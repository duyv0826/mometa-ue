#pragma once

#include "CoreMinimal.h"

/**
 * 借点机制（仅联机，填坑包五·命运骰与借点，已裁定）：
 *  - 同面数骰子才可借；借不到则不可借（UI 明示），不降级
 *  - 被借的骰子掷出点数后，物主下次投骰可选用该点数（仅下一次发起的投骰，不跨轮次）
 *  - 记录点数不可用于命运骰与回避骰；使用后清空；未使用则下次投骰后清空
 *  - 每场战斗全队 3 次借点次数，战斗结束重置；休整牌追加的骰子不计入
 */
class MOMETA_API FMometaDiceLending
{
public:
	struct FBorrowerState
	{
		int32 ReservedPoint = 0;		// 0 = 无记录
		bool bReservedFromOther = false;
	};

	void ResetBattle();

	/** 尝试借一颗 f 面骰（FromPlayer 借给 ToPlayer）。成功返回 true 并扣全队次数 */
	bool TryBorrow(int32 FromPlayer, int32 ToPlayer, int32 Faces);

	/** 某玩家当前可借出的同面数骰子数（由调用方按骰池统计） */
	void SetLendableFaces(int32 Player, int32 Faces, int32 Count);

	/** 被借骰掷出点数 → 记给物主 */
	void RecordPointForOwner(int32 OwnerPlayer, int32 Point);

	/** 物主下次投骰：是否使用记录点数（用后清空） */
	int32 ConsumeReservedPoint(int32 Player);

	/** 一次投骰结束后未使用则清空（不跨轮次） */
	void OnRollFinished(int32 Player);

	int32 GetTeamBorrowLeft() const { return TeamBorrowLeft; }

private:
	static constexpr int32 TeamBorrowMax = 3;
	int32 TeamBorrowLeft = TeamBorrowMax;
	TMap<int32, TMap<int32, int32>> Lendable;	// Player -> Faces -> Count
	TMap<int32, FBorrowerState> States;
};
