#include "MometaRunController.h"
#include "MometaDataSubsystem.h"
#include "MometaSaveGame.h"
#include "Engine/GameInstance.h"

bool UMometaRunController::StartRun(const FString& CharacterId, int32 Seed)
{
	if (!Data)
	{
		// 延迟绑定：第一次调用时从 GameInstance 取
		if (UGameInstance* GI = Cast<UGameInstance>(GetOuter()))
		{
			Data = GI->GetSubsystem<UMometaDataSubsystem>();
		}
	}
	if (!Data || Data->GetCards().Num() == 0) return false;

	CharId = CharacterId;
	SeedCounter = Seed;
	RunState = FMometaRunSystem::FRunState();
	LendSys.ResetBattle();

	// 塔罗：账号级累积 → 起始馈赠
	UMometaSaveGame* Save = UMometaSaveGame::LoadOrCreate();
	TarotSys.InitRun(Save->LitArcana, Data->GetRules().EnergyMax);

	// 牌库：基础牌 + 角色专属前 2 张
	const FCharacterDef* C = Data->GetCharacters().Find(CharId);
	if (!C) return false;
	TArray<FString> CharDeck;
	if (C->Deck.Num() >= 2) CharDeck = { C->Deck[0], C->Deck[1] };
	BattleSys.Cards().InitRun(Data->BuildBaseDeck(), CharDeck, Data->GetCards(), NextSeed());

	// 玩家血量随局推进（战斗外不自动恢复，填坑包十）；此处直接开第一场前记录
	Save->Runs++;
	Save->SaveToSlot();
	return true;
}

TArray<FMometaRunSystem::FNodeCandidate> UMometaRunController::GetDoors() const
{
	if (!Data || !Data->GetMaps().IsValidIndex(RunState.MapIndex)) return {};
	return RunSys.GenerateDoors(Data->GetMaps()[RunState.MapIndex], RunState, NextSeed());
}

UMometaRunController::FNodeEntry UMometaRunController::EnterDoor(int32 DoorIndex)
{
	FNodeEntry Entry;
	const TArray<FMometaRunSystem::FNodeCandidate> Doors = GetDoors();
	if (!Doors.IsValidIndex(DoorIndex)) return Entry;

	Entry.Type = Doors[DoorIndex].Type;
	Entry.Label = Doors[DoorIndex].Label;
	RunSys.EnterNode(RunState, Entry.Type);

	// 填充该节点内容
	if (!Data) return Entry;
	const FMapDef& Map = Data->GetMaps()[RunState.MapIndex];

	switch (Entry.Type)
	{
	case ENodeType::Event:
	{
		// 选本图事件
		TArray<FString> Ids;
		for (const auto& P : Data->GetEvents())
		{
			if (P.Value.MapIndex == RunState.MapIndex) Ids.Add(P.Key);
		}
		if (Ids.Num() > 0) Entry.EventId = Ids[NextSeed() % Ids.Num()];
		break;
	}
	case ENodeType::Puzzle:
	{
		TArray<FString> Ids;
		for (const auto& P : Data->GetPuzzles()) Ids.Add(P.Key);
		if (Ids.Num() > 0) Entry.PuzzleId = Ids[NextSeed() % Ids.Num()];
		break;
	}
	case ENodeType::Battle:
	case ENodeType::Crisis:
	case ENodeType::Encounter:
	{
		// 敌人：奇遇=精英+2 普通；危机=精英；战斗=普通
		TArray<FString> Pool;
		for (const auto& P : Data->GetEnemies())
		{
			Pool.Add(P.Key);
		}
		// 简化：按 id 前缀归图（flood_/pages_/obs_），取本图 1~3 个
		const FString Prefix = Map.Id.Left(4);
		TArray<FString> MapEnemies;
		for (const FString& Id : Pool)
		{
			if (Id.StartsWith(Prefix)) MapEnemies.Add(Id);
		}
		if (MapEnemies.Num() == 0) MapEnemies = Pool;
		const int32 Count = Entry.Type == ENodeType::Encounter ? 3 : 1;
		for (int32 i = 0; i < Count && MapEnemies.Num() > 0; ++i)
		{
			const int32 Idx = NextSeed() % MapEnemies.Num();
			Entry.EnemyIds.Add(MapEnemies[Idx]);
			MapEnemies.RemoveAt(Idx);
		}
		break;
	}
	default: break;
	}
	return Entry;
}

FMometaRunSystem::EEventOutcome UMometaRunController::ResolveEvent(const FString& EventId, int32 ChoiceIndex)
{
	const FEventDef* E = Data ? Data->GetEvents().Find(EventId) : nullptr;
	if (!E || !E->Choices.IsValidIndex(ChoiceIndex)) return FMometaRunSystem::EEventOutcome::Empty;
	return RunSys.ResolveEventChoice(E->Choices[ChoiceIndex], NextSeed());
}

FMometaRunSystem::FPuzzleSession UMometaRunController::BeginPuzzle(const FString& PuzzleId) const
{
	const FPuzzleDef* P = Data ? Data->GetPuzzles().Find(PuzzleId) : nullptr;
	return P ? RunSys.BeginPuzzle(*P) : FMometaRunSystem::FPuzzleSession();
}

bool UMometaRunController::PuzzleJugOp(FMometaRunSystem::FPuzzleSession& S, const FString& Op, int32 A, int32 B)
{
	const FPuzzleDef* P = Data ? Data->GetPuzzles().Find(S.PuzzleId) : nullptr;
	return P ? RunSys.PuzzleJugOp(S, *P, Op, A, B) : false;
}

bool UMometaRunController::PuzzleSubmit(FMometaRunSystem::FPuzzleSession& S, int32 Answer)
{
	const FPuzzleDef* P = Data ? Data->GetPuzzles().Find(S.PuzzleId) : nullptr;
	return P ? RunSys.PuzzleSubmit(S, *P, Answer) : false;
}

FMometaRunSystem::FAltarResult UMometaRunController::ResolveAltar(FMometaRunSystem::EAltarPick Pick)
{
	const FMometaRules& R = Data->GetRules();
	FMometaRunSystem::FAltarResult Result = RunSys.ResolveAltar(Pick, R.AltarEnergy, R.AltarHeal);
	if (Result.bSigilLit)
	{
		TarotSys.LightArcana(1 + (NextSeed() % 21)); // 点亮一个暗塔罗符
	}
	return Result;
}

TArray<FString> UMometaRunController::RollReward(const TArray<FString>& PoolOverride) const
{
	TArray<FString> Pool = PoolOverride;
	if (Pool.Num() == 0 && Data)
	{
		for (const auto& P : Data->GetCards())
		{
			// 已点亮（已拥有）的专属牌不再出现；基础牌全量
			if (P.Value.CharacterId == TEXT("base")) Pool.Add(P.Key);
			else if (P.Value.CharacterId == CharId && !TarotSys.LitThisRunHas(P.Value.Arcana)) Pool.Add(P.Key);
		}
	}
	return RunSys.RollRewardCards(Pool, 3, NextSeed());
}

void UMometaRunController::TakeRewardCard(const FString& CardId)
{
	if (CardId.IsEmpty()) return; // 放弃
	BattleSys.Cards().AddToMasterDeck(CardId);
}

int32 UMometaRunController::ResolveClue()
{
	return RunSys.ResolveClue(RunState);
}

FMometaBattleSystem::FBattleInit UMometaRunController::MakeBattle(const TArray<FString>& EnemyIds) const
{
	FMometaBattleSystem::FBattleInit Init;
	const FCharacterDef* C = Data ? Data->GetCharacters().Find(CharId) : nullptr;
	if (C)
	{
		Init.PlayerHp = BattleSys.GetPlayerHp() > 0 ? BattleSys.GetPlayerHp() : C->Hp;
		Init.PlayerAttackAttr = C->Attack;
		Init.PlayerDefenseAttr = C->Defense;
	}
	if (Data && EnemyIds.Num() > 0)
	{
		if (const FEnemyDef* E = Data->GetEnemies().Find(EnemyIds[0]))
		{
			Init.EnemyHp = E->HpSolo - RunState.BossBuffCount * 2; // 线索削增益的收益
			Init.EnemyDefense = E->Defense;
			Init.EnemyCycle = E->Cycle;
		}
	}
	Init.MapIndex = RunState.MapIndex;
	if (Data && Data->GetMaps().IsValidIndex(RunState.MapIndex))
	{
		const TArray<int32>& T = Data->GetMaps()[RunState.MapIndex].TRange;
		Init.TRange = T.Num() ? T[0] : 4;
	}
	Init.Seed = NextSeed();
	return Init;
}

void UMometaRunController::OnBattleEnded(bool bPlayerWin)
{
	if (bPlayerWin)
	{
		TarotSys.OnBattleEnd();
		if (RunState.Layer >= 12)
		{
			RunState.bBossDefeated = true;
		}
	}
	LendSys.ResetBattle(); // 全队借点次数战斗结束重置
}

bool UMometaRunController::IsRunOver() const
{
	if (BattleSys.GetPlayerHp() <= 0) return true;		// 全员归零判负
	if (RunState.bBossDefeated && RunState.MapIndex >= 2) return true; // 三图通关
	return false;
}
