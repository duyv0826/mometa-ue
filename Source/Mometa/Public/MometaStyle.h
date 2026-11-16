#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateStyle.h"

/**
 * Mometa 视觉样式（线描淡彩 · 六色体系）
 * 依据《游戏美术规范 V1.1》五色基底 + 每角色可变强调色：
 *   纸白 #F1E6D2 / 暖金 #C99559 / 赭棕 #896344 / 青灰 #6F8790 / 深青 #314B51
 * UI 层（C2）：代表色可大面积用；画面层收束（代表色只在瞳/意念物/刻痕）。
 */
class MOMETA_API FMometaStyle
{
public:
	static void Initialize();
	static void Shutdown();
	static const ISlateStyle& Get();
	static bool IsReady() { return StyleSet.IsValid(); }
	static FName GetStyleSetName();

	// 六色基底
	static const FLinearColor PaperWhite;
	static const FLinearColor WarmGold;
	static const FLinearColor Umber;
	static const FLinearColor BlueGrey;
	static const FLinearColor DeepInk;

	/** 代表色 → UI 强调（按角色） */
	static FLinearColor SignatureColor(const FString& CharacterId);

private:
	static TSharedPtr<FSlateStyleSet> StyleSet;
};
