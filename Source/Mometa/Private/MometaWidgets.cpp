#include "MometaWidgets.h"
#include "MometaStyle.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"

// 角色立绘文件（Art/ 下的线描淡彩素材）
static UTexture2D* LoadPortrait(UObject* Outer, const FString& CharId)
{
	static TMap<FString, FString> FileMap = {
		{ TEXT("wen_sheng"), TEXT("art_wen_sheng.jpg") },
		{ TEXT("lu_yan"),    TEXT("art_lu_yan.jpg") },
		{ TEXT("cen_jin"),   TEXT("art_cen_jin.jpg") },
	};
	const FString* File = FileMap.Find(CharId);
	if (!File) return nullptr;
	const FString Path = FPaths::ProjectDir() / TEXT("Art") / *File;
	if (!FPaths::FileExists(Path)) return nullptr;
	return UKismetRenderingLibrary::ImportFileAsTexture2D(Outer, Path);
}

// ---- 纯代码 UUserWidget：自建 WidgetTree 根（纸白底 Border 包一层） ----
namespace MometaUI
{
	static UPanelWidget* EnsureRoot(UUserWidget* W)
	{
		if (!W->WidgetTree)
		{
			W->WidgetTree = NewObject<UWidgetTree>(W, TEXT("WidgetTree"));
			UE_LOG(LogTemp, Log, TEXT("[Mometa] WidgetTree created"));
		}
		if (!W->WidgetTree->RootWidget)
		{
			UBorder* Back = NewObject<UBorder>(W);
			FSlateBrush Bg;
			Bg.DrawAs = ESlateBrushDrawType::Box;
			Bg.TintColor = FSlateColor(FMometaStyle::PaperWhite);
			Back->SetBrush(Bg);
			UVerticalBox* Root = NewObject<UVerticalBox>(W);
			Back->SetContent(Root);
			W->WidgetTree->RootWidget = Back;
		}
		// 根是 Border，内容是里面的 VerticalBox
		if (UBorder* Back = Cast<UBorder>(W->WidgetTree->RootWidget))
		{
			return Cast<UPanelWidget>(Back->GetContent());
		}
		return Cast<UPanelWidget>(W->WidgetTree->RootWidget);
	}

	static UButton* MakeBtn(UObject* Outer, const FString& Label, UMometaButtonProxy* Proxy)
	{
		UButton* B = NewObject<UButton>(Outer);
		if (FMometaStyle::IsReady())
		{
			B->SetStyle(FMometaStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("Mometa.Button.Paper")));
		}
		UTextBlock* T = NewObject<UTextBlock>(Outer);
		T->SetText(FText::FromString(Label));
		T->SetColorAndOpacity(FSlateColor(FMometaStyle::DeepInk));
		B->AddChild(T);
		if (Proxy)
		{
			B->OnClicked.AddDynamic(Proxy, &UMometaButtonProxy::HandleClicked);
		}
		return B;
	}

	static UMometaButtonProxy* MakeProxy(UObject* Outer, int32 Index, const FString& Payload,
		TArray<UMometaButtonProxy*>& Store)
	{
		UMometaButtonProxy* P = NewObject<UMometaButtonProxy>(Outer);
		P->Index = Index;
		P->Payload = Payload;
		Store.Add(P);
		return P;
	}
}

// ================= 选人 =================

TSharedRef<SWidget> UMometaCharSelectWidget::RebuildWidget()
{
	UE_LOG(LogTemp, Log, TEXT("[Mometa] RebuildWidget UMometaCharSelectWidget"));
	// 先建控件树再交给引擎构建 Slate（顺序关键）
	CardRow = Cast<UVerticalBox>(MometaUI::EnsureRoot(this));
	return Super::RebuildWidget();
}

void UMometaCharSelectWidget::BuildCards(const TArray<FCharacterDef>& Characters)
{
	if (!CardRow) return;
	CardRow->ClearChildren();
	Proxies.Reset();

	UTextBlock* Title = NewObject<UTextBlock>(this);
	Title->SetText(FText::FromString(TEXT("选择一个角色 · 一人一次深潜")));
	CardRow->AddChildToVerticalBox(Title);

	int32 Idx = 0;
	for (const FCharacterDef& C : Characters)
	{
		UMometaButtonProxy* P = MometaUI::MakeProxy(this, Idx++, C.Id, Proxies);
		P->OnClicked.AddDynamic(this, &UMometaCharSelectWidget::HandleProxy);

		UVerticalBox* Card = NewObject<UVerticalBox>(this);
		if (UTexture2D* Portrait = LoadPortrait(this, C.Id))
		{
			USizeBox* Size = NewObject<USizeBox>(this);
			Size->SetWidthOverride(120);
			Size->SetHeightOverride(156);
			UImage* Img = NewObject<UImage>(this);
			FSlateBrush Brush;
			Brush.SetResourceObject(Portrait);
			Brush.ImageSize = FVector2D(120, 156);
			Img->SetBrush(Brush);
			Size->AddChild(Img);
			Card->AddChildToVerticalBox(Size);
		}
		UButton* Btn = MometaUI::MakeBtn(this,
			FString::Printf(TEXT("%s · %s\nHP %d · 意念物：%s"), *C.Name, *C.Title, C.Hp, *C.Object), P);
		Card->AddChildToVerticalBox(Btn);
		CardRow->AddChildToVerticalBox(Card);
	}
}

void UMometaCharSelectWidget::HandleProxy(UMometaButtonProxy* Proxy)
{
	if (Proxy) OnCharacterChosen.Broadcast(Proxy->Payload);
}

// ================= 手牌 =================

TSharedRef<SWidget> UMometaHandWidget::RebuildWidget()
{
	UE_LOG(LogTemp, Log, TEXT("[Mometa] RebuildWidget UMometaHandWidget"));
	// 先建控件树再交给引擎构建 Slate（顺序关键）
	UVerticalBox* Root = Cast<UVerticalBox>(MometaUI::EnsureRoot(this));
	if (!Root) return;

	PileText = NewObject<UTextBlock>(this);
	Root->AddChildToVerticalBox(PileText);

	HandRow = NewObject<UHorizontalBox>(this);
	Root->AddChildToVerticalBox(HandRow);

	EndTurnBtn = MometaUI::MakeBtn(this, TEXT("结束回合"), nullptr);
	EndTurnBtn->OnClicked.AddDynamic(this, &UMometaHandWidget::HandleEndTurn);
	Root->AddChildToVerticalBox(EndTurnBtn);
	return Super::RebuildWidget();
}

void UMometaHandWidget::SetHand(const TArray<FString>& CardNames)
{
	if (!HandRow) return;
	HandRow->ClearChildren();
	Proxies.Reset();
	for (int32 i = 0; i < CardNames.Num(); ++i)
	{
		UMometaButtonProxy* P = MometaUI::MakeProxy(this, i, CardNames[i], Proxies);
		P->OnClicked.AddDynamic(this, &UMometaHandWidget::HandleProxy);
		UButton* Btn = MometaUI::MakeBtn(this, CardNames[i], P);
		HandRow->AddChildToHorizontalBox(Btn);
	}
}

void UMometaHandWidget::SetPileCounts(int32 Draw, int32 Discard, int32 Torn)
{
	if (PileText)
	{
		PileText->SetText(FText::FromString(
			FString::Printf(TEXT("牌库 %d · 弃牌 %d · 已撕 %d"), Draw, Discard, Torn)));
	}
}

void UMometaHandWidget::HandleProxy(UMometaButtonProxy* Proxy)
{
	if (Proxy) OnCardPicked.Broadcast(Proxy->Index);
}

void UMometaHandWidget::HandleEndTurn()
{
	OnEndTurn.Broadcast();
}

// ================= 门扉 =================

TSharedRef<SWidget> UMometaDoorWidget::RebuildWidget()
{
	UE_LOG(LogTemp, Log, TEXT("[Mometa] RebuildWidget UMometaDoorWidget"));
	// 先建控件树再交给引擎构建 Slate（顺序关键）
	DoorColumn = Cast<UVerticalBox>(MometaUI::EnsureRoot(this));
	return Super::RebuildWidget();
}

void UMometaDoorWidget::SetDoors(const TArray<FString>& Labels)
{
	if (!DoorColumn) return;
	DoorColumn->ClearChildren();
	Proxies.Reset();

	UTextBlock* Title = NewObject<UTextBlock>(this);
	Title->SetText(FText::FromString(TEXT("门扉 · 三选一")));
	DoorColumn->AddChildToVerticalBox(Title);

	for (int32 i = 0; i < Labels.Num(); ++i)
	{
		UMometaButtonProxy* P = MometaUI::MakeProxy(this, i, Labels[i], Proxies);
		P->OnClicked.AddDynamic(this, &UMometaDoorWidget::HandleProxy);
		UButton* Btn = MometaUI::MakeBtn(this, Labels[i], P);
		DoorColumn->AddChildToVerticalBox(Btn);
	}
}

void UMometaDoorWidget::HandleProxy(UMometaButtonProxy* Proxy)
{
	if (Proxy) OnDoorPicked.Broadcast(Proxy->Index);
}

// ================= 战斗 HUD =================

TSharedRef<SWidget> UMometaBattleWidget::RebuildWidget()
{
	UE_LOG(LogTemp, Log, TEXT("[Mometa] RebuildWidget UMometaBattleWidget"));
	// 先建控件树再交给引擎构建 Slate（顺序关键）
	UVerticalBox* Root = Cast<UVerticalBox>(MometaUI::EnsureRoot(this));
	if (!Root) return;

	PlayerText = NewObject<UTextBlock>(this);
	Root->AddChildToVerticalBox(PlayerText);
	PlayerHpBar = NewObject<UProgressBar>(this);
	Root->AddChildToVerticalBox(PlayerHpBar);
	EnergyText = NewObject<UTextBlock>(this);
	Root->AddChildToVerticalBox(EnergyText);
	EnergyBar = NewObject<UProgressBar>(this);
	Root->AddChildToVerticalBox(EnergyBar);

	EnemyText = NewObject<UTextBlock>(this);
	Root->AddChildToVerticalBox(EnemyText);
	EnemyHpBar = NewObject<UProgressBar>(this);
	Root->AddChildToVerticalBox(EnemyHpBar);
	IntentText = NewObject<UTextBlock>(this);
	Root->AddChildToVerticalBox(IntentText);
	InfoText = NewObject<UTextBlock>(this);
	Root->AddChildToVerticalBox(InfoText);

	Hand = CreateWidget<UMometaHandWidget>(GetOwningPlayer(), UMometaHandWidget::StaticClass());
	if (Hand) Root->AddChildToVerticalBox(Hand);
	return Super::RebuildWidget();
}

void UMometaBattleWidget::SetPlayer(int32 Hp, int32 MaxHp, int32 Energy, int32 EnergyMax, int32 T)
{
	if (PlayerText)
	{
		PlayerText->SetText(FText::FromString(FString::Printf(TEXT("生命 %d/%d   T=%d"), Hp, MaxHp, T)));
	}
	if (PlayerHpBar) PlayerHpBar->SetPercent(MaxHp > 0 ? (float)Hp / MaxHp : 0.f);
	if (EnergyText)
	{
		EnergyText->SetText(FText::FromString(FString::Printf(TEXT("能量 %d/%d"), Energy, EnergyMax)));
	}
	if (EnergyBar) EnergyBar->SetPercent(EnergyMax > 0 ? (float)Energy / EnergyMax : 0.f);
}

void UMometaBattleWidget::SetEnemy(const FString& Name, int32 Hp, int32 MaxHp, const FString& Intent)
{
	if (EnemyText)
	{
		EnemyText->SetText(FText::FromString(FString::Printf(TEXT("%s  HP %d/%d"), *Name, Hp, MaxHp)));
	}
	if (EnemyHpBar) EnemyHpBar->SetPercent(MaxHp > 0 ? (float)Hp / MaxHp : 0.f);
	if (IntentText) IntentText->SetText(FText::FromString(FString::Printf(TEXT("意图：%s"), *Intent)));
}

void UMometaBattleWidget::SetInfo(const FString& LogLine)
{
	if (InfoText) InfoText->SetText(FText::FromString(LogLine));
}
