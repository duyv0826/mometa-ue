#pragma once

#include "CoreMinimal.h"
#include "MometaTypes.h"
#include "DiceSystem.h"
#include "CardSystem.h"

/**
 * 战斗结算（纯逻辑）
 * 核心裁定（「给浮生-填坑包」二·卡牌与战斗）：
 *  「一次战斗交互 = 一次攻防投骰：双方各投，差值 = 我方 − 敌方。
 *   差值 > 0 敌方受伤，< 0 我方受伤，绝对值 = 伤害量。
 *   攻击牌决定『是否获得进攻资格』，防御牌决定『提高我方该次投骰点数』。」
 *  - 多骰求和；骰面受三角牌序升/降阶
 *  - 迈进/退守：双向同时改变双方攻击值（±1/±3/±8 按图），本场战斗内
 *  - 反应窗口：怪物攻击投骰完成后、结算伤害前，未打防御牌者可投回避骰
 *  - 回避：>攻击骰点=闪避；= =半伤且敌方受原伤；< =全伤且接下来两个轮次受伤 +50%
 *  - 命运骰 1~36 可替代任意普通骰（每局每人一次，同节点限一次）
 */
class MOMETA_API FMometaBattleSystem
{
public:
	struct FBattleInit
	{
		int32 PlayerHp = 36;
		int32 PlayerAttackAttr = 3;		// characters.attack
		int32 PlayerDefenseAttr = 0;
		int32 EnemyHp = 30;
		int32 EnemyDefense = 0;
		TArray<FEnemyMove> EnemyCycle;
		int32 MapIndex = 0;				// 0/1/2 —— stance by_map 与抽牌用
		int32 TRange = 4;				// 本图 T 值
		int32 Seed = 0;
	};

	/** 战斗流程阶段 */
	enum class EPhase : uint8
	{
		PlayerTurn,			// 玩家出牌阶段
		PlayerAttackRoll,	// 玩家发起攻防投骰
		EnemyTurn,			// 敌方行动
		EnemyRollReaction,	// 敌方投骰后 → 反应窗口（回避骰）
		BattleEnd
	};

	void Init(const FBattleInit& InInit);

	/** 战斗正式开始：起手抽牌+开局保底（须在 Cards().InitRun 之后调用） */
	void StartBattle(int32 InitialDraw);

	// ---- 玩家回合 ----
	void BeginPlayerTurn(int32 DrawCount);
	bool TryPlayCard(int32 HandIndex, FString& OutError);
	bool CanAttackThisTurn() const { return bAttackQualified; }
	int32 GetPlaysLeft() const { return PlaysLeft; }

	/** 玩家攻击：一次攻防投骰（攻击牌已打出→进攻资格） */
	int32 ResolvePlayerAttack(bool bUseFateDie, int32 FateValue);

	// ---- 敌方回合 ----
	FEnemyMove PeekEnemyMove() const;
	/** 敌方攻击结算前返回其骰点；随后进入反应窗口 */
	int32 BeginEnemyAttack(bool bUseFateDie, int32 FateValue);
	/** 反应窗口：使用回避骰（每场一次）。返回回避结果 */
	enum class EDodgeResult : uint8 { Miss, Half, Hit };
	EDodgeResult ResolveDodge(bool bUseDodge);
	/** 反应窗口结束，落伤害 */
	int32 ApplyEnemyDamage(EDodgeResult Dodge);

	// ---- 状态查询 ----
	int32 GetPlayerHp() const { return PlayerHp; }
	int32 GetEnemyHp() const { return EnemyHp; }
	bool IsBattleOver() const { return PlayerHp <= 0 || EnemyHp <= 0; }
	bool IsPlayerWin() const { return EnemyHp <= 0 && PlayerHp > 0; }
	EPhase GetPhase() const { return Phase; }
	FMometaCardSystem& Cards() { return CardSys; }
	FMometaDice& Dice() { return DiceSys; }

	// 迈进/退守（双向，本场战斗内）
	void ApplyStance(int32 DeltaByMap);

private:
	int32 CurrentEnemyMoveIdx = 0;
	int32 PlayerHp = 36, EnemyHp = 30;
	int32 PlayerAttackAttr = 3, PlayerDefenseAttr = 0, EnemyDefense = 0;
	int32 StanceDelta = 0;				// 双方同加减的攻击值
	int32 MapIndex = 0, TRange = 4;
	int32 PlaysLeft = 0;
	bool bAttackQualified = false;
	bool bDefensePlayedThisTurn = false;
	bool bDodgeUsed = false;			// 每场一次
	int32 PendingVulnerableRounds = 0;	// 回避失败：两轮 +50%
	int32 LastEnemyRollTotal = 0;
	int32 FaceStepDelta = 0;			// 三角牌序升/降阶累计（-1/0/+1）
	TArray<FEnemyMove> EnemyCycle;
	EPhase Phase = EPhase::PlayerTurn;
	FMometaDice DiceSys;
	FMometaCardSystem CardSys;
};
