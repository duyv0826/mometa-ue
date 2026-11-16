#include "TraitSystem.h"

void FMometaTraitSystem::Init(const FString& InCharId, int32 InTraitLevel)
{
	CharId = InCharId;
	TraitLevel = FMath::Max(1, InTraitLevel);
	EmberPool = 0;
	Evidence = 0;
	OnRoundStart();
}

void FMometaTraitSystem::OnRoundStart()
{
	bDefenseTriggeredThisRound = false;
	bRollTriggeredThisRound = false;
	bEmberTriggeredThisTurn = false;
	// 闻笙治疗每轮上限：常态 6，M 形态 8
	HealLeftThisRound = (CharId == TEXT("wen_sheng")) ? (TraitLevel >= 2 ? 8 : 6) : 0;
}

int32 FMometaTraitSystem::OnDefenseRegistered(int32 TargetHp, int32 TargetMaxHp)
{
	if (CharId != TEXT("wen_sheng")) return 0;
	if (bDefenseTriggeredThisRound) return 0;
	bDefenseTriggeredThisRound = true;

	const int32 Heal = (TraitLevel >= 2) ? 3 : 2; // M 形态 +3
	const int32 Actual = FMath::Min(Heal, HealLeftThisRound);
	HealLeftThisRound -= Actual;
	(void)TargetHp; (void)TargetMaxHp; // 调用方负责选「生命比例最低者」
	return Actual;
}

bool FMometaTraitSystem::OnNormalRoll(int32 NaturalPoint)
{
	if (CharId != TEXT("lu_yan")) return false;
	if (bRollTriggeredThisRound) return false;
	if (NaturalPoint <= 0) return false;
	bRollTriggeredThisRound = true;
	Evidence = FMath::Clamp(NaturalPoint, 1, 12);
	return true;
}

FMometaTraitSystem::FEmberResult FMometaTraitSystem::OnEnemyDamage(int32 Damage)
{
	FEmberResult R;
	if (CharId != TEXT("cen_jin") || bEmberTriggeredThisTurn)
	{
		R.ImmediateDamage = Damage;
		return R;
	}
	bEmberTriggeredThisTurn = true;
	const int32 Cap = (TraitLevel >= 2) ? 3 : 2;			// M 形态转 3
	const int32 PoolCap = (TraitLevel >= 2) ? 12 : 8;		// M 形态上限 12
	const int32 Deferred = FMath::Min3(Cap, Damage, PoolCap - EmberPool);
	EmberPool += Deferred;
	R.Deferred = Deferred;
	R.ImmediateDamage = Damage - Deferred;
	return R;
}

int32 FMometaTraitSystem::FlushEmber(int32 MaxAmount)
{
	const int32 Flush = FMath::Min(EmberPool, MaxAmount);
	EmberPool -= Flush;
	return Flush;
}
