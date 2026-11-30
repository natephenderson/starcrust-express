// T-131 (code task T-132): the techline HUD. Contract and tunable constants: TechlineHudHelpers.h. Run: python tools/ci/run_tests.py Test.TechlineHud
// Names: Test.TechlineHud.<Style|Layout|State|Widget|Font|World|Source>.<Behaviour>

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Camera/CameraComponent.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Font.h"
#include "UObject/Package.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "TechlineHudHelpers.h"

#define TLH_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define TLH_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, TLH_FLAGS)

using namespace TechlineQa;

namespace
{
	FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	/** Data as UpdateHudData fills the labels, so the states below read like the live HUD. */
	FCrustBucketHudData BaseData()
	{
		FCrustBucketHudData D;
		D.BoostState = EBoostState::Ready;
		D.BoostFraction = 1.f;
		D.BoostLabel = Ui(TEXT("UI_HUD_BOOST_READY"));
		D.PizzaCondition = 1.f;
		D.LaserCoilLabel = Ui(TEXT("UI_HUD_LASER_COIL"));
		D.LaserOverheatedText.Empty();
		return D;
	}

	FString SourceText(const TCHAR* Relative)
	{
		FString Out;
		FFileHelper::LoadFileToString(Out, *FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), Relative)));
		return Out;
	}
}

// ---------------------------------------------------------------- style tokens

TLH_TEST(FTlhPrimary, "Test.TechlineHud.Style.PrimaryIsExactlyTeal00D1D1")
bool FTlhPrimary::RunTest(const FString&)
{
	const FLinearColor Want = FLinearColor::FromSRGBColor(FColor(0, 209, 209));
	TestTrue(TEXT("Primary is #00D1D1"), SameRgb(HudStyle::Primary(), Want, 0.001f));
	return true;
}

TLH_TEST(FTlhTokens, "Test.TechlineHud.Style.PanelIsNavyAccentIsOnePurpleWarningIsWarmAndAllAreDistinct")
bool FTlhTokens::RunTest(const FString&)
{
	const FLinearColor Panel = HudStyle::Panel(), Accent = HudStyle::Accent(), Warn = HudStyle::Warning(), Prim = HudStyle::Primary(), Txt = HudStyle::Text();
	const FColor P = Panel.ToFColorSRGB();
	TestTrue(*FString::Printf(TEXT("Panel is navy: dark and blue-dominant (sRGB %d,%d,%d)"), P.R, P.G, P.B), P.B >= 40 && P.B <= 120 && P.R <= 50 && P.G <= 70 && P.B >= P.R + 25 && P.B >= P.G + 10);
	const FColor A = Accent.ToFColorSRGB();
	TestTrue(*FString::Printf(TEXT("Accent is purple: red and blue both above green (sRGB %d,%d,%d)"), A.R, A.G, A.B), A.R >= A.G + 30 && A.B >= A.G + 60 && A.B >= A.R);
	const FColor W = Warn.ToFColorSRGB();
	TestTrue(*FString::Printf(TEXT("Warning is warm (red or orange): red clearly above blue (sRGB %d,%d,%d)"), W.R, W.G, W.B), W.R >= 180 && W.R >= W.B + 80);
	const TArray<FLinearColor> All = { Prim, Panel, Accent, Warn, Txt };
	for (int32 i = 0; i < All.Num(); ++i)
	{
		for (int32 j = i + 1; j < All.Num(); ++j) { TestFalse(*FString::Printf(TEXT("Tokens %d and %d differ"), i, j), SameRgb(All[i], All[j], 0.01f)); }
	}
	return true;
}

TLH_TEST(FTlhOldPurple, "Test.TechlineHud.Style.TheOldPurplePlaceholderPanelColourIsGone")
bool FTlhOldPurple::RunTest(const FString&)
{
	const FLinearColor Old(0.07f, 0.02f, 0.22f);
	TestFalse(TEXT("The Panel token is not the old placeholder purple"), SameRgb(HudStyle::Panel(), Old, 0.03f));
	TestFalse(TEXT("The Accent token is not the old placeholder purple"), SameRgb(HudStyle::Accent(), Old, 0.03f));
	const FString Hud = SourceText(TEXT("Source/Test/CrustBucketHUD.cpp"));
	if (!TestFalse(TEXT("CrustBucketHUD.cpp loads"), Hud.IsEmpty()))
	{
		TestFalse(TEXT("No 'Purple(0.07f, 0.02f, 0.22f)' literal left in CrustBucketHUD.cpp"), Hud.Contains(TEXT("0.07f, 0.02f, 0.22f")) || Hud.Contains(TEXT("0.07f,0.02f,0.22f")));
		TestFalse(TEXT("No 'const FLinearColor Purple' placeholder left in CrustBucketHUD.cpp"), Hud.Contains(TEXT("FLinearColor Purple")));
		TestFalse(TEXT("No panel is drawn with the Purple placeholder"), Hud.Contains(TEXT(", Purple)")) || Hud.Contains(TEXT(": Purple)")));
	}
	return true;
}

TLH_TEST(FTlhNoStrayColours, "Test.TechlineHud.Style.TheTechlineSourceTakesEveryColourFromTheTokens")
bool FTlhNoStrayColours::RunTest(const FString&)
{
	const FString Src = SourceText(TEXT("Source/Test/TechlineHud.cpp"));
	if (!TestFalse(TEXT("TechlineHud.cpp loads"), Src.IsEmpty())) { return false; }
	TestFalse(TEXT("No FLinearColor(r, g, b) literals outside HudStyle.cpp"), Src.Contains(TEXT("FLinearColor(")));
	TestFalse(TEXT("No FColor(r, g, b) literals outside HudStyle.cpp"), Src.Contains(TEXT("FColor(")));
	TestTrue(TEXT("It reads HudStyle"), Src.Contains(TEXT("HudStyle::")));
	return true;
}

TLH_TEST(FTlhHudUsesWidget, "Test.TechlineHud.Source.TheHudCreatesTheTechlineWidget")
bool FTlhHudUsesWidget::RunTest(const FString&)
{
	const FString Hud = SourceText(TEXT("Source/Test/CrustBucketHUD.cpp"));
	if (!TestFalse(TEXT("CrustBucketHUD.cpp loads"), Hud.IsEmpty())) { return false; }
	TestTrue(TEXT("CrustBucketHUD.cpp creates UTechlineHudWidget"), Hud.Contains(TEXT("UTechlineHudWidget")));
	return true;
}

// ---------------------------------------------------------------- font

TLH_TEST(FTlhFont, "Test.TechlineHud.Font.TheFontAssetIsBundledAndLoads")
bool FTlhFont::RunTest(const FString&)
{
	const FString Pkg = HudStyle::FontPackage();
	if (!TestTrue(*FString::Printf(TEXT("%s exists"), *Pkg), FPackageName::DoesPackageExist(Pkg))) { return false; }
	UFont* F = LoadObject<UFont>(nullptr, *(Pkg + TEXT(".") + FPackageName::GetShortName(Pkg)));
	TestNotNull(TEXT("The font asset loads as a UFont"), F);
	const FSlateFontInfo Info = HudStyle::Font(24);
	TestTrue(TEXT("HudStyle::Font uses that asset"), Info.FontObject != nullptr && Info.FontObject == F);
	TestNearlyEqual(TEXT("HudStyle::Font honours the size"), Info.Size, 24.f, 0.01f);
	return true;
}

TLH_TEST(FTlhLicence, "Test.TechlineHud.Font.TheLicenceFileInTheRepoIsOflOrSimilarlyFree")
bool FTlhLicence::RunTest(const FString&)
{
	const FString Path = HudStyle::FontLicencePath();
	FString Text;
	if (!TestTrue(*FString::Printf(TEXT("The licence file %s exists"), *Path), FFileHelper::LoadFileToString(Text, *Path))) { return false; }
	const FString Up = Text.ToUpper();
	const bool bFree = Up.Contains(TEXT("SIL OPEN FONT LICENSE")) || Up.Contains(TEXT("APACHE LICENSE")) || Up.Contains(TEXT("PUBLIC DOMAIN")) || Up.Contains(TEXT("CC0"));
	TestTrue(TEXT("The licence text is SIL OFL, Apache 2.0, public domain or CC0"), bFree);
	TestTrue(TEXT("The licence file is a real licence text, not a stub (>= 500 characters)"), Text.Len() >= 500);
	TestTrue(TEXT("It is inside the project Content folder (bundled with the font)"), Path.Replace(TEXT("\\"), TEXT("/")).Contains(TEXT("/Content/")));
	return true;
}

// ---------------------------------------------------------------- layout

TLH_TEST(FTlhElements, "Test.TechlineHud.Layout.EveryElementHasARectInsideTheScreenAtBothAspectRatios")
bool FTlhElements::RunTest(const FString&)
{
	for (const FVector2D& V : Views())
	{
		const FHudLayout L = TechlineHud::ComputeLayout(V, RefShipRect(V), RefReticle(V));
		for (EHudElement E : AllElements())
		{
			const FBox2D* R = L.Rects.Find(E);
			if (!TestNotNull(*FString::Printf(TEXT("%.0fx%.0f: %s has a rect"), V.X, V.Y, *ElementName(E)), R)) { continue; }
			TestTrue(*FString::Printf(TEXT("%.0fx%.0f: %s has area"), V.X, V.Y, *ElementName(E)), R->GetSize().X > 2.0 && R->GetSize().Y > 2.0);
			TestTrue(*FString::Printf(TEXT("%.0fx%.0f: %s is on screen"), V.X, V.Y, *ElementName(E)), R->Min.X >= -0.5 && R->Min.Y >= -0.5 && R->Max.X <= V.X + 0.5 && R->Max.Y <= V.Y + 0.5);
		}
	}
	return true;
}

TLH_TEST(FTlhAnchors, "Test.TechlineHud.Layout.EachElementIsAnchoredInItsCornerOrEdgePerTheReference")
bool FTlhAnchors::RunTest(const FString&)
{
	for (const FVector2D& V : Views())
	{
		const FHudLayout L = TechlineHud::ComputeLayout(V, RefShipRect(V), RefReticle(V));
		auto C = [&](EHudElement E) { const FBox2D* R = L.Rects.Find(E); return R ? Centre(*R) : FVector2D(-1e9, -1e9); };
		auto Fx = [&](EHudElement E) { return C(E).X / V.X; };
		auto Fy = [&](EHudElement E) { return C(E).Y / V.Y; };
		const FString Tag = FString::Printf(TEXT("%.0fx%.0f "), V.X, V.Y);
		TestTrue(*(Tag + TEXT("Timer is top centre")), FMath::Abs(Fx(EHudElement::Timer) - 0.5) < 0.03 && Fy(EHudElement::Timer) < 0.15);
		TestTrue(*(Tag + TEXT("Scrap is top right")), Fx(EHudElement::Scrap) > 0.85 && Fy(EHudElement::Scrap) < 0.20);
		TestTrue(*(Tag + TEXT("Style Drive is bottom left")), Fx(EHudElement::StyleDrive) < 0.15 && Fy(EHudElement::StyleDrive) > 0.88);
		TestTrue(*(Tag + TEXT("Boost is bottom centre")), FMath::Abs(Fx(EHudElement::Boost) - 0.5) < 0.03 && Fy(EHudElement::Boost) > 0.88);
		TestTrue(*(Tag + TEXT("Laser Coil is bottom right")), Fx(EHudElement::LaserCoil) > 0.85 && Fy(EHudElement::LaserCoil) > 0.82);
		TestTrue(*(Tag + TEXT("Pizza is bottom right")), Fx(EHudElement::Pizza) > 0.85 && Fy(EHudElement::Pizza) > 0.90);
		TestTrue(*(Tag + TEXT("Laser Coil sits above Pizza")), L.Rects[EHudElement::LaserCoil].Max.Y <= L.Rects[EHudElement::Pizza].Min.Y + 1.0);
		TestTrue(*(Tag + TEXT("Toast is top left of centre")), Fx(EHudElement::Toast) > 0.15 && Fx(EHudElement::Toast) < 0.45 && Fy(EHudElement::Toast) > 0.10 && Fy(EHudElement::Toast) < 0.45);
		const FVector2D Ret = Centre(L.Rects[EHudElement::Reticle]);
		TestTrue(*(Tag + TEXT("The reticle rect is centred on the reticle")), FVector2D::Distance(Ret, RefReticle(V)) <= 2.0);
	}
	return true;
}

TLH_TEST(FTlhSafeArea, "Test.TechlineHud.Layout.TheCentreSafeAreaHoldsOnlyTheReticleAndTheParryRing")
bool FTlhSafeArea::RunTest(const FString&)
{
	for (const FVector2D& V : Views())
	{
		const FHudLayout L = TechlineHud::ComputeLayout(V, RefShipRect(V), RefReticle(V));
		const FBox2D Safe(FVector2D(kSafeX0 * V.X, kSafeY0 * V.Y), FVector2D(kSafeX1 * V.X, kSafeY1 * V.Y));
		for (EHudElement E : AllElements())
		{
			if (E == EHudElement::Reticle || E == EHudElement::ParryRing) { continue; }
			TestFalse(*FString::Printf(TEXT("%.0fx%.0f: %s stays out of the centre safe area"), V.X, V.Y, *ElementName(E)), Overlaps(L.Rects[E], Safe));
		}
	}
	return true;
}

TLH_TEST(FTlhNoOverlap, "Test.TechlineHud.Layout.NoTwoElementsOverlapExceptTheReticleInsideTheRing")
bool FTlhNoOverlap::RunTest(const FString&)
{
	for (const FVector2D& V : Views())
	{
		const FHudLayout L = TechlineHud::ComputeLayout(V, RefShipRect(V), RefReticle(V));
		const TArray<EHudElement>& A = AllElements();
		for (int32 i = 0; i < A.Num(); ++i)
		{
			for (int32 j = i + 1; j < A.Num(); ++j)
			{
				if (A[i] == EHudElement::Reticle || A[j] == EHudElement::Reticle) { continue; }
				TestFalse(*FString::Printf(TEXT("%.0fx%.0f: %s and %s do not overlap"), V.X, V.Y, *ElementName(A[i]), *ElementName(A[j])), Overlaps(L.Rects[A[i]], L.Rects[A[j]]));
			}
		}
	}
	return true;
}

TLH_TEST(FTlhScales, "Test.TechlineHud.Layout.ElementsScaleWithTheResolution")
bool FTlhScales::RunTest(const FString&)
{
	const FVector2D Small(1920, 1080), Big(3840, 2160);
	const FHudLayout A = TechlineHud::ComputeLayout(Small, RefShipRect(Small), RefReticle(Small));
	const FHudLayout B = TechlineHud::ComputeLayout(Big, RefShipRect(Big), RefReticle(Big));
	for (EHudElement E : AllElements())
	{
		if (E == EHudElement::Reticle) { continue; }
		const FVector2D SA = A.Rects[E].GetSize(), SB = B.Rects[E].GetSize();
		TestTrue(*FString::Printf(TEXT("%s is twice as wide at twice the resolution (%.0f vs %.0f)"), *ElementName(E), SA.X, SB.X), FMath::Abs(SB.X / SA.X - 2.0) < 0.06);
		TestTrue(*FString::Printf(TEXT("%s is twice as tall at twice the resolution (%.0f vs %.0f)"), *ElementName(E), SA.Y, SB.Y), FMath::Abs(SB.Y / SA.Y - 2.0) < 0.06);
	}
	return true;
}

TLH_TEST(FTlhRingSmall, "Test.TechlineHud.Layout.TheParryRingIsSmallRoundCentredOnTheReticleAndClearOfTheShip")
bool FTlhRingSmall::RunTest(const FString&)
{
	for (const FVector2D& V : Views())
	{
		const FBox2D Ship = RefShipRect(V);
		const FVector2D Ret = RefReticle(V);
		const FHudLayout L = TechlineHud::ComputeLayout(V, Ship, Ret);
		const FBox2D& R = L.Rects[EHudElement::ParryRing];
		const FString Tag = FString::Printf(TEXT("%.0fx%.0f "), V.X, V.Y);
		const FVector2D S = R.GetSize();
		TestTrue(*(Tag + FString::Printf(TEXT("The ring is square (%.1f x %.1f)"), S.X, S.Y)), FMath::Abs(S.X - S.Y) <= 1.5);
		TestTrue(*(Tag + FString::Printf(TEXT("The ring diameter %.0f px is %.2f..%.2f of the height"), S.X, kRingMinH, kRingMaxH)), S.X >= kRingMinH * V.Y && S.X <= kRingMaxH * V.Y);
		TestTrue(*(Tag + TEXT("The ring is centred on the reticle")), FVector2D::Distance(Centre(R), Ret) <= 0.01 * V.Y);
		TestTrue(*(Tag + TEXT("The ring contains the reticle")), R.IsInside(Ret));
		TestFalse(*(Tag + TEXT("The ring does not touch the ship's screen rect")), Overlaps(R, FBox2D(Ship.Min - FVector2D(kRingShipGapPx, kRingShipGapPx), Ship.Max + FVector2D(kRingShipGapPx, kRingShipGapPx)), 0.0));
	}
	return true;
}

TLH_TEST(FTlhRingAdapts, "Test.TechlineHud.Layout.TheParryRingShrinksWhenTheShipIsCloserToTheReticle")
bool FTlhRingAdapts::RunTest(const FString&)
{
	const FVector2D V(1920, 1080);
	const FVector2D Ret = RefReticle(V);
	FBox2D Ship = RefShipRect(V);
	// Move the ship up so only 0.06 of the height separates its top from the reticle.
	const double Gap = 0.06 * V.Y, Shift = (Ship.Min.Y - Ret.Y) - Gap;
	Ship = FBox2D(Ship.Min - FVector2D(0, Shift), Ship.Max - FVector2D(0, Shift));
	const FHudLayout L = TechlineHud::ComputeLayout(V, Ship, Ret);
	const FBox2D& R = L.Rects[EHudElement::ParryRing];
	TestFalse(TEXT("Still clear of the ship"), Overlaps(R, Ship, 0.0));
	TestTrue(TEXT("Still around the reticle"), R.IsInside(Ret));
	TestTrue(*FString::Printf(TEXT("Diameter %.0f px is at most twice the gap of %.0f px"), R.GetSize().X, Gap), R.GetSize().X <= 2.0 * Gap + 2.0);
	return true;
}

// ---------------------------------------------------------------- states

TLH_TEST(FTlhDefaults, "Test.TechlineHud.State.QuietDataShowsNoToastNoParryCueAndNoWarnings")
bool FTlhDefaults::RunTest(const FString&)
{
	const FHudVisuals V = TechlineHud::Evaluate(BaseData());
	TestFalse(TEXT("No toast"), V.bToastVisible);
	TestFalse(TEXT("No parry cue"), V.bParryCueVisible);
	TestFalse(TEXT("No laser warning"), V.bLaserWarning);
	TestFalse(TEXT("No pizza warning"), V.bPizzaWarning);
	TestFalse(TEXT("Boost not empty"), V.bBoostEmpty);
	TestFalse(TEXT("Boost not recharging"), V.bBoostRecharging);
	TestFalse(TEXT("No timer warning"), V.bTimerWarning);
	TestTrue(TEXT("Pizza reads 100%"), V.PizzaPercent == 100);
	TestTrue(TEXT("Laser colour is the primary"), SameRgb(V.LaserColour, HudStyle::Primary()));
	TestTrue(TEXT("Pizza colour is the primary"), SameRgb(V.PizzaColour, HudStyle::Primary()));
	TestTrue(TEXT("Style colour is the primary"), SameRgb(V.StyleColour, HudStyle::Primary()));
	TestTrue(TEXT("Boost colour is the primary while ready"), SameRgb(V.BoostColour, HudStyle::Primary()));
	return true;
}

TLH_TEST(FTlhOverheat, "Test.TechlineHud.State.LaserOverheatShowsThePurpleAccentOrAWarningAndItsText")
bool FTlhOverheat::RunTest(const FString&)
{
	FCrustBucketHudData D = BaseData();
	D.LaserCoilFraction = 1.f;
	D.bLaserOverheated = true;
	D.LaserOverheatedText = Ui(TEXT("UI_HUD_LASER_OVERHEATED"));
	const FHudVisuals V = TechlineHud::Evaluate(D);
	TestTrue(TEXT("Warning flag"), V.bLaserWarning);
	TestTrue(TEXT("Colour is the purple accent or the warning colour"), SameRgb(V.LaserColour, HudStyle::Accent()) || SameRgb(V.LaserColour, HudStyle::Warning()));
	TestEqual(TEXT("Label becomes the overheated text"), V.LaserText, D.LaserOverheatedText);
	TestEqual(TEXT("Every segment lit"), V.LaserLit, V.LaserSegments);
	FCrustBucketHudData Cool = BaseData();
	Cool.LaserCoilFraction = 0.3f;
	const FHudVisuals C = TechlineHud::Evaluate(Cool);
	TestFalse(TEXT("Cool: no warning"), C.bLaserWarning);
	TestTrue(TEXT("Cool: primary colour"), SameRgb(C.LaserColour, HudStyle::Primary()));
	TestEqual(TEXT("Cool: label is the coil label"), C.LaserText, Cool.LaserCoilLabel);
	return true;
}

TLH_TEST(FTlhLaserSegments, "Test.TechlineHud.State.TheLaserCoilFractionMapsToLitSegments")
bool FTlhLaserSegments::RunTest(const FString&)
{
	TestEqual(TEXT("Constant: 10 laser segments"), HudStyle::LaserSegments, 10);
	const TArray<TPair<float, int32>> Cases = { { 0.f, 0 }, { 0.05f, 0 }, { 0.15f, 1 }, { 0.5f, 5 }, { 0.95f, 9 }, { 1.f, 10 }, { -1.f, 0 }, { 2.f, 10 } };
	for (const TPair<float, int32>& C : Cases)
	{
		FCrustBucketHudData D = BaseData();
		D.LaserCoilFraction = C.Key;
		const FHudVisuals V = TechlineHud::Evaluate(D);
		TestEqual(*FString::Printf(TEXT("Segments in the bar for %.2f"), C.Key), V.LaserSegments, 10);
		TestEqual(*FString::Printf(TEXT("Lit segments for %.2f"), C.Key), V.LaserLit, C.Value);
	}
	return true;
}

TLH_TEST(FTlhLowPizza, "Test.TechlineHud.State.PizzaBelowTheThresholdShowsAWarningAtOrAboveItDoesNot")
bool FTlhLowPizza::RunTest(const FString&)
{
	TestEqual(TEXT("Threshold constant is 0.30"), HudStyle::PizzaLowThreshold, 0.30f);
	auto Eval = [](float Cond) { FCrustBucketHudData D = BaseData(); D.PizzaCondition = Cond; return TechlineHud::Evaluate(D); };
	TestFalse(TEXT("1.00: fine"), Eval(1.f).bPizzaWarning);
	TestFalse(TEXT("0.75: fine"), Eval(0.75f).bPizzaWarning);
	TestFalse(TEXT("Exactly the threshold: not low"), Eval(HudStyle::PizzaLowThreshold).bPizzaWarning);
	const FHudVisuals Low = Eval(0.25f);
	TestTrue(TEXT("0.25: low warning"), Low.bPizzaWarning);
	TestTrue(TEXT("0.25: warning colour"), SameRgb(Low.PizzaColour, HudStyle::Warning()));
	TestTrue(TEXT("0.00: low warning"), Eval(0.f).bPizzaWarning);
	TestTrue(TEXT("Fine pizza keeps the primary colour"), SameRgb(Eval(0.75f).PizzaColour, HudStyle::Primary()));
	return true;
}

TLH_TEST(FTlhPizzaPercent, "Test.TechlineHud.State.PizzaShowsItsConditionAsAPercent")
bool FTlhPizzaPercent::RunTest(const FString&)
{
	const TArray<TPair<float, int32>> Cases = { { 1.f, 100 }, { 0.75f, 75 }, { 0.5f, 50 }, { 0.25f, 25 }, { 0.f, 0 }, { 1.5f, 100 }, { -0.5f, 0 } };
	for (const TPair<float, int32>& C : Cases)
	{
		FCrustBucketHudData D = BaseData();
		D.PizzaCondition = C.Key;
		TestEqual(*FString::Printf(TEXT("%.2f shows"), C.Key), TechlineHud::Evaluate(D).PizzaPercent, C.Value);
	}
	return true;
}

TLH_TEST(FTlhBoostStates, "Test.TechlineHud.State.BoostEmptyAndBoostRechargingBothShowAndLookDifferent")
bool FTlhBoostStates::RunTest(const FString&)
{
	auto Eval = [](EBoostState S, float Fill, const TCHAR* LabelId) { FCrustBucketHudData D = BaseData(); D.BoostState = S; D.BoostFraction = Fill; D.BoostLabel = Ui(LabelId); return TechlineHud::Evaluate(D); };
	const FHudVisuals Ready = Eval(EBoostState::Ready, 1.f, TEXT("UI_HUD_BOOST_READY"));
	const FHudVisuals Drain = Eval(EBoostState::Draining, 0.6f, TEXT("UI_HUD_BOOST"));
	const FHudVisuals Empty = Eval(EBoostState::Empty, 0.f, TEXT("UI_HUD_BOOST_EMPTY"));
	const FHudVisuals Rech = Eval(EBoostState::Recharging, 0.2f, TEXT("UI_HUD_BOOST_RECHARGING"));
	TestFalse(TEXT("Ready: neither flag"), Ready.bBoostEmpty || Ready.bBoostRecharging);
	TestFalse(TEXT("Draining: neither flag"), Drain.bBoostEmpty || Drain.bBoostRecharging);
	TestTrue(TEXT("Empty: empty flag only"), Empty.bBoostEmpty && !Empty.bBoostRecharging);
	TestTrue(TEXT("Recharging: recharging flag only"), Rech.bBoostRecharging && !Rech.bBoostEmpty);
	TestNearlyEqual(TEXT("Empty fill is 0"), Empty.BoostFill, 0.f, 0.0001f);
	TestNearlyEqual(TEXT("Recharging fill follows the meter"), Rech.BoostFill, 0.2f, 0.0001f);
	TestNearlyEqual(TEXT("Draining fill follows the meter"), Drain.BoostFill, 0.6f, 0.0001f);
	TestNearlyEqual(TEXT("Ready fill is full"), Ready.BoostFill, 1.f, 0.0001f);
	TestEqual(TEXT("Empty shows UI_HUD_BOOST_EMPTY"), Empty.BoostText, Ui(TEXT("UI_HUD_BOOST_EMPTY")));
	TestEqual(TEXT("Ready shows UI_HUD_BOOST_READY"), Ready.BoostText, Ui(TEXT("UI_HUD_BOOST_READY")));
	TestFalse(TEXT("Recharging has its own, non-empty text"), Rech.BoostText.IsEmpty() || Rech.BoostText == Empty.BoostText || Rech.BoostText == Ready.BoostText);
	TestTrue(TEXT("Ready is the primary colour"), SameRgb(Ready.BoostColour, HudStyle::Primary()));
	TestFalse(TEXT("Empty is not the primary colour"), SameRgb(Empty.BoostColour, HudStyle::Primary()));
	TestFalse(TEXT("Recharging is not the primary colour"), SameRgb(Rech.BoostColour, HudStyle::Primary()));
	TestFalse(TEXT("Empty and recharging differ in colour"), SameRgb(Empty.BoostColour, Rech.BoostColour));
	return true;
}

TLH_TEST(FTlhStyleSegments, "Test.TechlineHud.State.TheStyleDriveLevelMapsToLitSegments")
bool FTlhStyleSegments::RunTest(const FString&)
{
	TestEqual(TEXT("Constant: 8 style segments"), HudStyle::StyleSegments, 8);
	const TArray<TPair<float, int32>> Cases = { { 0.f, 0 }, { 0.124f, 0 }, { 0.125f, 1 }, { 0.26f, 2 }, { 0.5f, 4 }, { 0.99f, 7 }, { 1.f, 8 }, { -0.3f, 0 }, { 1.7f, 8 } };
	int32 Prev = -1;
	for (const TPair<float, int32>& C : Cases)
	{
		FCrustBucketHudData D = BaseData();
		D.StyleFraction = C.Key;
		const FHudVisuals V = TechlineHud::Evaluate(D);
		TestEqual(*FString::Printf(TEXT("Segments in the bar for %.3f"), C.Key), V.StyleSegments, 8);
		TestEqual(*FString::Printf(TEXT("Lit segments for %.3f"), C.Key), V.StyleLit, C.Value);
	}
	for (int32 i = 0; i <= 100; ++i)
	{
		FCrustBucketHudData D = BaseData();
		D.StyleFraction = i / 100.f;
		const int32 Lit = TechlineHud::Evaluate(D).StyleLit;
		TestTrue(*FString::Printf(TEXT("Lit segments never drop as the level rises (%d%%)"), i), Lit >= Prev);
		Prev = Lit;
	}
	return true;
}

TLH_TEST(FTlhToast, "Test.TechlineHud.State.TheToastShowsItsTextAndHidesWhenTheTextIsGone")
bool FTlhToast::RunTest(const FString&)
{
	FCrustBucketHudData D = BaseData();
	TestFalse(TEXT("Hidden with no text"), TechlineHud::Evaluate(D).bToastVisible);
	D.SpeedLostText = Ui(TEXT("UI_HUD_SPEED_LOST"));
	FHudVisuals V = TechlineHud::Evaluate(D);
	TestTrue(TEXT("Shown for the speed-lost pop"), V.bToastVisible);
	TestEqual(TEXT("It carries that text"), V.ToastText, D.SpeedLostText);
	TestFalse(TEXT("The text is not empty"), V.ToastText.IsEmpty());
	D.SpeedLostText.Empty();
	TestFalse(TEXT("Hidden again once the text is gone"), TechlineHud::Evaluate(D).bToastVisible);
	D.PerfectDodgeText = Ui(TEXT("UI_HUD_PERFECT_DODGE"));
	V = TechlineHud::Evaluate(D);
	TestTrue(TEXT("Shown for the perfect-dodge pop"), V.bToastVisible);
	TestEqual(TEXT("It carries that text"), V.ToastText, D.PerfectDodgeText);
	return true;
}

TLH_TEST(FTlhParryCue, "Test.TechlineHud.State.TheParryCueShowsInItsWindowAndOnlyThen")
bool FTlhParryCue::RunTest(const FString&)
{
	FCrustBucketHudData D = BaseData();
	TestFalse(TEXT("Hidden outside the window"), TechlineHud::Evaluate(D).bParryCueVisible);
	D.bParryUp = true;
	FHudVisuals V = TechlineHud::Evaluate(D);
	TestTrue(TEXT("Shown while the shield is up"), V.bParryCueVisible);
	TestFalse(TEXT("With a label"), V.ParryText.IsEmpty());
	D.bParryUp = false;
	TestFalse(TEXT("Hidden when the shield drops"), TechlineHud::Evaluate(D).bParryCueVisible);
	D.BeamTimeParryText = Ui(TEXT("UI_HUD_BEAM_TIME_PARRY"));
	V = TechlineHud::Evaluate(D);
	TestTrue(TEXT("Shown in the beam's parry cue window"), V.bParryCueVisible);
	TestFalse(TEXT("With a label"), V.ParryText.IsEmpty());
	D.BeamTimeParryText.Empty();
	TestFalse(TEXT("Hidden when the cue window closes"), TechlineHud::Evaluate(D).bParryCueVisible);
	return true;
}

TLH_TEST(FTlhTimer, "Test.TechlineHud.State.TheTimerReadsMinutesAndSecondsAndWarnsWhenLow")
bool FTlhTimer::RunTest(const FString&)
{
	const TArray<TPair<float, FString>> Cases = { { 80.f, TEXT("1:20") }, { 5.f, TEXT("0:05") }, { 0.f, TEXT("0:00") }, { 600.f, TEXT("10:00") }, { 119.f, TEXT("1:59") }, { 60.f, TEXT("1:00") } };
	for (const TPair<float, FString>& C : Cases)
	{
		FCrustBucketHudData D = BaseData();
		D.bTunnelTimerActive = true;
		D.TunnelTimerSec = C.Key;
		const FHudVisuals V = TechlineHud::Evaluate(D);
		TestTrue(TEXT("Visible while the run timer is active"), V.bTimerVisible);
		TestEqual(*FString::Printf(TEXT("%.0f s reads"), C.Key), V.TimerText, C.Value);
	}
	TestFalse(TEXT("Hidden before a run"), TechlineHud::Evaluate(BaseData()).bTimerVisible);
	FCrustBucketHudData Low = BaseData();
	Low.bTunnelTimerActive = true; Low.TunnelTimerSec = 8.f; Low.bTunnelTimerLow = true;
	TestTrue(TEXT("Low timer warns"), TechlineHud::Evaluate(Low).bTimerWarning);
	Low.bTunnelTimerLow = false;
	TestFalse(TEXT("A comfortable timer does not"), TechlineHud::Evaluate(Low).bTimerWarning);
	return true;
}

TLH_TEST(FTlhScrap, "Test.TechlineHud.State.ScrapShowsTheCount")
bool FTlhScrap::RunTest(const FString&)
{
	for (int32 N : { 0, 7, 128, 9999 })
	{
		FCrustBucketHudData D = BaseData();
		D.ScrapCount = N;
		const FHudVisuals V = TechlineHud::Evaluate(D);
		TestEqual(*FString::Printf(TEXT("Scrap value %d"), N), V.ScrapValue, N);
		TestEqual(*FString::Printf(TEXT("Scrap text %d"), N), V.ScrapText, FString::FromInt(N));
	}
	return true;
}

// ---------------------------------------------------------------- the widget (headless UMG)

namespace
{
	UTechlineHudWidget* MakeWidget(FAutomationTestBase& T)
	{
		UTechlineHudWidget* W = NewObject<UTechlineHudWidget>(GetTransientPackage());
		if (!T.TestNotNull(TEXT("The widget can be created without a world"), W)) { return nullptr; }
		W->Build();
		return W;
	}

	/** Effective colour of the widgets that paint; alpha 0 means "not painting". Returns false for kinds the check does not read. */
	bool EffectiveColour(const UWidget* Wd, FLinearColor& Out)
	{
		if (const UTextBlock* T = Cast<UTextBlock>(Wd)) { Out = T->GetColorAndOpacity().GetSpecifiedColor(); return true; }
		if (const UBorder* B = Cast<UBorder>(Wd)) { Out = B->GetBrushColor() * B->Background.TintColor.GetSpecifiedColor(); return true; }
		if (const UImage* I = Cast<UImage>(Wd)) { Out = I->GetColorAndOpacity() * I->GetBrush().TintColor.GetSpecifiedColor(); return true; }
		return false;
	}
}

TLH_TEST(FTlhWidgetBuilds, "Test.TechlineHud.Widget.BuildsItsTreeInCodeWithAllNineElementsNamedHudElement")
bool FTlhWidgetBuilds::RunTest(const FString&)
{
	UTechlineHudWidget* W = MakeWidget(*this);
	if (!W) { return false; }
	TestNotNull(TEXT("A widget tree exists"), W->WidgetTree.Get());
	for (EHudElement E : AllElements())
	{
		UWidget* Wd = W->GetElementWidget(E);
		if (TestNotNull(*FString::Printf(TEXT("%s widget exists"), *ElementName(E)), Wd))
		{
			TestEqual(*FString::Printf(TEXT("%s widget name"), *ElementName(E)), Wd->GetFName().ToString(), FString(TEXT("Hud_")) + ElementName(E));
		}
	}
	W->Build();   // idempotent
	TestEqual(TEXT("Building twice adds nothing"), W->GetElementWidget(EHudElement::Boost) != nullptr, true);
	return true;
}

TLH_TEST(FTlhWidgetColours, "Test.TechlineHud.Widget.EveryPaintedWidgetUsesOnlyTheStyleTokens")
bool FTlhWidgetColours::RunTest(const FString&)
{
	UTechlineHudWidget* W = MakeWidget(*this);
	if (!W || !W->WidgetTree) { return false; }
	const FVector2D V(1920, 1080);
	FCrustBucketHudData D = BaseData();
	D.SpeedLostText = Ui(TEXT("UI_HUD_SPEED_LOST")); D.bParryUp = true; D.bTunnelTimerActive = true; D.TunnelTimerSec = 80.f; D.ScrapCount = 128; D.StyleFraction = 0.5f; D.LaserCoilFraction = 0.6f;
	W->Apply(D, V, RefShipRect(V), RefReticle(V));
	const TArray<FLinearColor> Tokens = { HudStyle::Primary(), HudStyle::Panel(), HudStyle::Accent(), HudStyle::Warning(), HudStyle::Text() };
	TArray<UWidget*> All;
	W->WidgetTree->GetAllWidgets(All);
	int32 Painted = 0, Stray = 0;
	for (const UWidget* Wd : All)
	{
		FLinearColor C;
		if (!EffectiveColour(Wd, C) || C.A <= 0.001f) { continue; }
		++Painted;
		bool bOk = false;
		for (const FLinearColor& T : Tokens) { bOk |= SameRgb(C, T, 0.01f); }
		if (!bOk && Stray++ < 10) { AddError(FString::Printf(TEXT("%s paints (%.3f, %.3f, %.3f), which is none of the style tokens"), *Wd->GetName(), C.R, C.G, C.B)); }
	}
	TestTrue(TEXT("The tree paints something (borders, images or text)"), Painted >= 20);
	TestEqual(TEXT("Widgets with colours outside the tokens"), Stray, 0);
	return true;
}

TLH_TEST(FTlhWidgetFont, "Test.TechlineHud.Widget.EveryTextBlockUsesTheBundledFont")
bool FTlhWidgetFont::RunTest(const FString&)
{
	UTechlineHudWidget* W = MakeWidget(*this);
	if (!W || !W->WidgetTree) { return false; }
	UFont* Font = LoadObject<UFont>(nullptr, *(FString(HudStyle::FontPackage()) + TEXT(".") + FPackageName::GetShortName(HudStyle::FontPackage())));
	if (!TestNotNull(TEXT("The font loads"), Font)) { return false; }
	TArray<UWidget*> All;
	W->WidgetTree->GetAllWidgets(All);
	int32 Texts = 0, Wrong = 0;
	for (UWidget* Wd : All)
	{
		if (const UTextBlock* T = Cast<UTextBlock>(Wd))
		{
			++Texts;
			if (T->GetFont().FontObject != Font && Wrong++ < 10) { AddError(FString::Printf(TEXT("%s does not use the HUD font"), *T->GetName())); }
		}
	}
	TestTrue(TEXT("The HUD has text blocks"), Texts >= 5);
	TestEqual(TEXT("Text blocks on another font"), Wrong, 0);
	return true;
}

TLH_TEST(FTlhWidgetRects, "Test.TechlineHud.Widget.ElementRectsMatchTheLayoutAtBothAspectRatios")
bool FTlhWidgetRects::RunTest(const FString&)
{
	UTechlineHudWidget* W = MakeWidget(*this);
	if (!W) { return false; }
	for (const FVector2D& V : Views())
	{
		const FBox2D Ship = RefShipRect(V);
		const FVector2D Ret = RefReticle(V);
		W->Apply(BaseData(), V, Ship, Ret);
		const FHudLayout L = TechlineHud::ComputeLayout(V, Ship, Ret);
		for (EHudElement E : AllElements())
		{
			const FBox2D R = W->GetElementRect(E);
			const FBox2D& Want = L.Rects[E];
			TestTrue(*FString::Printf(TEXT("%.0fx%.0f: %s rect matches the layout"), V.X, V.Y, *ElementName(E)),
				FVector2D::Distance(R.Min, Want.Min) <= 0.5 && FVector2D::Distance(R.Max, Want.Max) <= 0.5);
		}
	}
	return true;
}

TLH_TEST(FTlhWidgetStates, "Test.TechlineHud.Widget.ToastAndParryCueAppearAndDisappearWithTheData")
bool FTlhWidgetStates::RunTest(const FString&)
{
	UTechlineHudWidget* W = MakeWidget(*this);
	if (!W) { return false; }
	const FVector2D V(1920, 1080);
	auto Apply = [&](const FCrustBucketHudData& D) { W->Apply(D, V, RefShipRect(V), RefReticle(V)); };
	FCrustBucketHudData D = BaseData();
	Apply(D);
	TestFalse(TEXT("Quiet: toast hidden"), W->IsElementShown(EHudElement::Toast));
	TestFalse(TEXT("Quiet: parry ring hidden"), W->IsElementShown(EHudElement::ParryRing));
	for (EHudElement E : { EHudElement::Scrap, EHudElement::StyleDrive, EHudElement::Boost, EHudElement::LaserCoil, EHudElement::Pizza, EHudElement::Reticle })
	{
		TestTrue(*FString::Printf(TEXT("%s is always shown"), *ElementName(E)), W->IsElementShown(E));
	}
	TestFalse(TEXT("Timer is hidden before a run"), W->IsElementShown(EHudElement::Timer));
	D.SpeedLostText = Ui(TEXT("UI_HUD_SPEED_LOST")); D.bParryUp = true; D.bTunnelTimerActive = true; D.TunnelTimerSec = 80.f;
	Apply(D);
	TestTrue(TEXT("Toast shown"), W->IsElementShown(EHudElement::Toast));
	TestTrue(TEXT("Parry ring shown"), W->IsElementShown(EHudElement::ParryRing));
	TestTrue(TEXT("Timer shown"), W->IsElementShown(EHudElement::Timer));
	D.SpeedLostText.Empty(); D.bParryUp = false;
	Apply(D);
	TestFalse(TEXT("Toast hidden again"), W->IsElementShown(EHudElement::Toast));
	TestFalse(TEXT("Parry ring hidden again"), W->IsElementShown(EHudElement::ParryRing));
	return true;
}

// ---------------------------------------------------------------- the ship's screen area at the default chase camera

namespace
{
	/** Projects the visible ship meshes (or the collision sphere when none) through the pawn's own camera into a pixel rect. False when something is behind the camera. */
	bool ProjectShip(const ACrustBucketPawn* Pawn, const FVector2D& View, FBox2D& OutRect, FVector2D& OutReticle)
	{
		const UCameraComponent* Cam = Pawn->FindComponentByClass<UCameraComponent>();
		if (!Cam) { return false; }
		const FVector Loc = Cam->GetComponentLocation();
		const FRotationMatrix Rot(Cam->GetComponentRotation());
		const FVector Fwd = Rot.GetUnitAxis(EAxis::X), Right = Rot.GetUnitAxis(EAxis::Y), Up = Rot.GetUnitAxis(EAxis::Z);
		const double Focal = (View.X * 0.5) / FMath::Tan(FMath::DegreesToRadians(Cam->FieldOfView) * 0.5);
		auto Project = [&](const FVector& P, FVector2D& Out)
		{
			const FVector D = P - Loc;
			const double Z = FVector::DotProduct(D, Fwd);
			if (Z <= 1.0) { return false; }
			Out = FVector2D(View.X * 0.5 + FVector::DotProduct(D, Right) / Z * Focal, View.Y * 0.5 - FVector::DotProduct(D, Up) / Z * Focal);
			return true;
		};
		TArray<FBoxSphereBounds> Bounds;
		TArray<UStaticMeshComponent*> Meshes;
		Pawn->GetComponents<UStaticMeshComponent>(Meshes);
		for (const UStaticMeshComponent* M : Meshes) { if (M->IsVisible() && M->GetStaticMesh()) { Bounds.Add(M->Bounds); } }
		if (Bounds.IsEmpty()) { Bounds.Add(Pawn->GetRootComponent()->Bounds); }
		bool bAny = false;
		FBox2D Rect(ForceInit);
		for (const FBoxSphereBounds& B : Bounds)
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const FVector Corner = B.Origin + FVector((i & 1) ? B.BoxExtent.X : -B.BoxExtent.X, (i & 2) ? B.BoxExtent.Y : -B.BoxExtent.Y, (i & 4) ? B.BoxExtent.Z : -B.BoxExtent.Z);
				FVector2D S;
				if (!Project(Corner, S)) { return false; }
				Rect += S; bAny = true;
			}
		}
		if (!bAny) { return false; }
		OutRect = Rect;
		bool bOnTarget = false;
		const float AimDist = Pawn->GetAimDistanceCm(&bOnTarget);
		return Project(Pawn->GetActorLocation() + Pawn->GetAimDirection() * static_cast<double>(AimDist), OutReticle);
	}

	bool CheckRingAgainstWorldShip(FAutomationTestBase& T, bool bFlying)
	{
		FQaTestWorld World;
		ACrustBucketPawn* Pawn = World.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
		if (!T.TestTrue(TEXT("Test world and pawn"), World.IsReady() && Pawn)) { return false; }
		if (bFlying) { FlightTest::Fly(Pawn); }
		World.Tick(bFlying ? 1.5f : 0.3f);
		for (const FVector2D& V : Views())
		{
			FBox2D Ship(ForceInit);
			FVector2D Ret;
			if (!T.TestTrue(*FString::Printf(TEXT("%.0fx%.0f: the ship and reticle project onto the screen"), V.X, V.Y), ProjectShip(Pawn, V, Ship, Ret))) { continue; }
			const FString Tag = FString::Printf(TEXT("%.0fx%.0f "), V.X, V.Y);
			T.TestTrue(*(Tag + FString::Printf(TEXT("Precondition: the ship rect is %.0fx%.0f px, on screen"), Ship.GetSize().X, Ship.GetSize().Y)), Ship.GetSize().X > 4.0 && Ship.Max.Y > 0.0 && Ship.Min.Y < V.Y);
			T.TestFalse(*(Tag + TEXT("Precondition: the reticle is clear of the ship rect (the ring has room around it)")), Ship.IsInside(Ret));
			const FHudLayout L = TechlineHud::ComputeLayout(V, Ship, Ret);
			const FBox2D& R = L.Rects[EHudElement::ParryRing];
			T.TestFalse(*(Tag + FString::Printf(TEXT("The parry ring (%.0f..%.0f, %.0f..%.0f) never intersects the ship rect (%.0f..%.0f, %.0f..%.0f)"), R.Min.X, R.Max.X, R.Min.Y, R.Max.Y, Ship.Min.X, Ship.Max.X, Ship.Min.Y, Ship.Max.Y)), Overlaps(R, Ship, 0.0));
			T.TestTrue(*(Tag + TEXT("and still surrounds the reticle")), R.IsInside(Ret));
			T.TestTrue(*(Tag + TEXT("and is no bigger than the maximum")), R.GetSize().X <= kRingMaxH * V.Y);
		}
		return true;
	}
}

TLH_TEST(FTlhWorldRingParked, "Test.TechlineHud.World.TheParryRingNeverIntersectsTheShipAtTheDefaultChaseCameraParked")
bool FTlhWorldRingParked::RunTest(const FString&) { return CheckRingAgainstWorldShip(*this, false); }

TLH_TEST(FTlhWorldRingFlying, "Test.TechlineHud.World.TheParryRingNeverIntersectsTheShipAtTheDefaultChaseCameraAtCruise")
bool FTlhWorldRingFlying::RunTest(const FString&) { return CheckRingAgainstWorldShip(*this, true); }

TLH_TEST(FTlhWorldHud, "Test.TechlineHud.World.TheLiveHudDataFlowsIntoTheVisuals")
bool FTlhWorldHud::RunTest(const FString&)
{
	FQaTestWorld World;
	ACrustBucketPawn* Pawn = World.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	ACrustBucketHUD* Hud = World.Spawn<ACrustBucketHUD>();
	if (!TestTrue(TEXT("Test world, pawn and HUD"), World.IsReady() && Pawn && Hud)) { return false; }
	FlightTest::Fly(Pawn);
	World.Tick(0.3f);
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	const FHudVisuals V = TechlineHud::Evaluate(Hud->GetHudData());
	TestEqual(TEXT("A fresh pawn: pizza 100%"), V.PizzaPercent, 100);
	TestFalse(TEXT("A fresh pawn: no pizza warning"), V.bPizzaWarning);
	TestFalse(TEXT("A fresh pawn: no laser warning"), V.bLaserWarning);
	TestEqual(TEXT("Boost text is the live label"), V.BoostText, Hud->GetHudData().BoostLabel);
	TestFalse(TEXT("No toast at the start"), V.bToastVisible);
	TestFalse(TEXT("No parry cue at the start"), V.bParryCueVisible);
	Pawn->ApplyHullDamage(Pawn->GetMaxHull() * 0.8f);
	World.Tick(0.1f);
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	const FHudVisuals Hurt = TechlineHud::Evaluate(Hud->GetHudData());
	TestTrue(TEXT("After 80% hull damage the pizza warns"), Hurt.bPizzaWarning);
	TestTrue(TEXT("and reads about 20%"), Hurt.PizzaPercent >= 19 && Hurt.PizzaPercent <= 21);
	TestTrue(TEXT("The parry press raises the cue"), Pawn->TryParry());
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	TestTrue(TEXT("Parry cue shows while the shield is up"), TechlineHud::Evaluate(Hud->GetHudData()).bParryCueVisible);
	World.Tick(Pawn->ParryWindowSec + 0.2f);
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	TestFalse(TEXT("and is gone after the window"), TechlineHud::Evaluate(Hud->GetHudData()).bParryCueVisible);
	return true;
}
