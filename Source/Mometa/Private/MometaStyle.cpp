#include "MometaStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Styling/SlateTypes.h"
#include "Styling/CoreStyle.h"

TSharedPtr<FSlateStyleSet> FMometaStyle::StyleSet;

const FLinearColor FMometaStyle::PaperWhite(0.945f, 0.902f, 0.824f);	// #F1E6D2
const FLinearColor FMometaStyle::WarmGold(0.788f, 0.584f, 0.349f);		// #C99559
const FLinearColor FMometaStyle::Umber(0.537f, 0.388f, 0.267f);			// #896344
const FLinearColor FMometaStyle::BlueGrey(0.435f, 0.529f, 0.565f);		// #6F8790
const FLinearColor FMometaStyle::DeepInk(0.192f, 0.294f, 0.318f);		// #314B51

FName FMometaStyle::GetStyleSetName()
{
	static FName Name(TEXT("MometaStyle"));
	return Name;
}

FLinearColor FMometaStyle::SignatureColor(const FString& CharacterId)
{
	// 角色代表色（characters.json color）：铜绿/暮紫/金
	if (CharacterId == TEXT("wen_sheng")) return FLinearColor(FColor(0x79C6B5));
	if (CharacterId == TEXT("lu_yan"))   return FLinearColor(FColor(0xB694E6));
	if (CharacterId == TEXT("cen_jin"))  return FLinearColor(FColor(0xE4AC55));
	return WarmGold;
}

void FMometaStyle::Initialize()
{
	if (StyleSet.IsValid()) return;

	StyleSet = MakeShareable(new FSlateStyleSet(GetStyleSetName()));

	// 纸白面板（圆角）
	FButtonStyle PaperBtn;
	FSlateBrush Normal;
	Normal.DrawAs = ESlateBrushDrawType::RoundedBox;
	Normal.OutlineSettings.CornerRadii = FVector4(6, 6, 6, 6);
	Normal.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Normal.OutlineSettings.Color = Umber;
	Normal.OutlineSettings.Width = 1.2f;
	Normal.TintColor = FSlateColor(PaperWhite);

	FSlateBrush Hovered = Normal;
	Hovered.TintColor = FSlateColor(FLinearColor(1.f, 0.98f, 0.94f));
	FSlateBrush Pressed = Normal;
	Pressed.TintColor = FSlateColor(FLinearColor(0.88f, 0.82f, 0.70f));

	PaperBtn.SetNormal(Normal);
	PaperBtn.SetHovered(Hovered);
	PaperBtn.SetPressed(Pressed);
	PaperBtn.SetNormalPadding(FMargin(10, 6));
	PaperBtn.SetPressedPadding(FMargin(10, 7));
	StyleSet->Set(TEXT("Mometa.Button.Paper"), PaperBtn);

	// 主按钮（暖金）
	FButtonStyle GoldBtn = PaperBtn;
	FSlateBrush GoldNormal = Normal;
	GoldNormal.TintColor = FSlateColor(WarmGold);
	GoldBtn.SetNormal(GoldNormal);
	FSlateBrush GoldHovered = GoldNormal;
	GoldHovered.TintColor = FSlateColor(FLinearColor(0.85f, 0.65f, 0.40f));
	GoldBtn.SetHovered(GoldHovered);
	GoldBtn.SetPressed(GoldHovered);
	StyleSet->Set(TEXT("Mometa.Button.Gold"), GoldBtn);

	// 字体色（深青）
	const FTextBlockStyle InkText = FTextBlockStyle()
		.SetColorAndOpacity(FSlateColor(DeepInk))
		.SetFontSize(14);
	StyleSet->Set(TEXT("Mometa.Text.Ink"), InkText);

	const FTextBlockStyle DimText = FTextBlockStyle()
		.SetColorAndOpacity(FSlateColor(BlueGrey))
		.SetFontSize(12);
	StyleSet->Set(TEXT("Mometa.Text.Dim"), DimText);

	FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
}

void FMometaStyle::Shutdown()
{
	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		ensure(StyleSet.IsUnique());
		StyleSet.Reset();
	}
}

const ISlateStyle& FMometaStyle::Get()
{
	if (!StyleSet.IsValid())
	{
		return FCoreStyle::Get();
	}
	return *StyleSet;
}
