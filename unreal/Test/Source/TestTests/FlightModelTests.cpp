// Tests for FShipFlightModel. Originally T-007; rewritten for T-041 (code task T-042), Nate's T-039 playtest changes (work/T-040/spec.md).
//
// NEW / CHANGED API the Programmer must provide (names chosen by QA):
//   FShipInput::bAccelerate              bool. Accelerate held (L2/LT past 30 percent, Left Ctrl). FShipInput::bAirbrake is REMOVED.
//   FShipFlightModel::TopSpeed           float 5500 (replaces CruiseSpeed, which is REMOVED). The throttle top speed.
//   FShipFlightModel::BoostSpeed         float 8250 (was 5500).
//   FShipFlightModel::Accel              float 4000 (unchanged): used to speed up toward the target.
//   FShipFlightModel::AutobrakeDecel     float 4000 (TUNE, new): deceleration when not accelerating and not boosting. The speed floor is exactly 0.
//   FShipFlightModel::BoostDrainPerSec   0.125 (was 0.25).   FShipFlightModel::BoostRefillPerSec 0.05 (was 0.10).   BoostReuseThreshold stays 0.25.
//   REMOVED from the model: AirbrakeSpeed, AutoLevelRate, ThrustBurstSec, ThrustBurstPeakSpeed, ThrustCooldownSec, GetThrustLevel(), IsThrustOnCooldown().
//   A fresh FShipFlightModel starts with Speed == TopSpeed (the ship spawns already flying; with Accelerate held it simply stays there).
//   MinSpeedAfterHazard (100) stays: a hazard hit never takes a moving ship below 100 cm/s. A ship that is already at 0 stays at 0.
//
// Behaviour pinned here (the Extra Crispy, boost meter, thruster and level tests are in their own files):
//   target speed = BoostSpeed while boosting (needs meter, not locked out); else TopSpeed while Accelerate is held; else 0 (autobrake).
//   Boost does NOT need Accelerate. Steering, roll and pitch work at any speed, including 0.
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
	TestEqual(TEXT("TopSpeed"), M.TopSpeed, 5500.f);
	TestEqual(TEXT("BoostSpeed"), M.BoostSpeed, 8250.f);
	TestEqual(TEXT("Accel"), M.Accel, 4000.f);
	TestEqual(TEXT("AutobrakeDecel"), M.AutobrakeDecel, 4000.f);
	TestEqual(TEXT("TurnRate"), M.TurnRate, 90.f);
	TestEqual(TEXT("BoostDrainPerSec"), M.BoostDrainPerSec, 0.125f);
	TestEqual(TEXT("BoostRefillPerSec"), M.BoostRefillPerSec, 0.05f);
	TestEqual(TEXT("BoostReuseThreshold"), M.BoostReuseThreshold, 0.25f);
	TestEqual(TEXT("A fresh ship is already flying at TopSpeed"), M.GetSpeed(), M.TopSpeed);
	TestTrue(TEXT("BoostMeter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
	TestTrue(TEXT("Forward is unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f));
	return true;
}

// ---------------------------------------------------------------- accelerate

FLIGHT_TEST(FFlightAccelRises, "Test.Flight.Accelerate.SpeedRisesToTopSpeedAtAccel")
bool FFlightAccelRises::RunTest(const FString&)
{
	FShipFlightModel M;
	Stop(M);
	TestEqual(TEXT("Standing still"), M.GetSpeed(), 0.f);
	Run(M, 0.5f, MakeInput());
	TestNearlyEqual(TEXT("0.5 s at Accel 4000"), M.GetSpeed(), 2000.f, 5.f);
	Run(M, 0.5f, MakeInput());
	TestNearlyEqual(TEXT("1.0 s at Accel 4000"), M.GetSpeed(), 4000.f, 5.f);
	Run(M, 0.5f, MakeInput());
	TestNearlyEqual(TEXT("1.5 s: reached the top speed"), M.GetSpeed(), 5500.f, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAccelNeverExceeds, "Test.Flight.Accelerate.NeverExceedsTopSpeedWithoutBoost")
bool FFlightAccelNeverExceeds::RunTest(const FString&)
{
	FShipFlightModel M;
	Stop(M);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.GetSpeed() > M.TopSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Speed %f above TopSpeed at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	TestNearlyEqual(TEXT("Holding Accelerate stays at TopSpeed"), M.GetSpeed(), 5500.f, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAccelStays, "Test.Flight.Accelerate.HoldingItKeepsTopSpeedIndefinitely")
bool FFlightAccelStays::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (!FMath::IsNearlyEqual(M.GetSpeed(), 5500.f, 1.f))
		{
			AddError(FString::Printf(TEXT("Speed drifted to %f at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightAccelNoMeter, "Test.Flight.Accelerate.CostsNoBoostMeter")
bool FFlightAccelNoMeter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 5.f, MakeInput());
	TestNearlyEqual(TEXT("Meter still full"), M.GetBoostMeter(), 1.f, 0.001f);
	return true;
}

// ---------------------------------------------------------------- autobrake

FLIGHT_TEST(FFlightAutobrakeDecel, "Test.Flight.Autobrake.ReleasedSlowsAtFourThousandPerSecondToZero")
bool FFlightAutobrakeDecel::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	float Prev = M.GetSpeed();
	Run(M, 0.5f, Coast());
	TestNearlyEqual(TEXT("0.5 s after release: 5500 - 2000"), M.GetSpeed(), 3500.f, 5.f);
	Prev = M.GetSpeed();
	Run(M, 0.5f, Coast());
	TestNearlyEqual(TEXT("1.0 s after release: 5500 - 4000"), M.GetSpeed(), 1500.f, 5.f);
	TestTrue(TEXT("Falling"), M.GetSpeed() < Prev);
	Run(M, 0.5f, Coast());
	TestEqual(TEXT("1.5 s after release: stopped"), M.GetSpeed(), 0.f);
	return true;
}

FLIGHT_TEST(FFlightAutobrakeStays, "Test.Flight.Autobrake.StaysAtZeroAndNeverGoesNegative")
bool FFlightAutobrakeStays::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 60 * 10; ++i)
	{
		M.Step(Dt, Coast());
		if (M.GetSpeed() < 0.f || !FMath::IsFinite(M.GetSpeed()))
		{
			AddError(FString::Printf(TEXT("Speed %f at frame %d"), M.GetSpeed(), i));
			return true;
		}
		if (i > 120 && M.GetSpeed() != 0.f)
		{
			AddError(FString::Printf(TEXT("Not at rest %f at frame %d"), M.GetSpeed(), i));
			return true;
		}
	}
	TestEqual(TEXT("Hovering"), M.GetSpeed(), 0.f);
	return true;
}

FLIGHT_TEST(FFlightAutobrakeMonotonic, "Test.Flight.Autobrake.SpeedOnlyFallsAfterRelease")
bool FFlightAutobrakeMonotonic::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	float Prev = M.GetSpeed();
	for (int32 i = 0; i < 120; ++i)
	{
		M.Step(Dt, Coast());
		if (M.GetSpeed() > Prev + 0.01f)
		{
			AddError(FString::Printf(TEXT("Speed rose %f -> %f (frame %d)"), Prev, M.GetSpeed(), i));
			break;
		}
		Prev = M.GetSpeed();
	}
	return true;
}

FLIGHT_TEST(FFlightAutobrakeReaccel, "Test.Flight.Autobrake.PressingAccelerateAgainMidBrakeSpeedsUpFromWhereItIs")
bool FFlightAutobrakeReaccel::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, Coast());   // 3500
	Run(M, 0.25f, MakeInput());   // + 1000
	TestNearlyEqual(TEXT("3500 + 1000"), M.GetSpeed(), 4500.f, 10.f);
	return true;
}

FLIGHT_TEST(FFlightAutobrakeNoMeter, "Test.Flight.Autobrake.DoesNotTouchTheBoostMeterOtherThanRefilling")
bool FFlightAutobrakeNoMeter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, Coast());
	TestNearlyEqual(TEXT("Meter still full"), M.GetBoostMeter(), 1.f, 0.001f);
	return true;
}

FLIGHT_TEST(FFlightStoppedCanSteer, "Test.Flight.Autobrake.AtZeroSpeedTheShipStillSteersRollsAndPitches")
bool FFlightStoppedCanSteer::RunTest(const FString&)
{
	const FVector2D Dirs[] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
	for (const FVector2D& Steer : Dirs)
	{
		FShipFlightModel M;
		Stop(M);
		TestEqual(TEXT("Stopped"), M.GetSpeed(), 0.f);
		const FVector Start = M.GetForward();
		Run(M, 0.5f, MakeInput(false, false, Steer));
		TestEqual(TEXT("Still at 0 (no Accelerate)"), M.GetSpeed(), 0.f);
		const float Angle = AngleDeg(Start, M.GetForward());
		TestTrue(FString::Printf(TEXT("Heading changed for steer (%g,%g) at 0 speed: %f deg"), Steer.X, Steer.Y, Angle), Angle > 40.f);
	}
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Stop(M);
		const float Roll0 = M.GetRollDeg();
		Run(M, 0.5f, MakeInput(false, false, FVector2D::ZeroVector, Dir));
		TestTrue(FString::Printf(TEXT("Roll input %g at 0 speed rolled the ship (%f -> %f)"), Dir, Roll0, M.GetRollDeg()), FMath::Abs(M.GetRollDeg() - Roll0) > 40.f);
		TestEqual(TEXT("Still at 0"), M.GetSpeed(), 0.f);
	}
	return true;
}

FLIGHT_TEST(FFlightStoppedBarrelRolls, "Test.Flight.Autobrake.AtZeroSpeedABarrelRollStillWorks")
bool FFlightStoppedBarrelRolls::RunTest(const FString&)
{
	FShipFlightModel M;
	Stop(M);
	FShipInput Press = MakeInput(false, false, FVector2D(1, 0));
	Press.bThruster = true;
	M.Step(Dt, Press);
	TestTrue(TEXT("Barrel rolling at 0 speed"), M.IsBarrelRolling());
	TestTrue(FString::Printf(TEXT("Slides sideways (%s)"), *M.GetManeuverVelocity().ToString()), M.GetManeuverVelocity().SizeSquared() > 1.0);
	return true;
}

// ---------------------------------------------------------------- boost

FLIGHT_TEST(FFlightBoostRaisesSpeed, "Test.Flight.Boost.RaisesSpeedFromTopSpeedToBoostSpeedAt8250")
bool FFlightBoostRaisesSpeed::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);
	Run(M, 0.25f, Boost);
	TestNearlyEqual(TEXT("0.25 s of boost: 5500 + 1000"), M.GetSpeed(), 6500.f, 10.f);
	Run(M, 0.75f, Boost);
	TestNearlyEqual(TEXT("Speed reaches BoostSpeed within 1 s"), M.GetSpeed(), 8250.f, 1.f);
	return true;
}

FLIGHT_TEST(FFlightBoostNoAccelerate, "Test.Flight.Boost.WorksWithoutAccelerateHeld")
bool FFlightBoostNoAccelerate::RunTest(const FString&)
{
	FShipFlightModel M;
	Stop(M);
	const FShipInput Boost = MakeInput(true, false);
	Run(M, 0.5f, Boost);
	TestNearlyEqual(TEXT("Boost alone from a standstill, 0.5 s"), M.GetSpeed(), 2000.f, 10.f);
	Run(M, 2.f, Boost);
	TestNearlyEqual(TEXT("Boost alone reaches 8250"), M.GetSpeed(), 8250.f, 1.f);
	TestTrue(TEXT("Meter drains while boosting alone"), M.GetBoostMeter() < 0.75f);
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
			const FShipInput In = MakeInput(bBoost, false);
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

FLIGHT_TEST(FFlightBoostReleaseDecelAccel, "Test.Flight.Boost.ReleaseWhileAcceleratingReturnsToTopSpeed")
bool FFlightBoostReleaseDecelAccel::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;   // plain boost, no Extra Crispy hold
	Settle(M);
	BoostToMax(M);
	TestNearlyEqual(TEXT("At BoostSpeed"), M.GetSpeed(), 8250.f, 1.f);
	Run(M, 3.f, MakeInput());
	TestNearlyEqual(TEXT("Back at TopSpeed with Accelerate held"), M.GetSpeed(), 5500.f, 1.f);
	return true;
}

FLIGHT_TEST(FFlightBoostReleaseDecelCoast, "Test.Flight.Boost.ReleaseWithoutAccelerateBrakesToAStop")
bool FFlightBoostReleaseDecelCoast::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;
	Settle(M);
	BoostToMax(M);
	Run(M, 1.f, Coast());
	TestTrue(FString::Printf(TEXT("Slowing (%f)"), M.GetSpeed()), M.GetSpeed() < 8250.f - 3000.f);
	Run(M, 3.f, Coast());
	TestEqual(TEXT("Stopped"), M.GetSpeed(), 0.f);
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
		TestNearlyEqual(TEXT("Top speed 5500 -> 2750"), M.GetSpeed(), M.TopSpeed * 0.5f, 1.f);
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
	TestNearlyEqual(TEXT("Recovers to top speed with Accelerate held"), M.GetSpeed(), M.TopSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightHazardSlow, "Test.Flight.Hazard.WhileSlowedByAutobrake")
bool FFlightHazardSlow::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, Coast());   // 3500
	M.OnHazardHit();
	TestNearlyEqual(TEXT("3500 -> 1750"), M.GetSpeed(), 1750.f, 10.f);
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
		Run(M, 0.5f, MakeInput(false, true, Steer));
		const float Angle = AngleDeg(Start, M.GetForward());
		TestTrue(FString::Printf(TEXT("Heading changed for steer (%g,%g): %f deg"), Steer.X, Steer.Y, Angle), Angle > 5.f);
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
	Run(M, 5.f, Coast());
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
		const FShipInput In = MakeInput(false, true, Steer);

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

FLIGHT_TEST(FFlightSteerRateAtAnySpeed, "Test.Flight.Steer.TurnRateIsTheSameBoostingAcceleratingAndStopped")
bool FFlightSteerRateAtAnySpeed::RunTest(const FString&)
{
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FShipFlightModel M;
		Settle(M);
		if (Mode == 2) { Stop(M); }
		const FVector Start = M.GetForward();
		Run(M, 1.f, MakeInput(Mode == 0, Mode == 1, FVector2D(1, 0), 1.f));
		TestTrue(FString::Printf(TEXT("Mode %d: <= TurnRate deg in 1 s"), Mode), AngleDeg(Start, M.GetForward()) <= M.TurnRate + 0.01f);
		TestTrue(FString::Printf(TEXT("Mode %d: and it did turn"), Mode), AngleDeg(Start, M.GetForward()) > 30.f);
	}
	return true;
}

FLIGHT_TEST(FFlightSteerUnitForward, "Test.Flight.Steer.ForwardStaysUnitLength")
bool FFlightSteerUnitForward::RunTest(const FString&)
{
	FShipFlightModel M;
	const FShipInput In = MakeInput(false, true, FVector2D(1, 0.3f), 1.f);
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
		for (const bool bAccelerating : { true, false })
		{
			FShipFlightModel M;
			Settle(M);
			// Roll to about 40 degrees: 120 deg/s * (1/3 s).
			Run(M, 1.f / 3.f, MakeInput(false, bAccelerating, FVector2D::ZeroVector, Dir));
			const float Rolled = M.GetRollDeg();
			TestTrue(FString::Printf(TEXT("Set up: rolled about 40 deg (%f)"), Rolled), FMath::Abs(Rolled) > 35.f && FMath::Abs(Rolled) < 45.f);
			Run(M, 5.f, MakeInput(false, bAccelerating));
			TestTrue(FString::Printf(TEXT("Dir %g accel %d: roll %f after 5 s of no input, was %f"), Dir, bAccelerating, M.GetRollDeg(), Rolled), FMath::Abs(M.GetRollDeg() - Rolled) < 0.1f);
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
	Run(M, 0.2f, MakeInput(true, true, FVector2D(0, 1)));
	Run(M, 3.f, MakeInput(false, false));
	const float Roll = M.GetRollDeg();
	Run(M, 3.f, MakeInput(false, true));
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

FLIGHT_TEST(FFlightFovBoost, "Test.Flight.CameraFOV.MaxBoostIs100")
bool FFlightFovBoost::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	BoostToMax(M);
	TestNearlyEqual(TEXT("FOV at BoostSpeed"), M.GetCameraFOV(), 100.f, 0.05f);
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
	FShipFlightModel Mid;
	Mid.ExtraCrispySpeedFraction = 2.f;
	Settle(Mid);
	const FShipInput B = MakeInput(true);
	for (int32 i = 0; i < 120 && Mid.GetSpeed() < (Mid.TopSpeed + Mid.BoostSpeed) * 0.5f; ++i)
	{
		Mid.Step(Dt, B);
	}
	TestNearlyEqual(TEXT("FOV half way between top speed and boost speed is half way between 75 and 100"), Mid.GetCameraFOV(), 87.5f, 1.5f);
	return true;
}

FLIGHT_TEST(FFlightFovClampLow, "Test.Flight.CameraFOV.StaysAt75BelowTopSpeed")
bool FFlightFovClampLow::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, Coast());   // 3500
	TestNearlyEqual(TEXT("FOV while braking"), M.GetCameraFOV(), 75.f, 0.01f);
	Run(M, 3.f, Coast());
	TestNearlyEqual(TEXT("FOV when stopped"), M.GetCameraFOV(), 75.f, 0.01f);
	Settle(M);
	M.OnHazardHit();
	TestNearlyEqual(TEXT("FOV after a hazard hit slows below top speed"), M.GetCameraFOV(), 75.f, 0.01f);
	return true;
}

FLIGHT_TEST(FFlightFovClampHigh, "Test.Flight.CameraFOV.ClampedAboveBoostSpeed")
bool FFlightFovClampHigh::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	BoostToMax(M);
	M.BoostSpeed = 7000.f;
	TestNearlyEqual(TEXT("FOV capped at 100 above BoostSpeed"), M.GetCameraFOV(), 100.f, 0.05f);
	return true;
}

// ---------------------------------------------------------------- edge cases

FLIGHT_TEST(FFlightEdgeZeroDt, "Test.Flight.Edge.ZeroDtChangesNothing")
bool FFlightEdgeZeroDt::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeInput(true, true, FVector2D(1, 0)));
	const float Speed = M.GetSpeed();
	const float Meter = M.GetBoostMeter();
	const FVector Fwd = M.GetForward();

	const FShipInput Inputs[] = { MakeInput(), MakeInput(true), Coast(), MakeInput(false, true, FVector2D(1, 1), 1.f) };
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
			M.Step(BigDt, MakeInput(true, true, FVector2D(1, 1)));
			TestTrue(Ctx + TEXT(" boost: finite"), FMath::IsFinite(M.GetSpeed()) && FMath::IsFinite(M.GetBoostMeter()) && IsFiniteVec(M.GetForward()));
			TestTrue(Ctx + TEXT(" boost: speed in [0, BoostSpeed]"), M.GetSpeed() >= 0.f && M.GetSpeed() <= M.BoostSpeed + 1.f);
			TestTrue(Ctx + TEXT(" boost: meter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
			TestNearlyEqual(Ctx + TEXT(" boost: forward is unit"), static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f);
		}
		{	// Autobrake: lands on 0, not below.
			FShipFlightModel M;
			M.Step(BigDt, Coast());
			if (BigDt >= 2.f) { TestEqual(Ctx + TEXT(" coast: speed at 0"), M.GetSpeed(), 0.f); }
			TestTrue(Ctx + TEXT(" coast: speed in [0, TopSpeed]"), M.GetSpeed() >= 0.f && M.GetSpeed() <= M.TopSpeed);
		}
		{	// Accelerate: lands on the top speed, not overshooting.
			FShipFlightModel M;
			Stop(M);
			M.Step(BigDt, MakeInput());
			if (BigDt >= 2.f) { TestNearlyEqual(Ctx + TEXT(" accelerate: speed at top speed"), M.GetSpeed(), M.TopSpeed, 1.f); }
			TestTrue(Ctx + TEXT(" accelerate: speed in (0, TopSpeed]"), M.GetSpeed() > 0.f && M.GetSpeed() <= M.TopSpeed + 1.f);
			TestTrue(Ctx + TEXT(" accelerate: meter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
		}
	}
	return true;
}

FLIGHT_TEST(FFlightEdgeRepeatedHits, "Test.Flight.Edge.HazardEveryFrameKeepsAMovingShipMoving")
bool FFlightEdgeRepeatedHits::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput In = MakeInput(true, true, FVector2D(1, 0));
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

FLIGHT_TEST(FFlightEdgeHazardWhileStopped, "Test.Flight.Edge.HazardWhileStoppedKeepsItStopped")
bool FFlightEdgeHazardWhileStopped::RunTest(const FString&)
{
	FShipFlightModel M;
	Stop(M);
	M.OnHazardHit();
	TestEqual(TEXT("Still 0"), M.GetSpeed(), 0.f);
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
		M.Step(Dt, MakeInput((i % 2) == 0, (i % 7) != 0));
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
