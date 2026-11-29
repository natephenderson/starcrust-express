// Tests for FShipFlightModel. Originally T-007; T-041 added Accelerate/autobrake; REWRITTEN for T-043 (code task T-044), Nate's T-042 playtest
// (work/T-043/spec.md): the ship auto-accelerates to cruise and L2 is the BRAKE again.
//
// NEW / CHANGED API the Programmer must provide (names chosen by QA):
//   FShipInput::bBrake                   bool. Brake held (L2/LT past 30 percent, Left Ctrl). FShipInput::bAccelerate is REMOVED.
//   FShipInput::bSharpTurnLeft           bool. LB (Q) held.   FShipInput::bSharpTurnRight bool. RB (E) held. Both are in ADDITION to Roll (the bumpers keep rolling).
//   FShipFlightModel::BrakeDecel         float 4000 (TUNE; replaces AutobrakeDecel, which is REMOVED): deceleration while braking.
//   FShipFlightModel::BrakeDriftSpeed    float 800 (TUNE): braking slows the ship to this and no lower. The ship never fully stops.
//   FShipFlightModel::SharpTurnMultiplier float 1.75 (TUNE): yaw rate multiplier while the bumper on the steered side is held.
//   FShipFlightModel::BarrelRollCooldownSec 0.6 (was 1.0).
//   Unchanged: TopSpeed 5500, BoostSpeed 8250, Accel 4000, boost meter 0.125 / 0.05, MinSpeedAfterHazard 100, TurnRate 90.
//   A fresh FShipFlightModel starts with Speed == TopSpeed.
//
// T-071 (code task T-072, M2 round 2, work/T-069/m2_round2_spec.md sections 1-3) CHANGES: every speed doubled (cruise 11000, boost 16500, accel and brake decel 8000,
// brake drift 1600: the new defaults are pinned in HighOctaneTests.cpp), top yaw and pitch rate 63 deg/s (70 percent of 90), and the turn ramp and velocity lag
// (WeightyHandlingTests.cpp). The tests below read the tunables instead of the old numbers, and the steering tests measure the ramped response.
//
// Behaviour pinned here (the Extra Crispy, boost meter, thruster and level tests are in their own files):
//   target speed = BoostSpeed while boosting (needs meter, not locked out); else BrakeDriftSpeed while Brake is held; else TopSpeed (auto-cruise).
//   Boost does NOT need any other input. Steering, roll and pitch work at any speed.
//   Camera FOV: CameraFOVCruise (75) at TopSpeed (and below), rising linearly to CameraFOVBoost (100) at BoostSpeed.

#include "Misc/AutomationTest.h"
#include "FlightTestHelpers.h"

using namespace FlightTest;

#define FLIGHT_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define FLIGHT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, FLIGHT_TEST_FLAGS)

// ---------------------------------------------------------------- defaults

FLIGHT_TEST(FFlightDefaults, "Test.Flight.Defaults")
bool FFlightDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	// The speed numbers themselves (11000, 16500, 8000, 8000, 1600, TurnRate 63) are pinned once in HighOctaneTests.cpp and WeightyHandlingTests.cpp.
	TestTrue(TEXT("Speeds are ordered: drift < top < boost"), M.BrakeDriftSpeed > 0.f && M.BrakeDriftSpeed < M.TopSpeed && M.TopSpeed < M.BoostSpeed);
	TestEqual(TEXT("SharpTurnMultiplier"), M.SharpTurnMultiplier, 1.75f);
	TestEqual(TEXT("BarrelRollCooldownSec"), M.BarrelRollCooldownSec, 0.6f);
	TestEqual(TEXT("BoostDrainPerSec"), M.BoostDrainPerSec, 0.125f);
	TestEqual(TEXT("BoostRefillPerSec"), M.BoostRefillPerSec, 0.05f);
	TestEqual(TEXT("BoostReuseThreshold"), M.BoostReuseThreshold, 0.25f);
	TestEqual(TEXT("A fresh ship is already flying at TopSpeed"), M.GetSpeed(), M.TopSpeed);
	TestTrue(TEXT("BoostMeter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
	TestTrue(TEXT("Forward is unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f));
	return true;
}

// ---------------------------------------------------------------- auto-cruise

FLIGHT_TEST(FFlightAccelRises, "Test.Flight.Cruise.WithNoInputSpeedRisesToTopSpeedAtAccel")
bool FFlightAccelRises::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	TestNearlyEqual(TEXT("Drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 1.f);
	Run(M, 0.5f, MakeInput());
	TestNearlyEqual(TEXT("0.5 s at Accel: drift + Accel * 0.5"), M.GetSpeed(), M.BrakeDriftSpeed + M.Accel * 0.5f, 10.f);
	Run(M, 0.5f, MakeInput());
	TestNearlyEqual(TEXT("1.0 s: drift + Accel"), M.GetSpeed(), M.BrakeDriftSpeed + M.Accel, 10.f);
	Run(M, 0.5f, MakeInput());
	TestNearlyEqual(TEXT("1.5 s: reached the top speed"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAccelNeverExceeds, "Test.Flight.Cruise.NeverExceedsTopSpeedWithoutBoost")
bool FFlightAccelNeverExceeds::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.GetSpeed() > M.TopSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Speed %f above TopSpeed at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	TestNearlyEqual(TEXT("Stays at TopSpeed"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAccelStays, "Test.Flight.Cruise.NoInputKeepsTopSpeedIndefinitely")
bool FFlightAccelStays::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (!FMath::IsNearlyEqual(M.GetSpeed(), M.TopSpeed, 1.f))
		{
			AddError(FString::Printf(TEXT("Speed drifted to %f at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightAccelNoMeter, "Test.Flight.Cruise.CostsNoBoostMeter")
bool FFlightAccelNoMeter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 5.f, MakeInput());
	TestNearlyEqual(TEXT("Meter still full"), M.GetBoostMeter(), 1.f, 0.001f);
	return true;
}

// ---------------------------------------------------------------- brake

FLIGHT_TEST(FFlightAutobrakeDecel, "Test.Flight.Brake.SlowsAtBrakeDecelDownToTheDriftSpeed")
bool FFlightAutobrakeDecel::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeBrake());
	TestNearlyEqual(TEXT("0.5 s of brake: top - BrakeDecel * 0.5"), M.GetSpeed(), M.TopSpeed - M.BrakeDecel * 0.5f, 10.f);
	const float Prev = M.GetSpeed();
	Run(M, 0.5f, MakeBrake());
	TestNearlyEqual(TEXT("1.0 s of brake: top - BrakeDecel"), M.GetSpeed(), M.TopSpeed - M.BrakeDecel, 10.f);
	TestTrue(TEXT("Falling"), M.GetSpeed() < Prev);
	Run(M, 0.5f, MakeBrake());
	TestNearlyEqual(TEXT("1.5 s of brake: at the drift speed, not below"), M.GetSpeed(), M.BrakeDriftSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAutobrakeStays, "Test.Flight.Brake.NeverStopsAndNeverGoesBelowTheDriftSpeed")
bool FFlightAutobrakeStays::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 60 * 10; ++i)
	{
		M.Step(Dt, MakeBrake());
		if (!FMath::IsFinite(M.GetSpeed()) || M.GetSpeed() < M.BrakeDriftSpeed - 0.5f)
		{
			AddError(FString::Printf(TEXT("Speed %f below the drift speed at frame %d"), M.GetSpeed(), i));
			return true;
		}
		if (i > 120 && !FMath::IsNearlyEqual(M.GetSpeed(), M.BrakeDriftSpeed, 0.5f))
		{
			AddError(FString::Printf(TEXT("Not at the drift speed: %f at frame %d"), M.GetSpeed(), i));
			return true;
		}
	}
	TestNearlyEqual(TEXT("Drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	return true;
}

FLIGHT_TEST(FFlightAutobrakeMonotonic, "Test.Flight.Brake.SpeedOnlyFallsWhileBraking")
bool FFlightAutobrakeMonotonic::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	float Prev = M.GetSpeed();
	for (int32 i = 0; i < 120; ++i)
	{
		M.Step(Dt, MakeBrake());
		if (M.GetSpeed() > Prev + 0.01f)
		{
			AddError(FString::Printf(TEXT("Speed rose %f -> %f (frame %d)"), Prev, M.GetSpeed(), i));
			break;
		}
		Prev = M.GetSpeed();
	}
	return true;
}

FLIGHT_TEST(FFlightAutobrakeReaccel, "Test.Flight.Brake.ReleasingMidBrakeSpeedsUpFromWhereItIsToTopSpeed")
bool FFlightAutobrakeReaccel::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeBrake());   // top - BrakeDecel * 0.5
	const float Mid = M.GetSpeed();
	Run(M, 0.25f, MakeInput());
	TestNearlyEqual(TEXT("Mid + Accel * 0.25"), M.GetSpeed(), Mid + M.Accel * 0.25f, 20.f);
	Run(M, 2.f, MakeInput());
	TestNearlyEqual(TEXT("Back at cruise"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightBrakeReleaseFromDrift, "Test.Flight.Brake.ReleasingFromTheDriftReturnsToTopSpeed")
bool FFlightBrakeReleaseFromDrift::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	Run(M, 1.f, MakeInput());
	TestNearlyEqual(TEXT("1 s after release: drift + Accel"), M.GetSpeed(), M.BrakeDriftSpeed + M.Accel, 10.f);
	Run(M, 1.f, MakeInput());
	TestNearlyEqual(TEXT("Cruising again"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAutobrakeNoMeter, "Test.Flight.Brake.DoesNotTouchTheBoostMeterOtherThanRefilling")
bool FFlightAutobrakeNoMeter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, MakeBrake());
	TestNearlyEqual(TEXT("Meter still full"), M.GetBoostMeter(), 1.f, 0.001f);
	return true;
}

FLIGHT_TEST(FFlightStoppedCanSteer, "Test.Flight.Brake.AtDriftSpeedTheShipStillSteersRollsAndPitches")
bool FFlightStoppedCanSteer::RunTest(const FString&)
{
	const FVector2D Dirs[] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
	for (const FVector2D& Steer : Dirs)
	{
		FShipFlightModel M;
		SlowToDrift(M);
		const FVector Start = M.GetForward();
		Run(M, 0.5f, MakeBrake(false, Steer));
		TestNearlyEqual(TEXT("Still drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 1.f);
		const float Angle = AngleDeg(Start, M.GetForward());
		// T-071: 0.5 s of full stick on the ramp turns RampedTurnDeg (about 20 deg), not the instant 45.
		TestTrue(FString::Printf(TEXT("Heading changed for steer (%g,%g) at drift speed: %f deg"), Steer.X, Steer.Y, Angle), Angle > 0.7f * RampedTurnDeg(M.TurnRate, M.TurnRampSec, 0.5f));
	}
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		SlowToDrift(M);
		const float Roll0 = M.GetRollDeg();
		Run(M, 0.5f, MakeBrake(false, FVector2D::ZeroVector, Dir));
		TestTrue(FString::Printf(TEXT("Roll input %g at drift speed rolled the ship (%f -> %f)"), Dir, Roll0, M.GetRollDeg()), FMath::Abs(M.GetRollDeg() - Roll0) > 40.f);
		TestNearlyEqual(TEXT("Still drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 1.f);
	}
	return true;
}

FLIGHT_TEST(FFlightStoppedBarrelRolls, "Test.Flight.Brake.AtDriftSpeedABarrelRollStillWorks")
bool FFlightStoppedBarrelRolls::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	FShipInput Press = MakeBrake(false, FVector2D(1, 0));
	Press.bThruster = true;
	M.Step(Dt, Press);
	TestTrue(TEXT("Barrel rolling at drift speed"), M.IsBarrelRolling());
	TestTrue(FString::Printf(TEXT("Moves sideways (T-085: the roll impulse is in the velocity, %s)"), *M.GetVelocity().ToString()), FMath::Abs(M.GetVelocity().Y) > 1000.0);
	return true;
}

// ---------------------------------------------------------------- sharp turn (LB / RB)

namespace
{
	// T-071: heading change in degrees over Seconds at the STEADY yaw rate (after the turn ramp has finished), with the given bumper flags. Steer is pure yaw
	// so pitch plays no part. The old tests measured the first 0.5 s of turning, which now includes the spin-up; the multipliers under test (1.75, half
	// stick, the opposite bumper) are unchanged, so they are measured on the steady rate.
	float YawAfter(float SteerX, float Seconds, bool bLeft, bool bRight)
	{
		FShipFlightModel M;
		Settle(M);
		FShipInput In = MakeInput(false, FVector2D(SteerX, 0));
		In.bSharpTurnLeft = bLeft;
		In.bSharpTurnRight = bRight;
		return SteadyTurnRate(M, In, 1.5f, Seconds) * Seconds;
	}
}

FLIGHT_TEST(FFlightSharpRight, "Test.Flight.SharpTurn.RightBumperHeldWithRightSteerYawsAtOnePointSevenFiveTimes")
bool FFlightSharpRight::RunTest(const FString&)
{
	const float Plain = YawAfter(1.f, 0.5f, false, false);
	const float Sharp = YawAfter(1.f, 0.5f, false, true);
	const float Rate = FShipFlightModel().TurnRate;
	TestNearlyEqual(TEXT("Plain steady rate over 0.5 s of full right steer: TurnRate * 0.5"), Plain, Rate * 0.5f, 0.5f);
	TestNearlyEqual(TEXT("Sharp: 1.75x"), Sharp, Rate * 0.5f * 1.75f, 0.5f);
	return true;
}

FLIGHT_TEST(FFlightSharpLeft, "Test.Flight.SharpTurn.LeftBumperHeldWithLeftSteerYawsAtOnePointSevenFiveTimes")
bool FFlightSharpLeft::RunTest(const FString&)
{
	const float Plain = YawAfter(-1.f, 0.5f, false, false);
	const float Sharp = YawAfter(-1.f, 0.5f, true, false);
	const float Rate = FShipFlightModel().TurnRate;
	TestNearlyEqual(TEXT("Plain left"), Plain, Rate * 0.5f, 0.5f);
	TestNearlyEqual(TEXT("Sharp left: 1.75x"), Sharp, Rate * 0.5f * 1.75f, 0.5f);
	return true;
}

FLIGHT_TEST(FFlightSharpOpposite, "Test.Flight.SharpTurn.TheBumperOnTheOppositeSideChangesNothing")
bool FFlightSharpOpposite::RunTest(const FString&)
{
	const float Rate = FShipFlightModel().TurnRate;
	TestNearlyEqual(TEXT("LB held, steering right"), YawAfter(1.f, 0.5f, true, false), Rate * 0.5f, 0.5f);
	TestNearlyEqual(TEXT("RB held, steering left"), YawAfter(-1.f, 0.5f, false, true), Rate * 0.5f, 0.5f);
	return true;
}

FLIGHT_TEST(FFlightSharpNoSteer, "Test.Flight.SharpTurn.HoldingABumperWithNoSteerDoesNotTurnTheShip")
bool FFlightSharpNoSteer::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("LB alone"), YawAfter(0.f, 1.f, true, false), 0.f, 0.01f);
	TestNearlyEqual(TEXT("RB alone"), YawAfter(0.f, 1.f, false, true), 0.f, 0.01f);
	return true;
}

FLIGHT_TEST(FFlightSharpHalfStick, "Test.Flight.SharpTurn.ScalesAHalfStickDeflectionToo")
bool FFlightSharpHalfStick::RunTest(const FString&)
{
	const float Rate = FShipFlightModel().TurnRate;
	TestNearlyEqual(TEXT("Half right stick plain"), YawAfter(0.5f, 0.5f, false, false), Rate * 0.25f, 0.5f);
	TestNearlyEqual(TEXT("Half right stick with RB"), YawAfter(0.5f, 0.5f, false, true), Rate * 0.25f * 1.75f, 0.5f);
	return true;
}

FLIGHT_TEST(FFlightSharpKeepsRoll, "Test.Flight.SharpTurn.TheBumpersStillRollTheShip")
bool FFlightSharpKeepsRoll::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel Plain;
		FShipFlightModel Sharp;
		Settle(Plain);
		Settle(Sharp);
		const FShipInput P = MakeInput(false, FVector2D::ZeroVector, Dir);
		FShipInput S = P;
		S.bSharpTurnLeft = Dir > 0.f;   // Q (left, positive roll) is LB
		S.bSharpTurnRight = Dir < 0.f;
		Run(Plain, 0.4f, P);
		Run(Sharp, 0.4f, S);
		TestTrue(FString::Printf(TEXT("Roll %g rolled (%f)"), Dir, Sharp.GetRollDeg()), FMath::Abs(Sharp.GetRollDeg()) > 40.f);
		TestNearlyEqual(TEXT("Same roll with and without the sharp flag"), Sharp.GetRollDeg(), Plain.GetRollDeg(), 0.1f);
	}
	return true;
}

FLIGHT_TEST(FFlightSharpPitchUnchanged, "Test.Flight.SharpTurn.PitchSteeringIsNotSharpened")
bool FFlightSharpPitchUnchanged::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	FShipInput In = MakeInput(false, FVector2D(0, 1));
	In.bSharpTurnLeft = true;
	In.bSharpTurnRight = true;
	TestNearlyEqual(TEXT("Steady pitch rate (the bumpers do not sharpen pitch): TurnRate"), SteadyTurnRate(M, In, 0.6f, 0.2f), M.TurnRate, 0.6f);
	return true;
}

FLIGHT_TEST(FFlightSharpNoSpeedChange, "Test.Flight.SharpTurn.DoesNotChangeSpeed")
bool FFlightSharpNoSpeedChange::RunTest(const FString&)
{
	FShipFlightModel A;
	FShipFlightModel B;
	Settle(A);
	Settle(B);
	FShipInput In = MakeBrake(false, FVector2D(1, 0));
	In.bSharpTurnRight = true;
	Run(A, 0.5f, MakeBrake(false, FVector2D(1, 0)));
	Run(B, 0.5f, In);
	TestNearlyEqual(TEXT("Same speed"), B.GetSpeed(), A.GetSpeed(), 0.01f);
	return true;
}

// ---------------------------------------------------------------- boost

FLIGHT_TEST(FFlightBoostRaisesSpeed, "Test.Flight.Boost.RaisesSpeedFromTopSpeedToBoostSpeed")
bool FFlightBoostRaisesSpeed::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);
	Run(M, 0.25f, Boost);
	TestNearlyEqual(TEXT("0.25 s of boost: top + Accel * 0.25"), M.GetSpeed(), M.TopSpeed + M.Accel * 0.25f, 20.f);
	Run(M, 0.75f, Boost);
	TestNearlyEqual(TEXT("Speed reaches BoostSpeed within 1 s"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightBoostNoAccelerate, "Test.Flight.Boost.WorksFromTheDriftSpeed")
bool FFlightBoostNoAccelerate::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	const FShipInput Boost = MakeInput(true);
	Run(M, 0.5f, Boost);
	TestNearlyEqual(TEXT("Boost from the drift, 0.5 s: drift + Accel * 0.5"), M.GetSpeed(), M.BrakeDriftSpeed + M.Accel * 0.5f, 20.f);
	Run(M, 2.f, Boost);
	TestNearlyEqual(TEXT("Boost reaches BoostSpeed"), M.GetSpeed(), M.BoostSpeed, 1.f);
	TestTrue(TEXT("Meter drains while boosting"), M.GetBoostMeter() < 0.75f);
	return true;
}

FLIGHT_TEST(FFlightBoostNeverExceeds, "Test.Flight.Boost.NeverExceedsBoostSpeed")
bool FFlightBoostNeverExceeds::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);
	for (int32 i = 0; i < 300; ++i)
	{
		M.Step(Dt, Boost);
		if (M.GetSpeed() > M.BoostSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Speed %f exceeded BoostSpeed at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightBoostDrains, "Test.Flight.Boost.DrainsMeterAtOneEighthPerSecond")
bool FFlightBoostDrains::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;   // keep Extra Crispy out of this test
	Settle(M);
	TestNearlyEqual(TEXT("Meter is full after settling"), M.GetBoostMeter(), 1.f, 0.001f);
	Run(M, 1.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter after 1 s of boost (0.125/s)"), M.GetBoostMeter(), 0.875f, 0.01f);
	Run(M, 3.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter after 4 s of boost"), M.GetBoostMeter(), 0.5f, 0.01f);
	Run(M, 4.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter empty after 8 s of boost"), M.GetBoostMeter(), 0.f, 0.01f);
	return true;
}

FLIGHT_TEST(FFlightBoostMeterClamped, "Test.Flight.Boost.MeterStaysInRange")
bool FFlightBoostMeterClamped::RunTest(const FString&)
{
	FShipFlightModel M;
	for (int32 Cycle = 0; Cycle < 2; ++Cycle)
	{
		for (const bool bBoost : { true, false })
		{
			const FShipInput In = MakeInput(bBoost);
			const int32 Frames = bBoost ? 60 * 10 : 60 * 22;   // 10 s of boost empties it (8 s); 22 s released refills it (20 s from empty)
			for (int32 i = 0; i < Frames; ++i)
			{
				M.Step(Dt, In);
				const float Meter = M.GetBoostMeter();
				if (Meter < 0.f || Meter > 1.f)
				{
					AddError(FString::Printf(TEXT("Meter %f out of 0..1 (boost=%d, frame %d)"), Meter, bBoost, i));
					return true;
				}
			}
		}
	}
	TestNearlyEqual(TEXT("Meter full after long release"), M.GetBoostMeter(), 1.f, 0.001f);
	return true;
}

FLIGHT_TEST(FFlightBoostRefills, "Test.Flight.Boost.RefillsAtOneTwentiethPerSecondWhenReleased")
bool FFlightBoostRefills::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;
	Settle(M);
	Run(M, 8.5f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter empty"), M.GetBoostMeter(), 0.f, 0.03f);
	Run(M, 10.f, MakeInput(false));
	TestNearlyEqual(TEXT("Meter after 10 s released (0.05/s)"), M.GetBoostMeter(), 0.5f, 0.03f);
	Run(M, 10.f, MakeInput(false));
	TestNearlyEqual(TEXT("Meter after 20 s released"), M.GetBoostMeter(), 1.f, 0.03f);
	return true;
}

FLIGHT_TEST(FFlightBoostReleaseDecelAccel, "Test.Flight.Boost.ReleaseReturnsToTopSpeed")
bool FFlightBoostReleaseDecelAccel::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;   // plain boost, no Extra Crispy hold
	Settle(M);
	BoostToMax(M);
	TestNearlyEqual(TEXT("At BoostSpeed"), M.GetSpeed(), M.BoostSpeed, 1.f);
	Run(M, 3.f, MakeInput());
	TestNearlyEqual(TEXT("Back at TopSpeed with no input"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightBoostReleaseDecelCoast, "Test.Flight.Boost.ReleaseWhileBrakingSlowsToTheDriftSpeedAndNoLower")
bool FFlightBoostReleaseDecelCoast::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;
	Settle(M);
	BoostToMax(M);
	Run(M, 1.f, MakeBrake());
	TestTrue(FString::Printf(TEXT("Slowing (%f)"), M.GetSpeed()), M.GetSpeed() < M.BoostSpeed - 0.75f * M.BrakeDecel);
	Run(M, 3.f, MakeBrake());
	TestNearlyEqual(TEXT("Drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f);
	return true;
}

// ---------------------------------------------------------------- hazard

FLIGHT_TEST(FFlightHazardHalves, "Test.Flight.Hazard.HalvesSpeed")
bool FFlightHazardHalves::RunTest(const FString&)
{
	{
		FShipFlightModel M;
		Settle(M);
		M.OnHazardHit();
		TestNearlyEqual(TEXT("Top speed halved"), M.GetSpeed(), M.TopSpeed * 0.5f, 1.f);
	}
	{
		FShipFlightModel M;
		Settle(M);
		BoostToMax(M);
		const float Before = M.GetSpeed();
		M.OnHazardHit();
		TestNearlyEqual(TEXT("Boost speed halved"), M.GetSpeed(), Before * 0.5f, 1.f);
	}
	return true;
}

FLIGHT_TEST(FFlightHazardNeverZero, "Test.Flight.Hazard.NeverStopsAMovingShip")
bool FFlightHazardNeverZero::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 40; ++i)
	{
		M.OnHazardHit();   // back-to-back hits, no Step in between
		if (!(M.GetSpeed() > 0.f))
		{
			AddError(FString::Printf(TEXT("Speed is %f after %d consecutive hazard hits"), M.GetSpeed(), i + 1));
			return true;
		}
	}
	Run(M, 10.f, MakeInput());
	TestNearlyEqual(TEXT("Recovers to top speed with no input"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightHazardSlow, "Test.Flight.Hazard.WhileSlowedByTheBrake")
bool FFlightHazardSlow::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeBrake());   // top - BrakeDecel * 0.5
	const float Slowed = M.GetSpeed();
	M.OnHazardHit();
	TestNearlyEqual(TEXT("Halved"), M.GetSpeed(), Slowed * 0.5f, 10.f);
	TestTrue(TEXT("Still moving"), M.GetSpeed() > 0.f);
	return true;
}

FLIGHT_TEST(FFlightHazardKeepsMeter, "Test.Flight.Hazard.DoesNotChangeBoostMeter")
bool FFlightHazardKeepsMeter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, MakeInput(true));
	const float Before = M.GetBoostMeter();
	M.OnHazardHit();
	TestNearlyEqual(TEXT("Meter unchanged"), M.GetBoostMeter(), Before, 0.0001f);
	return true;
}

// ---------------------------------------------------------------- steering

FLIGHT_TEST(FFlightSteerChangesHeading, "Test.Flight.Steer.ChangesHeading")
bool FFlightSteerChangesHeading::RunTest(const FString&)
{
	const FVector2D Dirs[] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
	for (const FVector2D& Steer : Dirs)
	{
		FShipFlightModel M;
		Settle(M);
		const FVector Start = M.GetForward();
		Run(M, 0.5f, MakeInput(false, Steer));
		const float Angle = AngleDeg(Start, M.GetForward());
		TestTrue(FString::Printf(TEXT("Heading changed for steer (%g,%g): %f deg"), Steer.X, Steer.Y, Angle), Angle > 5.f);   // T-071: the ramp still gives about 20 deg in 0.5 s
	}
	return true;
}

FLIGHT_TEST(FFlightSteerNone, "Test.Flight.Steer.NoInputKeepsHeading")
bool FFlightSteerNone::RunTest(const FString&)
{
	FShipFlightModel M;
	const FVector Start = M.GetForward();
	Run(M, 5.f, MakeInput());
	TestTrue(TEXT("Heading unchanged"), AngleDeg(Start, M.GetForward()) < 0.01f);
	Run(M, 5.f, MakeBrake());
	TestTrue(TEXT("Heading unchanged while braking"), AngleDeg(Start, M.GetForward()) < 0.01f);
	return true;
}

FLIGHT_TEST(FFlightSteerRate, "Test.Flight.Steer.NeverExceedsTurnRate")
bool FFlightSteerRate::RunTest(const FString&)
{
	// Includes over-range stick values and diagonal input (must not turn faster than TurnRate in total).
	const FVector2D Steers[] = { FVector2D(1, 0), FVector2D(0, 1), FVector2D(1, 1), FVector2D(-1, 1), FVector2D(10, 10), FVector2D(-5, 0) };
	const float Tol = 0.01f;
	for (const FVector2D& Steer : Steers)
	{
		FShipFlightModel M;
		Settle(M);
		const FShipInput In = MakeInput(false, Steer);

		FVector Prev = M.GetForward();
		float Worst = 0.f;
		for (int32 i = 0; i < 120; ++i)
		{
			M.Step(Dt, In);
			Worst = FMath::Max(Worst, AngleDeg(Prev, M.GetForward()));
			Prev = M.GetForward();
		}
		TestTrue(FString::Printf(TEXT("Steer (%g,%g): worst frame turn %f deg > TurnRate*Dt %f"), Steer.X, Steer.Y, Worst, M.TurnRate * Dt),
			Worst <= M.TurnRate * Dt + Tol);

		FShipFlightModel M2;
		Settle(M2);
		const FVector Start = M2.GetForward();
		Run(M2, 1.f, In);
		const float OneSec = AngleDeg(Start, M2.GetForward());
		TestTrue(FString::Printf(TEXT("Steer (%g,%g): turned %f deg in 1 s, TurnRate %f"), Steer.X, Steer.Y, OneSec, M2.TurnRate),
			OneSec <= M2.TurnRate + Tol);
	}
	return true;
}

FLIGHT_TEST(FFlightSteerRateAtAnySpeed, "Test.Flight.Steer.TurnRateIsTheSameBoostingCruisingAndDrifting")
bool FFlightSteerRateAtAnySpeed::RunTest(const FString&)
{
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FShipFlightModel M;
		Settle(M);
		if (Mode == 2) { SlowToDrift(M); }
		const FVector Start = M.GetForward();
		Run(M, 1.f, (Mode == 2 ? MakeBrake(false, FVector2D(1, 0), 1.f) : MakeInput(Mode == 0, FVector2D(1, 0), 1.f)));
		TestTrue(FString::Printf(TEXT("Mode %d: <= TurnRate deg in 1 s"), Mode), AngleDeg(Start, M.GetForward()) <= M.TurnRate + 0.01f);
		TestTrue(FString::Printf(TEXT("Mode %d: and it did turn (the ramp gives at least TurnRate * (1 - RampSec / 2) = about 52 deg of 63)"), Mode), AngleDeg(Start, M.GetForward()) > 0.7f * M.TurnRate);
	}
	return true;
}

FLIGHT_TEST(FFlightSteerUnitForward, "Test.Flight.Steer.ForwardStaysUnitLength")
bool FFlightSteerUnitForward::RunTest(const FString&)
{
	FShipFlightModel M;
	const FShipInput In = MakeInput(false, FVector2D(1, 0.3f), 1.f);
	for (int32 i = 0; i < 1800; ++i)   // 30 s of turning: drift would show up
	{
		M.Step(Dt, In);
	}
	TestTrue(TEXT("Finite"), IsFiniteVec(M.GetForward()));
	TestNearlyEqual(TEXT("Unit length after 30 s of turning"), static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f);
	return true;
}

// ---------------------------------------------------------------- no roll auto-level (Nate: "the ship is doing something that you aren't controlling")

FLIGHT_TEST(FFlightNoAutoLevelRoll, "Test.Flight.Roll.HoldsItsAngleWithNoInput")
bool FFlightNoAutoLevelRoll::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		for (const bool bBraking : { true, false })
		{
			FShipFlightModel M;
			Settle(M);
			// Roll to about 40 degrees: 120 deg/s * (1/3 s).
			Run(M, 1.f / 3.f, MakeInput(false, FVector2D::ZeroVector, Dir));
			const float Rolled = M.GetRollDeg();
			TestTrue(FString::Printf(TEXT("Set up: rolled about 40 deg (%f)"), Rolled), FMath::Abs(Rolled) > 35.f && FMath::Abs(Rolled) < 45.f);
			Run(M, 5.f, bBraking ? MakeBrake() : MakeInput());
			TestTrue(FString::Printf(TEXT("Dir %g brake %d: roll %f after 5 s of no input, was %f"), Dir, bBraking, M.GetRollDeg(), Rolled), FMath::Abs(M.GetRollDeg() - Rolled) < 0.1f);
		}
	}
	return true;
}

FLIGHT_TEST(FFlightNoAutoLevelRollFromSetOrientation, "Test.Flight.Roll.AFortyDegreeBankStaysFortyDegreesForSeconds")
bool FFlightNoAutoLevelRollFromSetOrientation::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.SetOrientation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(40.0)));
	const float Start = M.GetRollDeg();
	for (int32 i = 0; i < 60 * 6; ++i)
	{
		M.Step(Dt, MakeInput());
		if (FMath::Abs(M.GetRollDeg() - Start) > 0.05f)
		{
			AddError(FString::Printf(TEXT("Roll moved from %f to %f at frame %d with no input"), Start, M.GetRollDeg(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightNoAutoLevelWhileSteering, "Test.Flight.Roll.SteeringAndBoostingDoNotLevelItEither")
bool FFlightNoAutoLevelWhileSteering::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.SetOrientation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(40.0)));
	const float Start = M.GetRollDeg();
	// Pitch-only steering rotates about the ship's own right axis, so the bank angle relative to the horizon may shift a little: allow a few degrees.
	Run(M, 0.2f, MakeInput(true, FVector2D(0, 1)));
	Run(M, 3.f, MakeInput(false));
	const float Roll = M.GetRollDeg();
	Run(M, 3.f, MakeInput(false));
	TestTrue(FString::Printf(TEXT("Roll did not move after the input stopped (%f -> %f)"), Roll, M.GetRollDeg()), FMath::Abs(M.GetRollDeg() - Roll) < 0.1f);
	TestTrue(FString::Printf(TEXT("And it never went back to level (start %f, now %f)"), Start, M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) > 20.f);
	return true;
}

FLIGHT_TEST(FFlightLevelOutStillLevels, "Test.Flight.Roll.LevelOutStillReturnsTheShipToFlat")
bool FFlightLevelOutStillLevels::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.SetOrientation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(40.0)));
	Run(M, 1.f, MakeInput());
	TestTrue(TEXT("Set up: still banked after a second"), FMath::Abs(M.GetRollDeg()) > 35.f);
	FShipInput Tap = MakeInput();
	Tap.bLevelOut = true;
	M.Step(Dt, Tap);
	Run(M, 2.f, MakeInput());
	TestTrue(FString::Printf(TEXT("Level Out levelled it (roll %f)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f);
	return true;
}

// ---------------------------------------------------------------- camera FOV

FLIGHT_TEST(FFlightFovTop, "Test.Flight.CameraFOV.TopSpeedIs75")
bool FFlightFovTop::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	TestNearlyEqual(TEXT("FOV at TopSpeed"), M.GetCameraFOV(), 75.f, 0.01f);
	return true;
}

// T-081 (code task T-082, M2 round 4, spec section 5): the FOV follows the ship's ACTUAL speed and is smoothed (critically damped, FOVSmoothSec 0.12 since T-085), with no Extra Crispy snap. The end values are the
// same (75 at and below TopSpeed, 100 at BoostSpeed) once the smoothing has settled. The new behaviour is in CameraSmoothingTests.cpp; the tests below were CHANGED to wait for the smoothing.

FLIGHT_TEST(FFlightFovBoost, "Test.Flight.CameraFOV.MaxBoostIs100")
bool FFlightFovBoost::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispyHoldSec = 10.f;
	Settle(M);
	BoostToMax(M);
	Run(M, 4.f, MakeInput(true));   // T-081: the FOV catches up with the speed over a few FOVSmoothSec
	TestNearlyEqual(TEXT("FOV at BoostSpeed (settled)"), M.GetCameraFOV(), 100.f, 0.1f);
	return true;
}

FLIGHT_TEST(FFlightFovRises, "Test.Flight.CameraFOV.RisesWithSpeedBetweenTopSpeedAndBoostSpeed")
bool FFlightFovRises::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	float Prev = M.GetCameraFOV();
	const FShipInput Boost = MakeInput(true);
	for (int32 i = 0; i < 60; ++i)
	{
		M.Step(Dt, Boost);
		const float Fov = M.GetCameraFOV();
		if (Fov < Prev - 0.001f)
		{
			AddError(FString::Printf(TEXT("FOV fell from %f to %f while speeding up (frame %d)"), Prev, Fov, i));
			break;
		}
		Prev = Fov;
	}
	// T-081: half way, at a steady speed (the FOV is smoothed). The ship flies on at 11000 while the cruise speed is lowered to 5500 and the slow-down switched off: 11000 is half way between 5500 and 16500.
	FShipFlightModel Mid;
	Settle(Mid);
	Mid.BrakeDecel = 1.f;
	Mid.TopSpeed = 5500.f;
	Run(Mid, 4.f, MakeInput());
	TestNearlyEqual(TEXT("FOV half way between top speed and boost speed is half way between 75 and 100"), Mid.GetCameraFOV(), 87.5f, 1.5f);
	return true;
}

FLIGHT_TEST(FFlightFovClampLow, "Test.Flight.CameraFOV.StaysAt75BelowTopSpeed")
bool FFlightFovClampLow::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeBrake());   // top - BrakeDecel * 0.5
	TestNearlyEqual(TEXT("FOV while braking"), M.GetCameraFOV(), 75.f, 0.01f);
	Run(M, 3.f, MakeBrake());
	TestNearlyEqual(TEXT("FOV when drifting"), M.GetCameraFOV(), 75.f, 0.01f);
	Settle(M);
	M.OnHazardHit();
	TestNearlyEqual(TEXT("FOV after a hazard hit slows below top speed"), M.GetCameraFOV(), 75.f, 0.01f);
	return true;
}

FLIGHT_TEST(FFlightFovClampHigh, "Test.Flight.CameraFOV.ClampedAboveBoostSpeed")
bool FFlightFovClampHigh::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispyHoldSec = 10.f;
	Settle(M);
	BoostToMax(M);
	M.BoostSpeed = M.TopSpeed * 1.2f;   // below the speed the ship is flying at
	Run(M, 4.f, MakeInput(true));
	TestNearlyEqual(TEXT("FOV capped at 100 above BoostSpeed"), M.GetCameraFOV(), 100.f, 0.1f);
	return true;
}

// ---------------------------------------------------------------- edge cases

FLIGHT_TEST(FFlightEdgeZeroDt, "Test.Flight.Edge.ZeroDtChangesNothing")
bool FFlightEdgeZeroDt::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeInput(true, FVector2D(1, 0)));
	const float Speed = M.GetSpeed();
	const float Meter = M.GetBoostMeter();
	const FVector Fwd = M.GetForward();

	const FShipInput Inputs[] = { MakeInput(), MakeInput(true), MakeBrake(), MakeInput(false, FVector2D(1, 1), 1.f) };
	for (const FShipInput& In : Inputs)
	{
		M.Step(0.f, In);
	}
	TestEqual(TEXT("Speed"), M.GetSpeed(), Speed);
	TestEqual(TEXT("Meter"), M.GetBoostMeter(), Meter);
	TestTrue(TEXT("Heading"), AngleDeg(Fwd, M.GetForward()) < 1e-3f);
	TestTrue(TEXT("Finite"), FMath::IsFinite(M.GetSpeed()) && IsFiniteVec(M.GetForward()));
	return true;
}

FLIGHT_TEST(FFlightEdgeHugeDt, "Test.Flight.Edge.HugeDtStaysSane")
bool FFlightEdgeHugeDt::RunTest(const FString&)
{
	const float Dts[] = { 1.f, 10.f, 1000.f, 1.0e6f };
	for (const float BigDt : Dts)
	{
		const FString Ctx = FString::Printf(TEXT("Dt=%g"), BigDt);

		{	// Boost: speed capped at BoostSpeed, meter clamped, no NaN.
			FShipFlightModel M;
			M.Step(BigDt, MakeInput(true, FVector2D(1, 1)));
			TestTrue(Ctx + TEXT(" boost: finite"), FMath::IsFinite(M.GetSpeed()) && FMath::IsFinite(M.GetBoostMeter()) && IsFiniteVec(M.GetForward()));
			TestTrue(Ctx + TEXT(" boost: speed in [0, BoostSpeed]"), M.GetSpeed() >= 0.f && M.GetSpeed() <= M.BoostSpeed + 1.f);
			TestTrue(Ctx + TEXT(" boost: meter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
			TestNearlyEqual(Ctx + TEXT(" boost: forward is unit"), static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f);
		}
		{	// Brake: lands on the drift speed, not below.
			FShipFlightModel M;
			M.Step(BigDt, MakeBrake());
			if (BigDt >= 2.f) { TestNearlyEqual(Ctx + TEXT(" brake: speed at the drift speed"), M.GetSpeed(), M.BrakeDriftSpeed, 0.5f); }
			TestTrue(Ctx + TEXT(" brake: speed in [drift, TopSpeed]"), M.GetSpeed() >= M.BrakeDriftSpeed - 0.5f && M.GetSpeed() <= M.TopSpeed);
		}
		{	// Cruise: lands on the top speed, not overshooting.
			FShipFlightModel M;
			SlowToDrift(M);
			M.Step(BigDt, MakeInput());
			if (BigDt >= 2.f) { TestNearlyEqual(Ctx + TEXT(" cruise: speed at top speed"), M.GetSpeed(), M.TopSpeed, 1.f); }
			TestTrue(Ctx + TEXT(" cruise: speed in (0, TopSpeed]"), M.GetSpeed() > 0.f && M.GetSpeed() <= M.TopSpeed + 1.f);
			TestTrue(Ctx + TEXT(" cruise: meter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
		}
	}
	return true;
}

FLIGHT_TEST(FFlightEdgeRepeatedHits, "Test.Flight.Edge.HazardEveryFrameKeepsAMovingShipMoving")
bool FFlightEdgeRepeatedHits::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput In = MakeInput(true, FVector2D(1, 0));
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, In);
		M.OnHazardHit();
		if (!(M.GetSpeed() > 0.f) || !FMath::IsFinite(M.GetSpeed()))
		{
			AddError(FString::Printf(TEXT("Speed %f at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightEdgeHazardWhileStopped, "Test.Flight.Edge.HazardWhileDriftingKeepsItMoving")
bool FFlightEdgeHazardWhileStopped::RunTest(const FString&)
{
	FShipFlightModel M;
	SlowToDrift(M);
	M.OnHazardHit();
	TestTrue(FString::Printf(TEXT("Still moving (%f)"), M.GetSpeed()), M.GetSpeed() >= 100.f - 0.5f && M.GetSpeed() <= M.BrakeDriftSpeed);
	Run(M, 3.f, MakeInput());
	TestNearlyEqual(TEXT("Recovers to cruise"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightEdgeTapping, "Test.Flight.Edge.TappingInputsNeverBreaksLimits")
bool FFlightEdgeTapping::RunTest(const FString&)
{
	// Input toggling every few frames: speed stays within [0, BoostSpeed], meter in 0..1.
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 1800; ++i)
	{
		M.Step(Dt, ((i % 7) != 0 ? MakeInput((i % 2) == 0) : MakeBrake((i % 2) == 0)));
		const float S = M.GetSpeed();
		const float B = M.GetBoostMeter();
		if (S < 0.f || S > M.BoostSpeed + 1.f || B < 0.f || B > 1.f || !FMath::IsFinite(S))
		{
			AddError(FString::Printf(TEXT("Out of range at frame %d: speed %f meter %f"), i, S, B));
			break;
		}
	}
	return true;
}
