#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrustBucketHUD.h"
#include "TechlineHud.generated.h"

class UBorder;
class UTextBlock;
class UCanvasPanel;
class UHorizontalBox;
class USpacer;
class USizeBox;

/** The nine screen elements of the techline HUD (art/reference/hud/r2_B_techline.jpg). */
enum class EHudElement : uint8
{
	Timer,
	Scrap,
	StyleDrive,
	Boost,
	LaserCoil,
	Pizza,
	Toast,
	ParryRing,
	Reticle
};

/** Screen rects in pixels, (0,0) top left. */
struct TEST_API FHudLayout
{
	TMap<EHudElement, FBox2D> Rects;
};

/** What the HUD shows for one frame of data. Pure: no world, no widgets. */
struct TEST_API FHudVisuals
{
	bool bTimerVisible = false;
	FString TimerText;
	bool bTimerWarning = false;
	FString TimerLabel;

	int32 ScrapValue = 0;
	FString ScrapText;
	FString ScrapLabel;
	bool bScrapPop = false;

	int32 StyleSegments = 8;
	int32 StyleLit = 0;
	FLinearColor StyleColour;
	FString StyleLabel;
	FString StyleStateText;
	bool bWarpReady = false;

	float BoostFill = 0.f;
	FString BoostText;
	bool bBoostEmpty = false;
	bool bBoostRecharging = false;
	FLinearColor BoostColour;

	int32 LaserSegments = 10;
	int32 LaserLit = 0;
	bool bLaserWarning = false;
	FLinearColor LaserColour;
	FString LaserText;

	int32 PizzaPercent = 100;
	bool bPizzaWarning = false;
	FLinearColor PizzaColour;
	FString PizzaLabel;

	bool bToastVisible = false;
	FString ToastText;

	bool bParryCueVisible = false;
	FString ParryText;
};

namespace TechlineHud
{
	TEST_API FHudVisuals Evaluate(const FCrustBucketHudData& Data);
	/** ShipRect: the ship's projected screen bounds in pixels. Sizes scale with the view height; positions are fractions of the view. */
	TEST_API FHudLayout ComputeLayout(const FVector2D& ViewSize, const FBox2D& ShipRect, const FVector2D& ReticleCentre);
}

/** The in-flight HUD. Builds its widget tree in code (like the menu screens), so it works headless. */
UCLASS()
class TEST_API UTechlineHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Idempotent; also creates the widget tree when there is none (NewObject without a world). */
	void Build();
	/** Evaluate + ComputeLayout, pushed into the widgets. Sizes are in Slate units (pixels divided by the DPI scale). */
	void Apply(const FCrustBucketHudData& Data, const FVector2D& ViewSize, const FBox2D& ShipRect, const FVector2D& ReticleCentre);
	UWidget* GetElementWidget(EHudElement Element) const;
	FBox2D GetElementRect(EHudElement Element) const;
	bool IsElementShown(EHudElement Element) const;
	const FHudVisuals& GetVisuals() const { return Visuals; }

protected:
	virtual void NativeOnInitialized() override;

private:
	UBorder* MakeFrame(const FName& Name, float Radius, const FMargin& InnerPad, UBorder*& OutInner);
	UTextBlock* MakeText(float BaseSize, ETextJustify::Type Justify);
	UBorder* MakeFill(float Radius);
	UHorizontalBox* MakeSegments(int32 Count, TArray<TObjectPtr<UBorder>>& Out);
	UWidget* MakeBar(UBorder*& OutFill, USpacer*& OutRest, bool bTick);
	USizeBox* MakeSized(float Width, float Height);
	void Place(EHudElement Element, UWidget* Widget);
	void ApplyScale(float Scale);
	void SetBarFill(UBorder* Fill, USpacer* Rest, float Fraction);
	void PaintSegments(TArray<TObjectPtr<UBorder>>& Segs, int32 Lit, const FLinearColor& Lit0, const FLinearColor& Lit1, int32 HeatFrom);
	void LayoutRing(const FBox2D& Rect, bool bShown);
	static void SetTextIfChanged(UTextBlock* T, const FString& S);

	bool bBuilt = false;
	float LastScale = -1.f;
	FVector2D LastRingSize = FVector2D::ZeroVector;
	FHudVisuals Visuals;
	TArray<FBox2D> Rects;

	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Root;
	UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> Elements;

	// Scaled bits: text sizes, paddings, corner radii.
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> ScaledTexts;
	UPROPERTY(Transient) TArray<float> ScaledTextBase;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> PadBorders;
	TArray<FMargin> PadBase;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> RadiusBorders;
	UPROPERTY(Transient) TArray<float> RadiusBase;
	UPROPERTY(Transient) TArray<TObjectPtr<USizeBox>> SizedBoxes;
	TArray<FVector2D> SizedBase;

	UPROPERTY(Transient) TObjectPtr<UTextBlock> TimerLabelText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TimerValueText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ScrapLabelText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ScrapValueText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StyleLabelText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StyleStateTextBlock;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> StyleSegs;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BoostLabelText;
	UPROPERTY(Transient) TObjectPtr<UBorder> BoostFillBorder;
	UPROPERTY(Transient) TObjectPtr<USpacer> BoostRest;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> LaserLabelText;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> LaserSegs;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PizzaLabelText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PizzaPercentText;
	UPROPERTY(Transient) TObjectPtr<UBorder> PizzaIcon;
	UPROPERTY(Transient) TObjectPtr<UBorder> PizzaFillBorder;
	UPROPERTY(Transient) TObjectPtr<USpacer> PizzaRest;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ToastTextBlock;
	UPROPERTY(Transient) TObjectPtr<UBorder> ParryLabelFrame;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ParryLabelText;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> RingTicks;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> RingBrackets;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> ScrapCircles;
};
