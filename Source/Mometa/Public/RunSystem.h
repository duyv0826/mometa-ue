#pragma once

#include "CoreMinimal.h"
#include "MometaTypes.h"

/**
 * 局内推进系统：地图/节点/门扉/奖励/事件/解谜/时坛/线索
 * 规则依据「给浮生-填坑包」：
 *  - 八·节点与门扉：七类按权重抽取；门扉每次 3 候选选 1；同类型可重复；
 *    每张图 11 个可选节点至少含 1 线索或危机；boss 占第 12 节点
 *  - 事件随机效果：奖励或战斗或空（按 choice.probabilities 掷）
 *  - 奖励：基础牌+角色专属随机 3 张选 1；已点亮专属牌不再出现；可放弃
 *  - 时坛：能量 +30 / 点亮一符 / 回复 6 血（各自独立选择）
 *  - 秘境：解谜 jugs/logic/order，max_attempts 次内成功得双倍奖励，失败扣 damage 血
 *  - 线索：看 boss 形象一角 + 删除一个 boss 增益
 *  - 奇遇：精英+2 普通，胜得本图强力法器（换图丢弃）
 */
class MOMETA_API FMometaRunSystem
{
public:
	struct FNodeCandidate
	{
		ENodeType Type = ENodeType::Battle;
		FString Label;
	};

	struct FRunState
	{
		int32 MapIndex = 0;
		int32 Layer = 0;				// 0..11；Layer==11 为 boss 节点
		int32 BossBuffCount = 2;		// boss 初始增益数（线索可削）
		bool bBossDefeated = false;
		TArray<ENodeType> Path;			// 走过的节点类型（路线记录）
		int32 ClueOrCrisisSeen = 0;		// 本图已出的线索/危机数（保底用）
	};

	/** 生成下一扇门的 3 个候选（第 12 层固定为 Boss） */
	TArray<FNodeCandidate> GenerateDoors(const FMapDef& Map, const FRunState& State, int32 Seed) const;

	/** 进入节点后推进层数 */
	void EnterNode(FRunState& State, ENodeType Type);

	// ---- 事件 ----
	enum class EEventOutcome : uint8 { Reward, Battle, Empty };
	EEventOutcome ResolveEventChoice(const struct FEventChoice& Choice, int32 Seed) const;

	// ---- 奖励：3 张选 1（可放弃返回 INDEX_NONE） ----
	TArray<FString> RollRewardCards(const TArray<FString>& Pool, int32 Count, int32 Seed) const;

	// ---- 时坛 ----
	enum class EAltarPick : uint8 { Energy, Sigil, Heal };
	struct FAltarResult { int32 EnergyGain = 0; int32 HealGain = 0; bool bSigilLit = false; };
	FAltarResult ResolveAltar(EAltarPick Pick, int32 AltarEnergy, int32 AltarHeal) const;

	// ---- 秘境（解谜会话） ----
	struct FPuzzleSession
	{
		FString PuzzleId;
		int32 AttemptsLeft = 2;
		bool bSolved = false;
		TArray<int32> JugState;			// jugs 当前水量
	};
	FPuzzleSession BeginPuzzle(const struct FPuzzleDef& Def) const;
	/** jugs 操作：Fill=装满 i，Empty=倒空 i，Transfer=i→j */
	bool PuzzleJugOp(FPuzzleSession& S, const struct FPuzzleDef& Def, const FString& Op, int32 A, int32 B);
	/** 提交答案（logic/order）；jugs 用 PuzzleJugOp 达标自动解 */
	bool PuzzleSubmit(FPuzzleSession& S, const struct FPuzzleDef& Def, int32 Answer);
	bool IsPuzzleFailed(const FPuzzleSession& S, const struct FPuzzleDef& Def) const;

	// ---- 线索 ----
	int32 ResolveClue(FRunState& State) const; // 返回削掉的增益数（0/1）

	// ---- 掷骰 ----
	int32 RollWeighted(const TMap<ENodeType, int32>& Weights, int32 SkipMask, int32 Seed) const;
};
