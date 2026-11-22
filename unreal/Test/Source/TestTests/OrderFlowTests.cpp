// T-026: pure-logic tests for the order pickup loop at Peppy Plorzod's (Design Doc: Systems, "Order pickup at Plorzod's").
// Written before the code exists. The full API contract is in work/T-026/handoff.md. Summary of what these tests need:
//
//   OrderFlow.h
//     enum class EOrderState : uint8 { None, Called, PickedUp, Delivered };
//     enum class EPickupResult : uint8 { Ignored, WrongShop, PickedUp, PickedUpQuick };
//     struct FOrderSpec { FName ShopId; FName CustomerId; int32 Fare = 100; float TimerSec = 60.f; float PickupParSec = 30.f; };
//     struct FOrderFlow {   // pure state machine, no world
//         void Call(const FOrderSpec&);  void Tick(float Dt);
//         EPickupResult TryPickup(FName ShopId);
//         bool TryDeliver(FName CustomerId, FDeliveryPayout& OutPayout, EDeliveryTier& OutTier);
//         EOrderState GetState() const;  const FOrderSpec& GetSpec() const;  FName GetTargetId() const;
//         float GetPickupElapsedSec() const;  float GetDeliveryRemainingSec() const;
//         bool IsDeliveryTimerRunning() const;  bool WasQuickPickup() const;
//     };
//   DeliveryRules.h
//     FDeliveryPayout::QuickBonus (int32), Total() = Fare + Tip + QuickBonus
//     FDeliveryRules::ComputePayout(int32 Fare, EDeliveryTier Tier, bool bQuickPickup = false)
//     FDeliveryRules::ComputeQuickPickupBonus(int32 Fare)  // 10% of fare, rounded
//     FDeliveryRules::IsQuickPickup(float PickupElapsedSec, float PickupParSec)  // elapsed <= par
//   PlorzodShop.h
//     struct FHatchRing { static bool SegmentPassesThrough(const FVector& Center, const FVector& Normal, float RadiusCm, const FVector& From, const FVector& To); };

#include "Misc/AutomationTest.h"
#include "DeliveryRules.h"
#include "OrderFlow.h"
#include "PlorzodShop.h"

#define ORDER_FLOW_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ORDER_FLOW_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ORDER_FLOW_FLAGS)

namespace OrderFlowTest
{
	inline FOrderSpec MakeSpec(int32 Fare = 100, float TimerSec = 60.f, float PickupParSec = 30.f)
	{
		FOrderSpec S;
		S.ShopId = FName(TEXT("Shop_A"));
		S.CustomerId = FName(TEXT("Cust_1"));
		S.Fare = Fare;
		S.TimerSec = TimerSec;
		S.PickupParSec = PickupParSec;
		return S;
	}

	// Ticks in 0.5 s steps (exact in binary floating point, so boundary checks are exact).
	inline void Run(FOrderFlow& F, float Seconds)
	{
		const int32 Steps = FMath::RoundToInt(Seconds / 0.5f);
		for (int32 i = 0; i < Steps; ++i) { F.Tick(0.5f); }
	}

	inline FName Shop() { return FName(TEXT("Shop_A")); }
	inline FName OtherShop() { return FName(TEXT("Shop_B")); }
	inline FName Cust() { return FName(TEXT("Cust_1")); }
	inline FName OtherCust() { return FName(TEXT("Cust_2")); }
}
using namespace OrderFlowTest;

// ---------------------------------------------------------------- rules: Quick Pickup bonus and payout

ORDER_FLOW_TEST(FOrderRulesBonus, "Test.Order.Rules.QuickPickupBonusIsTenPercentOfFare")
bool FOrderRulesBonus::RunTest(const FString&)
{
	TestEqual(TEXT("Easy fare 100 -> 10"), FDeliveryRules::ComputeQuickPickupBonus(100), 10);
	TestEqual(TEXT("Medium fare 200 -> 20"), FDeliveryRules::ComputeQuickPickupBonus(200), 20);
	TestEqual(TEXT("Hard fare 400 -> 40"), FDeliveryRules::ComputeQuickPickupBonus(400), 40);
	TestEqual(TEXT("Fare 0 -> 0"), FDeliveryRules::ComputeQuickPickupBonus(0), 0);
	return true;
}

ORDER_FLOW_TEST(FOrderRulesIsQuick, "Test.Order.Rules.QuickPickupIsAtOrUnderThePickupPar")
bool FOrderRulesIsQuick::RunTest(const FString&)
{
	TestTrue(TEXT("10 s of a 30 s par"), FDeliveryRules::IsQuickPickup(10.f, 30.f));
	TestTrue(TEXT("Exactly at par counts"), FDeliveryRules::IsQuickPickup(30.f, 30.f));
	TestFalse(TEXT("Just over par does not"), FDeliveryRules::IsQuickPickup(30.01f, 30.f));
	TestFalse(TEXT("Far over par does not"), FDeliveryRules::IsQuickPickup(300.f, 30.f));
	return true;
}

ORDER_FLOW_TEST(FOrderRulesPayout, "Test.Order.Rules.PayoutCarriesTheQuickBonusInItsTotal")
bool FOrderRulesPayout::RunTest(const FString&)
{
	const FDeliveryPayout Quick = FDeliveryRules::ComputePayout(100, EDeliveryTier::Hot, true);
	TestEqual(TEXT("Quick: fare"), Quick.Fare, 100);
	TestEqual(TEXT("Quick: tip (Hot = 60%)"), Quick.Tip, 60);
	TestEqual(TEXT("Quick: bonus"), Quick.QuickBonus, 10);
	TestEqual(TEXT("Quick: total = fare + tip + bonus"), Quick.Total(), 170);

	const FDeliveryPayout Slow = FDeliveryRules::ComputePayout(100, EDeliveryTier::Hot, false);
	TestEqual(TEXT("No quick: bonus 0"), Slow.QuickBonus, 0);
	TestEqual(TEXT("No quick: total unchanged from before (fare + tip)"), Slow.Total(), 160);

	const FDeliveryPayout Default = FDeliveryRules::ComputePayout(100, EDeliveryTier::Hot);
	TestEqual(TEXT("Two-argument call still works and has no bonus"), Default.Total(), 160);

	const FDeliveryPayout Late = FDeliveryRules::ComputePayout(100, EDeliveryTier::Late, true);
	TestEqual(TEXT("Late pays no fare"), Late.Fare, 0);
	TestEqual(TEXT("Late pays no tip"), Late.Tip, 0);
	TestEqual(TEXT("Late pays no quick bonus either (a late order earns nothing)"), Late.QuickBonus, 0);
	TestEqual(TEXT("Late total is 0"), Late.Total(), 0);

	TestEqual(TEXT("Blazing + quick on a 400 fare"), FDeliveryRules::ComputePayout(400, EDeliveryTier::Blazing, true).Total(), 400 + 400 + 40);
	return true;
}

// ---------------------------------------------------------------- flow: order called in naming one shop

ORDER_FLOW_TEST(FOrderFlowCalled, "Test.Order.Flow.CallNamesTheShopAndWaitsForPickup")
bool FOrderFlowCalled::RunTest(const FString&)
{
	FOrderFlow F;
	TestTrue(TEXT("A fresh flow has no order"), F.GetState() == EOrderState::None);
	TestTrue(TEXT("No target without an order"), F.GetTargetId().IsNone());

	F.Call(MakeSpec());
	TestTrue(TEXT("State is Called"), F.GetState() == EOrderState::Called);
	TestTrue(TEXT("Target is the shop"), F.GetTargetId() == Shop());
	TestTrue(TEXT("Spec keeps the shop"), F.GetSpec().ShopId == Shop());
	TestTrue(TEXT("Spec keeps the customer"), F.GetSpec().CustomerId == Cust());
	TestFalse(TEXT("Delivery timer is not running"), F.IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Pickup clock starts at 0"), F.GetPickupElapsedSec(), 0.f, 1e-4f);
	TestFalse(TEXT("No quick pickup yet"), F.WasQuickPickup());
	return true;
}

ORDER_FLOW_TEST(FOrderFlowCallAgain, "Test.Order.Flow.CallingAgainResetsEverything")
bool FOrderFlowCallAgain::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec());
	Run(F, 10.f);
	F.TryPickup(Shop());
	Run(F, 5.f);

	FOrderSpec Next = MakeSpec(200, 90.f, 20.f);
	Next.ShopId = OtherShop();
	Next.CustomerId = OtherCust();
	F.Call(Next);
	TestTrue(TEXT("Back to Called"), F.GetState() == EOrderState::Called);
	TestTrue(TEXT("Target is the new shop"), F.GetTargetId() == OtherShop());
	TestNearlyEqual(TEXT("Pickup clock reset"), F.GetPickupElapsedSec(), 0.f, 1e-4f);
	TestNearlyEqual(TEXT("Delivery timer shows the new par time"), F.GetDeliveryRemainingSec(), 90.f, 1e-3f);
	TestFalse(TEXT("Timer not running"), F.IsDeliveryTimerRunning());
	TestFalse(TEXT("Quick flag reset"), F.WasQuickPickup());
	return true;
}

// ---------------------------------------------------------------- flow: only the called shop accepts pickup

ORDER_FLOW_TEST(FOrderFlowWrongShop, "Test.Order.Flow.WrongShopDoesNothing")
bool FOrderFlowWrongShop::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec());
	Run(F, 4.f);
	const EPickupResult R = F.TryPickup(OtherShop());
	TestTrue(TEXT("Result is WrongShop (the joke line)"), R == EPickupResult::WrongShop);
	TestTrue(TEXT("Still Called"), F.GetState() == EOrderState::Called);
	TestTrue(TEXT("Target is still the real shop"), F.GetTargetId() == Shop());
	TestFalse(TEXT("Delivery timer not started"), F.IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Delivery timer untouched"), F.GetDeliveryRemainingSec(), 60.f, 1e-3f);

	// The pickup clock keeps running and the right shop still works afterwards.
	Run(F, 2.f);
	TestNearlyEqual(TEXT("Pickup clock kept running through the wrong shop"), F.GetPickupElapsedSec(), 6.f, 1e-3f);
	F.TryPickup(OtherShop());
	F.TryPickup(FName());
	TestTrue(TEXT("Repeated wrong shops and an empty id change nothing"), F.GetState() == EOrderState::Called);
	TestTrue(TEXT("The real shop still accepts"), F.TryPickup(Shop()) == EPickupResult::PickedUpQuick);
	TestTrue(TEXT("PickedUp"), F.GetState() == EOrderState::PickedUp);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowNoOrderPickup, "Test.Order.Flow.PickupWithNoOrderIsIgnored")
bool FOrderFlowNoOrderPickup::RunTest(const FString&)
{
	FOrderFlow F;
	TestTrue(TEXT("Ignored"), F.TryPickup(Shop()) == EPickupResult::Ignored);
	TestTrue(TEXT("Still None"), F.GetState() == EOrderState::None);
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Blazing;
	TestFalse(TEXT("Cannot deliver with no order"), F.TryDeliver(Cust(), P, T));
	return true;
}

ORDER_FLOW_TEST(FOrderFlowPickupOnce, "Test.Order.Flow.PickupHappensOnlyOnce")
bool FOrderFlowPickupOnce::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec());
	Run(F, 10.f);
	TestTrue(TEXT("First pass picks up"), F.TryPickup(Shop()) == EPickupResult::PickedUpQuick);
	Run(F, 5.f);
	const float Remaining = F.GetDeliveryRemainingSec();
	TestTrue(TEXT("Flying through the same hatch again is ignored"), F.TryPickup(Shop()) == EPickupResult::Ignored);
	TestTrue(TEXT("Flying through another shop after pickup is ignored"), F.TryPickup(OtherShop()) == EPickupResult::Ignored);
	TestTrue(TEXT("Still PickedUp"), F.GetState() == EOrderState::PickedUp);
	TestNearlyEqual(TEXT("The delivery timer was not restarted"), F.GetDeliveryRemainingSec(), Remaining, 1e-3f);
	TestTrue(TEXT("Target is now the customer"), F.GetTargetId() == Cust());
	return true;
}

// ---------------------------------------------------------------- flow: delivery timer starts at pickup, not at the call

ORDER_FLOW_TEST(FOrderFlowTimerIdle, "Test.Order.Flow.DeliveryTimerDoesNotRunBeforePickup")
bool FOrderFlowTimerIdle::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	Run(F, 100.f);   // far longer than the whole delivery timer: there is no timeout on the pickup leg
	TestTrue(TEXT("Still Called (no fail state)"), F.GetState() == EOrderState::Called);
	TestFalse(TEXT("Not running"), F.IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Shows the full par time, untouched"), F.GetDeliveryRemainingSec(), 60.f, 1e-3f);
	TestNearlyEqual(TEXT("The pickup clock did run"), F.GetPickupElapsedSec(), 100.f, 1e-2f);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowTimerStarts, "Test.Order.Flow.DeliveryTimerStartsAtPickup")
bool FOrderFlowTimerStarts::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	Run(F, 20.f);
	TestTrue(TEXT("Pickup accepted"), F.TryPickup(Shop()) == EPickupResult::PickedUpQuick);
	TestTrue(TEXT("State PickedUp"), F.GetState() == EOrderState::PickedUp);
	TestTrue(TEXT("Delivery timer running"), F.IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Starts from the full timer at the moment of pickup"), F.GetDeliveryRemainingSec(), 60.f, 1e-3f);
	Run(F, 5.f);
	TestNearlyEqual(TEXT("Counts down 1 s per second"), F.GetDeliveryRemainingSec(), 55.f, 1e-3f);
	TestNearlyEqual(TEXT("The pickup clock stopped at pickup"), F.GetPickupElapsedSec(), 20.f, 1e-3f);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowTimerKeepsRunningLate, "Test.Order.Flow.DeliveryTimerGoesNegativeWhenLateAndNeverPauses")
bool FOrderFlowTimerKeepsRunningLate::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 20.f, 30.f));
	F.TryPickup(Shop());
	Run(F, 25.f);
	TestNearlyEqual(TEXT("5 s past zero"), F.GetDeliveryRemainingSec(), -5.f, 1e-3f);
	TestTrue(TEXT("Still PickedUp (the player can finish it)"), F.GetState() == EOrderState::PickedUp);
	TestTrue(TEXT("Still running"), F.IsDeliveryTimerRunning());
	return true;
}

// ---------------------------------------------------------------- flow: Quick Pickup bonus

ORDER_FLOW_TEST(FOrderFlowQuick, "Test.Order.Flow.PickupWithinParIsQuick")
bool FOrderFlowQuick::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	Run(F, 29.5f);
	TestTrue(TEXT("29.5 s of a 30 s par is quick"), F.TryPickup(Shop()) == EPickupResult::PickedUpQuick);
	TestTrue(TEXT("WasQuickPickup"), F.WasQuickPickup());
	return true;
}

ORDER_FLOW_TEST(FOrderFlowQuickExact, "Test.Order.Flow.PickupExactlyAtParIsQuick")
bool FOrderFlowQuickExact::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	Run(F, 30.f);
	TestTrue(TEXT("Exactly at par is quick"), F.TryPickup(Shop()) == EPickupResult::PickedUpQuick);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowSlow, "Test.Order.Flow.PickupPastParIsNotQuickButStillWorks")
bool FOrderFlowSlow::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	Run(F, 30.5f);
	TestTrue(TEXT("Past par still picks up, without the bonus"), F.TryPickup(Shop()) == EPickupResult::PickedUp);
	TestFalse(TEXT("WasQuickPickup false"), F.WasQuickPickup());
	TestTrue(TEXT("State PickedUp"), F.GetState() == EOrderState::PickedUp);
	TestTrue(TEXT("Timer running"), F.IsDeliveryTimerRunning());
	TestNearlyEqual(TEXT("Delivery timer is the full timer (a slow pickup costs the timed leg nothing)"), F.GetDeliveryRemainingSec(), 60.f, 1e-3f);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowQuickPays, "Test.Order.Flow.QuickPickupAddsTenPercentOfFareToThePayout")
bool FOrderFlowQuickPays::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(200, 60.f, 30.f));
	Run(F, 10.f);
	F.TryPickup(Shop());
	Run(F, 5.f);   // 55/60 left: Blazing
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Late;
	TestTrue(TEXT("Delivery accepted"), F.TryDeliver(Cust(), P, T));
	TestTrue(TEXT("Tier Blazing"), T == EDeliveryTier::Blazing);
	TestEqual(TEXT("Fare"), P.Fare, 200);
	TestEqual(TEXT("Tip (Blazing = 100%)"), P.Tip, 200);
	TestEqual(TEXT("Quick bonus = 10% of fare"), P.QuickBonus, 20);
	TestEqual(TEXT("Total"), P.Total(), 420);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowSlowPays, "Test.Order.Flow.SlowPickupLosesOnlyTheBonus")
bool FOrderFlowSlowPays::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(200, 60.f, 30.f));
	Run(F, 80.f);
	F.TryPickup(Shop());
	Run(F, 5.f);
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Late;
	TestTrue(TEXT("Delivery accepted"), F.TryDeliver(Cust(), P, T));
	TestTrue(TEXT("Tier Blazing: the slow pickup leg did not cost any tip"), T == EDeliveryTier::Blazing);
	TestEqual(TEXT("Fare"), P.Fare, 200);
	TestEqual(TEXT("Tip"), P.Tip, 200);
	TestEqual(TEXT("No bonus"), P.QuickBonus, 0);
	TestEqual(TEXT("Total"), P.Total(), 400);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowTipFromPickup, "Test.Order.Flow.TipTierIsMeasuredFromPickupNotFromTheCall")
bool FOrderFlowTipFromPickup::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	Run(F, 200.f);
	F.TryPickup(Shop());
	Run(F, 25.f);   // 35 / 60 = 58% left: Hot, 60% tip
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Blazing;
	TestTrue(TEXT("Delivery accepted"), F.TryDeliver(Cust(), P, T));
	TestTrue(TEXT("Hot"), T == EDeliveryTier::Hot);
	TestEqual(TEXT("Tip is 60% of fare"), P.Tip, 60);
	TestEqual(TEXT("Total = fare + tip, no bonus"), P.Total(), 160);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowLateQuick, "Test.Order.Flow.LateDeliveryPaysNothingEvenAfterAQuickPickup")
bool FOrderFlowLateQuick::RunTest(const FString&)
{
	// ASSUMPTION (flagged to the Director): "A late order earns nothing", so the Quick Pickup bonus is not paid either.
	FOrderFlow F;
	F.Call(MakeSpec(100, 20.f, 30.f));
	Run(F, 5.f);
	TestTrue(TEXT("Quick pickup"), F.TryPickup(Shop()) == EPickupResult::PickedUpQuick);
	Run(F, 21.f);
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Blazing;
	TestTrue(TEXT("Late delivery still completes (frees the order)"), F.TryDeliver(Cust(), P, T));
	TestTrue(TEXT("Tier Late"), T == EDeliveryTier::Late);
	TestEqual(TEXT("Total 0"), P.Total(), 0);
	TestTrue(TEXT("Delivered"), F.GetState() == EOrderState::Delivered);
	return true;
}

// ---------------------------------------------------------------- flow: delivery

ORDER_FLOW_TEST(FOrderFlowDeliverBeforePickup, "Test.Order.Flow.CannotDeliverBeforePickup")
bool FOrderFlowDeliverBeforePickup::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec());
	Run(F, 5.f);
	FDeliveryPayout P;
	P.Fare = 7;   // must stay untouched when refused
	EDeliveryTier T = EDeliveryTier::Warm;
	TestFalse(TEXT("Reaching the customer without the pizza does nothing"), F.TryDeliver(Cust(), P, T));
	TestEqual(TEXT("Payout untouched"), P.Fare, 7);
	TestTrue(TEXT("Still Called"), F.GetState() == EOrderState::Called);
	TestTrue(TEXT("Target is still the shop"), F.GetTargetId() == Shop());
	return true;
}

ORDER_FLOW_TEST(FOrderFlowDeliverWrongCustomer, "Test.Order.Flow.OnlyTheOrdersCustomerAcceptsTheDelivery")
bool FOrderFlowDeliverWrongCustomer::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec());
	F.TryPickup(Shop());
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Warm;
	TestFalse(TEXT("Another customer's zone does nothing"), F.TryDeliver(OtherCust(), P, T));
	TestTrue(TEXT("Still PickedUp"), F.GetState() == EOrderState::PickedUp);
	TestTrue(TEXT("Timer still running"), F.IsDeliveryTimerRunning());
	TestTrue(TEXT("The right customer accepts"), F.TryDeliver(Cust(), P, T));
	TestTrue(TEXT("Delivered"), F.GetState() == EOrderState::Delivered);
	return true;
}

ORDER_FLOW_TEST(FOrderFlowDeliverOnce, "Test.Order.Flow.TimerStopsAtDeliveryAndPaysOnce")
bool FOrderFlowDeliverOnce::RunTest(const FString&)
{
	FOrderFlow F;
	F.Call(MakeSpec(100, 60.f, 30.f));
	F.TryPickup(Shop());
	Run(F, 10.f);
	FDeliveryPayout P;
	EDeliveryTier T = EDeliveryTier::Late;
	TestTrue(TEXT("Delivered"), F.TryDeliver(Cust(), P, T));
	TestFalse(TEXT("Timer stopped"), F.IsDeliveryTimerRunning());
	const float Frozen = F.GetDeliveryRemainingSec();
	TestNearlyEqual(TEXT("Frozen at 50 s left"), Frozen, 50.f, 1e-3f);
	Run(F, 30.f);
	TestNearlyEqual(TEXT("Does not move after the drop"), F.GetDeliveryRemainingSec(), Frozen, 1e-3f);

	FDeliveryPayout Second;
	EDeliveryTier T2 = EDeliveryTier::Blazing;
	TestFalse(TEXT("A second delivery is refused"), F.TryDeliver(Cust(), Second, T2));
	TestEqual(TEXT("Nothing paid twice"), Second.Total(), 0);
	TestTrue(TEXT("Pickup after delivery is ignored"), F.TryPickup(Shop()) == EPickupResult::Ignored);
	TestTrue(TEXT("Still Delivered"), F.GetState() == EOrderState::Delivered);
	return true;
}

// ---------------------------------------------------------------- hatch ring geometry (a shop's pickup hatch, a ring ~40 m wide)

namespace HatchTest
{
	const FVector Center(10000.0, 0.0, 5000.0);
	const FVector Normal(1.0, 0.0, 0.0);
	constexpr float Radius = 2000.f;   // 20 m radius = 40 m wide
}

ORDER_FLOW_TEST(FHatchThrough, "Test.Order.Hatch.CrossingTheCentreCounts")
bool FHatchThrough::RunTest(const FString&)
{
	using namespace HatchTest;
	TestTrue(TEXT("Straight through the middle"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(-50, 0, 0), Center + FVector(50, 0, 0)));
	TestTrue(TEXT("Either direction"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(50, 0, 0), Center + FVector(-50, 0, 0)));
	TestTrue(TEXT("At an angle through the middle"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(-300, -300, 0), Center + FVector(300, 300, 0)));
	return true;
}

ORDER_FLOW_TEST(FHatchEdges, "Test.Order.Hatch.InsideTheRadiusCountsOutsideDoesNot")
bool FHatchEdges::RunTest(const FString&)
{
	using namespace HatchTest;
	auto Cross = [&](const FVector& Offset)
	{
		return FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + Offset + FVector(-50, 0, 0), Center + Offset + FVector(50, 0, 0));
	};
	TestTrue(TEXT("90% of the radius to the side"), Cross(FVector(0, Radius * 0.9f, 0)));
	TestTrue(TEXT("90% of the radius above"), Cross(FVector(0, 0, Radius * 0.9f)));
	TestTrue(TEXT("90% of the radius below"), Cross(FVector(0, 0, -Radius * 0.9f)));
	TestFalse(TEXT("110% of the radius to the side"), Cross(FVector(0, Radius * 1.1f, 0)));
	TestFalse(TEXT("110% of the radius above"), Cross(FVector(0, 0, Radius * 1.1f)));
	TestFalse(TEXT("A square corner (80% each way) is outside a round ring"), Cross(FVector(0, Radius * 0.8f, Radius * 0.8f)));
	TestFalse(TEXT("Far away (200 m)"), Cross(FVector(0, 20000, 0)));
	return true;
}

ORDER_FLOW_TEST(FHatchNotReaching, "Test.Order.Hatch.StoppingShortOrNotCrossingDoesNotCount")
bool FHatchNotReaching::RunTest(const FString&)
{
	using namespace HatchTest;
	TestFalse(TEXT("Ends before the ring"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(-500, 0, 0), Center + FVector(-100, 0, 0)));
	TestFalse(TEXT("Starts after the ring"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(100, 0, 0), Center + FVector(500, 0, 0)));
	TestFalse(TEXT("Flies parallel to the ring's plane"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(100, -500, 0), Center + FVector(100, 500, 0)));
	TestFalse(TEXT("Zero-length segment (not moving) does not count"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(100, 0, 0), Center + FVector(100, 0, 0)));
	return true;
}

ORDER_FLOW_TEST(FHatchFast, "Test.Order.Hatch.WorksAtAnySpeedEvenWhenAFrameJumpsOverTheRing")
bool FHatchFast::RunTest(const FString&)
{
	using namespace HatchTest;
	// 5500 cm/s boost at 20 fps is 275 cm per frame, and a warp jump is far more: the check is on the path, not on where the ship is.
	TestTrue(TEXT("Boost-sized step over the ring"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(-137, 0, 0), Center + FVector(138, 0, 0)));
	TestTrue(TEXT("A warp-sized jump (800 m) over the ring"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(-40000, 0, 0), Center + FVector(40000, 0, 0)));
	TestTrue(TEXT("Tiny step across the plane (slow ship)"), FHatchRing::SegmentPassesThrough(Center, Normal, Radius, Center + FVector(-0.5, 0, 0), Center + FVector(0.5, 0, 0)));
	return true;
}

ORDER_FLOW_TEST(FHatchTilted, "Test.Order.Hatch.FollowsTheRingsFacingInFull3D")
bool FHatchTilted::RunTest(const FString&)
{
	using namespace HatchTest;
	// An underside hatch faces straight down: the ring is a horizontal disc, so flying up through it counts and flying along X does not.
	const FVector Down(0.0, 0.0, -1.0);
	TestTrue(TEXT("Rising up through a downward-facing hatch"), FHatchRing::SegmentPassesThrough(Center, Down, Radius, Center + FVector(0, 0, -300), Center + FVector(0, 0, 300)));
	TestTrue(TEXT("Same, 10 m off centre"), FHatchRing::SegmentPassesThrough(Center, Down, Radius, Center + FVector(1000, 0, -300), Center + FVector(1000, 0, 300)));
	TestFalse(TEXT("Flying level past the underside hatch"), FHatchRing::SegmentPassesThrough(Center, Down, Radius, Center + FVector(-300, 0, -300), Center + FVector(300, 0, -300)));
	return true;
}
