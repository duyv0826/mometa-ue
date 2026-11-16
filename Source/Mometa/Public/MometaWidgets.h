#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MometaTypes.h"
#include "MometaWidgets.generated.h"

class UButton;
class UTextBlock;
class UProgressBar;
class UHorizontalBox;
class UVerticalBox;

/**
 * 按钮点击代理：纯代码 UI 里定位「谁被点了」的标准做法——
 * 每个按钮一个代理对象，携带 Index/Payload，点击广播给所属界面。
 */
UCLASS()
class MOMETA_API UMometaButtonProxy : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Index = INDEX_NONE;
	UPROPERTY() FString Payload;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnProxyClicked, UMometaButtonProxy*, Proxy);
	UPROPERTY() FOnProxyClicked OnClicked;

	UFUNCTION() void HandleClicked() { OnClicked.Broadcast(this); }
};

/** 选人界面：三张角色卡（浏览器原型三栏布局的 UMG 版） */
UCLASS()
class MOMETA_API UMometaCharSelectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BuildCards(const TArray<FCharacterDef>& Characters);

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharChosen, const FString&, CharacterId);
	UPROPERTY(BlueprintAssignable) FOnCharChosen OnCharacterChosen;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UFUNCTION() void HandleProxy(UMometaButtonProxy* Proxy);

	UPROPERTY() UVerticalBox* CardRow = nullptr;
	UPROPERTY() TArray<UMometaButtonProxy*> Proxies;
};

/** 手牌桌：手牌横排 + 牌库计数 + 结束回合 */
UCLASS()
class MOMETA_API UMometaHandWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetHand(const TArray<FString>& CardNames);
	void SetPileCounts(int32 Draw, int32 Discard, int32 Torn);

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardPicked, int32, HandIndex);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEndTurn);
	UPROPERTY(BlueprintAssignable) FOnCardPicked OnCardPicked;
	UPROPERTY(BlueprintAssignable) FOnEndTurn OnEndTurn;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UFUNCTION() void HandleProxy(UMometaButtonProxy* Proxy);
	UFUNCTION() void HandleEndTurn();

	UPROPERTY() UHorizontalBox* HandRow = nullptr;
	UPROPERTY() UTextBlock* PileText = nullptr;
	UPROPERTY() UButton* EndTurnBtn = nullptr;
	UPROPERTY() TArray<UMometaButtonProxy*> Proxies;
};

/** 门扉：3 个候选选 1（填坑包八） */
UCLASS()
class MOMETA_API UMometaDoorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetDoors(const TArray<FString>& Labels);

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDoorPicked, int32, DoorIndex);
	UPROPERTY(BlueprintAssignable) FOnDoorPicked OnDoorPicked;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UFUNCTION() void HandleProxy(UMometaButtonProxy* Proxy);
	UPROPERTY() UVerticalBox* DoorColumn = nullptr;
	UPROPERTY() TArray<UMometaButtonProxy*> Proxies;
};

/** 战斗 HUD：血条/能量/T/敌方意图/信息行 + 内嵌手牌 */
UCLASS()
class MOMETA_API UMometaBattleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetPlayer(int32 Hp, int32 MaxHp, int32 Energy, int32 EnergyMax, int32 T);
	void SetEnemy(const FString& Name, int32 Hp, int32 MaxHp, const FString& Intent);
	void SetInfo(const FString& LogLine);
	UMometaHandWidget* GetHand() const { return Hand; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY() UTextBlock* PlayerText = nullptr;
	UPROPERTY() UProgressBar* PlayerHpBar = nullptr;
	UPROPERTY() UTextBlock* EnergyText = nullptr;
	UPROPERTY() UProgressBar* EnergyBar = nullptr;
	UPROPERTY() UTextBlock* EnemyText = nullptr;
	UPROPERTY() UProgressBar* EnemyHpBar = nullptr;
	UPROPERTY() UTextBlock* IntentText = nullptr;
	UPROPERTY() UTextBlock* InfoText = nullptr;
	UPROPERTY() UMometaHandWidget* Hand = nullptr;
};
