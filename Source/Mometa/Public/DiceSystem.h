#pragma once

#include "CoreMinimal.h"
#include "MometaTypes.h"

/**
 * 骰子系统（纯逻辑，可单测）
 * 规则依据「给浮生-填坑包」：
 *  - 多骰合并 = 求和（裁定三）
 *  - 面数默认 d4，三角牌序升/降阶，d4 不可再降 / d12 不可再升（溢出=额外投一颗 d12）
 *  - 数量默认 1 颗，休整牌等可增至上限 3 颗，超出丢弃
 *  - 命运骰 1~36（= 3×d12），每局每人一次，同节点限用一次
 *  - 回避骰 1~(面数×3)，默认 d4 时 1~12；每场战斗每人一次
 */
class MOMETA_API FMometaDice
{
public:
	explicit FMometaDice(int32 InSeed = 0);

	/** 投 n 颗 f 面骰求和 */
	int32 Roll(int32 Faces, int32 Count);

	/** 命运骰：指定点数直接生效（1~36，调用方负责次数限制） */
	int32 RollFate(int32 ChosenValue);

	/** 回避骰：1~(Faces*3) */
	int32 RollDodge(int32 Faces);

	/** 升/降阶：d4-d6-d8-d12，越界规则见类注释 */
	static int32 StepFaces(int32 Faces, int32 Steps);

	FRandomStream& GetStream() { return Stream; }

private:
	FRandomStream Stream;
};
