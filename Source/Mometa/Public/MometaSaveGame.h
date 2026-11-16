#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MometaSaveGame.generated.h"

/**
 * 跨局存档（填坑包六·M 形态与塔罗）：
 * 「已点亮的牌名为账号级状态，跨局累积（对应『世界线由无数小签名连笔构成』）」
 * 「跨局累积的用途：决定开局的起始符馈赠数量」
 */
UCLASS()
class MOMETA_API UMometaSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** 已点亮的塔罗牌名（arcana 编号 1~21；愚人 0 开局自动亮） */
	UPROPERTY(BlueprintReadOnly, Category = "Mometa")
	TSet<int32> LitArcana;

	/** 累计深潜次数 / 通关次数（战绩） */
	UPROPERTY(BlueprintReadOnly, Category = "Mometa")
	int32 Runs = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Mometa")
	int32 Wins = 0;

	static const FString SlotName;

	static UMometaSaveGame* LoadOrCreate();
	bool SaveToSlot() const;

	/** 开局起始符馈赠数量（跨局累积的用途）：每累计 5 个点亮符馈赠 1 个，上限 3 */
	int32 GetStarterGiftCount() const { return FMath::Clamp(LitArcana.Num() / 5, 0, 3); }
};
