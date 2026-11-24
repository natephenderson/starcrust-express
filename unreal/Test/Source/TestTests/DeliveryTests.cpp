// Tests for the delivery rules and UDeliveryOrder (T-009 API). Written before the implementation exists.
// Names and defaults come from the T-009 acceptance criteria. Assumptions are marked ASSUME.
// ASSUME: FDeliveryPayout has int32 members Fare and Tip (fare paid, tip paid).
// ASSUME: UDeliveryOrder::GetRemaining() returns seconds left; GetTier() uses Remaining / TimerSec.

#include "Misc/AutomationTest.h"
#include "DeliveryRules.h"
#include "CrustBucketPawn.h"   // EDeliveryTier, FDeliveryRules, FDeliveryPayout
#include "DeliveryOrder.h"   // UDeliveryOrder

#define DELIVERY_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define DELIVERY_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, DELIVERY_TEST_FLAGS)

namespace DeliveryTest
{
	inline UDeliveryOrder* MakeOrder(int32 Fare, float TimerSec)
	{
		UDeliveryOrder* Order = NewObject<UDeliveryOrder>(GetTransientPackage());
		Order->Start(Fare, TimerSec);
		return Order;
	}
}
using namespace DeliveryTest;

// ---------------------------------------------------------------- ComputeTimer

DELIVERY_TEST(FDeliveryTimerDefaultGrace, "Test.Delivery.Timer.DefaultGraceIs10")
bool FDeliveryTimerDefaultGrace::RunTest(const FString&)
{
	// 30000 cm at 3000 cm/s = 10 s, plus the default 10 s grace.
	TestNearlyEqual(TEXT("Par/Cruise + 10"), FDeliveryRules::ComputeTimer(30000.f, 3000.f), 20.f, 1e-3f);
	return true;
}

DELIVERY_TEST(FDeliveryTimerTopSpeedBase, "Test.Delivery.Timer.BaseSpeedIsTheThrottleTopSpeed")
bool FDeliveryTimerTopSpeedBase::RunTest(const FString&)
{
	// T-041 (T-040 spec section 5): the timer is par distance / cruise speed + 10 s grace (T-071: the cruise speed is now 11000, so the same distance has half the par;
	// the pawn line below reads the tunable). ComputeTimer takes the speed as an argument, so this pins the maths the
	// map data and the rest of the game use with the pawn's TopSpeed; the map side is Test.Zone.Map.TimerIsComputeTimerOfTheSafeDeliveryLeg.
	TestNearlyEqual(TEXT("55000 cm at 5500 cm/s = 10 s + 10 s grace"), FDeliveryRules::ComputeTimer(55000.f, 5500.f), 20.f, 1e-3f);
	TestNearlyEqual(TEXT("Zero distance is just the grace"), FDeliveryRules::ComputeTimer(0.f, 5500.f), 10.f, 1e-3f);
	TestNearlyEqual(TEXT("110000 cm = 20 s + 10 s grace"), FDeliveryRules::ComputeTimer(110000.f, 5500.f), 30.f, 1e-3f);
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestNearlyEqual(TEXT("The pawn's TopSpeed is the base speed: 10 s of flight is 10 * TopSpeed cm"), FDeliveryRules::ComputeTimer(10.f * P->TopSpeed, P->TopSpeed), 20.f, 1e-3f);
	TestNearlyEqual(TEXT("The same 55000 cm tunnel now has half the par (T-071)"), FDeliveryRules::ComputeTimer(55000.f, P->TopSpeed, 0.f), 5.f, 1e-3f);
	return true;
}

DELIVERY_TEST(FDeliveryTimerExplicitGrace, "Test.Delivery.Timer.ExplicitGrace")
bool FDeliveryTimerExplicitGrace::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("Grace 0"), FDeliveryRules::ComputeTimer(30000.f, 3000.f, 0.f), 10.f, 1e-3f);
	TestNearlyEqual(TEXT("Grace 5"), FDeliveryRules::ComputeTimer(30000.f, 3000.f, 5.f), 15.f, 1e-3f);
	TestNearlyEqual(TEXT("Different cruise speed"), FDeliveryRules::ComputeTimer(120000.f, 2000.f, 10.f), 70.f, 1e-3f);
	return true;
}

DELIVERY_TEST(FDeliveryTimerZeroPar, "Test.Delivery.Timer.ZeroDistanceIsJustGrace")
bool FDeliveryTimerZeroPar::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("Zero par distance"), FDeliveryRules::ComputeTimer(0.f, 3000.f), 10.f, 1e-3f);
	return true;
}

// ---------------------------------------------------------------- tier boundaries

DELIVERY_TEST(FDeliveryTierBlazing, "Test.Delivery.Tier.BlazingAt70AndAbove")
bool FDeliveryTierBlazing::RunTest(const FString&)
{
	TestTrue(TEXT("1.0"), FDeliveryRules::GetTier(1.0f) == EDeliveryTier::Blazing);
	TestTrue(TEXT("0.70 exactly goes to the higher tier"), FDeliveryRules::GetTier(0.70f) == EDeliveryTier::Blazing);
	TestTrue(TEXT("0.69 is Hot"), FDeliveryRules::GetTier(0.69f) == EDeliveryTier::Hot);
	return true;
}

DELIVERY_TEST(FDeliveryTierHot, "Test.Delivery.Tier.HotAt40Boundary")
bool FDeliveryTierHot::RunTest(const FString&)
{
	TestTrue(TEXT("0.40 exactly goes to Hot"), FDeliveryRules::GetTier(0.40f) == EDeliveryTier::Hot);
	TestTrue(TEXT("0.55 is Hot"), FDeliveryRules::GetTier(0.55f) == EDeliveryTier::Hot);
	TestTrue(TEXT("0.39 is Warm"), FDeliveryRules::GetTier(0.39f) == EDeliveryTier::Warm);
	return true;
}

DELIVERY_TEST(FDeliveryTierWarm, "Test.Delivery.Tier.WarmAt15Boundary")
bool FDeliveryTierWarm::RunTest(const FString&)
{
	TestTrue(TEXT("0.15 exactly goes to Warm"), FDeliveryRules::GetTier(0.15f) == EDeliveryTier::Warm);
	TestTrue(TEXT("0.25 is Warm"), FDeliveryRules::GetTier(0.25f) == EDeliveryTier::Warm);
	TestTrue(TEXT("0.14 is Lukewarm"), FDeliveryRules::GetTier(0.14f) == EDeliveryTier::Lukewarm);
	return true;
}

DELIVERY_TEST(FDeliveryTierLukewarm, "Test.Delivery.Tier.LukewarmUpToZero")
bool FDeliveryTierLukewarm::RunTest(const FString&)
{
	TestTrue(TEXT("0.05 is Lukewarm"), FDeliveryRules::GetTier(0.05f) == EDeliveryTier::Lukewarm);
	TestTrue(TEXT("Just above zero is Lukewarm"), FDeliveryRules::GetTier(0.0001f) == EDeliveryTier::Lukewarm);
	return true;
}

DELIVERY_TEST(FDeliveryTierLate, "Test.Delivery.Tier.LateAtZeroAndBelow")
bool FDeliveryTierLate::RunTest(const FString&)
{
	TestTrue(TEXT("0 exactly is Late"), FDeliveryRules::GetTier(0.f) == EDeliveryTier::Late);
	TestTrue(TEXT("Negative is Late"), FDeliveryRules::GetTier(-0.01f) == EDeliveryTier::Late);
	TestTrue(TEXT("Very negative is Late"), FDeliveryRules::GetTier(-100.f) == EDeliveryTier::Late);
	return true;
}

// ---------------------------------------------------------------- payout

namespace DeliveryTest
{
	inline void CheckPayout(FAutomationTestBase& T, int32 BaseFare, EDeliveryTier Tier, const TCHAR* Label, int32 ExpectFare, int32 ExpectTip)
	{
		const FDeliveryPayout P = FDeliveryRules::ComputePayout(BaseFare, Tier);
		T.TestEqual(*FString::Printf(TEXT("%s fare %d: Fare"), Label, BaseFare), P.Fare, ExpectFare);
		T.TestEqual(*FString::Printf(TEXT("%s fare %d: Tip"), Label, BaseFare), P.Tip, ExpectTip);
	}
}

DELIVERY_TEST(FDeliveryPayoutBlazing, "Test.Delivery.Payout.Blazing")
bool FDeliveryPayoutBlazing::RunTest(const FString&)
{
	// Tip share 1.0
	CheckPayout(*this, 100, EDeliveryTier::Blazing, TEXT("Blazing"), 100, 100);
	CheckPayout(*this, 200, EDeliveryTier::Blazing, TEXT("Blazing"), 200, 200);
	CheckPayout(*this, 400, EDeliveryTier::Blazing, TEXT("Blazing"), 400, 400);
	return true;
}

DELIVERY_TEST(FDeliveryPayoutHot, "Test.Delivery.Payout.Hot")
bool FDeliveryPayoutHot::RunTest(const FString&)
{
	// Tip share 0.6
	CheckPayout(*this, 100, EDeliveryTier::Hot, TEXT("Hot"), 100, 60);
	CheckPayout(*this, 200, EDeliveryTier::Hot, TEXT("Hot"), 200, 120);
	CheckPayout(*this, 400, EDeliveryTier::Hot, TEXT("Hot"), 400, 240);
	return true;
}

DELIVERY_TEST(FDeliveryPayoutWarm, "Test.Delivery.Payout.Warm")
bool FDeliveryPayoutWarm::RunTest(const FString&)
{
	// Tip share 0.3
	CheckPayout(*this, 100, EDeliveryTier::Warm, TEXT("Warm"), 100, 30);
	CheckPayout(*this, 200, EDeliveryTier::Warm, TEXT("Warm"), 200, 60);
	CheckPayout(*this, 400, EDeliveryTier::Warm, TEXT("Warm"), 400, 120);
	return true;
}

DELIVERY_TEST(FDeliveryPayoutLukewarm, "Test.Delivery.Payout.Lukewarm")
bool FDeliveryPayoutLukewarm::RunTest(const FString&)
{
	// Tip share 0.1
	CheckPayout(*this, 100, EDeliveryTier::Lukewarm, TEXT("Lukewarm"), 100, 10);
	CheckPayout(*this, 200, EDeliveryTier::Lukewarm, TEXT("Lukewarm"), 200, 20);
	CheckPayout(*this, 400, EDeliveryTier::Lukewarm, TEXT("Lukewarm"), 400, 40);
	return true;
}

DELIVERY_TEST(FDeliveryPayoutLate, "Test.Delivery.Payout.LatePaysNothing")
bool FDeliveryPayoutLate::RunTest(const FString&)
{
	CheckPayout(*this, 100, EDeliveryTier::Late, TEXT("Late"), 0, 0);
	CheckPayout(*this, 200, EDeliveryTier::Late, TEXT("Late"), 0, 0);
	CheckPayout(*this, 400, EDeliveryTier::Late, TEXT("Late"), 0, 0);
	return true;
}

// ---------------------------------------------------------------- UDeliveryOrder

DELIVERY_TEST(FDeliveryOrderStart, "Test.Delivery.Order.StartState")
bool FDeliveryOrderStart::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	TestNearlyEqual(TEXT("Remaining equals timer after Start"), Order->GetRemaining(), 100.f, 1e-3f);
	TestTrue(TEXT("Full timer is Blazing"), Order->GetTier() == EDeliveryTier::Blazing);
	TestFalse(TEXT("Not complete after Start"), Order->IsComplete());
	return true;
}

DELIVERY_TEST(FDeliveryOrderTick, "Test.Delivery.Order.TickReducesRemaining")
bool FDeliveryOrderTick::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	Order->Tick(10.f);
	TestNearlyEqual(TEXT("After 10 s"), Order->GetRemaining(), 90.f, 1e-3f);
	Order->Tick(0.5f);
	Order->Tick(0.5f);
	TestNearlyEqual(TEXT("After 11 s total"), Order->GetRemaining(), 89.f, 1e-3f);
	Order->Tick(0.f);
	TestNearlyEqual(TEXT("Zero Dt changes nothing"), Order->GetRemaining(), 89.f, 1e-3f);
	return true;
}

DELIVERY_TEST(FDeliveryOrderTierSteps, "Test.Delivery.Order.TierStepsDownWithTime")
bool FDeliveryOrderTierSteps::RunTest(const FString&)
{
	// Timer 100: the remaining fraction equals remaining seconds / 100. One Tick per boundary keeps the maths exact.
	struct FCase { float TickBy; EDeliveryTier Expect; const TCHAR* Label; };
	const FCase Cases[] = {
		{ 30.f, EDeliveryTier::Blazing,  TEXT("remaining 70 (0.70) is Blazing") },
		{  1.f, EDeliveryTier::Hot,      TEXT("remaining 69 is Hot") },
		{ 29.f, EDeliveryTier::Hot,      TEXT("remaining 40 (0.40) is Hot") },
		{  1.f, EDeliveryTier::Warm,     TEXT("remaining 39 is Warm") },
		{ 24.f, EDeliveryTier::Warm,     TEXT("remaining 15 (0.15) is Warm") },
		{  1.f, EDeliveryTier::Lukewarm, TEXT("remaining 14 is Lukewarm") },
		{ 13.f, EDeliveryTier::Lukewarm, TEXT("remaining 1 is Lukewarm") },
		{  1.f, EDeliveryTier::Late,     TEXT("remaining 0 is Late") },
		{  5.f, EDeliveryTier::Late,     TEXT("remaining -5 is Late") },
	};
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	for (const FCase& C : Cases)
	{
		Order->Tick(C.TickBy);
		TestTrue(C.Label, Order->GetTier() == C.Expect);
	}
	return true;
}

DELIVERY_TEST(FDeliveryOrderCompleteBlazing, "Test.Delivery.Order.CompleteEarlyPaysFullTip")
bool FDeliveryOrderCompleteBlazing::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	Order->Tick(10.f);   // 90% left: Blazing
	const FDeliveryPayout P = Order->Complete();
	TestEqual(TEXT("Fare"), P.Fare, 200);
	TestEqual(TEXT("Tip"), P.Tip, 200);
	TestTrue(TEXT("IsComplete"), Order->IsComplete());
	return true;
}

DELIVERY_TEST(FDeliveryOrderCompleteHot, "Test.Delivery.Order.CompleteInHotTier")
bool FDeliveryOrderCompleteHot::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(400, 100.f);
	Order->Tick(50.f);   // 50% left: Hot
	const FDeliveryPayout P = Order->Complete();
	TestEqual(TEXT("Fare"), P.Fare, 400);
	TestEqual(TEXT("Tip"), P.Tip, 240);
	return true;
}

DELIVERY_TEST(FDeliveryOrderCompleteLukewarm, "Test.Delivery.Order.CompleteInLukewarmTier")
bool FDeliveryOrderCompleteLukewarm::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(100, 100.f);
	Order->Tick(95.f);   // 5% left: Lukewarm
	const FDeliveryPayout P = Order->Complete();
	TestEqual(TEXT("Fare"), P.Fare, 100);
	TestEqual(TEXT("Tip"), P.Tip, 10);
	return true;
}

DELIVERY_TEST(FDeliveryOrderStopsOnComplete, "Test.Delivery.Order.TimerStopsOnComplete")
bool FDeliveryOrderStopsOnComplete::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	Order->Tick(20.f);
	Order->Complete();
	const float RemainingAtComplete = Order->GetRemaining();
	const EDeliveryTier TierAtComplete = Order->GetTier();
	Order->Tick(50.f);
	Order->Tick(500.f);
	TestEqual(TEXT("Remaining frozen after Complete"), Order->GetRemaining(), RemainingAtComplete);
	TestTrue(TEXT("Tier frozen after Complete"), Order->GetTier() == TierAtComplete);
	TestNearlyEqual(TEXT("Remaining is still 80"), Order->GetRemaining(), 80.f, 1e-3f);
	return true;
}

DELIVERY_TEST(FDeliveryOrderRunsAfterLate, "Test.Delivery.Order.KeepsTickingAfterLate")
bool FDeliveryOrderRunsAfterLate::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	Order->Tick(100.f);
	TestTrue(TEXT("Late at zero"), Order->GetTier() == EDeliveryTier::Late);
	TestFalse(TEXT("Late does not auto-complete"), Order->IsComplete());
	Order->Tick(30.f);
	TestTrue(TEXT("Still Late after more ticking"), Order->GetTier() == EDeliveryTier::Late);
	TestTrue(TEXT("Remaining is not positive"), Order->GetRemaining() <= 0.f);
	TestFalse(TEXT("Still not complete"), Order->IsComplete());
	return true;
}

DELIVERY_TEST(FDeliveryOrderCompleteLate, "Test.Delivery.Order.CompleteAfterLatePaysZero")
bool FDeliveryOrderCompleteLate::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(400, 100.f);
	Order->Tick(130.f);
	const FDeliveryPayout P = Order->Complete();
	TestEqual(TEXT("Fare is 0"), P.Fare, 0);
	TestEqual(TEXT("Tip is 0"), P.Tip, 0);
	TestTrue(TEXT("Order is complete"), Order->IsComplete());
	return true;
}

DELIVERY_TEST(FDeliveryOrderCompleteTwice, "Test.Delivery.Order.SecondCompleteIgnored")
bool FDeliveryOrderCompleteTwice::RunTest(const FString&)
{
	UDeliveryOrder* Order = MakeOrder(200, 100.f);
	Order->Tick(10.f);
	const FDeliveryPayout First = Order->Complete();
	TestEqual(TEXT("First Fare"), First.Fare, 200);
	TestEqual(TEXT("First Tip"), First.Tip, 200);

	// ASSUME: an ignored Complete returns an empty payout, so a caller can never be paid twice.
	const FDeliveryPayout Second = Order->Complete();
	TestEqual(TEXT("Second Fare is 0"), Second.Fare, 0);
	TestEqual(TEXT("Second Tip is 0"), Second.Tip, 0);
	TestTrue(TEXT("Still complete"), Order->IsComplete());
	TestNearlyEqual(TEXT("Remaining unchanged"), Order->GetRemaining(), 90.f, 1e-3f);
	return true;
}
