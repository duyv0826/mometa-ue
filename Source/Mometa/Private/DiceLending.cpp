#include "DiceLending.h"

void FMometaDiceLending::ResetBattle()
{
	TeamBorrowLeft = TeamBorrowMax;
	Lendable.Reset();
	States.Reset();
}

void FMometaDiceLending::SetLendableFaces(int32 Player, int32 Faces, int32 Count)
{
	Lendable.FindOrAdd(Player).FindOrAdd(Faces) = Count;
}

bool FMometaDiceLending::TryBorrow(int32 FromPlayer, int32 ToPlayer, int32 Faces)
{
	if (TeamBorrowLeft <= 0) return false;
	if (FromPlayer == ToPlayer) return false;

	TMap<int32, int32>* FacesMap = Lendable.Find(FromPlayer);
	if (!FacesMap) return false;
	int32* Count = FacesMap->Find(Faces);
	if (!Count || *Count <= 0) return false; // 借不到同面数：不可借（不降级）

	(*Count)--;
	TeamBorrowLeft--;
	return true;
}

void FMometaDiceLending::RecordPointForOwner(int32 OwnerPlayer, int32 Point)
{
	FBorrowerState& S = States.FindOrAdd(OwnerPlayer);
	S.ReservedPoint = Point;
	S.bReservedFromOther = true;
}

int32 FMometaDiceLending::ConsumeReservedPoint(int32 Player)
{
	FBorrowerState* S = States.Find(Player);
	if (!S || S->ReservedPoint <= 0) return 0;
	const int32 P = S->ReservedPoint;
	S->ReservedPoint = 0;
	S->bReservedFromOther = false;
	return P;
}

void FMometaDiceLending::OnRollFinished(int32 Player)
{
	// 未使用则清空（不跨轮次保留）
	FBorrowerState* S = States.Find(Player);
	if (S && S->ReservedPoint > 0)
	{
		S->ReservedPoint = 0;
		S->bReservedFromOther = false;
	}
}
