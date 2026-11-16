#include "BattleSystem.h"

void FMometaBattleSystem::Init(const FBattleInit& InInit)
{
	PlayerHp = InInit.PlayerHp;
	PlayerAttackAttr = InInit.PlayerAttackAttr;
	PlayerDefenseAttr = InInit.PlayerDefenseAttr;
	EnemyHp = InInit.EnemyHp;
	EnemyDefense = InInit.EnemyDefense;
	EnemyCycle = InInit.EnemyCycle;
	MapIndex = FMath::Clamp(InInit.MapIndex, 0, 2);
	TRange = InInit.TRange;
	DiceSys = FMometaDice(InInit.Seed);
	StanceDelta = 0;
	CurrentEnemyMoveIdx = 0;
	bDodgeUsed = false;
	PendingVulnerableRounds = 0;
	FaceStepDelta = 0;
	Phase = EPhase::PlayerTurn;
}

void FMometaBattleSystem::StartBattle(int32 InitialDraw)
{
	CardSys.StartBattle(InitialDraw); // 含开局保底
	BeginPlayerTurn(0);               // 起手已在 StartBattle 抽完，本回合不再抽
}

void FMometaBattleSystem::BeginPlayerTurn(int32 DrawCount)
{
	bAttackQualified = false;
	bDefensePlayedThisTurn = false;
	PlaysLeft = TRange;					// T 值 = 本回合可出牌上限
	CardSys.DrawCards(DrawCount);		// 2/3/1 按图
	CardSys.DiscardOverflow(8);			// 手牌上限 8（超限弃回牌库）
	Phase = EPhase::PlayerTurn;
}

bool FMometaBattleSystem::TryPlayCard(int32 HandIndex, FString& OutError)
{
	if (Phase != EPhase::PlayerTurn) { OutError = TEXT("不在出牌阶段"); return false; }
	if (PlaysLeft <= 0) { OutError = TEXT("本回合出牌数已达 T 上限"); return false; }

	ECardType Type;
	FString DefId;
	if (!CardSys.PlayCard(HandIndex, Type, DefId))
	{
		OutError = TEXT("该牌当前不可打出（战斗牌后禁止行动牌，或下标无效）");
		return false;
	}

	// 三角牌序
	const FMometaCardSystem::ETriangle Tri = CardSys.ConsumeTriangle(Type);
	switch (Tri)
	{
	case FMometaCardSystem::ETriangle::ActionThenCombat:
		FaceStepDelta += 1;		// 骰面升一阶
		break;
	case FMometaCardSystem::ETriangle::DecisionThenCombat:
		FaceStepDelta -= 1;		// 骰面降一阶
		break;
	default: break;
	}

	if (Type == ECardType::Attack) bAttackQualified = true;
	if (Type == ECardType::Defense) bDefensePlayedThisTurn = true;

	// 迈进/退守：by_map[MapIndex] 双向（填坑包：节奏调节器）
	// 具体数值从卡牌定义读取由上层传入；此处记录资格，调 ApplyStance 落值
	--PlaysLeft;
	return true;
}

void FMometaBattleSystem::ApplyStance(int32 DeltaByMap)
{
	StanceDelta += DeltaByMap; // 双方同加减；攻击值钳制 ≥0 由结算处处理
}

int32 FMometaBattleSystem::ResolvePlayerAttack(bool bUseFateDie, int32 FateValue)
{
	// 一次攻防投骰：双方各投求和，差值=我方−敌方
	const int32 Faces = FMometaDice::StepFaces(4, FaceStepDelta);
	const int32 MyRoll = bUseFateDie ? DiceSys.RollFate(FateValue) : DiceSys.Roll(Faces, 1);
	const int32 EnemyRoll = DiceSys.Roll(Faces, 1);

	int32 MyTotal = MyRoll + FMath::Max(0, PlayerAttackAttr + StanceDelta) + PlayerDefenseAttr;
	int32 EnemyTotal = EnemyRoll + FMath::Max(0, EnemyDefense - StanceDelta / 2);
	const int32 Diff = MyTotal - EnemyTotal;

	if (Diff > 0) EnemyHp = FMath::Max(0, EnemyHp - Diff);
	// 差值≤0：按裁定「差值<0 我方受伤」，=0 无伤
	else if (Diff < 0) PlayerHp = FMath::Max(0, PlayerHp + Diff);

	Phase = EPhase::EnemyTurn;
	return Diff;
}

FEnemyMove FMometaBattleSystem::PeekEnemyMove() const
{
	if (EnemyCycle.Num() == 0) return FEnemyMove();
	return EnemyCycle[CurrentEnemyMoveIdx % EnemyCycle.Num()];
}

int32 FMometaBattleSystem::BeginEnemyAttack(bool bUseFateDie, int32 FateValue)
{
	const FEnemyMove Move = PeekEnemyMove();
	CurrentEnemyMoveIdx++;

	if (Move.Type != TEXT("attack"))
	{
		// guard / buff 类：不产生攻防投骰，直接进入回合尾
		LastEnemyRollTotal = 0;
		Phase = EPhase::EnemyRollReaction;
		return 0;
	}

	const int32 Faces = FMometaDice::StepFaces(4, FaceStepDelta);
	LastEnemyRollTotal = bUseFateDie ? DiceSys.RollFate(FateValue)
	                                 : DiceSys.Roll(Faces, 1) + Move.Value + FMath::Max(0, StanceDelta);
	Phase = EPhase::EnemyRollReaction;
	return LastEnemyRollTotal;
}

FMometaBattleSystem::EDodgeResult FMometaBattleSystem::ResolveDodge(bool bUseDodge)
{
	if (!bUseDodge || bDodgeUsed || bDefensePlayedThisTurn)
	{
		return EDodgeResult::Hit; // 不可用/已用/已防御 → 直接吃伤害路径
	}
	bDodgeUsed = true;
	const int32 DodgeVal = DiceSys.RollDodge(4); // 1~12（面数×3）
	if (DodgeVal > LastEnemyRollTotal) return EDodgeResult::Miss;
	if (DodgeVal == LastEnemyRollTotal) return EDodgeResult::Half;
	PendingVulnerableRounds = 2; // 接下来两个轮次受伤 +50%
	return EDodgeResult::Hit;
}

int32 FMometaBattleSystem::ApplyEnemyDamage(EDodgeResult Dodge)
{
	if (LastEnemyRollTotal <= 0) { Phase = EPhase::PlayerTurn; return 0; }

	int32 Damage = FMath::Max(1, LastEnemyRollTotal - FMath::Max(0, PlayerDefenseAttr));
	if (Dodge == EDodgeResult::Miss) Damage = 0;
	else if (Dodge == EDodgeResult::Half) Damage = FMath::Max(1, Damage / 2);

	if (PendingVulnerableRounds > 0)
	{
		Damage = Damage + Damage / 2; // +50%
		PendingVulnerableRounds--;
	}

	PlayerHp = FMath::Max(0, PlayerHp - Damage);
	// 半伤同时「怪物受到原伤害值」（回避=结果）
	if (Dodge == EDodgeResult::Half)
	{
		EnemyHp = FMath::Max(0, EnemyHp - FMath::Max(1, LastEnemyRollTotal - EnemyDefense));
	}

	Phase = IsBattleOver() ? EPhase::BattleEnd : EPhase::PlayerTurn;
	return Damage;
}
