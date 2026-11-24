// T-032 (code task T-033): HUD for Extra Crispy, the Pepperoni Ring notice, and shop/customer display names. Written before the code exists.
// Additions to unreal/Test/Source/Test/CrustBucketHUD.h (FCrustBucketHudData) and CrustBucketPawn.h (QA's names; the Programmer matches them):
//   FCrustBucketHudData:
//     bool    bExtraCrispy;              // the hold is active
//     bool    bCoolingDown;              // the ease-down is active
//     float   ExtraCrispyRemainingSec;   // hold seconds left (0 when not Extra Crispy)
//     FString ExtraCrispyText;           // GetUIText(UI_HUD_EXTRA_CRISPY) during the hold, GetUIText(UI_HUD_COOLING_DOWN) during the ease, "" otherwise
//     FString RingNoticeText;            // for about 1.5 s after a ring: UI_HUD_RING_BOOST ("+10% Boost"), or UI_HUD_EXTRA_CRISPY_EXTENDED if the ring extended a
//                                        // hold that was already running; "" otherwise
//     FString MarkerTargetName;          // the shop or customer the marker points at: GetUIText("UI_SHOP_<ID>_NAME") / GetUIText("UI_CUST_<ID>_NAME") where <ID> is
//                                        // the layout id minus its "Shop_" / "Cust_" prefix, uppercased (Shop_Crater -> UI_SHOP_CRATER_NAME). If the id has no row
//                                        // in ui_text.csv (test scenes use Shop_A) it is the raw id, never empty while there is a target; "" with no target.
//   ACrustBucketPawn:
//     bool  IsExtraCrispy() const;  void NotifyPepperoniRingHit();
//     float GetSecondsSinceLastRingHit() const;   // large before the first ring
//     bool  DidLastRingExtend() const;            // the last ring hit landed while Extra Crispy was already on
// The HUD source draws these (checked by a source scan below); the strings come from design/ui_text.csv (Design Doc names: Extra Crispy, Pepperoni Rings).

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "CrustBucketHUD.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define XCH_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define XCH_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, XCH_FLAGS)

namespace XcHud
{
	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	struct FXcHudScene
	{
		FQaTestWorld World;
		ACrustBucketPawn* Pawn = nullptr;
		ACrustBucketHUD* Hud = nullptr;
		bool Valid() const { return World.IsReady() && Pawn && Hud; }
		const FCrustBucketHudData& Update() { Hud->UpdateHudData(Pawn, nullptr, nullptr); return Hud->GetHudData(); }
		FXcHudScene()
		{
			Pawn = World.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
			FlightTest::Fly(Pawn);   // T-041: Accelerate held, so the ship eases back to top speed after the hold
			Hud = World.Spawn<ACrustBucketHUD>();
			World.Tick(0.3f);
		}
	};

	inline bool CsvHas(const FString& Csv, const TCHAR* Id) { return Csv.Contains(FString(Id) + TEXT(",")); }
}
using namespace XcHud;

// ---------------------------------------------------------------- Extra Crispy badge

XCH_TEST(FXchOff, "Test.ExtraCrispy.Hud.NothingShownAtTopSpeed")
bool FXchOff::RunTest(const FString&)
{
	FXcHudScene S;
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	const FCrustBucketHudData& D = S.Update();
	TestFalse(TEXT("Not Extra Crispy"), D.bExtraCrispy);
	TestFalse(TEXT("Not cooling down"), D.bCoolingDown);
	TestTrue(TEXT("No badge text"), D.ExtraCrispyText.IsEmpty());
	TestTrue(TEXT("No ring notice"), D.RingNoticeText.IsEmpty());
	TestEqual(TEXT("No hold left"), D.ExtraCrispyRemainingSec, 0.f);
	return true;
}

XCH_TEST(FXchBadge, "Test.ExtraCrispy.Hud.ShowsTheExtraCrispyBadgeWithTheHoldTimeLeft")
bool FXchBadge::RunTest(const FString&)
{
	FXcHudScene S;
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	S.Pawn->NotifyPepperoniRingHit();
	S.World.Tick(0.5f);
	const FCrustBucketHudData& D = S.Update();
	TestTrue(TEXT("Extra Crispy"), D.bExtraCrispy);
	TestFalse(TEXT("Not cooling down"), D.bCoolingDown);
	TestEqual(TEXT("Text comes from UI_HUD_EXTRA_CRISPY"), D.ExtraCrispyText, Ui(TEXT("UI_HUD_EXTRA_CRISPY")));
	TestFalse(TEXT("The row exists (not the raw id)"), D.ExtraCrispyText.IsEmpty() || D.ExtraCrispyText == TEXT("UI_HUD_EXTRA_CRISPY"));
	TestTrue(FString::Printf(TEXT("About 1.0 s of hold left (1.5 s ring hold, 0.5 s ago: %f)"), D.ExtraCrispyRemainingSec), D.ExtraCrispyRemainingSec > 0.8f && D.ExtraCrispyRemainingSec < 1.2f);
	return true;
}

XCH_TEST(FXchCooling, "Test.ExtraCrispy.Hud.ShowsCoolingDownDuringTheEaseDown")
bool FXchCooling::RunTest(const FString&)
{
	FXcHudScene S;
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	S.Pawn->NotifyPepperoniRingHit();
	S.World.Tick(2.f);   // 1.5 s ring hold, then 0.5 s into the ease
	const FCrustBucketHudData& D = S.Update();
	TestFalse(TEXT("Not Extra Crispy any more"), D.bExtraCrispy);
	TestTrue(TEXT("Cooling down"), D.bCoolingDown);
	TestEqual(TEXT("Text comes from UI_HUD_COOLING_DOWN"), D.ExtraCrispyText, Ui(TEXT("UI_HUD_COOLING_DOWN")));
	TestFalse(TEXT("The row exists"), D.ExtraCrispyText.IsEmpty() || D.ExtraCrispyText == TEXT("UI_HUD_COOLING_DOWN"));
	S.World.Tick(2.f);
	const FCrustBucketHudData& E = S.Update();
	TestFalse(TEXT("Badge gone after the ease"), E.bCoolingDown || E.bExtraCrispy);
	TestTrue(TEXT("Text gone"), E.ExtraCrispyText.IsEmpty());
	return true;
}

XCH_TEST(FXchRingNotice, "Test.ExtraCrispy.Hud.RingNoticeShowsPlusTenPercentBoostThenFades")
bool FXchRingNotice::RunTest(const FString&)
{
	FXcHudScene S;
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	S.Pawn->NotifyPepperoniRingHit();
	TestTrue(TEXT("Just now"), S.Pawn->GetSecondsSinceLastRingHit() < 0.1f);
	TestFalse(TEXT("A ring from cruise is not an extension"), S.Pawn->DidLastRingExtend());
	TestEqual(TEXT("Notice is UI_HUD_RING_BOOST"), S.Update().RingNoticeText, Ui(TEXT("UI_HUD_RING_BOOST")));
	TestFalse(TEXT("The row exists"), S.Update().RingNoticeText.IsEmpty() || S.Update().RingNoticeText == TEXT("UI_HUD_RING_BOOST"));
	S.World.Tick(3.f);
	TestTrue(TEXT("Notice faded"), S.Update().RingNoticeText.IsEmpty());
	return true;
}

XCH_TEST(FXchRingExtendNotice, "Test.ExtraCrispy.Hud.RingDuringExtraCrispyShowsTheExtendedNotice")
bool FXchRingExtendNotice::RunTest(const FString&)
{
	FXcHudScene S;
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	S.Pawn->NotifyPepperoniRingHit();
	S.World.Tick(0.5f);
	S.Pawn->NotifyPepperoniRingHit();
	TestTrue(TEXT("The second ring extended"), S.Pawn->DidLastRingExtend());
	TestEqual(TEXT("Notice is UI_HUD_EXTRA_CRISPY_EXTENDED"), S.Update().RingNoticeText, Ui(TEXT("UI_HUD_EXTRA_CRISPY_EXTENDED")));
	TestTrue(FString::Printf(TEXT("About 2.5 s of hold left (1.0 left + 1.5 extension: %f)"), S.Update().ExtraCrispyRemainingSec), S.Update().ExtraCrispyRemainingSec > 2.2f && S.Update().ExtraCrispyRemainingSec < 2.8f);
	return true;
}

// ---------------------------------------------------------------- shop and customer names

namespace XcHud
{
	struct FXcNameScene
	{
		FQaTestWorld World;
		ACrustBucketPawn* Pawn = nullptr;
		AOrderDirector* Director = nullptr;
		ACrustBucketHUD* Hud = nullptr;
		FXcNameScene(const TCHAR* ShopId, const TCHAR* CustId)
		{
			Pawn = World.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
			Director = World.Spawn<AOrderDirector>(FVector(0, 0, 90000));
			Hud = World.Spawn<ACrustBucketHUD>();
			APlorzodShop* Shop = World.Spawn<APlorzodShop>(FVector(0, 30000, 0));
			ADeliveryDropZone* Cust = World.Spawn<ADeliveryDropZone>(FVector(0, 50000, 0));
			if (Shop) { Shop->ShopId = FName(ShopId); }
			if (Cust) { Cust->CustomerId = FName(CustId); }
			if (Director)
			{
				FOrderSpec Spec;
				Spec.ShopId = FName(ShopId);
				Spec.CustomerId = FName(CustId);
				Spec.Fare = 100;
				Spec.TimerSec = 60.f;
				Spec.PickupParSec = 12.f;
				Director->Orders = { Spec };
				Director->StartShift();
			}
		}
		bool Valid() const { return World.IsReady() && Pawn && Director && Hud; }
		const FCrustBucketHudData& Update() { Hud->UpdateHudData(Pawn, nullptr, Director); return Hud->GetHudData(); }
	};
}

XCH_TEST(FXchShopName, "Test.Order.Hud.ShopAndCustomerNamesComeFromTheUiTextRows")
bool FXchShopName::RunTest(const FString&)
{
	struct FPair { const TCHAR* Shop; const TCHAR* Cust; const TCHAR* ShopRow; const TCHAR* CustRow; };
	const FPair Pairs[] = {
		{ TEXT("Shop_Crater"), TEXT("Cust_Pennant"), TEXT("UI_SHOP_CRATER_NAME"), TEXT("UI_CUST_PENNANT_NAME") },
		{ TEXT("Shop_Orbit"), TEXT("Cust_Basin"), TEXT("UI_SHOP_ORBIT_NAME"), TEXT("UI_CUST_BASIN_NAME") },
		{ TEXT("Shop_Skyline"), TEXT("Cust_Gully"), TEXT("UI_SHOP_SKYLINE_NAME"), TEXT("UI_CUST_GULLY_NAME") },
		{ TEXT("Shop_Cellar"), TEXT("Cust_Spire"), TEXT("UI_SHOP_CELLAR_NAME"), TEXT("UI_CUST_SPIRE_NAME") },
	};
	for (const FPair& P : Pairs)
	{
		FXcNameScene S(P.Shop, P.Cust);
		if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
		const FString ShopName = Ui(P.ShopRow);
		const FString CustName = Ui(P.CustRow);
		TestTrue(FString::Printf(TEXT("%s is a real row (%s)"), P.ShopRow, *ShopName), !ShopName.IsEmpty() && ShopName != P.ShopRow);
		TestTrue(FString::Printf(TEXT("%s is a real row (%s)"), P.CustRow, *CustName), !CustName.IsEmpty() && CustName != P.CustRow);

		const FCrustBucketHudData& Called = S.Update();
		TestTrue(TEXT("Marker points at the shop"), Called.MarkerTarget == EHudMarkerTarget::Shop);
		TestEqual(FString::Printf(TEXT("%s: shop name"), P.Shop), Called.MarkerTargetName, ShopName);
		TestNotEqual(TEXT("Not the raw id"), Called.MarkerTargetName, FString(P.Shop));

		S.Director->NotifyHatchPassed(FName(P.Shop));
		const FCrustBucketHudData& Picked = S.Update();
		TestTrue(TEXT("Marker points at the customer"), Picked.MarkerTarget == EHudMarkerTarget::Customer);
		TestEqual(FString::Printf(TEXT("%s: customer name"), P.Cust), Picked.MarkerTargetName, CustName);
		TestNotEqual(TEXT("Not the raw id"), Picked.MarkerTargetName, FString(P.Cust));
	}
	return true;
}

XCH_TEST(FXchNameFallback, "Test.Order.Hud.AnIdWithNoUiTextRowFallsBackToTheRawIdNotAnEmptyLabel")
bool FXchNameFallback::RunTest(const FString&)
{
	FXcNameScene S(TEXT("Shop_A"), TEXT("Cust_1"));
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	TestEqual(TEXT("Shop fallback"), S.Update().MarkerTargetName, FString(TEXT("Shop_A")));
	S.Director->NotifyHatchPassed(FName(TEXT("Shop_A")));
	TestEqual(TEXT("Customer fallback"), S.Update().MarkerTargetName, FString(TEXT("Cust_1")));
	return true;
}

XCH_TEST(FXchNoTargetNoName, "Test.Order.Hud.NoOrderMeansNoTargetName")
bool FXchNoTargetNoName::RunTest(const FString&)
{
	FXcHudScene S;
	if (!TestTrue(TEXT("Scene"), S.Valid())) { return false; }
	TestTrue(TEXT("Empty"), S.Update().MarkerTargetName.IsEmpty());
	return true;
}

// ---------------------------------------------------------------- ui_text.csv rows and the HUD source

XCH_TEST(FXchCsvAndSource, "Test.ExtraCrispy.Hud.UiTextRowsExistAndTheHudSourceUsesThem")
bool FXchCsvAndSource::RunTest(const FString&)
{
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	const TCHAR* Rows[] = { TEXT("UI_HUD_EXTRA_CRISPY"), TEXT("UI_HUD_EXTRA_CRISPY_EXTENDED"), TEXT("UI_HUD_COOLING_DOWN"), TEXT("UI_HUD_RING_BOOST"), TEXT("UI_HUD_RING"),
		TEXT("UI_SHOP_CRATER_NAME"), TEXT("UI_SHOP_ORBIT_NAME"), TEXT("UI_SHOP_SKYLINE_NAME"), TEXT("UI_SHOP_CELLAR_NAME"),
		TEXT("UI_CUST_PENNANT_NAME"), TEXT("UI_CUST_BASIN_NAME"), TEXT("UI_CUST_GULLY_NAME"), TEXT("UI_CUST_SPIRE_NAME") };
	for (const TCHAR* Id : Rows) { TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), CsvHas(Csv, Id)); }

	FString Hud;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/CrustBucketHUD.cpp")));
	if (!TestTrue(TEXT("HUD source loads"), FFileHelper::LoadFileToString(Hud, *Path))) { return false; }
	TestTrue(TEXT("HUD source looks up UI_HUD_EXTRA_CRISPY"), Hud.Contains(TEXT("UI_HUD_EXTRA_CRISPY"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("HUD source looks up UI_HUD_COOLING_DOWN"), Hud.Contains(TEXT("UI_HUD_COOLING_DOWN"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("HUD source looks up UI_HUD_RING_BOOST"), Hud.Contains(TEXT("UI_HUD_RING_BOOST"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("HUD source builds shop names from UI_SHOP_"), Hud.Contains(TEXT("UI_SHOP_"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("HUD source builds customer names from UI_CUST_"), Hud.Contains(TEXT("UI_CUST_"), ESearchCase::CaseSensitive));
	TestFalse(TEXT("The marker label no longer prints the raw id"), Hud.Contains(TEXT("Data.MarkerTargetId.ToString()"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("The marker label draws the name"), Hud.Contains(TEXT("Data.MarkerTargetName"), ESearchCase::CaseSensitive));
	return true;
}
