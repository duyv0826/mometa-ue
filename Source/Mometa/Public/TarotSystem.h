#pragma once

#include "CoreMinimal.h"
#include "MometaTypes.h"

/**
 * 塔罗 / 能量 / M 形态系统（纯逻辑）
 * 填坑包六·M 形态与塔罗（已裁定）：
 *  - 已点亮牌名账号级跨局累积；愚人(0)开局自动亮；世界牌(21)是触发卡
 *  - 单局进入条件：本局点亮符数 ≥ 3 且能量已满 → 打出世界牌进入 M 形态
 *  - M 形态效果（最小改动方案）：提升能量上限与特性等级，持续至本场战斗结束，
 *    不可主动退出，同局不可重复进入；三名玩家可同时进入，各自独立叠加
 *  - 能量：有标记（上/下）的牌按三角牌序打出时积攒；无标记不积攒也不中断链
 *    （填坑包七，标注「最需要确认」）
 */
class MOMETA_API FMometaTarotSystem
{
public:
	void InitRun(const TSet<int32>& InAccountLit, int32 InEnergyMax);

	/** 打出一张牌：按方向标记与三角牌序结果积攒能量 */
	void OnCardPlayed(ECardDirection Dir, bool bTriangleSucceeded);

	/** 点亮牌名（打出过该牌名）；愚人自动亮由 InitRun 处理 */
	void LightArcana(int32 Arcana);

	/** 本局点亮数（含愚人） */
	int32 GetLitCountThisRun() const { return LitThisRun.Num(); }
	/** 本局是否已点亮某牌名 */
	bool LitThisRunHas(int32 Arcana) const { return LitThisRun.Contains(Arcana); }

	/** 能量 */
	int32 GetEnergy() const { return Energy; }
	int32 GetEnergyMax() const { return bMForm ? EnergyMax + EnergyMax / 2 : EnergyMax; }
	bool IsEnergyFull() const { return Energy >= GetEnergyMax(); }

	/** 能否打出世界牌进入 M 形态（本局点亮≥3 + 能量满 + 未进过） */
	bool CanEnterMForm() const;

	/** 打出世界牌：进入 M 形态（返回 false 表示条件不满足） */
	bool TryEnterMForm();

	bool IsMForm() const { return bMForm; }
	bool HasEnteredMFormThisRun() const { return bEnteredMForm; }

	/** M 形态效果：特性等级提升（+1 级，调用方读取） */
	int32 GetTraitLevelBonus() const { return bMForm ? 1 : 0; }

	/** 战斗结束：M 形态按裁定「持续至本场战斗结束」 */
	void OnBattleEnd();

	/** 局结束：把本局点亮合并进账号级集合 */
	TSet<int32> MergeToAccount(TSet<int32>& AccountLit) const;

	/** 每次成功三角积攒的能量值（有标记牌） */
	static constexpr int32 EnergyPerMatch = 1;

private:
	TSet<int32> LitThisRun;
	int32 Energy = 0;
	int32 EnergyMax = 100;
	bool bMForm = false;
	bool bEnteredMForm = false;
};
