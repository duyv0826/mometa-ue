#pragma once

#include "CoreMinimal.h"

/**
 * 角色特性（被动）——数值来自 characters.json trait/trait_config，M 形态=特性等级+1
 * 闻笙·修复者：每轮首次成功登记防御 → 全队生命比例最低者 +2（M +3）；治疗每轮上限 6→8
 * 陆砚·证人：每轮首次含有效自然点的普通投骰后，记录最高一枚自然点为「证据」（1-12）
 * 岑烬·守灯人：敌方回合首次受最终伤害时，最多 2 点转为「余烬」延后结算（上限 8）；M 形态 3/12
 */
class MOMETA_API FMometaTraitSystem
{
public:
	void Init(const FString& InCharId, int32 InTraitLevel);
	void OnRoundStart();

	/** 闻笙：防御牌成功登记时触发；返回治疗量（0=无治疗） */
	int32 OnDefenseRegistered(int32 TargetHp, int32 TargetMaxHp);

	/** 陆砚：普通投骰后记录证据；返回是否记录 */
	bool OnNormalRoll(int32 NaturalPoint);
	int32 GetEvidence() const { return Evidence; }
	int32 ConsumeEvidence() { const int32 E = Evidence; Evidence = 0; return E; }

	/** 岑烬：敌方伤害转余烬；返回实际立即受伤，余烬入池 */
	struct FEmberResult { int32 ImmediateDamage = 0; int32 Deferred = 0; };
	FEmberResult OnEnemyDamage(int32 Damage);
	/** 余烬结算（后续轮次） */
	int32 FlushEmber(int32 MaxAmount);

	int32 GetHealPerRoundLeft() const { return HealLeftThisRound; }

private:
	FString CharId;
	int32 TraitLevel = 1;		// 1=常态，2=M 形态
	int32 HealLeftThisRound = 0;
	bool bDefenseTriggeredThisRound = false;
	int32 Evidence = 0;
	bool bRollTriggeredThisRound = false;
	int32 EmberPool = 0;
	bool bEmberTriggeredThisTurn = false;
};
