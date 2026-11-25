// T-032 (code task T-033): Extra Crispy (the held-speed state) and the model side of Pepperoni Rings.
// T-041 (code task T-042) CHANGES, from Nate's T-039 playtest (work/T-040/spec.md). All numbers TUNE:
//   BoostSpeed 8250 (was 5500) so ExtraCrispySpeedFraction * BoostSpeed = 7837.5 cm/s. Hold at 8250 for 2.5 s whatever the input.
// T-043 (code task T-044) CHANGES, from Nate's T-042 playtest (work/T-043/spec.md): the ship auto-accelerates, L2 is the BRAKE again.
//   After the hold the ship eases over 1.5 s toward TopSpeed (5500), or toward the drift speed (800) if Brake is held.
//   Extra Crispy ends early on a collision (OnHazardHit) AND when Brake is pressed during the hold (as before T-042). No input at all does not end it.
// T-071 (code task T-072, M2 round 2, work/T-069/m2_round2_spec.md sections 1 and 3) CHANGES:
//   Every speed doubled (cruise 11000, boost 16500, drift 1600; the Extra Crispy entry is still ExtraCrispySpeedFraction * BoostSpeed = 15675). The tests read the
//   tunables; the new defaults are pinned once in HighOctaneTests.cpp. Accel and brake decel doubled too, so every TIME here (boost to threshold, ease, brake) is unchanged.
//   The hold gained from a Pepperoni Ring or Boost Gate drops from 2.5 s to 1.5 s: NEW tunable FShipFlightModel::RingHoldSec (1.5, fresh hold from a ring) and
//   RingHoldExtendSec 2.5 -> 1.5 (what a ring adds to a hold already running). The hold you get from BOOSTING up to the threshold (ExtraCrispyHoldSec) stays 2.5 s:
//   the spec says only "the hold gained from a gate". The cap (ExtraCrispyMaxHoldSec 6) is unchanged.
// API the Programmer must provide for these tests (see FlightModelTests.cpp for the full list): FShipInput::bBrake, bSharpTurnLeft / bSharpTurnRight,
// FShipFlightModel::BrakeDecel, BrakeDriftSpeed, ACrustBucketPawn::TopSpeed and BoostSpeed (8250).

#include "Misc/AutomationTest.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"

#define XC_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define XC_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, XC_FLAGS)

using namespace FlightTest;

namespace XcTest
{
	// Boosts from cruise until the model reports Extra Crispy (bounded). The last Step had boost held.
	inline bool EnterByBoost(FShipFlightModel& M)
	{
		const FShipInput Boost = MakeInput(true);
		for (int32 i = 0; i < 180; ++i)
		{
			M.Step(Dt, Boost);
			if (M.IsExtraCrispy()) { return true; }
		}
		return false;
	}

	// Empties the meter (8 s of boost) and leaves a collision-ended, slowed ship with a meter of about 0.01 (Recharging).
	inline void RunDry(FShipFlightModel& M)
	{
		Settle(M);
		Run(M, 8.1f, MakeInput(true));
		M.OnHazardHit();                 // ends Extra Crispy at once, whatever state it was in
		Run(M, 0.1f, MakeInput(true));   // still holding boost on the empty meter
	}
}
using namespace XcTest;

// ---------------------------------------------------------------- defaults and entering

XC_TEST(FXcDefaults, "Test.ExtraCrispy.Defaults")
bool FXcDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("ExtraCrispySpeedFraction"), M.ExtraCrispySpeedFraction, 0.95f);
	TestEqual(TEXT("ExtraCrispyHoldSec"), M.ExtraCrispyHoldSec, 2.5f);
	TestEqual(TEXT("ExtraCrispyEaseSec"), M.ExtraCrispyEaseSec, 1.5f);
	TestEqual(TEXT("ExtraCrispyMaxHoldSec"), M.ExtraCrispyMaxHoldSec, 6.f);
	TestEqual(TEXT("RingMeterBonus"), M.RingMeterBonus, 0.10f);
	TestEqual(TEXT("RingHoldSec (T-071: the hold a ring or gate gives, was 2.5)"), M.RingHoldSec, 1.5f);
	TestEqual(TEXT("RingHoldExtendSec (T-071: was 2.5)"), M.RingHoldExtendSec, 1.5f);
	TestTrue(TEXT("The threshold is 95 percent of BoostSpeed (15675 cm/s at the new speeds)"), FMath::IsNearlyEqual(M.ExtraCrispySpeedFraction * M.BoostSpeed, 0.95f * M.BoostSpeed, 0.5f));
	return true;
}

XC_TEST(FXcNotAtCruise, "Test.ExtraCrispy.NotActiveAtStartOrTopSpeed")
bool FXcNotAtCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	TestFalse(TEXT("Not Extra Crispy on a fresh model"), M.IsExtraCrispy());
	TestFalse(TEXT("Not cooling down"), M.IsCoolingDown());
	TestEqual(TEXT("No hold left"), M.GetExtraCrispyTimeRemaining(), 0.f);
	Settle(M);
	TestFalse(TEXT("Not Extra Crispy at top speed"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcEnterAtThreshold, "Test.ExtraCrispy.EnteredWhenBoostingReachesTheThreshold")
bool FXcEnterAtThreshold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);
	const float Threshold = M.ExtraCrispySpeedFraction * M.BoostSpeed;
	bool bEntered = false;
	for (int32 i = 0; i < 180 && !bEntered; ++i)
	{
		const float Before = M.GetSpeed();
		M.Step(Dt, Boost);
		if (M.IsExtraCrispy())
		{
			bEntered = true;
			TestTrue(FString::Printf(TEXT("Entered at speed %f, the frame before was %f (threshold %f)"), M.GetSpeed(), Before, Threshold),
				M.GetSpeed() >= Threshold - 1.f && Before < Threshold + 1.f);
			TestTrue(FString::Printf(TEXT("Hold starts at about 2.5 s (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 2.4f && M.GetExtraCrispyTimeRemaining() <= 2.501f);
		}
		else
		{
			TestTrue(FString::Printf(TEXT("Below the threshold the state is off (speed %f)"), M.GetSpeed()), M.GetSpeed() < Threshold + 1.f);
		}
	}
	TestTrue(TEXT("Entered while boosting"), bEntered);
	return true;
}

XC_TEST(FXcNotBelowThreshold, "Test.ExtraCrispy.ShortBoostBelowThresholdNeverEntersIt")
bool FXcNotBelowThreshold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.4f, MakeInput(true));   // top + Accel * 0.4 = 14200 cm/s, under the 15675 threshold
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.IsExtraCrispy() || M.IsCoolingDown())
		{
			AddError(FString::Printf(TEXT("Extra Crispy or cooling at frame %d (speed %f)"), i, M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Back at top speed"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

XC_TEST(FXcEnterFromStandstill, "Test.ExtraCrispy.BoostFromTheBrakeDriftStillEntersItAtSpeed")
bool FXcEnterFromStandstill::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	const FShipInput Boost = MakeInput(true);
	bool bEntered = false;
	for (int32 i = 0; i < 60 * 4 && !bEntered; ++i)
	{
		M.Step(Dt, Boost);
		bEntered = M.IsExtraCrispy();
		if (!bEntered) { TestTrue(FString::Printf(TEXT("Below the threshold the state is off (speed %f)"), M.GetSpeed()), M.GetSpeed() < M.ExtraCrispySpeedFraction * M.BoostSpeed + 1.f); }
	}
	TestTrue(TEXT("Entered while boosting from the drift"), bEntered);
	TestTrue(FString::Printf(TEXT("At or past the threshold (%f)"), M.GetSpeed()), M.GetSpeed() >= M.ExtraCrispySpeedFraction * M.BoostSpeed - 1.f);
	return true;
}

// ---------------------------------------------------------------- hold, ease

XC_TEST(FXcHold, "Test.ExtraCrispy.HoldsBoostSpeedForTwoAndAHalfSecondsWithNoInput")
bool FXcHold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	// Let go of boost: the free speed is the reward, nothing brakes.
	for (int32 i = 0; i < FMath::RoundToInt(2.3f / Dt); ++i)
	{
		M.Step(Dt, Coast());
		if (!M.IsExtraCrispy() || M.GetSpeed() < M.BoostSpeed - 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d after letting go: Extra Crispy %d speed %f (expected held at %f)"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed(), M.BoostSpeed));
			break;
		}
	}
	TestTrue(FString::Printf(TEXT("Remaining hold is small but positive (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 0.f && M.GetExtraCrispyTimeRemaining() < 0.3f);
	return true;
}

XC_TEST(FXcHoldAccelerating, "Test.ExtraCrispy.HoldsBoostSpeedWhileSteeringRollingAndSharpTurning")
bool FXcHoldAccelerating::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	FShipInput In = MakeInput(false, FVector2D(1.f, 0.f), 1.f);
	In.bSharpTurnLeft = true;
	In.bSharpTurnRight = true;
	for (int32 i = 0; i < FMath::RoundToInt(2.3f / Dt); ++i)
	{
		M.Step(Dt, In);
		if (!M.IsExtraCrispy() || M.GetSpeed() < M.BoostSpeed - 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d: Extra Crispy %d speed %f (expected held at %f)"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed(), M.BoostSpeed));
			break;
		}
	}
	return true;
}

XC_TEST(FXcHoldTwoPointFiveExactly, "Test.ExtraCrispy.TheHoldLastsTwoAndAHalfSecondsFromEntry")
bool FXcHoldTwoPointFiveExactly::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 2.4f, Coast());
	TestTrue(TEXT("Still holding 2.4 s after entry"), M.IsExtraCrispy() && M.GetSpeed() > M.BoostSpeed - 1.f);
	Run(M, 0.2f, Coast());
	TestFalse(TEXT("Hold over 2.6 s after entry"), M.IsExtraCrispy());
	TestTrue(TEXT("Cooling down"), M.IsCoolingDown());
	return true;
}

XC_TEST(FXcEase, "Test.ExtraCrispy.AfterTheHoldEasesDownToTopSpeedOverAboutOnePointFiveSeconds")
bool FXcEase::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 2.6f, MakeInput());   // 2.5 s hold, then 0.1 s into the ease
	TestFalse(TEXT("Not Extra Crispy once the hold is over"), M.IsExtraCrispy());
	TestTrue(TEXT("Cooling down"), M.IsCoolingDown());
	TestTrue(FString::Printf(TEXT("Easing has begun (%f)"), M.GetSpeed()), M.GetSpeed() < M.BoostSpeed - 20.f && M.GetSpeed() > M.TopSpeed);

	float Prev = M.GetSpeed();
	Run(M, 0.65f, MakeInput());  // 0.75 s into the ease
	TestTrue(FString::Printf(TEXT("About half way down (%f)"), M.GetSpeed()), M.GetSpeed() > M.TopSpeed + 300.f && M.GetSpeed() < M.BoostSpeed - 300.f);
	TestTrue(TEXT("Still cooling down"), M.IsCoolingDown());
	Prev = M.GetSpeed();
	for (int32 i = 0; i < FMath::RoundToInt(1.4f / Dt); ++i)   // up to 2.75 s into the ease
	{
		M.Step(Dt, MakeInput());
		if (M.GetSpeed() > Prev + 0.01f)
		{
			AddError(FString::Printf(TEXT("Speed rose during the ease (%f -> %f)"), Prev, M.GetSpeed()));
			break;
		}
		Prev = M.GetSpeed();
	}
	TestNearlyEqual(TEXT("At top speed about 1.5 s after the hold ended"), M.GetSpeed(), M.TopSpeed, 30.f);
	TestFalse(TEXT("Cooling down is over"), M.IsCoolingDown());
	TestFalse(TEXT("Not Extra Crispy"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcEaseCoast, "Test.ExtraCrispy.AfterTheHoldWithBrakeHeldTheShipDecaysTowardTheDriftSpeedAndNeverSpeedsBackUp")
bool FXcEaseCoast::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 2.55f, MakeInput());   // 2.5 s hold, then the ease begins
	TestFalse(TEXT("Not Extra Crispy once the hold is over"), M.IsExtraCrispy());
	// Brake is pressed during the ease: from here the target is the drift speed.
	float Prev = M.GetSpeed();
	for (int32 i = 0; i < 60 * 6; ++i)
	{
		M.Step(Dt, MakeBrake());
		if (M.GetSpeed() > Prev + 0.01f)
		{
			AddError(FString::Printf(TEXT("Speed rose while braking after the hold (%f -> %f at frame %d)"), Prev, M.GetSpeed(), i));
			break;
		}
		if (M.GetSpeed() < M.BrakeDriftSpeed - 0.5f)
		{
			AddError(FString::Printf(TEXT("Speed %f went below the drift speed at frame %d"), M.GetSpeed(), i));
			break;
		}
		Prev = M.GetSpeed();
	}
	TestNearlyEqual(TEXT("Settled at the drift speed"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	TestFalse(TEXT("Not Extra Crispy"), M.IsExtraCrispy());
	TestFalse(TEXT("Not cooling down"), M.IsCoolingDown());
	return true;
}

XC_TEST(FXcEaseBrakeHeldThroughTheHold, "Test.ExtraCrispy.BrakeHeldFromTheMomentTheHoldEndsEasesTowardTheDriftSpeedNotTopSpeed")
bool FXcEaseBrakeHeldThroughTheHold::RunTest(const FString&)
{
	// Brake pressed in the very frame the hold would run out is the same as pressing it during the hold: it ends the state and the ship slows to the drift.
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 2.45f, MakeInput());
	TestTrue(TEXT("Still holding"), M.IsExtraCrispy());
	Run(M, 4.f, MakeBrake());
	TestNearlyEqual(TEXT("Drifting, not at top speed"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	return true;
}

XC_TEST(FXcBoostDoesNotExtend, "Test.ExtraCrispy.HoldingBoostDoesNotExtendTheHoldButStillDrainsTheMeter")
bool FXcBoostDoesNotExtend::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	const float Meter0 = M.GetBoostMeter();
	Run(M, 1.f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("1 s later the hold has 1.5 s left, not 2.5 (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 1.35f && M.GetExtraCrispyTimeRemaining() < 1.65f);
	TestNearlyEqual(TEXT("Boosting during the state still drains the meter (0.125/s)"), M.GetBoostMeter(), Meter0 - 0.125f, 0.02f);
	return true;
}

XC_TEST(FXcNoDrainWhenReleased, "Test.ExtraCrispy.LettingGoOfBoostStopsTheMeterDraining")
bool FXcNoDrainWhenReleased::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	const float Meter0 = M.GetBoostMeter();
	Run(M, 1.5f, MakeInput());
	TestTrue(FString::Printf(TEXT("Meter did not fall while coasting (%f -> %f)"), Meter0, M.GetBoostMeter()), M.GetBoostMeter() >= Meter0 - 0.001f);
	TestTrue(TEXT("Still Extra Crispy"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcReenter, "Test.ExtraCrispy.BoostingBackUpToTheThresholdWhileEasingStartsAFreshHold")
bool FXcReenter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 3.25f, MakeInput());   // 2.5 s hold + 0.75 s ease
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	bool bBack = false;
	const FShipInput Boost = MakeInput(true);
	for (int32 i = 0; i < 60 && !bBack; ++i)
	{
		M.Step(Dt, Boost);
		bBack = M.IsExtraCrispy();
	}
	TestTrue(TEXT("Extra Crispy again within a second of boosting"), bBack);
	TestTrue(FString::Printf(TEXT("Fresh 2.5 s hold (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 2.4f);
	TestFalse(TEXT("No longer cooling down"), M.IsCoolingDown());
	return true;
}

// ---------------------------------------------------------------- ending early

XC_TEST(FXcReleaseAccelerateDoesNotEndIt, "Test.ExtraCrispy.NoInputDoesNotEndTheHoldOrSlowTheShip")
bool FXcReleaseAccelerateDoesNotEndIt::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	TestTrue(TEXT("Holding"), M.IsExtraCrispy());
	Run(M, 1.f, MakeInput());
	TestTrue(TEXT("Still holding 1.5 s later"), M.IsExtraCrispy());
	TestNearlyEqual(TEXT("No braking during the hold"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcBrakeEndsIt, "Test.ExtraCrispy.PressingBrakeDuringTheHoldEndsItAtOnceAndTheShipSlowsToTheDrift")
bool FXcBrakeEndsIt::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	TestTrue(TEXT("Holding"), M.IsExtraCrispy());
	M.Step(Dt, MakeBrake());
	TestFalse(TEXT("One frame of Brake ends it"), M.IsExtraCrispy());
	TestFalse(TEXT("And no ease-down"), M.IsCoolingDown());
	float Prev = M.GetSpeed();
	TestTrue(FString::Printf(TEXT("Slowing at once (%f)"), Prev), Prev < M.BoostSpeed);
	for (int32 i = 0; i < 60 * 4; ++i)
	{
		M.Step(Dt, MakeBrake());
		if (M.IsExtraCrispy() || M.GetSpeed() > Prev + 0.01f || M.GetSpeed() < M.BrakeDriftSpeed - 0.5f)
		{
			AddError(FString::Printf(TEXT("Frame %d: Extra Crispy %d speed %f (previous %f)"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed(), Prev));
			break;
		}
		Prev = M.GetSpeed();
	}
	TestNearlyEqual(TEXT("Drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	return true;
}

XC_TEST(FXcBrakeTapReturnsToTopSpeed, "Test.ExtraCrispy.ATapOfBrakeEndsItAndTheShipThenReturnsToTopSpeedNotBoostSpeed")
bool FXcBrakeTapReturnsToTopSpeed::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	M.Step(Dt, MakeBrake());
	TestFalse(TEXT("Ended"), M.IsExtraCrispy());
	for (int32 i = 0; i < 60 * 6; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.IsExtraCrispy() || M.GetSpeed() > M.BoostSpeed + 0.01f)
		{
			AddError(FString::Printf(TEXT("Frame %d: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Back at top speed"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

XC_TEST(FXcHazard, "Test.ExtraCrispy.HazardHitEndsItAtOnceAndTheShipRecoversToTopSpeedNotBoost")
bool FXcHazard::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	const float Before = M.GetSpeed();
	M.OnHazardHit();
	TestFalse(TEXT("Hazard hit ends it at once"), M.IsExtraCrispy());
	TestFalse(TEXT("And not cooling down"), M.IsCoolingDown());
	TestNearlyEqual(TEXT("Speed halved"), M.GetSpeed(), Before * 0.5f, 1.f);
	for (int32 i = 0; i < 480; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.IsExtraCrispy() || M.GetSpeed() > M.TopSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d after the hit: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Back at top speed"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

XC_TEST(FXcHazardCoasting, "Test.ExtraCrispy.AHazardHitWithBrakeHeldEndsItAndTheShipNeverReturnsToBoostSpeed")
bool FXcHazardCoasting::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	TestTrue(TEXT("Holding"), M.IsExtraCrispy());
	M.OnHazardHit();
	TestFalse(TEXT("The collision ends it"), M.IsExtraCrispy());
	TestFalse(TEXT("And no ease-down either"), M.IsCoolingDown());
	TestNearlyEqual(TEXT("Speed halved"), M.GetSpeed(), M.BoostSpeed * 0.5f, 1.f);
	for (int32 i = 0; i < 360; ++i)
	{
		M.Step(Dt, MakeBrake());
		if (M.IsExtraCrispy() || M.GetSpeed() > M.BoostSpeed * 0.5f + 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d after the hit: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Braked to the drift speed"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	return true;
}

XC_TEST(FXcHazardWhileCooling, "Test.ExtraCrispy.HazardHitEndsTheCoolingDownToo")
bool FXcHazardWhileCooling::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 3.f, MakeInput());
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	M.OnHazardHit();
	TestFalse(TEXT("Not cooling down after the hit"), M.IsCoolingDown());
	Run(M, 5.f, MakeInput());
	TestNearlyEqual(TEXT("Top speed"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

XC_TEST(FXcManeuversDoNotEnd, "Test.ExtraCrispy.SteeringAndRollDoNotEndIt")
bool FXcManeuversDoNotEnd::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 1.5f, MakeInput(false, FVector2D(1.f, 0.5f), 1.f));
	TestTrue(TEXT("Still Extra Crispy while steering and rolling"), M.IsExtraCrispy());
	TestNearlyEqual(TEXT("Speed held"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

// ---------------------------------------------------------------- Pepperoni Rings (model)

XC_TEST(FXcRingFromCruise, "Test.Ring.Model.GivesInstantExtraCrispyEvenAtCruiseAndHoldsTheRingHold")
bool FXcRingFromCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	TestFalse(TEXT("Not Extra Crispy before"), M.IsExtraCrispy());
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy right away (no Step needed)"), M.IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("T-078: the speed does not snap to boost speed on the hit (%f); it eases there over the gate ramp (Test.GateRamp.*)"), M.GetSpeed()), M.GetSpeed() < M.TopSpeed + 0.1f * (M.BoostSpeed - M.TopSpeed));
	TestTrue(FString::Printf(TEXT("Hold is RingHoldSec, 1.5 s (%f)"), M.GetExtraCrispyTimeRemaining()), FMath::IsNearlyEqual(M.GetExtraCrispyTimeRemaining(), M.RingHoldSec, 0.01f));
	for (int32 i = 0; i < FMath::RoundToInt((M.RingHoldSec - 0.1f) / Dt); ++i)
	{
		M.Step(Dt, MakeInput());
		if (!M.IsExtraCrispy() || (i * Dt > M.GateRampSecMax + 0.05f && M.GetSpeed() < M.BoostSpeed - 1.f))
		{
			AddError(FString::Printf(TEXT("Frame %d: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	return true;
}

XC_TEST(FXcRingMeter, "Test.Ring.Model.AddsTenPercentOfTheMeterAndClampsAtFull")
bool FXcRingMeter::RunTest(const FString&)
{
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 2.f, MakeInput(true));   // 0.5
		const float Before = M.GetBoostMeter();
		M.OnPepperoniRingHit();
		TestNearlyEqual(TEXT("+0.10"), M.GetBoostMeter(), Before + 0.10f, 0.001f);
	}
	{
		FShipFlightModel M;
		Settle(M);
		M.OnPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("Full meter stays at 1 (%f)"), M.GetBoostMeter()), M.GetBoostMeter() <= 1.f && M.GetBoostMeter() > 0.999f);
	}
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.4f, MakeInput(true));   // 0.9
		M.OnPepperoniRingHit();
		M.OnPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("Clamped at 1 (%f)"), M.GetBoostMeter()), M.GetBoostMeter() <= 1.f && M.GetBoostMeter() > 0.999f);
	}
	return true;
}

XC_TEST(FXcRingExtends, "Test.Ring.Model.ExtendsTheHoldByRingHoldExtendSecAndCapsAtSix")
bool FXcRingExtends::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	// T-071: 1.5 s for the first gate, +1.5 s for each one flown while the hold is still running: 1.5, 3.0, 4.5, 6.0 (the cap), 6.0.
	const float Expected[] = { 1.5f, 3.f, 4.5f, 6.f, 6.f };
	for (int32 Ring = 0; Ring < 5; ++Ring)
	{
		M.OnPepperoniRingHit();
		TestNearlyEqual(FString::Printf(TEXT("Ring %d while Extra Crispy"), Ring + 1), M.GetExtraCrispyTimeRemaining(), Expected[Ring], 0.01f);
	}
	Run(M, 1.f, MakeInput());
	TestNearlyEqual(TEXT("1 s later: 5 s left"), M.GetExtraCrispyTimeRemaining(), 5.f, 0.05f);
	TestNearlyEqual(TEXT("Speed held"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcRingExtendsMidHold, "Test.Ring.Model.AddsToWhatIsLeftNotToAFreshHold")
bool FXcRingExtendsMidHold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	Run(M, 1.f, MakeInput());   // RingHoldSec - 1 = 0.5 s left
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("0.5 + 1.5"), M.GetExtraCrispyTimeRemaining(), M.RingHoldSec - 1.f + M.RingHoldExtendSec, 0.05f);
	return true;
}

XC_TEST(FXcRingWhileCooling, "Test.Ring.Model.DuringTheEaseDownStartsAFreshHold")
bool FXcRingWhileCooling::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	Run(M, M.RingHoldSec + 0.75f, MakeInput());   // the hold, then 0.75 s into the ease
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy again"), M.IsExtraCrispy());
	TestFalse(TEXT("Not cooling down"), M.IsCoolingDown());
	TestNearlyEqual(TEXT("Fresh RingHoldSec"), M.GetExtraCrispyTimeRemaining(), M.RingHoldSec, 0.01f);
	Run(M, M.GateRampSecMax + 0.05f, MakeInput());   // T-078 / T-081: it ramps back up to boost speed (0.5 s from here, the longest ramp is 0.9 s)
	TestNearlyEqual(TEXT("Back at boost speed after the ramp"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcRingWhileAirbraking, "Test.Ring.Model.FromTheBrakeDriftStillGivesExtraCrispy")
bool FXcRingWhileAirbraking::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	SlowToDrift(M);
	TestNearlyEqual(TEXT("Drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy from a drifting ship"), M.IsExtraCrispy());
	Run(M, M.GateRampSecMax + 0.05f, MakeInput());   // T-078 / T-081: it ramps up to boost speed from the drift (0.9 s)
	TestNearlyEqual(TEXT("At boost speed after the ramp"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcRingRecharging, "Test.Ring.Model.CountsTowardTheTwentyFivePercentNeededToUnlockBoost")
bool FXcRingRecharging::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	Run(M, 3.f, MakeInput());   // about 0.16 (RunDry leaves about 0.01)
	TestTrue(TEXT("Recharging"), M.GetBoostState() == EBoostState::Recharging);
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("Meter 0.26"), M.GetBoostMeter(), 0.26f, 0.02f);
	TestTrue(TEXT("Ready again"), M.GetBoostState() == EBoostState::Ready);
	return true;
}

XC_TEST(FXcRingEdgeLimits, "Test.Ring.Model.RepeatedRingsAndInputNeverBreakLimits")
bool FXcRingEdgeLimits::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 1800; ++i)
	{
		if (i % 7 == 0) { M.OnPepperoniRingHit(); }
		if (i % 90 == 45) { M.OnHazardHit(); }
		M.Step(Dt, (i % 11) != 0 ? MakeInput((i % 3) == 0, FVector2D(0.3f, -0.2f), 0.5f) : MakeBrake((i % 3) == 0, FVector2D(0.3f, -0.2f), 0.5f));
		const float S = M.GetSpeed(), B = M.GetBoostMeter(), R = M.GetExtraCrispyTimeRemaining();
		if (!FMath::IsFinite(S) || S < 0.f || S > M.BoostSpeed + 1.f || B < 0.f || B > 1.f || R < 0.f || R > M.ExtraCrispyMaxHoldSec + 0.001f)
		{
			AddError(FString::Printf(TEXT("Frame %d: speed %f meter %f hold %f"), i, S, B, R));
			break;
		}
	}
	return true;
}

// ---------------------------------------------------------------- pawn

XC_TEST(FXcPawnDefaults, "Test.ExtraCrispy.Pawn.TunableDefaultsAreTheNewValues")
bool FXcPawnDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	const FShipFlightModel Model;
	TestEqual(TEXT("TopSpeed matches the flight model's"), P->TopSpeed, Model.TopSpeed);
	TestEqual(TEXT("BoostSpeed matches the flight model's"), P->BoostSpeed, Model.BoostSpeed);
	TestEqual(TEXT("RingHoldSec (T-071: 1.5)"), P->RingHoldSec, 1.5f);
	TestEqual(TEXT("RingHoldExtendSec (T-071: 1.5)"), P->RingHoldExtendSec, 1.5f);
	TestEqual(TEXT("BoostDrainPerSec"), P->BoostDrainPerSec, 0.125f);
	TestEqual(TEXT("BoostRefillPerSec"), P->BoostRefillPerSec, 0.05f);
	return true;
}

XC_TEST(FXcPawnBoostDrainRefill, "Test.ExtraCrispy.Pawn.UsesTheNewDrainAndRefillRates")
bool FXcPawnBoostDrainRefill::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	P->SetDebugInput(MakeInput(true));
	W.Tick(0.4f);   // top -> top + Accel * 0.4, under the Extra Crispy threshold
	P->SetDebugInput(MakeInput());   // boost released
	TestNearlyEqual(TEXT("Meter after 0.4 s of boost (0.125/s)"), P->GetBoostFraction(), 0.95f, 0.01f);
	P->SetDebugInput(MakeInput(true));
	W.Tick(2.f);
	P->SetDebugInput(MakeInput());
	const float Low = P->GetBoostFraction();
	TestNearlyEqual(TEXT("Meter after 2.4 s of boost in all"), Low, 0.7f, 0.03f);
	W.Tick(2.f);
	TestNearlyEqual(TEXT("Meter 2 s later (0.05/s refill)"), P->GetBoostFraction(), Low + 0.1f, 0.01f);
	return true;
}

XC_TEST(FXcPawnRing, "Test.ExtraCrispy.Pawn.RingHitMakesItExtraCrispyAndHazardEndsIt")
bool FXcPawnRing::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.3f);
	TestFalse(TEXT("Not Extra Crispy at cruise"), P->IsExtraCrispy());
	P->NotifyPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy after a ring"), P->IsExtraCrispy());
	W.Tick(1.f);   // T-071: the ring hold is 1.5 s, so 0.5 s are left
	TestTrue(TEXT("Still holding"), P->IsExtraCrispy());
	TestNearlyEqual(TEXT("At boost speed"), P->GetFlightModel().GetSpeed(), P->BoostSpeed, 1.f);
	P->NotifyHazardHit();
	TestFalse(TEXT("Hazard hit ends it"), P->IsExtraCrispy());
	W.Tick(0.2f);
	TestFalse(TEXT("And it stays ended"), P->IsExtraCrispy());
	return true;
}

XC_TEST(FXcPawnRingMeter, "Test.ExtraCrispy.Pawn.RingHitAddsTenPercentOfTheMeter")
bool FXcPawnRingMeter::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	for (int32 Tap = 0; Tap < 6; ++Tap)   // six short taps, each under the Extra Crispy threshold (back at cruise between them), spend about 0.15 net
	{
		P->SetDebugInput(MakeInput(true));
		W.Tick(0.4f);
		P->SetDebugInput(MakeInput());   // released
		W.Tick(0.5f);
	}
	TestFalse(TEXT("Taps did not make it Extra Crispy"), P->IsExtraCrispy());
	const float Before = P->GetBoostFraction();
	TestTrue(FString::Printf(TEXT("Meter is below 0.9 (%f)"), Before), Before < 0.9f);
	P->NotifyPepperoniRingHit();
	TestNearlyEqual(TEXT("+0.10"), P->GetBoostFraction(), Before + 0.10f, 0.005f);
	return true;
}

XC_TEST(FXcPawnAirbrake, "Test.ExtraCrispy.Pawn.NoInputDoesNotEndIt")
bool FXcPawnAirbrake::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.3f);
	P->NotifyPepperoniRingHit();
	W.Tick(0.3f);
	TestTrue(TEXT("Holding"), P->IsExtraCrispy());
	P->SetDebugInput(FShipInput());   // nothing held at all
	W.Tick(0.8f);   // T-071: 1.1 s into a 1.5 s hold
	TestTrue(TEXT("Still holding with no input"), P->IsExtraCrispy());
	TestNearlyEqual(TEXT("At boost speed"), P->GetFlightModel().GetSpeed(), P->BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcPawnBrakeEndsIt, "Test.ExtraCrispy.Pawn.HoldingBrakeEndsItAndSlowsTheShip")
bool FXcPawnBrakeEndsIt::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.3f);
	P->NotifyPepperoniRingHit();
	W.Tick(0.5f);
	TestTrue(TEXT("Holding"), P->IsExtraCrispy());
	P->SetDebugInput(MakeBrake());
	W.Tick(0.2f);
	TestFalse(TEXT("Brake ended it"), P->IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("Slowing (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() < P->BoostSpeed - 0.1f * P->BrakeDecel);
	W.Tick(3.f);
	TestNearlyEqual(TEXT("Drifting"), P->GetFlightModel().GetSpeed(), P->GetFlightModel().BrakeDriftSpeed, 2.f);
	return true;
}
