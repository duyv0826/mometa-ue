#include "RunSystem.h"

TArray<FMometaRunSystem::FNodeCandidate> FMometaRunSystem::GenerateDoors(const FMapDef& Map, const FRunState& State, int32 Seed) const
{
	TArray<FNodeCandidate> Doors;

	// 第 12 节点固定 Boss（填坑包八）
	if (State.Layer >= 11)
	{
		FNodeCandidate Boss;
		Boss.Type = ENodeType::Battle;
		Boss.Label = TEXT("Map Boss");
		Doors.Add(Boss);
		return Doors;
	}

	FRandomStream Stream(Seed);

	// 保底：11 个可选节点至少含 1 个线索或危机 —— 还没出过且本层是最后可选层时强制
	const bool bForceClueOrCrisis =
		(State.ClueOrCrisisSeen == 0 && State.Layer == 10);

	for (int32 i = 0; i < 3; ++i)
	{
		FNodeCandidate C;
		if (bForceClueOrCrisis && i == 0)
		{
			C.Type = (Stream.RandRange(0, 1) == 0) ? ENodeType::Clue : ENodeType::Crisis;
		}
		else
		{
			// 按权重抽（同类型可重复）
			int32 Total = 0;
			for (const auto& W : Map.Weights) Total += FMath::Max(0, W.Value);
			int32 Roll = Stream.RandRange(0, FMath::Max(0, Total - 1));
			C.Type = ENodeType::Battle;
			for (const auto& W : Map.Weights)
			{
				Roll -= FMath::Max(0, W.Value);
				if (Roll < 0) { C.Type = W.Key; break; }
			}
		}

		static const TCHAR* Names[] = { TEXT("战斗"), TEXT("事件"), TEXT("危机"), TEXT("时坛"), TEXT("秘境"), TEXT("线索"), TEXT("奇遇") };
		C.Label = Names[(int32)C.Type];
		Doors.Add(C);
	}
	return Doors;
}

void FMometaRunSystem::EnterNode(FRunState& State, ENodeType Type)
{
	State.Path.Add(Type);
	if (Type == ENodeType::Clue || Type == ENodeType::Crisis)
	{
		State.ClueOrCrisisSeen++;
	}
	State.Layer++;
	if (State.Layer >= 12)
	{
		State.bBossDefeated = true; // boss 战胜判定由战斗系统回调
	}
}

FMometaRunSystem::EEventOutcome FMometaRunSystem::ResolveEventChoice(const FEventChoice& Choice, int32 Seed) const
{
	FRandomStream Stream(Seed);
	const int32 Total = Choice.PReward + Choice.PBattle + Choice.PEmpty;
	const int32 Roll = Stream.RandRange(0, FMath::Max(0, Total - 1));
	if (Roll < Choice.PReward) return EEventOutcome::Reward;
	if (Roll < Choice.PReward + Choice.PBattle) return EEventOutcome::Battle;
	return EEventOutcome::Empty;
}

TArray<FString> FMometaRunSystem::RollRewardCards(const TArray<FString>& Pool, int32 Count, int32 Seed) const
{
	FRandomStream Stream(Seed);
	TArray<FString> Shuffled = Pool;
	for (int32 i = Shuffled.Num() - 1; i > 0; --i)
	{
		Shuffled.Swap(i, Stream.RandRange(0, i));
	}
	if (Shuffled.Num() > Count) Shuffled.SetNum(Count);
	return Shuffled;
}

FMometaRunSystem::FAltarResult FMometaRunSystem::ResolveAltar(EAltarPick Pick, int32 AltarEnergy, int32 AltarHeal) const
{
	FAltarResult R;
	switch (Pick)
	{
	case EAltarPick::Energy: R.EnergyGain = AltarEnergy; break;
	case EAltarPick::Sigil:  R.bSigilLit = true; break;
	case EAltarPick::Heal:   R.HealGain = AltarHeal; break;
	}
	return R;
}

FMometaRunSystem::FPuzzleSession FMometaRunSystem::BeginPuzzle(const FPuzzleDef& Def) const
{
	FPuzzleSession S;
	S.PuzzleId = Def.Id;
	S.AttemptsLeft = Def.MaxAttempts;
	S.bSolved = false;
	if (Def.Type == TEXT("jugs") && Def.Capacities.Num() > 0)
	{
		S.JugState.Init(0, Def.Capacities.Num());
	}
	return S;
}

bool FMometaRunSystem::PuzzleJugOp(FPuzzleSession& S, const FPuzzleDef& Def, const FString& Op, int32 A, int32 B)
{
	if (S.bSolved || Def.Type != TEXT("jugs")) return false;
	if (!S.JugState.IsValidIndex(A)) return false;

	if (Op == TEXT("fill")) S.JugState[A] = Def.Capacities[A];
	else if (Op == TEXT("empty")) S.JugState[A] = 0;
	else if (Op == TEXT("transfer"))
	{
		if (!S.JugState.IsValidIndex(B)) return false;
		const int32 Space = Def.Capacities[B] - S.JugState[B];
		const int32 Moved = FMath::Min(Space, S.JugState[A]);
		S.JugState[B] += Moved;
		S.JugState[A] -= Moved;
	}
	else return false;

	// 达标：任一容器恰为 target
	for (int32 i = 0; i < S.JugState.Num(); ++i)
	{
		if (S.JugState[i] == Def.Target) { S.bSolved = true; return true; }
	}
	return true;
}

bool FMometaRunSystem::PuzzleSubmit(FPuzzleSession& S, const FPuzzleDef& Def, int32 Answer)
{
	if (S.bSolved) return true;
	const bool bMatch = Def.AnswerText.IsEmpty()
		? (Answer == Def.Answer)
		: (Def.AnswerText == LexToString(Answer));
	if (bMatch)
	{
		S.bSolved = true;
		return true;
	}
	S.AttemptsLeft--;
	return false;
}

bool FMometaRunSystem::IsPuzzleFailed(const FPuzzleSession& S, const FPuzzleDef& Def) const
{
	return !S.bSolved && S.AttemptsLeft <= 0;
}

int32 FMometaRunSystem::ResolveClue(FRunState& State) const
{
	if (State.BossBuffCount > 0)
	{
		State.BossBuffCount--;
		return 1;
	}
	return 0;
}

int32 FMometaRunSystem::RollWeighted(const TMap<ENodeType, int32>& Weights, int32 SkipMask, int32 Seed) const
{
	FRandomStream Stream(Seed);
	int32 Total = 0;
	for (const auto& W : Weights)
	{
		if (SkipMask & (1 << (int32)W.Key)) continue;
		Total += FMath::Max(0, W.Value);
	}
	int32 Roll = Stream.RandRange(0, FMath::Max(0, Total - 1));
	for (const auto& W : Weights)
	{
		if (SkipMask & (1 << (int32)W.Key)) continue;
		Roll -= FMath::Max(0, W.Value);
		if (Roll < 0) return (int32)W.Key;
	}
	return (int32)ENodeType::Battle;
}
