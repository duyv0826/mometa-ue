#pragma once

#include "CoreMinimal.h"
#include "MometaTypes.h"

/**
 * 卡牌系统（纯逻辑，可单测）
 * 规则依据「给浮生-填坑包」：
 *  - 撕牌：战斗中打出的牌撕毁，战斗结束重置（裁定：撕牌=资源压力，取消自由弃牌）
 *  - 弃牌约束：仅手牌超过上限 8 时弃至 8，被弃的牌回牌库洗乱
 *  - 牌库抽空：弃牌区洗回；弃牌区也空则跳过抽牌
 *  - 开局保底：起手 5 张若无攻击牌则替换一张为基础攻击牌，无防御牌同理
 *  - 三角牌序：窗口=仅紧邻前一张，不跨回合
 */
class MOMETA_API FMometaCardSystem
{
public:
	void InitRun(const TArray<FString>& BaseDeck, const TArray<FString>& CharDeck2, const TMap<FString, FCardDef>& InDefs, int32 InSeed);

	/** 战斗开始：抽 N 张并应用开局保底 */
	void StartBattle(int32 DrawCount);

	/** 回合开始抽牌；牌库空则从弃牌区洗回；仍空则跳过 */
	void DrawCards(int32 Count);

	/** 打出一张牌（手牌下标）。返回 false 表示不能打（如战斗牌后禁打行动牌） */
	bool PlayCard(int32 HandIndex, ECardType& OutType, FString& OutDefId);

	/** 超限弃牌：手牌 > 上限时弃至上限，被弃的回牌库洗乱 */
	int32 DiscardOverflow(int32 HandLimit);

	/** 战斗结束：撕毁的牌复原，全部洗回牌库 */
	void EndBattle();

	/** 奖励入包：向总牌库加一张（立即可抽） */
	void AddToMasterDeck(const FString& DefId);

	/** 三角牌序结算（填坑包四）：返回效果类别 */
	enum class ETriangle : uint8
	{
		None,				// 无效果（或被禁止的组合在 PlayCard 已拦）
		CombatThenDecision,	// 1. 战斗→决策：下回合多抽一张
		DecisionThenAction,	// 2. 决策→行动：本张行动牌多打出一次
		ActionThenCombat,	// 3. 行动→战斗：本次投骰面数升一阶
		ActionThenDecision,	// 5. 行动→决策：本张决策牌数值减半
		DecisionThenCombat	// 6. 决策→战斗：本次投骰面数降一阶
	};
	ETriangle ConsumeTriangle(ECardType JustPlayed);

	const TArray<FCardInstance>& GetHand() const { return Hand; }
	int32 GetDrawCount() const { return DrawPile.Num(); }
	int32 GetDiscardCount() const { return DiscardPile.Num(); }
	int32 GetTornCount() const { return TornPile.Num(); }

private:
	void Shuffle(TArray<FCardInstance>& Pile);
	bool DrawOne(TArray<FCardInstance>& From, TArray<FCardInstance>& To);

	TMap<FString, FCardDef> Defs;
	TArray<FCardInstance> DrawPile;
	TArray<FCardInstance> Hand;
	TArray<FCardInstance> DiscardPile;
	TArray<FCardInstance> TornPile;
	TArray<FCardInstance> MasterDeck;	// 全量（撕牌复原用）
	ELastCardKind LastKind = ELastCardKind::None;
	FRandomStream Stream;
	int32 PendingExtraDraw = 0;			// 战斗→决策：下回合多抽一张
};
