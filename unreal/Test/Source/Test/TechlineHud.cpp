#include "TechlineHud.h"
#include "HudStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "HAL/PlatformTime.h"

namespace
{
	constexpr int32 RingTickCount = 48;
	/** Alpha of an unlit segment / bar track (the same teal, dimmed). */
	constexpr float DimAlpha = 0.22f;
	/** The glass of the plates. */
	constexpr float GlassAlpha = 0.88f;

	/** Reference sizes at 1080 high (pixels). */
	const FVector2D TimerSize(440.0, 118.0);
	const FVector2D StyleSize(370.0, 104.0);
	const FVector2D BoostSize(460.0, 100.0);
	const FVector2D LaserSize(380.0, 74.0);
	const FVector2D PizzaSize(380.0, 74.0);
	const FVector2D ToastSize(300.0, 150.0);
	constexpr double ScrapDiameter = 230.0;
	constexpr double ReticleSize = 36.0;
	/** Preferred ring diameter as a fraction of the view height. */
	constexpr double RingPreferredH = 0.13;

	FBox2D BoxAt(const FVector2D& Min, const FVector2D& Size) { return FBox2D(Min, Min + Size); }

	FString ClockText(float Seconds)
	{
		const int32 Secs = FMath::Max(0, FMath::CeilToInt(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60);
	}

	int32 LitSegments(float Fraction, int32 Segments)
	{
		return FMath::Clamp(FMath::FloorToInt(FMath::Clamp(Fraction, 0.f, 1.f) * Segments), 0, Segments);
	}
}

// ------------------------------------------------------------------------------------------------ pure state

FHudVisuals TechlineHud::Evaluate(const FCrustBucketHudData& D)
{
	FHudVisuals V;

	V.bTimerVisible = D.bTunnelTimerActive || D.bHasOrder;
	const bool bOrderClock = D.bHasOrder && !D.bTunnelTimerActive;
	V.TimerText = ClockText(bOrderClock ? FMath::Abs(D.TimerRemainingSec) : D.TunnelTimerSec);
	if (bOrderClock && D.bLate) { V.TimerText = FString(TEXT("-")) + V.TimerText; }
	V.bTimerWarning = bOrderClock ? D.bLate : D.bTunnelTimerLow;
	V.TimerLabel = !D.TunnelTimerLowText.IsEmpty() ? D.TunnelTimerLowText : ACrustBucketHUD::GetUIText(bOrderClock && D.bTimerIdle ? TEXT("UI_HUD_PAR") : TEXT("UI_HUD_TIMER"));

	V.ScrapValue = D.ScrapCount;
	V.ScrapText = FString::FromInt(D.ScrapCount);
	V.ScrapLabel = D.ScrapLabel.IsEmpty() ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_SCRAP")) : D.ScrapLabel;
	V.bScrapPop = D.bScrapPop;

	V.StyleSegments = HudStyle::StyleSegments;
	V.StyleLit = LitSegments(D.StyleFraction, HudStyle::StyleSegments);
	V.StyleColour = HudStyle::Primary();
	V.StyleLabel = D.StyleLabel.IsEmpty() ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_STYLE")) : D.StyleLabel;
	V.StyleStateText = D.StyleStateText;
	V.bWarpReady = D.bWarpReady;

	V.BoostFill = FMath::Clamp(D.BoostFraction, 0.f, 1.f);
	V.BoostText = D.BoostLabel;
	V.bBoostEmpty = D.BoostState == EBoostState::Empty;
	V.bBoostRecharging = D.BoostState == EBoostState::Recharging;
	V.BoostColour = V.bBoostEmpty ? HudStyle::Warning() : (V.bBoostRecharging ? HudStyle::Accent() : HudStyle::Primary());

	V.LaserSegments = HudStyle::LaserSegments;
	V.bLaserWarning = D.bLaserOverheated;
	V.LaserLit = V.bLaserWarning ? HudStyle::LaserSegments : LitSegments(D.LaserCoilFraction, HudStyle::LaserSegments);
	V.LaserColour = V.bLaserWarning ? HudStyle::Accent() : HudStyle::Primary();
	V.LaserText = V.bLaserWarning ? (D.LaserOverheatedText.IsEmpty() ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_LASER_OVERHEATED")) : D.LaserOverheatedText)
								  : (D.LaserCoilLabel.IsEmpty() ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_LASER_COIL")) : D.LaserCoilLabel);

	V.PizzaPercent = FMath::Clamp(FMath::CeilToInt(D.PizzaCondition * 100.f), 0, 100);
	V.bPizzaWarning = D.PizzaCondition < HudStyle::PizzaLowThreshold;
	V.PizzaColour = V.bPizzaWarning ? HudStyle::Warning() : HudStyle::Primary();
	V.PizzaLabel = D.bHullCritical ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_HULL_CRITICAL")) : (D.PizzaLabel.IsEmpty() ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_HULL")) : D.PizzaLabel);

	V.ToastText = !D.SpeedLostText.IsEmpty() ? D.SpeedLostText : D.PerfectDodgeText;
	V.bToastVisible = !V.ToastText.IsEmpty();

	V.bParryCueVisible = D.bParryUp || !D.BeamTimeParryText.IsEmpty();
	V.ParryText = D.BeamTimeParryText.IsEmpty() ? ACrustBucketHUD::GetUIText(TEXT("UI_HUD_BEAM_TIME_PARRY")) : D.BeamTimeParryText;
	return V;
}

FHudLayout TechlineHud::ComputeLayout(const FVector2D& V, const FBox2D& ShipRect, const FVector2D& Reticle)
{
	const double S = V.Y / 1080.0;
	const double Margin = 22.0 * S;
	FHudLayout L;

	L.Rects.Add(EHudElement::Timer, BoxAt(FVector2D(V.X * 0.5 - TimerSize.X * 0.5 * S, 20.0 * S), TimerSize * S));
	L.Rects.Add(EHudElement::Scrap, BoxAt(FVector2D(V.X - 24.0 * S - ScrapDiameter * S, 18.0 * S), FVector2D(ScrapDiameter, ScrapDiameter) * S));
	L.Rects.Add(EHudElement::StyleDrive, BoxAt(FVector2D(Margin, V.Y - Margin - StyleSize.Y * S), StyleSize * S));
	L.Rects.Add(EHudElement::Boost, BoxAt(FVector2D(V.X * 0.5 - BoostSize.X * 0.5 * S, V.Y - Margin - BoostSize.Y * S), BoostSize * S));
	const FVector2D PizzaMin(V.X - Margin - PizzaSize.X * S, V.Y - Margin - PizzaSize.Y * S);
	L.Rects.Add(EHudElement::Pizza, BoxAt(PizzaMin, PizzaSize * S));
	L.Rects.Add(EHudElement::LaserCoil, BoxAt(FVector2D(V.X - Margin - LaserSize.X * S, PizzaMin.Y - 8.0 * S - LaserSize.Y * S), LaserSize * S));
	L.Rects.Add(EHudElement::Toast, BoxAt(FVector2D(V.X * 0.20, V.Y * 0.22), ToastSize * S));
	L.Rects.Add(EHudElement::Reticle, BoxAt(Reticle - FVector2D(ReticleSize, ReticleSize) * 0.5 * S, FVector2D(ReticleSize, ReticleSize) * S));

	// The parry ring: a small square around the reticle. A square of half-size r around the reticle touches a rect once r exceeds
	// the larger of the reticle's x and y distances to it, so r stays that distance less a gap: the ring never covers the ship.
	double Half = RingPreferredH * V.Y * 0.5;
	if (ShipRect.bIsValid)
	{
		const double Dx = FMath::Max3(ShipRect.Min.X - Reticle.X, 0.0, Reticle.X - ShipRect.Max.X);
		const double Dy = FMath::Max3(ShipRect.Min.Y - Reticle.Y, 0.0, Reticle.Y - ShipRect.Max.Y);
		Half = FMath::Min(Half, FMath::Max(Dx, Dy) - 1.5);
	}
	Half = FMath::Max(Half, 3.0 * S);
	L.Rects.Add(EHudElement::ParryRing, FBox2D(Reticle - FVector2D(Half, Half), Reticle + FVector2D(Half, Half)));
	return L;
}

// ------------------------------------------------------------------------------------------------ widget building

void UTechlineHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Build();
}

UBorder* UTechlineHudWidget::MakeFill(float Radius)
{
	UBorder* B = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	B->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, Radius));
	B->SetBrushColor(HudStyle::Primary());
	B->SetPadding(FMargin(0.f));
	B->SetHorizontalAlignment(HAlign_Fill);
	B->SetVerticalAlignment(VAlign_Fill);
	RadiusBorders.Add(B);
	RadiusBase.Add(Radius);
	return B;
}

UBorder* UTechlineHudWidget::MakeFrame(const FName& Name, float Radius, const FMargin& InnerPad, UBorder*& OutInner)
{
	constexpr float Outline = 3.f;
	UBorder* Outer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
	Outer->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, Radius));
	Outer->SetBrushColor(HudStyle::Primary());
	Outer->SetPadding(FMargin(Outline));
	RadiusBorders.Add(Outer);
	RadiusBase.Add(Radius);
	PadBorders.Add(Outer);
	PadBase.Add(FMargin(Outline));

	OutInner = MakeFill(FMath::Max(2.f, Radius - Outline));
	OutInner->SetBrushColor(HudStyle::Panel().CopyWithNewOpacity(GlassAlpha));
	OutInner->SetPadding(InnerPad);
	PadBorders.Add(OutInner);
	PadBase.Add(InnerPad);
	Outer->SetContent(OutInner);
	return Outer;
}

UTextBlock* UTechlineHudWidget::MakeText(float BaseSize, ETextJustify::Type Justify)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetFont(HudStyle::Font(FMath::RoundToInt(BaseSize)));
	T->SetColorAndOpacity(FSlateColor(HudStyle::Text()));
	T->SetJustification(Justify);
	ScaledTexts.Add(T);
	ScaledTextBase.Add(BaseSize);
	return T;
}

USizeBox* UTechlineHudWidget::MakeSized(float Width, float Height)
{
	USizeBox* B = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	B->SetWidthOverride(Width);
	B->SetHeightOverride(Height);
	SizedBoxes.Add(B);
	SizedBase.Add(FVector2D(Width, Height));
	return B;
}

UHorizontalBox* UTechlineHudWidget::MakeSegments(int32 Count, TArray<TObjectPtr<UBorder>>& Out)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 i = 0; i < Count; ++i)
	{
		// A transparent cell with padding keeps the gap between segments scaling with the HUD.
		UBorder* Cell = MakeFill(0.f);
		Cell->SetBrushColor(HudStyle::Primary().CopyWithNewOpacity(0.f));
		Cell->SetPadding(FMargin(2.f, 0.f));
		PadBorders.Add(Cell);
		PadBase.Add(FMargin(2.f, 0.f));
		UBorder* Seg = MakeFill(3.f);
		Cell->SetContent(Seg);
		Out.Add(Seg);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(Cell)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
	}
	return Row;
}

UWidget* UTechlineHudWidget::MakeBar(UBorder*& OutFill, USpacer*& OutRest, bool bTick)
{
	UOverlay* Bar = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UBorder* Track = MakeFill(6.f);
	Track->SetBrushColor(HudStyle::Primary().CopyWithNewOpacity(DimAlpha));
	if (UOverlaySlot* S = Bar->AddChildToOverlay(Track)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	OutFill = MakeFill(6.f);
	OutRest = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
	if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(OutFill)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
	if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(OutRest)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
	if (UOverlaySlot* S = Bar->AddChildToOverlay(Row)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

	if (bTick)
	{
		// The 25% mark: where boost becomes usable again after running dry.
		UHorizontalBox* TickRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USpacer* Before = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		USpacer* After = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		USizeBox* Tick = MakeSized(3.f, 0.f);
		Tick->ClearHeightOverride();
		UBorder* Mark = MakeFill(0.f);
		Mark->SetBrushColor(HudStyle::Text());
		Tick->SetContent(Mark);
		if (UHorizontalBoxSlot* S = TickRow->AddChildToHorizontalBox(Before)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		if (UHorizontalBoxSlot* S = TickRow->AddChildToHorizontalBox(Tick)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); S->SetVerticalAlignment(VAlign_Fill); }
		if (UHorizontalBoxSlot* S = TickRow->AddChildToHorizontalBox(After)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		FSlateChildSize Quarter(ESlateSizeRule::Fill);
		Quarter.Value = 0.25f;
		Cast<UHorizontalBoxSlot>(Before->Slot)->SetSize(Quarter);
		Quarter.Value = 0.75f;
		Cast<UHorizontalBoxSlot>(After->Slot)->SetSize(Quarter);
		if (UOverlaySlot* S = Bar->AddChildToOverlay(TickRow)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }
	}
	return Bar;
}

void UTechlineHudWidget::Place(EHudElement Element, UWidget* Widget)
{
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Widget))
	{
		S->SetAutoSize(false);
		S->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
	}
	const int32 Index = static_cast<int32>(Element);
	if (Elements.Num() <= Index) { Elements.SetNum(Index + 1); }
	Elements[Index] = Widget;
}

void UTechlineHudWidget::Build()
{
	if (bBuilt) { return; }
	if (!WidgetTree) { WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient); }
	bBuilt = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);

	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Hud_Root"));
	WidgetTree->RootWidget = Root;
	Elements.SetNum(static_cast<int32>(EHudElement::Reticle) + 1);
	const FMargin PlatePad(14.f, 8.f, 14.f, 10.f);
	UBorder* Inner = nullptr;

	// Timer, top centre.
	{
		UBorder* Frame = MakeFrame(TEXT("Hud_Timer"), 22.f, FMargin(14.f, 6.f), Inner);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		TimerLabelText = MakeText(20.f, ETextJustify::Center);
		TimerValueText = MakeText(46.f, ETextJustify::Center);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(TimerLabelText)) { S->SetHorizontalAlignment(HAlign_Center); }
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(TimerValueText)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		Inner->SetContent(Col);
		Place(EHudElement::Timer, Frame);
	}

	// Scrap, top right: an orbit ring around a round plate.
	{
		UOverlay* Orb = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Hud_Scrap"));
		UBorder* Ring = MakeFill(ScrapDiameter * 0.5f);
		UBorder* Disc = MakeFill(ScrapDiameter * 0.5f - 5.f);
		Disc->SetBrushColor(HudStyle::Panel().CopyWithNewOpacity(GlassAlpha));
		Ring->SetPadding(FMargin(5.f));
		PadBorders.Add(Ring);
		PadBase.Add(FMargin(5.f));
		Ring->SetContent(Disc);
		ScrapCircles.Add(Ring);
		ScrapCircles.Add(Disc);
		if (UOverlaySlot* S = Orb->AddChildToOverlay(Ring)) { S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill); }

		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		ScrapLabelText = MakeText(20.f, ETextJustify::Center);
		ScrapValueText = MakeText(44.f, ETextJustify::Center);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(ScrapLabelText)) { S->SetHorizontalAlignment(HAlign_Center); }
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(ScrapValueText)) { S->SetHorizontalAlignment(HAlign_Center); }
		if (UOverlaySlot* S = Orb->AddChildToOverlay(Col)) { S->SetHorizontalAlignment(HAlign_Center); S->SetVerticalAlignment(VAlign_Center); }

		// The little moon on the orbit.
		USizeBox* MoonBox = MakeSized(26.f, 26.f);
		UBorder* MoonRing = MakeFill(13.f);
		UBorder* MoonCore = MakeFill(8.f);
		MoonCore->SetBrushColor(HudStyle::Panel());
		MoonRing->SetPadding(FMargin(4.f));
		PadBorders.Add(MoonRing);
		PadBase.Add(FMargin(4.f));
		MoonRing->SetContent(MoonCore);
		MoonBox->SetContent(MoonRing);
		if (UOverlaySlot* S = Orb->AddChildToOverlay(MoonBox)) { S->SetHorizontalAlignment(HAlign_Left); S->SetVerticalAlignment(VAlign_Bottom); S->SetPadding(FMargin(14.f, 0.f, 0.f, 14.f)); }
		Place(EHudElement::Scrap, Orb);
	}

	// Style Drive, bottom left.
	{
		UBorder* Frame = MakeFrame(TEXT("Hud_StyleDrive"), 14.f, PlatePad, Inner);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		StyleLabelText = MakeText(20.f, ETextJustify::Left);
		StyleStateTextBlock = MakeText(18.f, ETextJustify::Right);
		if (UHorizontalBoxSlot* S = Head->AddChildToHorizontalBox(StyleLabelText)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		if (UHorizontalBoxSlot* S = Head->AddChildToHorizontalBox(StyleStateTextBlock)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); S->SetVerticalAlignment(VAlign_Center); }
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Head)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); }
		UHorizontalBox* Segs = MakeSegments(HudStyle::StyleSegments, StyleSegs);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Segs)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f)); }
		Inner->SetContent(Col);
		Place(EHudElement::StyleDrive, Frame);
	}

	// Boost, bottom centre.
	{
		UBorder* Frame = MakeFrame(TEXT("Hud_Boost"), 22.f, FMargin(26.f, 8.f, 26.f, 14.f), Inner);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		BoostLabelText = MakeText(22.f, ETextJustify::Center);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(BoostLabelText)) { S->SetHorizontalAlignment(HAlign_Center); }
		USpacer* RestUnused = nullptr;
		UBorder* FillUnused = nullptr;
		UWidget* Bar = MakeBar(FillUnused, RestUnused, true);
		BoostFillBorder = FillUnused;
		BoostRest = RestUnused;
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Bar)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f)); }
		Inner->SetContent(Col);
		Place(EHudElement::Boost, Frame);
	}

	// Laser Coil, bottom right, above the pizza.
	{
		UBorder* Frame = MakeFrame(TEXT("Hud_LaserCoil"), 12.f, FMargin(14.f, 6.f, 14.f, 8.f), Inner);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		LaserLabelText = MakeText(18.f, ETextJustify::Left);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(LaserLabelText)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); }
		UHorizontalBox* Segs = MakeSegments(HudStyle::LaserSegments, LaserSegs);
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Segs)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f)); }
		Inner->SetContent(Col);
		Place(EHudElement::LaserCoil, Frame);
	}

	// Pizza condition with its icon.
	{
		UBorder* Frame = MakeFrame(TEXT("Hud_Pizza"), 12.f, FMargin(14.f, 6.f, 14.f, 10.f), Inner);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		PizzaLabelText = MakeText(18.f, ETextJustify::Left);
		PizzaPercentText = MakeText(20.f, ETextJustify::Right);
		USizeBox* IconBox = MakeSized(24.f, 24.f);
		PizzaIcon = MakeFill(12.f);
		IconBox->SetContent(PizzaIcon);
		if (UHorizontalBoxSlot* S = Head->AddChildToHorizontalBox(PizzaLabelText)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetVerticalAlignment(VAlign_Center); }
		if (UHorizontalBoxSlot* S = Head->AddChildToHorizontalBox(IconBox)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(6.f, 0.f)); }
		if (UHorizontalBoxSlot* S = Head->AddChildToHorizontalBox(PizzaPercentText)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); S->SetVerticalAlignment(VAlign_Center); }
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Head)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); }
		USpacer* RestUnused = nullptr;
		UBorder* FillUnused = nullptr;
		UWidget* Bar = MakeBar(FillUnused, RestUnused, false);
		PizzaFillBorder = FillUnused;
		PizzaRest = RestUnused;
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(Bar)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f)); }
		Inner->SetContent(Col);
		Place(EHudElement::Pizza, Frame);
	}

	// Toast, top left of centre.
	{
		UBorder* Frame = MakeFrame(TEXT("Hud_Toast"), 46.f, FMargin(26.f, 14.f), Inner);
		ToastTextBlock = MakeText(32.f, ETextJustify::Center);
		ToastTextBlock->SetAutoWrapText(true);
		Inner->SetContent(ToastTextBlock);
		Inner->SetHorizontalAlignment(HAlign_Center);
		Inner->SetVerticalAlignment(VAlign_Center);
		Place(EHudElement::Toast, Frame);
		Frame->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Parry ring: a ring of tiles and four corner brackets around the reticle, laid out in Apply.
	{
		UCanvasPanel* Ring = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Hud_ParryRing"));
		for (int32 i = 0; i < RingTickCount + 8; ++i)
		{
			UBorder* Tile = MakeFill(0.f);
			(i < RingTickCount ? RingTicks : RingBrackets).Add(Tile);
			if (UCanvasPanelSlot* S = Ring->AddChildToCanvas(Tile)) { S->SetAutoSize(false); }
		}
		Place(EHudElement::ParryRing, Ring);
		Ring->SetVisibility(ESlateVisibility::Collapsed);

		ParryLabelFrame = MakeFrame(TEXT("Hud_ParryLabel"), 14.f, FMargin(12.f, 4.f), Inner);
		ParryLabelText = MakeText(26.f, ETextJustify::Center);
		Inner->SetContent(ParryLabelText);
		if (UCanvasPanelSlot* S = Root->AddChildToCanvas(ParryLabelFrame)) { S->SetAutoSize(false); }
		ParryLabelFrame->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Reticle: only its anchor. The crosshair itself stays on the canvas HUD (kill flash, lock-on), so this plate paints nothing.
	{
		UBorder* Anchor = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Hud_Reticle"));
		Anchor->SetBrushColor(HudStyle::Primary().CopyWithNewOpacity(0.f));
		Place(EHudElement::Reticle, Anchor);
	}
	ApplyScale(1.f);
}

// ------------------------------------------------------------------------------------------------ per frame

void UTechlineHudWidget::SetTextIfChanged(UTextBlock* T, const FString& S)
{
	if (T && !T->GetText().ToString().Equals(S, ESearchCase::CaseSensitive)) { T->SetText(FText::FromString(S)); }
}

void UTechlineHudWidget::ApplyScale(float Scale)
{
	if (FMath::Abs(Scale - LastScale) < 0.001f) { return; }
	LastScale = Scale;
	for (int32 i = 0; i < ScaledTexts.Num(); ++i)
	{
		if (ScaledTexts[i]) { ScaledTexts[i]->SetFont(HudStyle::Font(FMath::Max(6, FMath::RoundToInt(ScaledTextBase[i] * Scale)))); }
	}
	for (int32 i = 0; i < PadBorders.Num(); ++i)
	{
		const FMargin& M = PadBase[i];
		if (PadBorders[i]) { PadBorders[i]->SetPadding(FMargin(M.Left * Scale, M.Top * Scale, M.Right * Scale, M.Bottom * Scale)); }
	}
	for (int32 i = 0; i < RadiusBorders.Num(); ++i)
	{
		if (RadiusBorders[i]) { RadiusBorders[i]->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, RadiusBase[i] * Scale)); }
	}
	for (int32 i = 0; i < SizedBoxes.Num(); ++i)
	{
		if (SizedBoxes[i])
		{
			SizedBoxes[i]->SetWidthOverride(SizedBase[i].X * Scale);
			if (SizedBase[i].Y > 0.0) { SizedBoxes[i]->SetHeightOverride(SizedBase[i].Y * Scale); }
		}
	}
}

void UTechlineHudWidget::SetBarFill(UBorder* Fill, USpacer* Rest, float Fraction)
{
	if (!Fill || !Rest) { return; }
	FSlateChildSize A(ESlateSizeRule::Fill), B(ESlateSizeRule::Fill);
	A.Value = Fraction;
	B.Value = 1.f - Fraction;
	if (UHorizontalBoxSlot* S = Cast<UHorizontalBoxSlot>(Fill->Slot)) { S->SetSize(A); }
	if (UHorizontalBoxSlot* S = Cast<UHorizontalBoxSlot>(Rest->Slot)) { S->SetSize(B); }
}

void UTechlineHudWidget::PaintSegments(TArray<TObjectPtr<UBorder>>& Segs, int32 Lit, const FLinearColor& Lit0, const FLinearColor& Lit1, int32 HeatFrom)
{
	for (int32 i = 0; i < Segs.Num(); ++i)
	{
		const FLinearColor& On = i >= HeatFrom ? Lit1 : Lit0;
		Segs[i]->SetBrushColor(i < Lit ? On : Lit0.CopyWithNewOpacity(DimAlpha));
	}
}

void UTechlineHudWidget::LayoutRing(const FBox2D& Rect, bool bShown)
{
	if (!bShown) { return; }
	const double D = Rect.GetSize().X;
	const double Seconds = FPlatformTime::Seconds();
	// A bright arc sweeps round the ring.
	const int32 Head = static_cast<int32>(FMath::Fmod(Seconds * 1.6, 1.0) * RingTickCount);
	const bool bResize = FMath::Abs(D - LastRingSize.X) > 0.5;
	LastRingSize = FVector2D(D, D);
	const double Thick = FMath::Max(3.0, D * 0.075);
	const double RMid = D * 0.5 - Thick * 0.5;
	const double Arc = 2.0 * PI * RMid / RingTickCount * 1.02;
	for (int32 i = 0; i < RingTicks.Num(); ++i)
	{
		UBorder* Tile = RingTicks[i];
		const int32 Behind = (Head - i + RingTickCount) % RingTickCount;
		Tile->SetBrushColor(Behind < 7 ? HudStyle::Text() : HudStyle::Primary());
		if (!bResize) { continue; }
		const double A = (i + 0.5) / RingTickCount * 2.0 * PI;
		if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Tile->Slot))
		{
			S->SetSize(FVector2D(Arc, Thick));
			S->SetPosition(FVector2D(D * 0.5 + FMath::Cos(A) * RMid - Arc * 0.5, D * 0.5 + FMath::Sin(A) * RMid - Thick * 0.5));
		}
		Tile->SetRenderTransformAngle(static_cast<float>(FMath::RadiansToDegrees(A) + 90.0));
	}
	if (!bResize) { return; }
	const double Arm = D * 0.26, T2 = FMath::Max(2.0, D * 0.04);
	for (int32 c = 0; c < 4; ++c)
	{
		const bool bRight = (c & 1) != 0, bBottom = (c & 2) != 0;
		const double X = bRight ? D : 0.0, Y = bBottom ? D : 0.0;
		const FVector2D HPos(bRight ? X - Arm : X, bBottom ? Y - T2 : Y), VPos(bRight ? X - T2 : X, bBottom ? Y - Arm : Y);
		if (UCanvasPanelSlot* H = Cast<UCanvasPanelSlot>(RingBrackets[c * 2]->Slot)) { H->SetPosition(HPos); H->SetSize(FVector2D(Arm, T2)); }
		if (UCanvasPanelSlot* V = Cast<UCanvasPanelSlot>(RingBrackets[c * 2 + 1]->Slot)) { V->SetPosition(VPos); V->SetSize(FVector2D(T2, Arm)); }
	}
}

void UTechlineHudWidget::Apply(const FCrustBucketHudData& Data, const FVector2D& ViewSize, const FBox2D& ShipRect, const FVector2D& ReticleCentre)
{
	Build();
	Visuals = TechlineHud::Evaluate(Data);
	const FHudLayout Layout = TechlineHud::ComputeLayout(ViewSize, ShipRect, ReticleCentre);
	const FHudVisuals& V = Visuals;
	ApplyScale(FMath::Max(0.1f, static_cast<float>(ViewSize.Y / 1080.0)));

	Rects.SetNum(static_cast<int32>(EHudElement::Reticle) + 1);
	for (const TPair<EHudElement, FBox2D>& P : Layout.Rects)
	{
		const int32 Index = static_cast<int32>(P.Key);
		Rects[Index] = P.Value;
		if (UWidget* W = Elements[Index])
		{
			if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(W->Slot))
			{
				S->SetPosition(P.Value.Min);
				S->SetSize(P.Value.GetSize());
			}
		}
	}
	auto Show = [this](EHudElement E, bool bShow)
	{
		if (UWidget* W = Elements[static_cast<int32>(E)]) { W->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed); }
	};
	Show(EHudElement::Timer, V.bTimerVisible);
	Show(EHudElement::Toast, V.bToastVisible);
	Show(EHudElement::ParryRing, V.bParryCueVisible);
	for (EHudElement E : { EHudElement::Scrap, EHudElement::StyleDrive, EHudElement::Boost, EHudElement::LaserCoil, EHudElement::Pizza, EHudElement::Reticle }) { Show(E, true); }

	// Timer.
	SetTextIfChanged(TimerLabelText, V.TimerLabel);
	SetTextIfChanged(TimerValueText, V.TimerText);
	const FSlateColor TimerInk(V.bTimerWarning ? HudStyle::Warning() : HudStyle::Text());
	TimerValueText->SetColorAndOpacity(TimerInk);
	TimerLabelText->SetColorAndOpacity(V.bTimerWarning ? TimerInk : FSlateColor(HudStyle::Primary()));

	// Scrap.
	SetTextIfChanged(ScrapLabelText, V.ScrapLabel);
	SetTextIfChanged(ScrapValueText, V.ScrapText);
	ScrapValueText->SetColorAndOpacity(FSlateColor(V.bScrapPop ? HudStyle::Primary() : HudStyle::Text()));

	// Style Drive.
	SetTextIfChanged(StyleLabelText, V.StyleLabel);
	SetTextIfChanged(StyleStateTextBlock, V.StyleStateText);
	StyleStateTextBlock->SetColorAndOpacity(FSlateColor(V.bWarpReady ? HudStyle::Primary() : HudStyle::Text()));
	PaintSegments(StyleSegs, V.StyleLit, V.StyleColour, V.StyleColour, V.StyleSegments);

	// Boost.
	SetTextIfChanged(BoostLabelText, V.BoostText);
	BoostLabelText->SetColorAndOpacity(FSlateColor(V.BoostColour == HudStyle::Primary() ? HudStyle::Text() : V.BoostColour));
	BoostFillBorder->SetBrushColor(V.BoostColour);
	SetBarFill(BoostFillBorder, BoostRest, V.BoostFill);

	// Laser Coil: teal, purple towards the hot end; all purple while overheated.
	SetTextIfChanged(LaserLabelText, V.LaserText);
	LaserLabelText->SetColorAndOpacity(FSlateColor(V.bLaserWarning ? HudStyle::Accent() : HudStyle::Text()));
	PaintSegments(LaserSegs, V.LaserLit, V.bLaserWarning ? HudStyle::Accent() : HudStyle::Primary(), HudStyle::Accent(), V.bLaserWarning ? 0 : V.LaserSegments * 6 / 10);

	// Pizza.
	SetTextIfChanged(PizzaLabelText, V.PizzaLabel);
	SetTextIfChanged(PizzaPercentText, FString::Printf(TEXT("%d%%"), V.PizzaPercent));
	PizzaLabelText->SetColorAndOpacity(FSlateColor(V.bPizzaWarning ? HudStyle::Warning() : HudStyle::Text()));
	PizzaPercentText->SetColorAndOpacity(FSlateColor(V.bPizzaWarning ? HudStyle::Warning() : HudStyle::Text()));
	PizzaIcon->SetBrushColor(V.PizzaColour);
	PizzaFillBorder->SetBrushColor(V.PizzaColour);
	SetBarFill(PizzaFillBorder, PizzaRest, V.PizzaPercent / 100.f);

	// Toast and parry cue.
	SetTextIfChanged(ToastTextBlock, V.ToastText);
	SetTextIfChanged(ParryLabelText, V.ParryText);
	LayoutRing(Layout.Rects[EHudElement::ParryRing], V.bParryCueVisible);
	if (ParryLabelFrame)
	{
		ParryLabelFrame->SetVisibility(V.bParryCueVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(ParryLabelFrame->Slot))
		{
			const double Sc = ViewSize.Y / 1080.0;
			const FVector2D Size(300.0 * Sc, 56.0 * Sc);
			const FBox2D& R = Layout.Rects[EHudElement::ParryRing];
			S->SetSize(Size);
			S->SetPosition(FVector2D((R.Min.X + R.Max.X) * 0.5 - Size.X * 0.5, R.Min.Y - 10.0 * Sc - Size.Y));
		}
	}
}

UWidget* UTechlineHudWidget::GetElementWidget(EHudElement Element) const
{
	const int32 Index = static_cast<int32>(Element);
	return Elements.IsValidIndex(Index) ? Elements[Index].Get() : nullptr;
}

FBox2D UTechlineHudWidget::GetElementRect(EHudElement Element) const
{
	const int32 Index = static_cast<int32>(Element);
	return Rects.IsValidIndex(Index) ? Rects[Index] : FBox2D(ForceInit);
}

bool UTechlineHudWidget::IsElementShown(EHudElement Element) const
{
	const UWidget* W = GetElementWidget(Element);
	return W && W->GetVisibility() != ESlateVisibility::Collapsed && W->GetVisibility() != ESlateVisibility::Hidden;
}
