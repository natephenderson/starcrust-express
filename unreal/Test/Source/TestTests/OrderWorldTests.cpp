// T-026: world-level tests for the pickup loop: shops, hatch rings, the order director and customer drop zones with a real
// Crust Bucket flying in a transient world (headless, no player controller). Written before the code exists.
// Full API in work/T-026/handoff.md. Used here:
//
//   PlorzodShop.h   class APlorzodShop : AActor
//       FName ShopId;  float HatchRadiusCm (default ~2000, i.e. a ring about 40 m wide);
//       the hatch is a disc at the actor's location facing the actor's forward vector;
//       bool IsBeaconLit() const;   // true only while this shop is the director's current pickup target
//       The shop finds every ACrustBucketPawn in its world itself (no PlayerController needed), and reports a pass to the
//       director when the pawn's movement between two ticks crosses the disc (FHatchRing::SegmentPassesThrough).
//   OrderDirector.h class AOrderDirector : AActor
//       TArray<FOrderSpec> Orders;  bool bAutoStartShift = true;   // BeginPlay starts the shift only if Orders is non-empty
//       void StartShift();                       // (re)starts at order 0 and calls it in at once
//       const FOrderFlow& GetFlow() const;       // the current order
//       int32 GetOrderIndex() const;             // 0-based index of the current order
//       int32 GetDeliveredCount() const;  int32 GetQuickPickupCount() const;  bool IsShiftComplete() const;
//       const FDeliveryPayout& GetLastPayout() const;  EDeliveryTier GetLastTier() const;
//       EPickupResult GetLastPickupResult() const;  FName GetLastPickupShopId() const;   // last hatch pass that mattered
//       bool GetMarkerTargetLocation(FVector& Out) const;   // shop hatch while Called, customer zone while PickedUp
//       EPickupResult NotifyHatchPassed(FName ShopId);  bool NotifyCustomerReached(FName CustomerId);   // what shops and zones call
//   DeliveryDropZone.h  ADeliveryDropZone gains: FName CustomerId. With a director in the world, a pawn entering the zone calls
//       Director->NotifyCustomerReached(CustomerId). That must work in a bare transient world (no physics-scene overlap
//       assumptions): check the pawn's position against the Trigger box in Tick if needed.
//
// "Called" means an order is waiting for pickup. After a drop the director calls the next order in the same tick, so
// Delivered is only observable through GetLastPayout/GetDeliveredCount (and on the flow when the shift ends).

#include "Misc/AutomationTest.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "DeliveryRules.h"
#include "OrderFlow.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "ShipFlightModel.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define ORDER_WORLD_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ORDER_WORLD_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ORDER_WORLD_FLAGS)

namespace OrderWorld
{
	inline FName N(const TCHAR* S) { return FName(S); }

	inline FOrderSpec Spec(const TCHAR* Shop, const TCHAR* Customer, int32 Fare = 100, float TimerSec = 60.f, float PickupParSec = 12.f)
	{
		FOrderSpec S;
		S.ShopId = N(Shop);
		S.CustomerId = N(Customer);
		S.Fare = Fare;
		S.TimerSec = TimerSec;
		S.PickupParSec = PickupParSec;
		return S;
	}

	// T-041: the pawn starts at the origin flying +X at top speed with the hands off (FlightTest::Fly), so a shop D(55000) cm down +X is reached
	// at about 10 s, the same timing the tests used when the cruise speed was 3000 cm/s and the shop 30000 cm away.
	// T-071: the ship now cruises at 11000 cm/s; D(oldCm) scales a distance written for 5500 cm/s by the cruise speed, so the 10 s timings hold.
	// Shops default-face +X, so the hatch disc is crossed head-on.
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }

	struct FOrderScene
	{
		FQaTestWorld World;
		ACrustBucketPawn* Pawn = nullptr;
		AOrderDirector* Director = nullptr;
		TMap<FName, APlorzodShop*> Shops;
		TMap<FName, ADeliveryDropZone*> Customers;

		FOrderScene() { Pawn = World.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(Pawn); Director = World.Spawn<AOrderDirector>(FVector(0, 0, 50000)); }

		bool Valid() const { return World.IsReady() && Pawn && Director; }

		APlorzodShop* AddShop(const TCHAR* Id, const FVector& Loc)
		{
			APlorzodShop* S = World.Spawn<APlorzodShop>(Loc);
			if (S) { S->ShopId = N(Id); Shops.Add(N(Id), S); }
			return S;
		}
		ADeliveryDropZone* AddCustomer(const TCHAR* Id, const FVector& Loc)
		{
			ADeliveryDropZone* Z = World.Spawn<ADeliveryDropZone>(Loc);
			if (Z) { Z->CustomerId = N(Id); Customers.Add(N(Id), Z); }
			return Z;
		}
		void Start(const TArray<FOrderSpec>& Orders)
		{
			Director->Orders = Orders;
			Director->StartShift();
		}
		// Puts the pawn inside a customer's zone and lets a few frames pass. The pawn is released (no held input) first.
		void DropAt(const TCHAR* Customer)
		{
			Pawn->SetDebugInput(FlightTest::MakeInput());
			Pawn->SetActorLocation(Customers.FindChecked(N(Customer))->GetActorLocation());
			World.Tick(0.2f);
		}
	};

	// Standard layout: shop A straight ahead (10 s away) on the pawn's line, shop B far off to the side, customer 1 far away.
	inline void Standard(FOrderScene& S)
	{
		S.AddShop(TEXT("Shop_A"), FVector(D(55000), 0, 0));
		S.AddShop(TEXT("Shop_B"), FVector(D(55000), 40000, 0));
		S.AddCustomer(TEXT("Cust_1"), FVector(0, 60000, 20000));
	}
}
using namespace OrderWorld;

// ---------------------------------------------------------------- class contracts

ORDER_WORLD_TEST(FOrderWorldShopDefaults, "Test.Order.Shop.HatchRingIsAboutFortyMetresWide")
bool FOrderWorldShopDefaults::RunTest(const FString&)
{
	const APlorzodShop* Shop = GetDefault<APlorzodShop>();
	if (!TestNotNull(TEXT("APlorzodShop CDO"), Shop)) { return false; }
	TestTrue(FString::Printf(TEXT("HatchRadiusCm %f is about 20 m (1500..2500)"), Shop->HatchRadiusCm), Shop->HatchRadiusCm >= 1500.f && Shop->HatchRadiusCm <= 2500.f);
	TestTrue(TEXT("ShopId is unset by default (every shop must be given one)"), Shop->ShopId.IsNone());
	return true;
}

// ---------------------------------------------------------------- order is called in naming one shop

ORDER_WORLD_TEST(FOrderWorldStartShift, "Test.Order.Director.StartShiftCallsTheFirstOrder")
bool FOrderWorldStartShift::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")), Spec(TEXT("Shop_B"), TEXT("Cust_1")) });

	TestTrue(TEXT("State is Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	TestTrue(TEXT("It names Shop_A"), S.Director->GetFlow().GetSpec().ShopId == N(TEXT("Shop_A")));
	TestEqual(TEXT("Order index 0"), S.Director->GetOrderIndex(), 0);
	TestFalse(TEXT("Shift not complete"), S.Director->IsShiftComplete());
	TestEqual(TEXT("Nothing delivered yet"), S.Director->GetDeliveredCount(), 0);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldBeacon, "Test.Order.Shop.OnlyTheCalledShopIsLit")
bool FOrderWorldBeacon::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });
	S.World.Tick(0.2f);
	TestTrue(TEXT("Shop_A is lit"), S.Shops[N(TEXT("Shop_A"))]->IsBeaconLit());
	TestFalse(TEXT("Shop_B is not lit"), S.Shops[N(TEXT("Shop_B"))]->IsBeaconLit());

	// Fly through A: the beacon goes out (the marker moves on to the customer).
	S.World.Tick(10.f);
	TestTrue(TEXT("Picked up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	TestFalse(TEXT("Shop_A no longer lit after pickup"), S.Shops[N(TEXT("Shop_A"))]->IsBeaconLit());
	TestFalse(TEXT("Shop_B still not lit"), S.Shops[N(TEXT("Shop_B"))]->IsBeaconLit());
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	return true;
}

// ---------------------------------------------------------------- only the called shop's hatch accepts a fly-through

ORDER_WORLD_TEST(FOrderWorldPickup, "Test.Order.Pickup.FlyingThroughTheCalledShopsHatchPicksUp")
bool FOrderWorldPickup::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1"), 100, 60.f, 12.f) });

	S.World.Tick(8.f);
	TestTrue(TEXT("Not there yet at 8 s: still Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	S.World.Tick(2.8f);   // x = 55000 is crossed at about 10 s
	TestTrue(TEXT("Picked up on passing the hatch"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	TestTrue(TEXT("Within the 12 s pickup par: quick"), S.Director->GetFlow().WasQuickPickup());
	TestTrue(TEXT("Last pickup result is PickedUpQuick"), S.Director->GetLastPickupResult() == EPickupResult::PickedUpQuick);
	TestEqual(TEXT("Quick pickups counted"), S.Director->GetQuickPickupCount(), 1);
	TestTrue(TEXT("Delivery timer running"), S.Director->GetFlow().IsDeliveryTimerRunning());
	return true;
}

ORDER_WORLD_TEST(FOrderWorldWrongShop, "Test.Order.Pickup.WrongShopHatchDoesNothingButALine")
bool FOrderWorldWrongShop::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	// The called shop (A) is far off to the side; the pawn flies straight through shop B's hatch instead.
	S.AddShop(TEXT("Shop_A"), FVector(D(55000), 40000, 0));
	S.AddShop(TEXT("Shop_B"), FVector(D(55000), 0, 0));
	S.AddCustomer(TEXT("Cust_1"), FVector(0, 60000, 20000));
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });

	S.World.Tick(11.f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Still Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	TestFalse(TEXT("Delivery timer not started"), S.Director->GetFlow().IsDeliveryTimerRunning());
	TestTrue(TEXT("The pass is reported as a wrong shop (the joke line)"), S.Director->GetLastPickupResult() == EPickupResult::WrongShop);
	TestTrue(TEXT("It names the shop that was hit"), S.Director->GetLastPickupShopId() == N(TEXT("Shop_B")));
	TestEqual(TEXT("No quick pickup counted"), S.Director->GetQuickPickupCount(), 0);
	TestTrue(TEXT("Beacon still on the real shop"), S.Shops[N(TEXT("Shop_A"))]->IsBeaconLit());
	TestFalse(TEXT("Wrong shop never lit"), S.Shops[N(TEXT("Shop_B"))]->IsBeaconLit());
	return true;
}

ORDER_WORLD_TEST(FOrderWorldMissRing, "Test.Order.Pickup.MissingTheRingDoesNotPickUpAndTheHatchStaysOpen")
bool FOrderWorldMissRing::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	// Shop A's ring centre is 30 m off the flight line: 10 m outside a 20 m radius.
	APlorzodShop* A = S.AddShop(TEXT("Shop_A"), FVector(D(55000), 3000, 0));
	S.AddCustomer(TEXT("Cust_1"), FVector(0, 60000, 20000));
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });
	if (!TestNotNull(TEXT("Shop"), A)) { return false; }
	TestTrue(TEXT("Test assumes a ring radius under 30 m"), A->HatchRadiusCm < 3000.f);

	S.World.Tick(12.f);
	TestTrue(TEXT("Flew past the ring: still Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	TestFalse(TEXT("Delivery timer not started"), S.Director->GetFlow().IsDeliveryTimerRunning());
	TestTrue(TEXT("A miss is not a wrong shop either"), S.Director->GetLastPickupResult() != EPickupResult::WrongShop);

	// Come back for a second approach to the (still open) ring. Each relocation is ticked so no single jump crosses the ring's plane.
	for (const FVector& Step : { FVector(D(61000), 50000, 0), FVector(D(52000), 50000, 0), FVector(D(52000), 3000, 0) })
	{
		S.Pawn->SetActorLocation(Step);
		S.World.Tick(1.f / 60.f);
	}
	S.World.Tick(1.5f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Second approach through the open hatch picks up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldInsideRing, "Test.Order.Pickup.OffCentreInsideTheRingStillPicksUp")
bool FOrderWorldInsideRing::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	APlorzodShop* A = S.AddShop(TEXT("Shop_A"), FVector(D(55000), 1200, 0));   // 12 m off the line, inside a 20 m radius
	S.AddCustomer(TEXT("Cust_1"), FVector(0, 60000, 20000));
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });
	if (!TestNotNull(TEXT("Shop"), A)) { return false; }
	TestTrue(TEXT("Test assumes a ring radius over 15 m"), A->HatchRadiusCm > 1500.f);
	S.World.Tick(11.f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Picked up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldAnySpeed, "Test.Order.Pickup.WorksAtTopSpeedAndAtBoostSpeedWithNoInput")
bool FOrderWorldAnySpeed::RunTest(const FString&)
{
	struct FCase { const TCHAR* Name; bool bBoost; float Seconds; };
	const FCase Cases[] = {
		{ TEXT("top speed"), false, 11.f },
		{ TEXT("boost"), true, 8.f },
	};
	for (const FCase& C : Cases)
	{
		FOrderScene S;
		if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
		Standard(S);
		FShipInput In;
		In.bBoost = C.bBoost;
		S.Pawn->SetDebugInput(In);
		S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1"), 100, 60.f, 40.f) });
		S.World.Tick(C.Seconds);
		S.Pawn->SetDebugInput(FlightTest::MakeInput());
		TestTrue(FString::Printf(TEXT("Picked up at %s"), C.Name), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	}
	return true;
}

ORDER_WORLD_TEST(FOrderWorldNoStop, "Test.Order.Pickup.DoesNotStopOrSlowTheShip")
bool FOrderWorldNoStop::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });
	S.World.Tick(9.f);
	const float Before = S.Pawn->GetFlightModel().GetSpeed();
	const double X0 = S.Pawn->GetActorLocation().X;
	S.World.Tick(3.f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Picked up on the way"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	TestTrue(FString::Printf(TEXT("Speed %f is not lower than before (%f)"), S.Pawn->GetFlightModel().GetSpeed(), Before), S.Pawn->GetFlightModel().GetSpeed() >= Before - 1.f);
	TestTrue(FString::Printf(TEXT("Covered the full 3 s at top speed (%f cm)"), S.Pawn->GetActorLocation().X - X0), S.Pawn->GetActorLocation().X - X0 > 3.0 * S.Pawn->GetFlightModel().GetSpeed() - 1000.0);
	return true;
}

// ---------------------------------------------------------------- delivery timer

ORDER_WORLD_TEST(FOrderWorldTimerIdle, "Test.Order.Timer.DoesNotRunBeforePickupInTheWorld")
bool FOrderWorldTimerIdle::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	// Shop A far away to the side, so the pawn just flies for 20 s without reaching it.
	S.AddShop(TEXT("Shop_A"), FVector(D(55000), 90000, 0));
	S.AddCustomer(TEXT("Cust_1"), FVector(0, 60000, 20000));
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1"), 100, 60.f, 12.f) });
	S.World.Tick(20.f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Still Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	TestFalse(TEXT("Not running"), S.Director->GetFlow().IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Remaining is still the full par time"), S.Director->GetFlow().GetDeliveryRemainingSec(), 60.f, 0.01f);
	TestNearlyEqual(TEXT("The pickup clock did run (~20 s)"), S.Director->GetFlow().GetPickupElapsedSec(), 20.f, 0.5f);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldTimerStarts, "Test.Order.Timer.StartsAtPickupInTheWorld")
bool FOrderWorldTimerStarts::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1"), 100, 60.f, 12.f) });
	S.World.Tick(11.f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Picked up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	const float AtPickup = S.Director->GetFlow().GetDeliveryRemainingSec();
	TestTrue(FString::Printf(TEXT("Timer has only run since pickup (%f of 60 left; pickup was at about 10 s)"), AtPickup), AtPickup > 58.f && AtPickup <= 60.f);
	S.World.Tick(5.f);
	TestNearlyEqual(TEXT("Counts down in real time after pickup"), S.Director->GetFlow().GetDeliveryRemainingSec(), AtPickup - 5.f, 0.05f);
	return true;
}

// ---------------------------------------------------------------- delivery at the customer, payout, next order

ORDER_WORLD_TEST(FOrderWorldCustomerBeforePickup, "Test.Order.Delivery.CustomerZoneDoesNothingBeforePickup")
bool FOrderWorldCustomerBeforePickup::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });
	S.DropAt(TEXT("Cust_1"));
	TestTrue(TEXT("Still Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	TestEqual(TEXT("Nothing delivered"), S.Director->GetDeliveredCount(), 0);
	TestEqual(TEXT("Nothing paid"), S.Director->GetLastPayout().Total(), 0);
	TestEqual(TEXT("Still the first order"), S.Director->GetOrderIndex(), 0);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldDeliverQuick, "Test.Order.Delivery.QuickPickupBonusIsPaidAtTheDrop")
bool FOrderWorldDeliverQuick::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1"), 100, 60.f, 12.f), Spec(TEXT("Shop_B"), TEXT("Cust_1"), 200, 90.f, 30.f) });
	S.World.Tick(11.f);   // quick pickup at about 10 s
	TestTrue(TEXT("Picked up quickly"), S.Director->GetFlow().WasQuickPickup());
	S.DropAt(TEXT("Cust_1"));

	TestEqual(TEXT("One delivered"), S.Director->GetDeliveredCount(), 1);
	TestTrue(TEXT("Blazing (a couple of seconds of 60 used)"), S.Director->GetLastTier() == EDeliveryTier::Blazing);
	TestEqual(TEXT("Fare"), S.Director->GetLastPayout().Fare, 100);
	TestEqual(TEXT("Tip"), S.Director->GetLastPayout().Tip, 100);
	TestEqual(TEXT("Quick bonus is +10% of the fare"), S.Director->GetLastPayout().QuickBonus, 10);
	TestEqual(TEXT("Total"), S.Director->GetLastPayout().Total(), 210);

	// The next order is called in right after the drop.
	TestEqual(TEXT("On to order 2"), S.Director->GetOrderIndex(), 1);
	TestTrue(TEXT("Next order is Called"), S.Director->GetFlow().GetState() == EOrderState::Called);
	TestTrue(TEXT("It names Shop_B"), S.Director->GetFlow().GetSpec().ShopId == N(TEXT("Shop_B")));
	TestFalse(TEXT("Its delivery timer is not running"), S.Director->GetFlow().IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Its pickup clock starts fresh"), S.Director->GetFlow().GetPickupElapsedSec(), 0.f, 0.3f);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldDeliverSlow, "Test.Order.Delivery.SlowPickupPaysNoBonusButNothingIsLost")
bool FOrderWorldDeliverSlow::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1"), 100, 60.f, 5.f) });   // par 5 s, the shop is 10 s away
	S.World.Tick(11.f);
	TestTrue(TEXT("Picked up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	TestFalse(TEXT("Not quick"), S.Director->GetFlow().WasQuickPickup());
	TestTrue(TEXT("Last pickup result is plain PickedUp"), S.Director->GetLastPickupResult() == EPickupResult::PickedUp);
	S.DropAt(TEXT("Cust_1"));
	TestEqual(TEXT("Delivered"), S.Director->GetDeliveredCount(), 1);
	TestEqual(TEXT("No quick pickups counted"), S.Director->GetQuickPickupCount(), 0);
	TestEqual(TEXT("Fare"), S.Director->GetLastPayout().Fare, 100);
	TestEqual(TEXT("Tip"), S.Director->GetLastPayout().Tip, 100);
	TestEqual(TEXT("No bonus"), S.Director->GetLastPayout().QuickBonus, 0);
	TestEqual(TEXT("Total is the normal fare plus tip"), S.Director->GetLastPayout().Total(), 200);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldShift, "Test.Order.Director.ShiftRunsOrdersOneAtATimeAndCompletes")
bool FOrderWorldShift::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.AddShop(TEXT("Shop_A"), FVector(D(55000), 0, 0));
	S.AddCustomer(TEXT("Cust_1"), FVector(0, 60000, 20000));
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")), Spec(TEXT("Shop_A"), TEXT("Cust_1")) });

	S.World.Tick(11.f);
	TestTrue(TEXT("Order 1 picked up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	// One at a time: reaching the next order's shop early cannot happen; the only called order is the current one.
	S.DropAt(TEXT("Cust_1"));
	TestEqual(TEXT("Delivered 1"), S.Director->GetDeliveredCount(), 1);
	TestEqual(TEXT("On order index 1"), S.Director->GetOrderIndex(), 1);
	TestFalse(TEXT("Shift not complete"), S.Director->IsShiftComplete());

	// Order 2: put the pawn back in front of the same shop and fly through again.
	S.Pawn->SetActorLocation(FVector(D(55000) - D(6000), 0, 0));
	S.World.Tick(3.f);
	S.Pawn->SetDebugInput(FlightTest::MakeInput());
	TestTrue(TEXT("Order 2 picked up"), S.Director->GetFlow().GetState() == EOrderState::PickedUp);
	S.DropAt(TEXT("Cust_1"));
	TestEqual(TEXT("Delivered 2"), S.Director->GetDeliveredCount(), 2);
	TestTrue(TEXT("Shift complete after the last drop"), S.Director->IsShiftComplete());
	TestTrue(TEXT("The finished flow reads Delivered"), S.Director->GetFlow().GetState() == EOrderState::Delivered);
	TestEqual(TEXT("Index does not run off the end"), S.Director->GetOrderIndex(), 1);
	return true;
}

ORDER_WORLD_TEST(FOrderWorldEmptyShift, "Test.Order.Director.NoOrdersDoesNothingAndDoesNotCrash")
bool FOrderWorldEmptyShift::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	S.World.Tick(1.f);   // BeginPlay with an empty Orders array
	TestTrue(TEXT("No order"), S.Director->GetFlow().GetState() == EOrderState::None);
	S.Director->StartShift();
	TestTrue(TEXT("Still no order after StartShift with an empty list"), S.Director->GetFlow().GetState() == EOrderState::None);
	FVector Out;
	TestFalse(TEXT("No marker target"), S.Director->GetMarkerTargetLocation(Out));
	TestTrue(TEXT("Hatch pass with no order is ignored"), S.Director->NotifyHatchPassed(N(TEXT("Shop_A"))) == EPickupResult::Ignored);
	TestFalse(TEXT("Customer reached with no order is refused"), S.Director->NotifyCustomerReached(N(TEXT("Cust_1"))));
	return true;
}

ORDER_WORLD_TEST(FOrderWorldTargetLocation, "Test.Order.Director.TargetIsTheShopThenTheCustomer")
bool FOrderWorldTargetLocation::RunTest(const FString&)
{
	FOrderScene S;
	if (!TestTrue(TEXT("Scene valid"), S.Valid())) { return false; }
	Standard(S);
	S.Start({ Spec(TEXT("Shop_A"), TEXT("Cust_1")) });
	FVector T;
	if (!TestTrue(TEXT("A target exists while Called"), S.Director->GetMarkerTargetLocation(T))) { return false; }
	TestTrue(FString::Printf(TEXT("Target is Shop_A's hatch (%s)"), *T.ToString()), T.Equals(FVector(D(55000), 0, 0), 1.0));

	TestTrue(TEXT("Direct hatch pass picks up"), S.Director->NotifyHatchPassed(N(TEXT("Shop_A"))) != EPickupResult::Ignored);
	if (!TestTrue(TEXT("A target exists while PickedUp"), S.Director->GetMarkerTargetLocation(T))) { return false; }
	TestTrue(FString::Printf(TEXT("Target is Cust_1's zone (%s)"), *T.ToString()), T.Equals(FVector(0, 60000, 20000), 1.0));
	return true;
}
