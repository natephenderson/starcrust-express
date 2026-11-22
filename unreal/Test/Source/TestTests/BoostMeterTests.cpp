// T-026: boost meter states for the HUD (Design Doc: HUD, "Boost meter"). Written before the code exists.
// API added to ShipFlightModel.h (and passed through by ACrustBucketPawn, see OrderHudTests.cpp):
//   enum class EBoostState : uint8 { Ready, Draining, Empty, Recharging };
//   FShipFlightModel::BoostReuseThreshold = 0.25f;           // after running dry, boost is usable again once the meter refills to this
//   EBoostState FShipFlightModel::GetBoostState() const;
//
// State rules the tests pin down:
//   Ready       boost can be used: meter above 0 and no run-dry lockout. Includes a part-used meter that was released before empty.
//   Draining    boost is requested and the ship is actually boosting (meter falling). Airbrake overrides boost, so then it is Ready.
//   Empty       the meter hit 0 (lockout). Stays Empty while the button is still held, because the meter only refills while released.
//   Recharging  locked out and the meter is above 0 but below BoostReuseThreshold. Boost thrust is refused in this state.
//   Back to Ready the moment the meter reaches 0.25, NOT only at full. Existing refill rate 0.25/s and drain 0.5/s are unchanged.
// T-032 update: drain 0.25/s (4 s from full) and refill 0.10/s (2.5 s from empty to the 25% reuse threshold). Reaching 5225 cm/s is Extra Crispy,
// which carries the ship at boost speed after the meter is dry, so RunDry now waits until the ship is back at cruise.

#include "Misc/AutomationTest.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"

#define BOOST_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define BOOST_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, BOOST_TEST_FLAGS)

using namespace FlightTest;

namespace BoostState
{
	inline bool Is(const FShipFlightModel& M, EBoostState S) { return M.GetBoostState() == S; }

	// Settle, then hold boost until the meter is empty (4 s) AND Extra Crispy is over (at most 2.5 s hold + 1.5 s ease more).
	// Leaves boost still held, speed back at cruise.
	inline void RunDry(FShipFlightModel& M)
	{
		Settle(M);
		Run(M, 4.5f, MakeInput(true));   // 1.0 / 0.25 per s = 4 s to empty
		Run(M, 4.5f, MakeInput(true));
	}
}
using namespace BoostState;

BOOST_TEST(FBoostDefaultThreshold, "Test.Boost.State.ReuseThresholdDefaultsToTwentyFivePercent")
bool FBoostDefaultThreshold::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("BoostReuseThreshold"), M.BoostReuseThreshold, 0.25f);
	return true;
}

BOOST_TEST(FBoostStartsReady, "Test.Boost.State.StartsReadyAndFull")
bool FBoostStartsReady::RunTest(const FString&)
{
	FShipFlightModel M;
	TestTrue(TEXT("Ready on a fresh model"), Is(M, EBoostState::Ready));
	TestNearlyEqual(TEXT("Full"), M.GetBoostMeter(), 1.f, 1e-4f);
	Settle(M);
	TestTrue(TEXT("Ready after flying at cruise"), Is(M, EBoostState::Ready));
	return true;
}

BOOST_TEST(FBoostDraining, "Test.Boost.State.DrainingWhileBoosting")
bool FBoostDraining::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, MakeInput(true));
	TestTrue(TEXT("Draining while boost is held"), Is(M, EBoostState::Draining));
	TestNearlyEqual(TEXT("Meter about three quarters"), M.GetBoostMeter(), 0.75f, 0.03f);
	return true;
}

BOOST_TEST(FBoostReleaseEarly, "Test.Boost.State.ReleasingBeforeEmptyIsReadyAgainAtOnce")
bool FBoostReleaseEarly::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.5f, MakeInput(true));      // meter about 0.25, not empty
	Run(M, 0.1f, MakeInput());          // released
	TestTrue(TEXT("Ready: a part-used meter needs no recharge wait"), Is(M, EBoostState::Ready));
	const float MeterBefore = M.GetBoostMeter();
	Run(M, 0.6f, MakeInput(true));
	TestTrue(TEXT("Boost works again immediately (the meter drains)"), M.GetBoostMeter() < MeterBefore - 0.1f);
	TestTrue(TEXT("Draining"), Is(M, EBoostState::Draining));
	return true;
}

BOOST_TEST(FBoostEmpty, "Test.Boost.State.EmptyWhenTheMeterRunsDry")
bool FBoostEmpty::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	TestNearlyEqual(TEXT("Meter 0"), M.GetBoostMeter(), 0.f, 1e-3f);
	TestTrue(TEXT("Empty with the button still held"), Is(M, EBoostState::Empty));
	Run(M, 3.f, MakeInput(true));
	TestTrue(TEXT("Still Empty after holding for 3 s more (nothing refills while held)"), Is(M, EBoostState::Empty));
	TestTrue(TEXT("No boost thrust"), M.GetSpeed() <= M.CruiseSpeed + 250.f);
	return true;
}

BOOST_TEST(FBoostRecharging, "Test.Boost.State.RechargingAfterEmptyOnceReleased")
bool FBoostRecharging::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	Run(M, 0.5f, MakeInput());   // 0.05 refilled (0.10/s)
	TestNearlyEqual(TEXT("Meter about 0.05"), M.GetBoostMeter(), 0.05f, 0.03f);
	TestTrue(TEXT("Recharging"), Is(M, EBoostState::Recharging));
	return true;
}

BOOST_TEST(FBoostRefused, "Test.Boost.State.NoBoostWhileRechargingBelowTwentyFivePercent")
bool FBoostRefused::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	Run(M, 1.5f, MakeInput());              // about 0.15
	Run(M, 0.3f, MakeInput(true));          // tries to boost: below 0.25 even if it keeps refilling
	TestTrue(FString::Printf(TEXT("Meter %f still below 0.25"), M.GetBoostMeter()), M.GetBoostMeter() < 0.25f);
	TestTrue(FString::Printf(TEXT("No boost thrust (speed %f)"), M.GetSpeed()), M.GetSpeed() <= M.CruiseSpeed + 250.f);
	TestFalse(TEXT("Not Draining"), Is(M, EBoostState::Draining));
	TestFalse(TEXT("Not Ready"), Is(M, EBoostState::Ready));
	TestTrue(TEXT("Meter did not drop below what it was (no draining below the threshold)"), M.GetBoostMeter() >= 0.1f);
	return true;
}

BOOST_TEST(FBoostReusableAt25, "Test.Boost.State.ReadyAgainAtTwentyFivePercentNotAtFull")
bool FBoostReusableAt25::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	Run(M, 2.3f, MakeInput());   // 0.23
	TestTrue(FString::Printf(TEXT("Meter %f just under 25%%"), M.GetBoostMeter()), M.GetBoostMeter() < 0.25f);
	TestTrue(TEXT("Still Recharging at 23%"), Is(M, EBoostState::Recharging));

	Run(M, 0.4f, MakeInput());   // 0.27
	TestTrue(FString::Printf(TEXT("Meter %f just over 25%% and far from full"), M.GetBoostMeter()), M.GetBoostMeter() >= 0.25f && M.GetBoostMeter() < 0.4f);
	TestTrue(TEXT("Ready at 27% (not waiting for full)"), Is(M, EBoostState::Ready));

	const float MeterBefore = M.GetBoostMeter();
	Run(M, 0.6f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("Boost works: meter drains %f -> %f"), MeterBefore, M.GetBoostMeter()), M.GetBoostMeter() < MeterBefore - 0.1f);
	TestTrue(TEXT("Draining"), Is(M, EBoostState::Draining));
	return true;
}

BOOST_TEST(FBoostHeldThroughRecharge, "Test.Boost.State.HoldingBoostAfterEmptyNeverBoostsUntilReleasedAndRefilled")
bool FBoostHeldThroughRecharge::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	// Hold the button for 10 s straight through the empty meter: no thrust at any frame, no negative meter.
	const FShipInput Hold = MakeInput(true);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, Hold);
		// RunDry already waited for Extra Crispy to end, so any boost thrust is a bug from the first frame.
		if ((M.GetSpeed() > M.CruiseSpeed + 250.f) || M.GetBoostMeter() < 0.f || M.GetBoostMeter() > 0.01f)
		{
			AddError(FString::Printf(TEXT("Frame %d: speed %f meter %f"), i, M.GetSpeed(), M.GetBoostMeter()));
			break;
		}
	}
	// Releasing, waiting, and pressing again is what brings boost back.
	Run(M, 2.6f, MakeInput());
	TestTrue(TEXT("Ready after a 2.6 s release (0.26 refilled)"), Is(M, EBoostState::Ready));
	return true;
}

BOOST_TEST(FBoostAirbrake, "Test.Boost.State.AirbrakeOverridesBoostSoItIsNotDraining")
bool FBoostAirbrake::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, MakeInput(true, true));   // boost AND airbrake: airbrake wins
	TestTrue(TEXT("Meter not spent"), M.GetBoostMeter() > 0.95f);
	TestTrue(TEXT("Ready, not Draining"), Is(M, EBoostState::Ready));
	return true;
}

BOOST_TEST(FBoostSecondRun, "Test.Boost.State.CanRunDryAndRecoverRepeatedly")
bool FBoostSecondRun::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 Cycle = 0; Cycle < 3; ++Cycle)
	{
		Run(M, 4.5f, MakeInput(true));
		if (!TestTrue(FString::Printf(TEXT("Cycle %d: Empty"), Cycle), Is(M, EBoostState::Empty))) { return true; }
		Run(M, 2.6f, MakeInput());
		if (!TestTrue(FString::Printf(TEXT("Cycle %d: Ready again after 2.6 s"), Cycle), Is(M, EBoostState::Ready))) { return true; }
	}
	return true;
}
