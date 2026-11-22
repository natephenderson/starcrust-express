// T-026: HUD tests for the pickup loop and the boost meter (Design Doc: HUD). Written before the code exists.
// Additions to unreal/Test/Source/Test/CrustBucketHUD.h (full API in work/T-026/handoff.md):
//
//   enum class EHudMarkerTarget : uint8 { None, Shop, Customer };
//   struct FCrustBucketHudData {   // existing fields stay; new ones:
//       EOrderState OrderState;            // None / Called / PickedUp / Delivered
//       EHudMarkerTarget MarkerTarget;     // Shop before pickup, Customer after, None with no order
//       FName MarkerTargetId;
//       float DistanceMeters;              // now: distance to the MARKER target (shop, then customer) when a director order is active
//       float HeightDiffMeters;            // target Z minus pawn Z, metres, positive = above
//       FString HeightText;                // e.g. "80 m above", "150 m below", "0 m level"; words from ui_text.csv (UI_HUD_ALT_*)
//       bool bTimerIdle;                   // true before pickup (timer greyed, shows par time)
//       float PickupBarFraction;           // Quick Pickup bar: 1 at the call, drains to 0 at the pickup par
//       FString NoticeText;                // short-lived line after a hatch pass (empty when none)
//       EBoostState BoostState;  float BoostFraction;  FString BoostLabel;
//   };
//   void ACrustBucketHUD::UpdateHudData(const ACrustBucketPawn*, const ADeliveryDropZone*, const AOrderDirector*);   // new overload; null-safe
//   ACrustBucketPawn::GetBoostState() / GetBoostFraction()   // pass-through of the flight model
//
// Order of the old 2-argument UpdateHudData and its tests is unchanged (no director = the M1 single-order behaviour).

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "CrustBucketHUD.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "DeliveryRules.h"
#include "OrderFlow.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "ShipFlightModel.h"
#include "WorldTestHelpers.h"

#define ORDER_HUD_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ORDER_HUD_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ORDER_HUD_FLAGS)

namespace OrderHud
{
	inline FName N(const TCHAR* S) { return FName(S); }
	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	// Pawn at the origin (not ticked unless a test says so). Shop A 300 m away and 80 m above; customer 500 m away and 150 m below.
	struct FHudOrderScene
	{
		FQaTestWorld World;
		ACrustBucketPawn* Pawn = nullptr;
		AOrderDirector* Director = nullptr;
		ACrustBucketHUD* Hud = nullptr;
		APlorzodShop* ShopA = nullptr;
		APlorzodShop* ShopB = nullptr;
		ADeliveryDropZone* Customer = nullptr;

		FHudOrderScene(float ShopAHeightCm = 8000.f, float CustomerHeightCm = -15000.f, float PickupParSec = 12.f)
		{
			Pawn = World.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
			Director = World.Spawn<AOrderDirector>(FVector(0, 0, 90000));
			Hud = World.Spawn<ACrustBucketHUD>();
			ShopA = World.Spawn<APlorzodShop>(FVector(0, 30000, ShopAHeightCm));   // off to the side so the flying pawn never touches it
			ShopB = World.Spawn<APlorzodShop>(FVector(0, -30000, 0));
			Customer = World.Spawn<ADeliveryDropZone>(FVector(0, 50000, CustomerHeightCm));
			if (ShopA) { ShopA->ShopId = N(TEXT("Shop_A")); }
			if (ShopB) { ShopB->ShopId = N(TEXT("Shop_B")); }
			if (Customer) { Customer->CustomerId = N(TEXT("Cust_1")); }
			if (Director)
			{
				FOrderSpec S;
				S.ShopId = N(TEXT("Shop_A"));
				S.CustomerId = N(TEXT("Cust_1"));
				S.Fare = 100;
				S.TimerSec = 60.f;
				S.PickupParSec = PickupParSec;
				Director->Orders = { S };
				Director->StartShift();
			}
		}
		bool Valid() const { return World.IsReady() && Pawn && Director && Hud && ShopA && ShopB && Customer; }
		const FCrustBucketHudData& Update() { Hud->UpdateHudData(Pawn, nullptr, Director); return Hud->GetHudData(); }
	};
}
using namespace OrderHud;

// ---------------------------------------------------------------- marker target

ORDER_HUD_TEST(FOrderHudMarkerShop, "Test.Order.Hud.MarkerTargetsTheShopBeforePickup")
bool FOrderHudMarkerShop::RunTest(const FString&)
{
	FHudOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	const FCrustBucketHudData& D = S.Update();
	TestTrue(TEXT("Has an order (the order card)"), D.bHasOrder);
	TestTrue(TEXT("Order state Called"), D.OrderState == EOrderState::Called);
	TestTrue(TEXT("Marker is on a shop"), D.MarkerTarget == EHudMarkerTarget::Shop);
	TestTrue(TEXT("Marker names Shop_A"), D.MarkerTargetId == N(TEXT("Shop_A")));
	const float Expected = static_cast<float>(FVector::Dist(S.Pawn->GetActorLocation(), S.ShopA->GetActorLocation())) / 100.f;
	TestTrue(FString::Printf(TEXT("Distance %f m is the distance to the shop (%f m)"), D.DistanceMeters, Expected), FMath::IsNearlyEqual(D.DistanceMeters, Expected, 0.1f));
	return true;
}

ORDER_HUD_TEST(FOrderHudMarkerCustomer, "Test.Order.Hud.MarkerTargetsTheCustomerAfterPickup")
bool FOrderHudMarkerCustomer::RunTest(const FString&)
{
	FHudOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.Director->NotifyHatchPassed(N(TEXT("Shop_A")));
	const FCrustBucketHudData& D = S.Update();
	TestTrue(TEXT("Order state PickedUp"), D.OrderState == EOrderState::PickedUp);
	TestTrue(TEXT("Marker swapped to the customer"), D.MarkerTarget == EHudMarkerTarget::Customer);
	TestTrue(TEXT("Marker names Cust_1"), D.MarkerTargetId == N(TEXT("Cust_1")));
	const float Expected = static_cast<float>(FVector::Dist(S.Pawn->GetActorLocation(), S.Customer->GetActorLocation())) / 100.f;
	TestTrue(FString::Printf(TEXT("Distance %f m is the distance to the customer (%f m)"), D.DistanceMeters, Expected), FMath::IsNearlyEqual(D.DistanceMeters, Expected, 0.1f));
	return true;
}

ORDER_HUD_TEST(FOrderHudMarkerWrongShop, "Test.Order.Hud.WrongShopDoesNotMoveTheMarker")
bool FOrderHudMarkerWrongShop::RunTest(const FString&)
{
	FHudOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.Director->NotifyHatchPassed(N(TEXT("Shop_B")));
	const FCrustBucketHudData& D = S.Update();
	TestTrue(TEXT("Marker still on the shop"), D.MarkerTarget == EHudMarkerTarget::Shop);
	TestTrue(TEXT("Still Shop_A"), D.MarkerTargetId == N(TEXT("Shop_A")));
	TestTrue(TEXT("Order state still Called"), D.OrderState == EOrderState::Called);
	return true;
}

ORDER_HUD_TEST(FOrderHudMarkerNone, "Test.Order.Hud.NoOrderMeansNoMarkerAndNullsAreSafe")
bool FOrderHudMarkerNone::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* Pawn = W.Spawn<ACrustBucketPawn>();
	AOrderDirector* Dir = W.Spawn<AOrderDirector>();
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestTrue(TEXT("Spawned"), Pawn && Dir && Hud)) { return false; }
	Hud->UpdateHudData(Pawn, nullptr, Dir);   // director with no orders
	TestFalse(TEXT("No order"), Hud->GetHudData().bHasOrder);
	TestTrue(TEXT("No marker"), Hud->GetHudData().MarkerTarget == EHudMarkerTarget::None);
	TestTrue(TEXT("State None"), Hud->GetHudData().OrderState == EOrderState::None);
	Hud->UpdateHudData(nullptr, nullptr, nullptr);
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	Hud->UpdateHudData(nullptr, nullptr, Dir);
	TestFalse(TEXT("Nulls: no order"), Hud->GetHudData().bHasOrder);
	return true;
}

// ---------------------------------------------------------------- height difference text

ORDER_HUD_TEST(FOrderHudHeightAbove, "Test.Order.Hud.HeightTextSaysHowFarAboveTheTargetIs")
bool FOrderHudHeightAbove::RunTest(const FString&)
{
	FHudOrderScene S;   // shop is 80 m above the pawn
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	const FCrustBucketHudData& D = S.Update();
	TestTrue(FString::Printf(TEXT("HeightDiffMeters %f is +80"), D.HeightDiffMeters), FMath::IsNearlyEqual(D.HeightDiffMeters, 80.f, 0.5f));
	TestTrue(FString::Printf(TEXT("HeightText \"%s\" has 80"), *D.HeightText), D.HeightText.Contains(TEXT("80")));
	TestTrue(FString::Printf(TEXT("HeightText \"%s\" says above (%s)"), *D.HeightText, *Ui(TEXT("UI_HUD_ALT_ABOVE"))), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_ABOVE"))));
	TestFalse(TEXT("Not below"), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_BELOW"))));
	TestFalse(TEXT("Not a raw string ID"), D.HeightText.Contains(TEXT("UI_HUD")));
	return true;
}

ORDER_HUD_TEST(FOrderHudHeightBelow, "Test.Order.Hud.HeightTextSaysHowFarBelowTheCustomerIs")
bool FOrderHudHeightBelow::RunTest(const FString&)
{
	FHudOrderScene S;   // customer is 150 m below the pawn
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.Director->NotifyHatchPassed(N(TEXT("Shop_A")));
	const FCrustBucketHudData& D = S.Update();
	TestTrue(FString::Printf(TEXT("HeightDiffMeters %f is -150"), D.HeightDiffMeters), FMath::IsNearlyEqual(D.HeightDiffMeters, -150.f, 0.5f));
	TestTrue(FString::Printf(TEXT("HeightText \"%s\" has 150"), *D.HeightText), D.HeightText.Contains(TEXT("150")));
	TestTrue(FString::Printf(TEXT("HeightText \"%s\" says below (%s)"), *D.HeightText, *Ui(TEXT("UI_HUD_ALT_BELOW"))), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_BELOW"))));
	TestFalse(TEXT("Not above"), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_ABOVE"))));
	return true;
}

ORDER_HUD_TEST(FOrderHudHeightLevel, "Test.Order.Hud.HeightTextSaysLevelWhenAtTheSameHeight")
bool FOrderHudHeightLevel::RunTest(const FString&)
{
	FHudOrderScene S(0.f);   // shop at the pawn's height
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	const FCrustBucketHudData& D = S.Update();
	TestTrue(FString::Printf(TEXT("HeightDiffMeters %f is 0"), D.HeightDiffMeters), FMath::IsNearlyEqual(D.HeightDiffMeters, 0.f, 0.5f));
	TestTrue(FString::Printf(TEXT("HeightText \"%s\" says level (%s)"), *D.HeightText, *Ui(TEXT("UI_HUD_ALT_LEVEL"))), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_LEVEL"))));
	TestFalse(TEXT("Not above"), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_ABOVE"))));
	TestFalse(TEXT("Not below"), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_BELOW"))));
	return true;
}

ORDER_HUD_TEST(FOrderHudHeightFollowsThePawn, "Test.Order.Hud.HeightDifferenceFollowsThePawnsHeight")
bool FOrderHudHeightFollowsThePawn::RunTest(const FString&)
{
	FHudOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.Pawn->SetActorLocation(FVector(0, 0, 8000));   // now level with the shop
	TestTrue(TEXT("Level at the shop's height"), FMath::IsNearlyEqual(S.Update().HeightDiffMeters, 0.f, 0.5f));
	S.Pawn->SetActorLocation(FVector(0, 0, 20000));  // 120 m above the shop
	const FCrustBucketHudData& D = S.Update();
	TestTrue(FString::Printf(TEXT("Shop is now 120 m below (%f)"), D.HeightDiffMeters), FMath::IsNearlyEqual(D.HeightDiffMeters, -120.f, 0.5f));
	TestTrue(TEXT("Text says below"), D.HeightText.Contains(Ui(TEXT("UI_HUD_ALT_BELOW"))));
	return true;
}

// ---------------------------------------------------------------- timer idle, Quick Pickup bar, notices

ORDER_HUD_TEST(FOrderHudTimerIdle, "Test.Order.Hud.TimerIsIdleAndShowsParBeforePickup")
bool FOrderHudTimerIdle::RunTest(const FString&)
{
	FHudOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.World.Tick(5.f);
	S.Pawn->SetDebugInput(FShipInput());
	const FCrustBucketHudData D1 = S.Update();
	TestTrue(TEXT("Timer idle before pickup"), D1.bTimerIdle);
	TestTrue(FString::Printf(TEXT("Shows the par time, not a running one (%f)"), D1.TimerRemainingSec), FMath::IsNearlyEqual(D1.TimerRemainingSec, 60.f, 0.01f));
	TestTrue(TEXT("Tip meter is full (Blazing) and not draining"), D1.Tier == EDeliveryTier::Blazing);
	TestFalse(TEXT("Not late"), D1.bLate);

	S.Director->NotifyHatchPassed(N(TEXT("Shop_A")));
	const FCrustBucketHudData D2 = S.Update();
	TestFalse(TEXT("Timer no longer idle after pickup"), D2.bTimerIdle);
	S.World.Tick(2.f);
	S.Pawn->SetDebugInput(FShipInput());
	TestTrue(FString::Printf(TEXT("Counting down after pickup (%f)"), S.Update().TimerRemainingSec), FMath::IsNearlyEqual(S.Update().TimerRemainingSec, 58.f, 0.1f));
	return true;
}

ORDER_HUD_TEST(FOrderHudQuickBar, "Test.Order.Hud.QuickPickupBarDrainsTowardThePickupPar")
bool FOrderHudQuickBar::RunTest(const FString&)
{
	FHudOrderScene S(8000.f, -15000.f, 12.f);
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	TestTrue(FString::Printf(TEXT("Full at the call (%f)"), S.Update().PickupBarFraction), FMath::IsNearlyEqual(S.Update().PickupBarFraction, 1.f, 0.02f));
	S.World.Tick(6.f);
	S.Pawn->SetDebugInput(FShipInput());
	TestTrue(FString::Printf(TEXT("About half at 6 s of a 12 s par (%f)"), S.Update().PickupBarFraction), FMath::IsNearlyEqual(S.Update().PickupBarFraction, 0.5f, 0.05f));
	S.World.Tick(10.f);
	S.Pawn->SetDebugInput(FShipInput());
	TestTrue(FString::Printf(TEXT("Empty past the par, and never negative (%f)"), S.Update().PickupBarFraction), S.Update().PickupBarFraction >= 0.f && S.Update().PickupBarFraction < 0.01f);
	return true;
}

ORDER_HUD_TEST(FOrderHudNotices, "Test.Order.Hud.NoticesForWrongShopPickupAndQuickPickup")
bool FOrderHudNotices::RunTest(const FString&)
{
	{
		FHudOrderScene S;
		if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
		TestTrue(TEXT("No notice before anything happens"), S.Update().NoticeText.IsEmpty());
		S.Director->NotifyHatchPassed(N(TEXT("Shop_B")));
		TestEqual(TEXT("Wrong shop line"), S.Update().NoticeText, Ui(TEXT("UI_HUD_WRONG_SHOP")));
	}
	{
		FHudOrderScene S(8000.f, -15000.f, 12.f);
		if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
		S.Director->NotifyHatchPassed(N(TEXT("Shop_A")));   // at 0 s: quick
		TestEqual(TEXT("Quick Pickup flash"), S.Update().NoticeText, Ui(TEXT("UI_HUD_QUICK_PICKUP")));
	}
	{
		FHudOrderScene S(8000.f, -15000.f, 5.f);
		if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
		S.World.Tick(6.f);
		S.Pawn->SetDebugInput(FShipInput());
		S.Director->NotifyHatchPassed(N(TEXT("Shop_A")));   // at 6 s of a 5 s par: slow
		TestEqual(TEXT("Plain picked-up line"), S.Update().NoticeText, Ui(TEXT("UI_HUD_PICKED_UP")));
	}
	return true;
}

ORDER_HUD_TEST(FOrderHudPayoutBonus, "Test.Order.Hud.PayoutScreenKeepsTheQuickBonus")
bool FOrderHudPayoutBonus::RunTest(const FString&)
{
	FHudOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	FDeliveryPayout P;
	P.Fare = 200;
	P.Tip = 120;
	P.QuickBonus = 20;
	S.Hud->ShowPayout(P, EDeliveryTier::Hot);
	TestTrue(TEXT("Shown"), S.Hud->IsPayoutShown());
	TestEqual(TEXT("Quick bonus kept"), S.Hud->GetLastPayout().QuickBonus, 20);
	TestEqual(TEXT("Total includes it"), S.Hud->GetLastPayout().Total(), 340);
	return true;
}

// ---------------------------------------------------------------- boost meter (always visible; Ready / Draining / Empty / Recharging)

ORDER_HUD_TEST(FOrderHudBoostReady, "Test.Order.Hud.BoostMeterIsVisibleAndReadyAtTheStart")
bool FOrderHudBoostReady::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* Pawn = W.Spawn<ACrustBucketPawn>();
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestTrue(TEXT("Spawned"), Pawn && Hud)) { return false; }
	Hud->UpdateHudData(Pawn, nullptr, nullptr);   // no order at all: the boost meter is still there
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("Ready"), D.BoostState == EBoostState::Ready);
	TestTrue(FString::Printf(TEXT("Full (%f)"), D.BoostFraction), FMath::IsNearlyEqual(D.BoostFraction, 1.f, 0.01f));
	TestEqual(TEXT("Label is Boost Ready (from ui_text.csv)"), D.BoostLabel, Ui(TEXT("UI_HUD_BOOST_READY")));
	TestTrue(TEXT("The pawn reports the same state"), Pawn->GetBoostState() == EBoostState::Ready);
	return true;
}

ORDER_HUD_TEST(FOrderHudBoostCycle, "Test.Order.Hud.BoostMeterShowsDrainingEmptyRechargingReady")
bool FOrderHudBoostCycle::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* Pawn = W.Spawn<ACrustBucketPawn>();
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestTrue(TEXT("Spawned"), Pawn && Hud)) { return false; }

	FShipInput Boost;
	Boost.bBoost = true;
	Pawn->SetDebugInput(Boost);
	W.Tick(1.f);
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	TestTrue(TEXT("Draining after 1 s of boost"), Hud->GetHudData().BoostState == EBoostState::Draining);
	TestTrue(FString::Printf(TEXT("About three quarters left (%f)"), Hud->GetHudData().BoostFraction), FMath::IsNearlyEqual(Hud->GetHudData().BoostFraction, 0.75f, 0.06f));
	TestEqual(TEXT("Label while draining is Boost"), Hud->GetHudData().BoostLabel, Ui(TEXT("UI_HUD_BOOST")));

	W.Tick(3.5f);   // dry (4 s of boost in all)
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	TestTrue(TEXT("Empty"), Hud->GetHudData().BoostState == EBoostState::Empty);
	TestTrue(FString::Printf(TEXT("Fraction 0 (%f)"), Hud->GetHudData().BoostFraction), Hud->GetHudData().BoostFraction < 0.02f);
	TestEqual(TEXT("Label is Boost Empty"), Hud->GetHudData().BoostLabel, Ui(TEXT("UI_HUD_BOOST_EMPTY")));

	Pawn->SetDebugInput(FShipInput());   // release
	W.Tick(0.5f);
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	TestTrue(TEXT("Recharging"), Hud->GetHudData().BoostState == EBoostState::Recharging);
	TestEqual(TEXT("Label is Recharging"), Hud->GetHudData().BoostLabel, Ui(TEXT("UI_HUD_BOOST_RECHARGING")));

	W.Tick(2.2f);   // 0.27 in the meter: past 25%
	Hud->UpdateHudData(Pawn, nullptr, nullptr);
	TestTrue(TEXT("Ready again at 25%+, not waiting for full"), Hud->GetHudData().BoostState == EBoostState::Ready);
	TestTrue(FString::Printf(TEXT("The meter is nowhere near full (%f)"), Hud->GetHudData().BoostFraction), Hud->GetHudData().BoostFraction < 0.5f);
	TestEqual(TEXT("Label is Boost Ready"), Hud->GetHudData().BoostLabel, Ui(TEXT("UI_HUD_BOOST_READY")));
	Pawn->SetDebugInput(FShipInput());
	return true;
}

// ---------------------------------------------------------------- strings come from ui_text.csv

ORDER_HUD_TEST(FOrderHudUiIds, "Test.Order.Hud.NewUiTextIdsExistInTheCsvAndAreUsedByTheSource")
bool FOrderHudUiIds::RunTest(const FString&)
{
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }

	const TCHAR* Ids[] = { TEXT("UI_HUD_PICKUP"), TEXT("UI_HUD_DELIVER"), TEXT("UI_HUD_TIMER_IDLE"), TEXT("UI_HUD_QUICK_PICKUP"), TEXT("UI_HUD_PICKED_UP"),
		TEXT("UI_HUD_WRONG_SHOP"), TEXT("UI_HUD_ALT_ABOVE"), TEXT("UI_HUD_ALT_BELOW"), TEXT("UI_HUD_ALT_LEVEL"), TEXT("UI_HUD_BOOST"),
		TEXT("UI_HUD_BOOST_READY"), TEXT("UI_HUD_BOOST_EMPTY"), TEXT("UI_HUD_BOOST_RECHARGING"), TEXT("UI_ORDER_PICKUP"), TEXT("UI_PAYOUT_QUICK") };

	// All the gameplay sources (not the Variant_* template folders) as one string.
	FString All;
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/")));
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.*")), true, false);
	for (const FString& File : Files)
	{
		if (!(File.EndsWith(TEXT(".cpp")) || File.EndsWith(TEXT(".h")))) { continue; }
		FString Text;
		FFileHelper::LoadFileToString(Text, *(Dir / File));
		All += Text;
	}

	for (const TCHAR* Id : Ids)
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(",")));
		TestTrue(FString::Printf(TEXT("Source looks up %s"), Id), All.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}
