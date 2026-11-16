#include "CardSystem.h"

void FMometaCardSystem::InitRun(const TArray<FString>& BaseDeck, const TArray<FString>& CharDeck2, const TMap<FString, FCardDef>& InDefs, int32 InSeed)
{
	Defs = InDefs;
	Stream = FRandomStream(InSeed == 0 ? FMath::Rand() : InSeed);
	MasterDeck.Reset();
	for (const FString& Id : BaseDeck)
	{
		if (!Defs.Contains(Id)) continue;
		FCardInstance C; C.DefId = Id; C.bFromBase = true;
		MasterDeck.Add(C);
	}
	for (const FString& Id : CharDeck2)
	{
		if (!Defs.Contains(Id)) continue;
		FCardInstance C; C.DefId = Id; C.bFromBase = false;
		MasterDeck.Add(C);
	}
	EndBattle(); // 用 MasterDeck 初始化抽牌堆
}

void FMometaCardSystem::Shuffle(TArray<FCardInstance>& Pile)
{
	for (int32 i = Pile.Num() - 1; i > 0; --i)
	{
		const int32 j = Stream.RandRange(0, i);
		Pile.Swap(i, j);
	}
}

bool FMometaCardSystem::DrawOne(TArray<FCardInstance>& From, TArray<FCardInstance>& To)
{
	if (From.Num() == 0) return false;
	To.Add(From.Pop());
	return true;
}

void FMometaCardSystem::StartBattle(int32 DrawCount)
{
	EndBattle(); // 战斗开始总是从全量牌库洗牌
	DrawCards(DrawCount);

	// ====== 开局保底（填坑包·三） ======
	auto HasType = [this](ECardType T)->bool
	{
		for (const FCardInstance& C : Hand)
		{
			const FCardDef* Def = Defs.Find(C.DefId);
			if (Def && Def->Type == T) return true;
		}
		return false;
	};
	auto ReplaceOneWith = [this](ECardType T)
	{
		// 找一张非该类型的牌换回牌库，从牌库找一张该类型换进手
		for (int32 i = 0; i < Hand.Num(); ++i)
		{
			const FCardDef* Def = Defs.Find(Hand[i].DefId);
			if (!Def || Def->Type == T) continue;
			for (int32 j = 0; j < DrawPile.Num(); ++j)
			{
				const FCardDef* D2 = Defs.Find(DrawPile[j].DefId);
				if (D2 && D2->Type == T)
				{
					Swap(Hand[i], DrawPile[j]);
					return;
				}
			}
		}
	};
	if (!HasType(ECardType::Attack)) ReplaceOneWith(ECardType::Attack);
	if (!HasType(ECardType::Defense)) ReplaceOneWith(ECardType::Defense);
}

void FMometaCardSystem::DrawCards(int32 Count)
{
	const int32 Actual = Count + PendingExtraDraw;
	PendingExtraDraw = 0;
	for (int32 i = 0; i < Actual; ++i)
	{
		if (!DrawOne(DrawPile, Hand))
		{
			// 弃牌区洗回再抽
			if (DiscardPile.Num() > 0)
			{
				DrawPile = DiscardPile;
				DiscardPile.Reset();
				Shuffle(DrawPile);
				if (!DrawOne(DrawPile, Hand)) break;
			}
			else
			{
				break; // 牌源空：跳过抽牌（保底规则仍生效）
			}
		}
	}
}

bool FMometaCardSystem::PlayCard(int32 HandIndex, ECardType& OutType, FString& OutDefId)
{
	if (!Hand.IsValidIndex(HandIndex)) return false;
	const FCardDef* Def = Defs.Find(Hand[HandIndex].DefId);
	if (!Def) return false;

	// 填坑包·三角 4：打出战斗牌后禁止打出行动牌
	if (LastKind == ELastCardKind::Combat && Def->Type == ECardType::Action)
	{
		return false;
	}

	OutType = Def->Type;
	OutDefId = Def->Id;

	FCardInstance Card = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);
	Card.bTorn = true;
	TornPile.Add(Card); // 撕牌：打出即撕，战斗结束复原
	return true;
}

FMometaCardSystem::ETriangle FMometaCardSystem::ConsumeTriangle(ECardType JustPlayed)
{
	const ELastCardKind Prev = LastKind;
	ELastCardKind Now = ELastCardKind::None;
	switch (JustPlayed)
	{
	case ECardType::Attack:
	case ECardType::Defense: Now = ELastCardKind::Combat; break;
	case ECardType::Decision: Now = ELastCardKind::Decision; break;
	case ECardType::Action:   Now = ELastCardKind::Action; break;
	}
	LastKind = Now;

	if (Prev == ELastCardKind::None || Now == ELastCardKind::None) return ETriangle::None;

	if (Prev == ELastCardKind::Combat && Now == ELastCardKind::Decision)
	{
		PendingExtraDraw += 1; // 下回合多抽一张
		return ETriangle::CombatThenDecision;
	}
	if (Prev == ELastCardKind::Decision && Now == ELastCardKind::Action)
		return ETriangle::DecisionThenAction; // 多打出一次由调用方执行（不占 T）
	if (Prev == ELastCardKind::Action && Now == ELastCardKind::Combat)
		return ETriangle::ActionThenCombat;	  // 骰面升一阶
	if (Prev == ELastCardKind::Action && Now == ELastCardKind::Decision)
		return ETriangle::ActionThenDecision; // 数值减半
	if (Prev == ELastCardKind::Decision && Now == ELastCardKind::Combat)
		return ETriangle::DecisionThenCombat; // 骰面降一阶
	return ETriangle::None;
}

int32 FMometaCardSystem::DiscardOverflow(int32 HandLimit)
{
	int32 Discarded = 0;
	while (Hand.Num() > HandLimit)
	{
		const int32 Idx = Stream.RandRange(0, Hand.Num() - 1);
		DiscardPile.Add(Hand[Idx]);
		Hand.RemoveAt(Idx);
		++Discarded;
	}
	return Discarded;
}

void FMometaCardSystem::AddToMasterDeck(const FString& DefId)
{
	if (!Defs.Contains(DefId)) return;
	FCardInstance C;
	C.DefId = DefId;
	MasterDeck.Add(C);
	DrawPile.Add(C); // 立即可抽
}

void FMometaCardSystem::EndBattle()
{
	// 撕牌复原 + 全部回牌库
	for (FCardInstance& C : TornPile) C.bTorn = false;
	MasterDeck.Append(TornPile);
	TornPile.Reset();
	MasterDeck.Append(Hand);
	Hand.Reset();
	MasterDeck.Append(DiscardPile);
	DiscardPile.Reset();
	DrawPile = MasterDeck;
	Shuffle(DrawPile);
	LastKind = ELastCardKind::None;
	PendingExtraDraw = 0;
}
