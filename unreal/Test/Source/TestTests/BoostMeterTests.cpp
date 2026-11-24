// T-026: boost meter states for the HUD (Design Doc: HUD, "Boost meter"). Rewritten for T-041 (code task T-042), Nate's T-039 playtest (work/T-040/spec.md).
//
//   enum class EBoostState : uint8 { Ready, Draining, Empty, Recharging };   (unchanged)
//   FShipFlightModel::BoostReuseThreshold = 0.25f;                           (unchanged)
//   FShipFlightModel::BoostDrainPerSec    = 0.125f;   // T-042: was 0.25, so 8 s from full
//   FShipFlightModel::BoostRefillPerSec   = 0.05f;    // T-042: was 0.10, so 20 s from empty
//   ACrustBucketPawn::BoostDrainPerSec / BoostRefillPerSec carry the same defaults.
//
// State rules the tests pin down:
//   Ready       boost can be used: meter above 0 and no run-dry lockout. Includes a part-used meter that was released before empty.
//   Draining    boost is held and the ship is actually boosting (meter falling).
//   Empty       the meter is exactly 0 (the frame it ran dry).
//   Recharging  locked out and the meter is above 0 but below BoostReuseThreshold. Boost thrust is refused in this state.
//   Back to Ready (and boosting again if the button is still held) the moment the meter reaches 0.25, NOT only at full.
// T-042 CHANGE (Nate: "make the boost continue to recharge under the threshold even when the player holds the boost button"):
//   the meter refills whenever the ship is NOT actually boosting. Holding boost while locked out (Recharging) still refills it, at the same
//   0.05 per second as releasing it. Only an actual boost drains it. Before T-042 holding the button on an empty meter kept it empty forever.
// Extra Crispy would keep the ship at boost speed for a while after the meter runs dry, so these tests switch it off with
// ExtraCrispySpeedFraction = 2 (never reached) and look at the meter and the state; Extra Crispy has its own tests.

#include "Misc/AutomationTest.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"

#define BOOST_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define BOOST_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, BOOST_TEST_FLAGS)

using namespace FlightTest;

namespace BoostState
{
	inline bool Is(const FShipFlightModel& M, EBoostState S) { return M.GetBoostState() == S; }

	/** A model flying at top speed with a full meter and Extra Crispy switched off. */
	inline FShipFlightModel Make()
	{
		FShipFlightModel M;
		M.ExtraCrispySpeedFraction = 2.f;
		Settle(M);
		return M;
	}

	/** Holds boost (and Accelerate) frame by frame until the meter is empty. Leaves the model on the frame it ran dry. Returns false if it never did (12 s). */
	inline bool DrainToEmpty(FShipFlightModel& M)
	{
		const FShipInput Boost = MakeInput(true);
		for (int32 i = 0; i < 60 * 12; ++i)
		{
			M.Step(Dt, Boost);
			if (M.GetBoostMeter() <= 0.f) { return true; }
		}
		return false;
	}
}
using namespace BoostState;

BOOST_TEST(FBoostDefaults, "Test.Boost.State.DefaultsAreDrainEighthRefillTwentiethThresholdQuarter")
bool FBoostDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("BoostDrainPerSec"), M.BoostDrainPerSec, 0.125f);
	TestEqual(TEXT("BoostRefillPerSec"), M.BoostRefillPerSec, 0.05f);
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
	TestTrue(TEXT("Ready after flying at top speed"), Is(M, EBoostState::Ready));
	return true;
}

BOOST_TEST(FBoostDraining, "Test.Boost.State.DrainingWhileBoostingAtAnEighthPerSecond")
bool FBoostDraining::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	Run(M, 1.f, MakeInput(true));
	TestTrue(TEXT("Draining while boost is held"), Is(M, EBoostState::Draining));
	TestNearlyEqual(TEXT("Meter 0.875 after 1 s"), M.GetBoostMeter(), 0.875f, 0.01f);
	Run(M, 3.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter 0.5 after 4 s"), M.GetBoostMeter(), 0.5f, 0.01f);
	return true;
}

BOOST_TEST(FBoostDrainsOnlyWhileActuallyBoosting, "Test.Boost.State.TheMeterNeverRefillsWhileTheShipIsActuallyBoosting")
bool FBoostDrainsOnlyWhileActuallyBoosting::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	float Prev = M.GetBoostMeter();
	for (int32 i = 0; i < 60 * 6; ++i)
	{
		M.Step(Dt, MakeInput(true));
		if (M.GetBoostMeter() > Prev) { AddError(FString::Printf(TEXT("Meter rose %f -> %f at frame %d while boosting"), Prev, M.GetBoostMeter(), i)); break; }
		Prev = M.GetBoostMeter();
	}
	return true;
}

BOOST_TEST(FBoostReleaseEarly, "Test.Boost.State.ReleasingBeforeEmptyIsReadyAgainAtOnce")
bool FBoostReleaseEarly::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	Run(M, 6.f, MakeInput(true));       // meter about 0.25, not empty
	Run(M, 0.1f, MakeInput());          // released
	TestTrue(TEXT("Ready: a part-used meter needs no recharge wait"), Is(M, EBoostState::Ready));
	const float MeterBefore = M.GetBoostMeter();
	Run(M, 0.6f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("Boost works again immediately (meter %f -> %f)"), MeterBefore, M.GetBoostMeter()), M.GetBoostMeter() < MeterBefore - 0.05f);
	TestTrue(TEXT("Draining"), Is(M, EBoostState::Draining));
	return true;
}

BOOST_TEST(FBoostEmpty, "Test.Boost.State.EmptyOnTheFrameTheMeterRunsDryThenRechargingWhileStillHeld")
bool FBoostEmpty::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	if (!TestTrue(TEXT("The meter ran dry within 12 s of boosting"), DrainToEmpty(M))) { return false; }
	TestNearlyEqual(TEXT("Meter 0"), M.GetBoostMeter(), 0.f, 1e-4f);
	TestTrue(TEXT("Empty on the frame it ran dry"), Is(M, EBoostState::Empty));
	M.Step(Dt, MakeInput(true));   // the button is STILL held
	TestTrue(FString::Printf(TEXT("The meter starts refilling even though boost is held (%f)"), M.GetBoostMeter()), M.GetBoostMeter() > 0.f);
	TestTrue(TEXT("Recharging once it is above 0"), Is(M, EBoostState::Recharging));
	return true;
}

BOOST_TEST(FBoostRefillWhileHeld, "Test.Boost.State.HoldingBoostWhileLockedOutRefillsTheMeterAtOneTwentiethPerSecond")
bool FBoostRefillWhileHeld::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	if (!TestTrue(TEXT("Ran dry"), DrainToEmpty(M))) { return false; }
	Run(M, 2.f, MakeInput(true));
	TestNearlyEqual(TEXT("Held for 2 s: meter 0.10"), M.GetBoostMeter(), 0.10f, 0.01f);
	TestTrue(TEXT("Still Recharging"), Is(M, EBoostState::Recharging));
	TestTrue(FString::Printf(TEXT("No boost thrust while locked out (speed %f)"), M.GetSpeed()), M.GetSpeed() <= M.TopSpeed + 1.f);
	Run(M, 2.f, MakeInput(true));
	TestNearlyEqual(TEXT("Held for 4 s: meter 0.20"), M.GetBoostMeter(), 0.20f, 0.01f);
	return true;
}

BOOST_TEST(FBoostRefillHeldEqualsReleased, "Test.Boost.State.HoldingBoostRefillsExactlyAsFastAsReleasingIt")
bool FBoostRefillHeldEqualsReleased::RunTest(const FString&)
{
	FShipFlightModel Held = Make();
	FShipFlightModel Released = Make();
	DrainToEmpty(Held);
	DrainToEmpty(Released);
	for (int32 i = 0; i < 60 * 3; ++i)
	{
		Held.Step(Dt, MakeInput(true));
		Released.Step(Dt, MakeInput(false));
	}
	TestTrue(FString::Printf(TEXT("Meter held %f vs released %f"), Held.GetBoostMeter(), Released.GetBoostMeter()), FMath::Abs(Held.GetBoostMeter() - Released.GetBoostMeter()) < 1.0e-4f);
	TestTrue(TEXT("Same state"), Held.GetBoostState() == Released.GetBoostState());
	return true;
}

BOOST_TEST(FBoostResumesAtThresholdIfHeld, "Test.Boost.State.BoostResumesAtTwentyFivePercentIfTheButtonIsStillHeld")
bool FBoostResumesAtThresholdIfHeld::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	if (!TestTrue(TEXT("Ran dry"), DrainToEmpty(M))) { return false; }
	Run(M, 4.8f, MakeInput(true));    // 0.24: just under the threshold
	TestTrue(FString::Printf(TEXT("Meter %f just under 25%%"), M.GetBoostMeter()), M.GetBoostMeter() < 0.25f && M.GetBoostMeter() > 0.22f);
	TestTrue(TEXT("Still Recharging"), Is(M, EBoostState::Recharging));
	TestTrue(FString::Printf(TEXT("No boost thrust yet (speed %f)"), M.GetSpeed()), M.GetSpeed() <= M.TopSpeed + 1.f);
	Run(M, 0.5f, MakeInput(true));    // crosses 0.25 and boosts for about 0.3 s
	TestTrue(TEXT("Boosting again without releasing the button: Draining"), Is(M, EBoostState::Draining));
	TestTrue(FString::Printf(TEXT("Speed above top speed (%f)"), M.GetSpeed()), M.GetSpeed() > M.TopSpeed + 500.f);
	TestTrue(FString::Printf(TEXT("Meter is falling from about 0.25 (%f)"), M.GetBoostMeter()), M.GetBoostMeter() < 0.25f && M.GetBoostMeter() > 0.15f);
	return true;
}

BOOST_TEST(FBoostRecharging, "Test.Boost.State.RechargingAfterEmptyOnceReleased")
bool FBoostRecharging::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	DrainToEmpty(M);
	Run(M, 1.f, MakeInput());   // 0.05 refilled
	TestNearlyEqual(TEXT("Meter about 0.05"), M.GetBoostMeter(), 0.05f, 0.01f);
	TestTrue(TEXT("Recharging"), Is(M, EBoostState::Recharging));
	return true;
}

BOOST_TEST(FBoostRefused, "Test.Boost.State.NoBoostWhileRechargingBelowTwentyFivePercent")
bool FBoostRefused::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	DrainToEmpty(M);
	Run(M, 3.f, MakeInput());              // 0.15
	Run(M, 0.3f, MakeInput(true));         // tries to boost: below 0.25
	TestTrue(FString::Printf(TEXT("Meter %f still below 0.25"), M.GetBoostMeter()), M.GetBoostMeter() < 0.25f);
	TestTrue(FString::Printf(TEXT("No boost thrust (speed %f)"), M.GetSpeed()), M.GetSpeed() <= M.TopSpeed + 1.f);
	TestFalse(TEXT("Not Draining"), Is(M, EBoostState::Draining));
	TestFalse(TEXT("Not Ready"), Is(M, EBoostState::Ready));
	TestTrue(FString::Printf(TEXT("The meter kept rising, it did not drain (%f)"), M.GetBoostMeter()), M.GetBoostMeter() > 0.15f);
	return true;
}

BOOST_TEST(FBoostReusableAt25, "Test.Boost.State.ReadyAgainAtTwentyFivePercentNotAtFull")
bool FBoostReusableAt25::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	DrainToEmpty(M);
	Run(M, 4.6f, MakeInput());   // 0.23
	TestTrue(FString::Printf(TEXT("Meter %f just under 25%%"), M.GetBoostMeter()), M.GetBoostMeter() < 0.25f);
	TestTrue(TEXT("Still Recharging at 23%"), Is(M, EBoostState::Recharging));

	Run(M, 0.8f, MakeInput());   // 0.27
	TestTrue(FString::Printf(TEXT("Meter %f just over 25%% and far from full"), M.GetBoostMeter()), M.GetBoostMeter() >= 0.25f && M.GetBoostMeter() < 0.4f);
	TestTrue(TEXT("Ready at 27% (not waiting for full)"), Is(M, EBoostState::Ready));

	const float MeterBefore = M.GetBoostMeter();
	Run(M, 0.6f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("Boost works: meter drains %f -> %f"), MeterBefore, M.GetBoostMeter()), M.GetBoostMeter() < MeterBefore - 0.05f);
	TestTrue(TEXT("Draining"), Is(M, EBoostState::Draining));
	return true;
}

BOOST_TEST(FBoostRefillsWhileAccelerating, "Test.Boost.State.AcceleratingWithoutBoostingRefillsTheMeter")
bool FBoostRefillsWhileAccelerating::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	Run(M, 4.f, MakeInput(true));   // 0.5
	Run(M, 2.f, MakeInput());       // Accelerate held, no boost: +0.1
	TestNearlyEqual(TEXT("Refilled at 0.05 per second"), M.GetBoostMeter(), 0.6f, 0.01f);
	Run(M, 2.f, Coast());           // and while braking: +0.1
	TestNearlyEqual(TEXT("Also while autobraking"), M.GetBoostMeter(), 0.7f, 0.01f);
	return true;
}

BOOST_TEST(FBoostSecondRun, "Test.Boost.State.CanRunDryAndRecoverRepeatedly")
bool FBoostSecondRun::RunTest(const FString&)
{
	FShipFlightModel M = Make();
	for (int32 Cycle = 0; Cycle < 3; ++Cycle)
	{
		if (!TestTrue(FString::Printf(TEXT("Cycle %d: ran dry"), Cycle), DrainToEmpty(M))) { return true; }
		if (!TestTrue(FString::Printf(TEXT("Cycle %d: Empty"), Cycle), Is(M, EBoostState::Empty))) { return true; }
		Run(M, 5.2f, MakeInput());   // released: 0.26
		if (!TestTrue(FString::Printf(TEXT("Cycle %d: Ready again after 5.2 s"), Cycle), Is(M, EBoostState::Ready))) { return true; }
	}
	return true;
}

BOOST_TEST(FBoostBoostWithoutAccelerateDrains, "Test.Boost.State.BoostAloneWithoutAccelerateDrainsAndRefillsTheSameWay")
bool FBoostBoostWithoutAccelerateDrains::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;
	Stop(M);
	Run(M, 2.f, MakeInput(true, false));
	TestNearlyEqual(TEXT("Boost alone: 0.25 spent in 2 s"), M.GetBoostMeter(), 0.75f, 0.01f);
	TestTrue(TEXT("Draining"), Is(M, EBoostState::Draining));
	return true;
}
