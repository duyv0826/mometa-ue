#include "DiceSystem.h"

FMometaDice::FMometaDice(int32 InSeed)
	: Stream(InSeed == 0 ? FMath::Rand() : InSeed)
{
}

int32 FMometaDice::Roll(int32 Faces, int32 Count)
{
	const int32 ClampedFaces = FMath::Clamp(Faces, 4, 12);
	const int32 ClampedCount = FMath::Clamp(Count, 1, 3);
	int32 Total = 0;
	for (int32 i = 0; i < ClampedCount; ++i)
	{
		Total += Stream.RandRange(1, ClampedFaces);
	}
	return Total;
}

int32 FMometaDice::RollFate(int32 ChosenValue)
{
	// 命运骰是指定点数生效；这里只做范围校验
	return FMath::Clamp(ChosenValue, 1, 36);
}

int32 FMometaDice::RollDodge(int32 Faces)
{
	const int32 Max = FMath::Clamp(Faces, 4, 12) * 3; // d4→12，d12→36
	return Stream.RandRange(1, Max);
}

int32 FMometaDice::StepFaces(int32 Faces, int32 Steps)
{
	static const int32 Ladder[] = { 4, 6, 8, 12 };
	int32 Idx = 0;
	for (int32 i = 0; i < 4; ++i)
	{
		if (Ladder[i] >= Faces) { Idx = i; break; }
	}
	Idx += Steps;
	if (Idx < 0) return 4;			// d4 不可再降
	if (Idx > 3) return 12;			// d12 不可再升（溢出由调用方改为额外骰）
	return Ladder[Idx];
}
