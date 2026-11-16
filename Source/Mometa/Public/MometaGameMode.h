#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MometaTypes.h"
#include "BattleSystem.h"
#include "MometaGameMode.generated.h"

class UMometaBattleWidget;

/** 最小游戏模式：加载数据 → 选人/战斗纵切（UMG 界面接入） */
UCLASS()
class MOMETA_API AMometaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Mometa")
	void StartTestBattle(const FString& CharacterId, const FString& EnemyId, int32 MapIndex);

	FMometaBattleSystem::FBattleInit BuildBattleInit(const FString& CharacterId, const FString& EnemyId, int32 MapIndex) const;

protected:
	UFUNCTION() void OnCardPicked(int32 HandIndex);
	UFUNCTION() void OnEndTurn();
	void RefreshUI();

	FMometaBattleSystem Battle;

	UPROPERTY() UMometaBattleWidget* BattleUI = nullptr;
	int32 MaxPlayerHp = 36;
	int32 MaxEnemyHp = 30;
	int32 CurrentMapIndex = 0;
};
