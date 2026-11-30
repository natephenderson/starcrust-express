// T-131 (code task T-132): helpers and the API CONTRACT for the techline HUD. Written before the code exists: TechlineHudTests.cpp does not compile until the Programmer adds the headers below.
// Names are QA's: match them, or tell QA in a task note (never weaken a check). Run: python tools/ci/run_tests.py Test.TechlineHud
// Look: art/reference/hud/r2_B_techline.jpg and r2_B_techline_parry.jpg (Nate approved). Headless C++ UMG like MenuWidgets: the widget builds its tree in code (no WBP, no MCP, no world, no player controller).
//
// ===================================================== NEW FILES (module Test, all TEST_API)
//   Source/Test/HudStyle.h / .cpp        the ONE style-token source.
//   Source/Test/TechlineHud.h / .cpp     pure layout + state functions, and UTechlineHudWidget.
//   ACrustBucketHUD (CrustBucketHUD.cpp) creates and shows UTechlineHudWidget (source scan: the file mentions UTechlineHudWidget). The old purple placeholder `Purple(0.07f, 0.02f, 0.22f)` is gone from it
//   (no panel in the file uses it; the other HUD-drawn panels (review card, fail panel, payout) take HudStyle::Panel() / Primary()).
//
// ===================================================== HudStyle.h  (namespace HudStyle)
//   FLinearColor Primary();     // exactly #00D1D1: FColor(0, 209, 209).ReinterpretAsLinear()-equivalent (FLinearColor::FromSRGBColor(FColor(0,209,209)))
//   FLinearColor Panel();       // navy glass: blue-dominant and dark (see the colour test)
//   FLinearColor Accent();      // THE one purple (heat, recharge)
//   FLinearColor Warning();     // red / orange, used by low pizza, empty boost, low timer
//   FLinearColor Text();        // light ink on the panels
//   const TCHAR* FontPackage(); // "/Game/UI/Fonts/F_Techline" (a UFont asset; the Programmer may pick the name but it must match what this returns)
//   FString      FontLicencePath(); // absolute path of the licence file bundled with the font, e.g. <Content>/UI/Fonts/OFL.txt
//   FSlateFontInfo Font(int32 Size);  // FontObject = the loaded UFont
//   constexpr float PizzaLowThreshold = 0.30f;   // PizzaCondition strictly below this is "low"
//   constexpr int32 StyleSegments = 8;  constexpr int32 LaserSegments = 10;
//
// ===================================================== TechlineHud.h
//   enum class EHudElement : uint8 { Timer, Scrap, StyleDrive, Boost, LaserCoil, Pizza, Toast, ParryRing, Reticle };
//   struct FHudLayout { TMap<EHudElement, FBox2D> Rects; };                    // screen pixels, (0,0) top left
//   struct FHudVisuals {
//     bool bTimerVisible; FString TimerText /* "m:ss", seconds rounded UP: 80 -> "1:20", 5 -> "0:05", 0 -> "0:00" */; bool bTimerWarning /* = Data.bTunnelTimerLow */;
//     int32 ScrapValue; FString ScrapText /* FString::FromInt(ScrapCount) */;
//     int32 StyleSegments /* StyleSegments */; int32 StyleLit /* floor(StyleFraction * 8) clamped 0..8 */; FLinearColor StyleColour /* Primary */;
//     float BoostFill /* BoostFraction clamped 0..1 */; FString BoostText /* = Data.BoostLabel */; bool bBoostEmpty /* state Empty only */; bool bBoostRecharging /* state Recharging only */; FLinearColor BoostColour;
//     int32 LaserSegments /* 10 */; int32 LaserLit /* floor(LaserCoilFraction * 10) clamped 0..10 */; bool bLaserWarning /* = overheated */; FLinearColor LaserColour; FString LaserText;
//     int32 PizzaPercent /* CeilToInt(PizzaCondition * 100) clamped 0..100 */; bool bPizzaWarning /* PizzaCondition < PizzaLowThreshold */; FLinearColor PizzaColour;
//     bool bToastVisible; FString ToastText /* the first non-empty of SpeedLostText, PerfectDodgeText */;
//     bool bParryCueVisible /* bParryUp, or BeamTimeParryText not empty */; FString ParryText /* "PARRY!"-style label, non empty when visible */;
//   };
//   namespace TechlineHud {
//     FHudVisuals Evaluate(const FCrustBucketHudData& Data);
//     FHudLayout  ComputeLayout(const FVector2D& ViewSize, const FBox2D& ShipRect, const FVector2D& ReticleCentre);   // ShipRect: the ship's projected screen bounds in pixels
//   }
//   UCLASS() class UTechlineHudWidget : public UUserWidget {
//     void Build();                                    // idempotent; works on NewObject<UTechlineHudWidget>(GetTransientPackage()): creates the WidgetTree if there is none
//     void Apply(const FCrustBucketHudData& Data, const FVector2D& ViewSize, const FBox2D& ShipRect, const FVector2D& ReticleCentre);   // Evaluate + ComputeLayout, pushed into the widgets
//     UWidget* GetElementWidget(EHudElement) const;    // top-level widget of the element, FName "Hud_<Timer|Scrap|StyleDrive|Boost|LaserCoil|Pizza|Toast|ParryRing|Reticle>"
//     FBox2D   GetElementRect(EHudElement) const;      // = ComputeLayout's rect at the last Apply
//     bool     IsElementShown(EHudElement) const;      // false = hidden / collapsed
//   };
//
// ===================================================== LAYOUT RULES (fractions of the view; the checks are in TechlineHudTests.cpp)
//   Top centre Timer; top right Scrap (orbit ring); bottom left StyleDrive; bottom centre Boost; bottom right LaserCoil with Pizza directly BELOW it; Toast top left of centre;
//   ParryRing small, centred on the reticle, never touching the ship's rect. The centre safe area (kSafe below) holds only Reticle and ParryRing. Nothing leaves the screen. 16:9 and 16:10 both hold.
//
// ===================================================== FONT
//   The UFont asset FontPackage() exists and loads; FontLicencePath() exists and says SIL Open Font License (or Apache 2.0 / public domain / CC0: free).

#pragma once

#include "CoreMinimal.h"
#include "HudStyle.h"
#include "TechlineHud.h"
#include "CrustBucketHUD.h"

namespace TechlineQa
{
	// ------------------------------------------------------------------ TUNABLE CONSTANTS (changes need a task note to QA)
	/** Centre safe area as fractions of the view: only Reticle and ParryRing may enter it. */
	constexpr double kSafeX0 = 0.42, kSafeX1 = 0.58, kSafeY0 = 0.20, kSafeY1 = 0.80;
	/** Parry ring diameter as a fraction of the view height: small, never the 0.5 of the mockup. */
	constexpr double kRingMinH = 0.04, kRingMaxH = 0.30;
	/** Pixel margin kept between the ring and the ship rect. */
	constexpr double kRingShipGapPx = 1.0;
	/** The reference frame (r2_B_techline.jpg is 1376 x 768): ship rect and reticle in it. */
	inline FBox2D RefShipRect(const FVector2D& V) { return FBox2D(FVector2D(612.0 / 1376.0 * V.X, 420.0 / 768.0 * V.Y), FVector2D(770.0 / 1376.0 * V.X, 565.0 / 768.0 * V.Y)); }
	inline FVector2D RefReticle(const FVector2D& V) { return FVector2D(695.0 / 1376.0 * V.X, 320.0 / 768.0 * V.Y); }

	/** The views the layout must hold at: 16:9 and 16:10. */
	inline const TArray<FVector2D>& Views()
	{
		static const TArray<FVector2D> V = { FVector2D(1920, 1080), FVector2D(1280, 720), FVector2D(1920, 1200), FVector2D(1280, 800) };
		return V;
	}

	inline const TArray<EHudElement>& AllElements()
	{
		static const TArray<EHudElement> E = { EHudElement::Timer, EHudElement::Scrap, EHudElement::StyleDrive, EHudElement::Boost, EHudElement::LaserCoil, EHudElement::Pizza,
			EHudElement::Toast, EHudElement::ParryRing, EHudElement::Reticle };
		return E;
	}
	inline FString ElementName(EHudElement E)
	{
		switch (E)
		{
		case EHudElement::Timer: return TEXT("Timer");
		case EHudElement::Scrap: return TEXT("Scrap");
		case EHudElement::StyleDrive: return TEXT("StyleDrive");
		case EHudElement::Boost: return TEXT("Boost");
		case EHudElement::LaserCoil: return TEXT("LaserCoil");
		case EHudElement::Pizza: return TEXT("Pizza");
		case EHudElement::Toast: return TEXT("Toast");
		case EHudElement::ParryRing: return TEXT("ParryRing");
		default: return TEXT("Reticle");
		}
	}

	/** True when the two rects share more than a hair of area (touching edges do not count). */
	inline bool Overlaps(const FBox2D& A, const FBox2D& B, double Slack = 0.5)
	{
		return A.Min.X < B.Max.X - Slack && B.Min.X < A.Max.X - Slack && A.Min.Y < B.Max.Y - Slack && B.Min.Y < A.Max.Y - Slack;
	}
	inline bool SameRgb(const FLinearColor& A, const FLinearColor& B, float Tol = 0.002f)
	{
		return FMath::Abs(A.R - B.R) <= Tol && FMath::Abs(A.G - B.G) <= Tol && FMath::Abs(A.B - B.B) <= Tol;
	}
	inline FVector2D Centre(const FBox2D& B) { return (B.Min + B.Max) * 0.5; }
}
