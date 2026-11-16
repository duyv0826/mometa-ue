#include "TarotSystem.h"

void FMometaTarotSystem::InitRun(const TSet<int32>& InAccountLit, int32 InEnergyMax)
{
	EnergyMax = InEnergyMax;
	Energy = 0;
	bMForm = false;
	bEnteredMForm = false;
	LitThisRun.Reset();
	LitThisRun.Add(0); // 愚人符：游戏开始时自动点亮（新的开始）
	// 起始符馈赠：账号级累积折算（每 5 个点亮馈赠 1 个，上限 3），直接点亮
	int32 Gift = FMath::Clamp(InAccountLit.Num() / 5, 0, 3);
	for (int32 Arcana = 1; Arcana <= 21 && Gift > 0; ++Arcana)
	{
		if (!LitThisRun.Contains(Arcana))
		{
			LitThisRun.Add(Arcana);
			--Gift;
		}
	}
}

void FMometaTarotSystem::OnCardPlayed(ECardDirection Dir, bool bTriangleSucceeded)
{
	// 无标记牌：不积攒、也不中断已积累的能量链（填坑包七）
	if (Dir == ECardDirection::None) return;
	if (bTriangleSucceeded)
	{
		Energy = FMath::Min(Energy + EnergyPerMatch, GetEnergyMax());
	}
}

void FMometaTarotSystem::LightArcana(int32 Arcana)
{
	if (Arcana >= 0 && Arcana <= 21)
	{
		LitThisRun.Add(Arcana);
	}
}

bool FMometaTarotSystem::CanEnterMForm() const
{
	// 世界牌仅能在其他牌名均已点亮且能量已满的情况下打出（设计原文）；
	// 填坑包放宽为：单局点亮符数 ≥ 3 且能量已满即可打出世界牌
	return !bEnteredMForm && LitThisRun.Num() >= 3 && IsEnergyFull();
}

bool FMometaTarotSystem::TryEnterMForm()
{
	if (!CanEnterMForm()) return false;
	bMForm = true;
	bEnteredMForm = true; // 同一局内不可重复进入
	LitThisRun.Add(21);   // 世界牌点亮
	return true;
}

void FMometaTarotSystem::OnBattleEnd()
{
	// M 形态持续至本场战斗结束
	bMForm = false;
}

TSet<int32> FMometaTarotSystem::MergeToAccount(TSet<int32>& AccountLit) const
{
	for (int32 A : LitThisRun)
	{
		AccountLit.Add(A);
	}
	return AccountLit;
}
