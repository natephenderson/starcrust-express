// Tests for FShipFlightModel (T-007 API). Written before the implementation exists.
// Assumptions are marked ASSUME. Default values come from the T-007 acceptance criteria.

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
	TestEqual(TEXT("CruiseSpeed"), M.CruiseSpeed, 3000.f);
	TestEqual(TEXT("BoostSpeed"), M.BoostSpeed, 5500.f);
	TestEqual(TEXT("AirbrakeSpeed"), M.AirbrakeSpeed, 1500.f);
	TestEqual(TEXT("Accel"), M.Accel, 4000.f);
	TestEqual(TEXT("TurnRate"), M.TurnRate, 90.f);
	// T-032: drain 0.5 -> 0.25/s, refill 0.25 -> 0.10/s (Design Doc: Boost, Extra Crispy and Pepperoni Rings).
	TestEqual(TEXT("BoostDrainPerSec"), M.BoostDrainPerSec, 0.25f);
	TestEqual(TEXT("BoostRefillPerSec"), M.BoostRefillPerSec, 0.10f);
	TestTrue(TEXT("BoostMeter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
	TestTrue(TEXT("Forward is unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f));
	return true;
}

// ---------------------------------------------------------------- cruise

FLIGHT_TEST(FFlightCruiseReached, "Test.Flight.Cruise.ReachedWithNoInput")
bool FFlightCruiseReached::RunTest(const FString&)
{
	FShipFlightModel M;
	Run(M, 10.f, MakeInput());
	TestNearlyEqual(TEXT("Speed after 10 s with no input"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightCruiseStable, "Test.Flight.Cruise.StaysAtCruise")
bool FFlightCruiseStable::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (!FMath::IsNearlyEqual(M.GetSpeed(), M.CruiseSpeed, 1.f))
		{
			AddError(FString::Printf(TEXT("Speed drifted to %f at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightCruiseAlwaysForward, "Test.Flight.Cruise.AlwaysFlyingForward")
bool FFlightCruiseAlwaysForward::RunTest(const FString&)
{
	// The ship never stops: speed stays > 0 on every frame from the start, under any input.
	FShipFlightModel M;
	const FShipInput Inputs[] = { MakeInput(), MakeInput(true), MakeInput(false, true), MakeInput(true, true) };
	for (const FShipInput& In : Inputs)
	{
		for (int32 i = 0; i < 300; ++i)
		{
			M.Step(Dt, In);
			if (M.GetSpeed() <= 0.f)
			{
				AddError(FString::Printf(TEXT("Speed was %f (<= 0) at frame %d"), M.GetSpeed(), i));
				return true;
			}
		}
	}
	return true;
}

// ---------------------------------------------------------------- boost

FLIGHT_TEST(FFlightBoostRaisesSpeed, "Test.Flight.Boost.RaisesSpeedTowardBoostSpeed")
bool FFlightBoostRaisesSpeed::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);

	const float Prev = M.GetSpeed();
	Run(M, 0.25f, Boost);
	TestTrue(TEXT("Speed is above cruise after 0.25 s of boost"), M.GetSpeed() > M.CruiseSpeed + 500.f);
	TestTrue(TEXT("Speed rose"), M.GetSpeed() > Prev);

	// Accel is 4000, so cruise -> boost needs ~0.63 s. Allow up to 1 s.
	Run(M, 0.75f, Boost);
	TestNearlyEqual(TEXT("Speed reaches BoostSpeed within 1 s"), M.GetSpeed(), M.BoostSpeed, 1.f);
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

FLIGHT_TEST(FFlightBoostDrains, "Test.Flight.Boost.DrainsMeter")
bool FFlightBoostDrains::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	TestNearlyEqual(TEXT("Meter is full after settling"), M.GetBoostMeter(), 1.f, 0.001f);

	Run(M, 1.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter after 1 s of boost (0.25/s)"), M.GetBoostMeter(), 0.75f, 0.03f);

	Run(M, 1.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter after 2 s of boost"), M.GetBoostMeter(), 0.5f, 0.03f);
	return true;
}

FLIGHT_TEST(FFlightBoostMeterClamped, "Test.Flight.Boost.MeterStaysInRange")
bool FFlightBoostMeterClamped::RunTest(const FString&)
{
	FShipFlightModel M;
	// Boost 5 s (empties), release 10 s (overfills if unclamped), repeat.
	for (int32 Cycle = 0; Cycle < 2; ++Cycle)
	{
		for (const bool bBoost : { true, false })
		{
			const FShipInput In = MakeInput(bBoost);
			const int32 Frames = bBoost ? 300 : 720;   // 5 s of boost empties it (4 s); 12 s released refills it (10 s from empty)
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

FLIGHT_TEST(FFlightBoostRefills, "Test.Flight.Boost.RefillsWhenReleased")
bool FFlightBoostRefills::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 5.f, MakeInput(true));     // 4 s drains it fully
	TestNearlyEqual(TEXT("Meter empty"), M.GetBoostMeter(), 0.f, 0.03f);

	Run(M, 5.f, MakeInput());
	TestNearlyEqual(TEXT("Meter after 5 s released (0.10/s)"), M.GetBoostMeter(), 0.5f, 0.03f);

	Run(M, 5.f, MakeInput());
	TestNearlyEqual(TEXT("Meter after 10 s released"), M.GetBoostMeter(), 1.f, 0.03f);
	return true;
}

FLIGHT_TEST(FFlightBoostEmpty, "Test.Flight.Boost.NoBoostAtZeroMeter")
bool FFlightBoostEmpty::RunTest(const FString&)
{
	// ASSUME: with the meter empty and boost still held, there is no boost thrust and speed
	// settles back to cruise (not above). A small allowance covers an implementation that lets
	// the refill trickle through while the button is held.
	FShipFlightModel M;
	Settle(M);
	Run(M, 5.f, MakeInput(true));
	TestNearlyEqual(TEXT("Meter empty"), M.GetBoostMeter(), 0.f, 0.03f);

	Run(M, 9.f, MakeInput(true));   // T-032: Extra Crispy may still be holding or easing when the meter runs dry (up to 4 s more)
	TestTrue(TEXT("Speed is back at or near cruise with boost held on an empty meter"), M.GetSpeed() <= M.CruiseSpeed + 250.f);
	TestTrue(TEXT("Speed has not collapsed below cruise"), M.GetSpeed() >= M.CruiseSpeed - 1.f);
	TestTrue(TEXT("Meter never negative"), M.GetBoostMeter() >= 0.f);
	return true;
}

FLIGHT_TEST(FFlightBoostReleaseDecel, "Test.Flight.Boost.ReleaseReturnsToCruise")
bool FFlightBoostReleaseDecel::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	BoostToMax(M);
	TestNearlyEqual(TEXT("At BoostSpeed"), M.GetSpeed(), M.BoostSpeed, 1.f);
	// T-032: reaching 95% of boost speed is Extra Crispy: 2.5 s hold + 1.5 s ease after release (was 3 s of plain decel).
	Run(M, 6.f, MakeInput());
	TestNearlyEqual(TEXT("Back at cruise 6 s after release"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

// ---------------------------------------------------------------- airbrake

FLIGHT_TEST(FFlightAirbrakeLowers, "Test.Flight.Airbrake.LowersSpeedTowardAirbrakeSpeed")
bool FFlightAirbrakeLowers::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Brake = MakeInput(false, true);

	float Prev = M.GetSpeed();
	for (int32 i = 0; i < 60; ++i)
	{
		M.Step(Dt, Brake);
		if (M.GetSpeed() > Prev + 0.01f)
		{
			AddError(FString::Printf(TEXT("Speed rose from %f to %f under airbrake (frame %d)"), Prev, M.GetSpeed(), i));
			break;
		}
		Prev = M.GetSpeed();
	}
	TestTrue(TEXT("Slower than cruise after 1 s"), M.GetSpeed() < M.CruiseSpeed - 100.f);

	Run(M, 3.f, Brake);
	TestNearlyEqual(TEXT("Speed settles at AirbrakeSpeed"), M.GetSpeed(), M.AirbrakeSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAirbrakeFloor, "Test.Flight.Airbrake.NeverBelowAirbrakeSpeed")
bool FFlightAirbrakeFloor::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Brake = MakeInput(false, true);
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, Brake);
		if (M.GetSpeed() < M.AirbrakeSpeed - 1.f)
		{
			AddError(FString::Printf(TEXT("Speed %f below AirbrakeSpeed at frame %d"), M.GetSpeed(), i));
			break;
		}
	}
	return true;
}

FLIGHT_TEST(FFlightAirbrakeRelease, "Test.Flight.Airbrake.ReleaseReturnsToCruise")
bool FFlightAirbrakeRelease::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, MakeInput(false, true));
	Run(M, 3.f, MakeInput());
	TestNearlyEqual(TEXT("Back at cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightAirbrakeNoDrain, "Test.Flight.Airbrake.DoesNotDrainBoostMeter")
bool FFlightAirbrakeNoDrain::RunTest(const FString&)
{
	// ASSUME: airbrake alone costs nothing.
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, MakeInput(false, true));
	TestNearlyEqual(TEXT("Meter still full"), M.GetBoostMeter(), 1.f, 0.001f);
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
		TestNearlyEqual(TEXT("Cruise 3000 -> 1500"), M.GetSpeed(), M.CruiseSpeed * 0.5f, 1.f);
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

FLIGHT_TEST(FFlightHazardNeverZero, "Test.Flight.Hazard.NeverStopsShip")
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
	// And it recovers: the ship keeps flying and returns to cruise.
	Run(M, 10.f, MakeInput());
	TestNearlyEqual(TEXT("Recovers to cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightHazardSlow, "Test.Flight.Hazard.WhileAirbraking")
bool FFlightHazardSlow::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, MakeInput(false, true));   // at 1500
	M.OnHazardHit();
	TestNearlyEqual(TEXT("1500 -> 750"), M.GetSpeed(), 750.f, 1.f);
	TestTrue(TEXT("Still moving"), M.GetSpeed() > 0.f);
	return true;
}

FLIGHT_TEST(FFlightHazardKeepsMeter, "Test.Flight.Hazard.DoesNotChangeBoostMeter")
bool FFlightHazardKeepsMeter::RunTest(const FString&)
{
	// ASSUME: a hazard hit affects speed only.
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
		Run(M, 0.5f, MakeInput(false, false, Steer));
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
		const FShipInput In = MakeInput(false, false, Steer);

		// Per frame.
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

		// Per second: angle between headings 1 s apart (never more than the path length).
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

FLIGHT_TEST(FFlightSteerRateWhileBoosting, "Test.Flight.Steer.TurnRateHoldsWhileBoostingAndBraking")
bool FFlightSteerRateWhileBoosting::RunTest(const FString&)
{
	for (const bool bBoost : { true, false })
	{
		FShipFlightModel M;
		Settle(M);
		const FVector Start = M.GetForward();
		Run(M, 1.f, MakeInput(bBoost, !bBoost, FVector2D(1, 0), 1.f));
		TestTrue(TEXT("<= TurnRate deg in 1 s"), AngleDeg(Start, M.GetForward()) <= M.TurnRate + 0.01f);
	}
	return true;
}

FLIGHT_TEST(FFlightSteerUnitForward, "Test.Flight.Steer.ForwardStaysUnitLength")
bool FFlightSteerUnitForward::RunTest(const FString&)
{
	FShipFlightModel M;
	const FShipInput In = MakeInput(false, false, FVector2D(1, 0.3f), 1.f);
	for (int32 i = 0; i < 1800; ++i)   // 30 s of turning: drift would show up
	{
		M.Step(Dt, In);
	}
	TestTrue(TEXT("Finite"), IsFiniteVec(M.GetForward()));
	TestNearlyEqual(TEXT("Unit length after 30 s of turning"), static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f);
	return true;
}

// ---------------------------------------------------------------- camera FOV

FLIGHT_TEST(FFlightFovCruise, "Test.Flight.CameraFOV.CruiseIs75")
bool FFlightFovCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	TestNearlyEqual(TEXT("FOV at cruise"), M.GetCameraFOV(), 75.f, 0.01f);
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

FLIGHT_TEST(FFlightFovRises, "Test.Flight.CameraFOV.RisesWithSpeedBetweenCruiseAndBoost")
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
	// Mid-way (speed strictly between cruise and boost) must be strictly between 75 and 100.
	FShipFlightModel Mid;
	Settle(Mid);
	const FShipInput B = MakeInput(true);
	for (int32 i = 0; i < 120 && Mid.GetSpeed() < (Mid.CruiseSpeed + Mid.BoostSpeed) * 0.5f; ++i)
	{
		Mid.Step(Dt, B);
	}
	TestTrue(TEXT("FOV mid-boost is between 75 and 100"), Mid.GetCameraFOV() > 76.f && Mid.GetCameraFOV() < 99.f);
	return true;
}

FLIGHT_TEST(FFlightFovClampLow, "Test.Flight.CameraFOV.ClampedBelowCruise")
bool FFlightFovClampLow::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, MakeInput(false, true));   // speed 1500 < cruise
	TestNearlyEqual(TEXT("FOV under airbrake"), M.GetCameraFOV(), 75.f, 0.01f);
	M.OnHazardHit();
	TestNearlyEqual(TEXT("FOV after hazard hit slows below cruise"), M.GetCameraFOV(), 75.f, 0.01f);
	return true;
}

FLIGHT_TEST(FFlightFovClampHigh, "Test.Flight.CameraFOV.ClampedAboveBoostSpeed")
bool FFlightFovClampHigh::RunTest(const FString&)
{
	// ASSUME: FOV is computed from current speed against the CruiseSpeed/BoostSpeed fields, so
	// lowering the public BoostSpeed field while flying at 5500 puts the ship above the range.
	FShipFlightModel M;
	Settle(M);
	BoostToMax(M);
	M.BoostSpeed = 4000.f;
	TestNearlyEqual(TEXT("FOV capped at 100 above BoostSpeed"), M.GetCameraFOV(), 100.f, 0.05f);
	return true;
}

// ---------------------------------------------------------------- edge cases

FLIGHT_TEST(FFlightEdgeZeroDt, "Test.Flight.Edge.ZeroDtChangesNothing")
bool FFlightEdgeZeroDt::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeInput(true, false, FVector2D(1, 0)));
	const float Speed = M.GetSpeed();
	const float Meter = M.GetBoostMeter();
	const FVector Fwd = M.GetForward();

	const FShipInput Inputs[] = { MakeInput(), MakeInput(true), MakeInput(false, true, FVector2D(1, 1), 1.f) };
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
			M.Step(BigDt, MakeInput(true, false, FVector2D(1, 1)));
			TestTrue(Ctx + TEXT(" boost: finite"), FMath::IsFinite(M.GetSpeed()) && FMath::IsFinite(M.GetBoostMeter()) && IsFiniteVec(M.GetForward()));
			TestTrue(Ctx + TEXT(" boost: speed in (0, BoostSpeed]"), M.GetSpeed() > 0.f && M.GetSpeed() <= M.BoostSpeed + 1.f);
			TestTrue(Ctx + TEXT(" boost: meter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
			TestNearlyEqual(Ctx + TEXT(" boost: forward is unit"), static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f);
		}
		{	// Airbrake: lands on AirbrakeSpeed, not below.
			FShipFlightModel M;
			M.Step(BigDt, MakeInput(false, true));
			TestNearlyEqual(Ctx + TEXT(" airbrake: speed at AirbrakeSpeed"), M.GetSpeed(), M.AirbrakeSpeed, 1.f);
		}
		{	// No input: lands on cruise, not overshooting.
			FShipFlightModel M;
			M.Step(BigDt, MakeInput());
			TestNearlyEqual(Ctx + TEXT(" idle: speed at cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
			TestTrue(Ctx + TEXT(" idle: meter in 0..1"), M.GetBoostMeter() >= 0.f && M.GetBoostMeter() <= 1.f);
		}
	}
	return true;
}

FLIGHT_TEST(FFlightEdgeBothHeld, "Test.Flight.Edge.AirbrakeWinsOverBoost")
bool FFlightEdgeBothHeld::RunTest(const FString&)
{
	// ASSUME: when boost and airbrake are held together, airbrake wins: the ship slows toward
	// AirbrakeSpeed and never goes faster than cruise.
	FShipFlightModel M;
	Settle(M);
	const FShipInput Both = MakeInput(true, true);
	for (int32 i = 0; i < 60; ++i)
	{
		M.Step(Dt, Both);
		if (M.GetSpeed() > M.CruiseSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Speed %f above cruise with both held (frame %d)"), M.GetSpeed(), i));
			break;
		}
	}
	Run(M, 3.f, Both);
	TestNearlyEqual(TEXT("Speed at AirbrakeSpeed"), M.GetSpeed(), M.AirbrakeSpeed, 1.f);
	return true;
}

FLIGHT_TEST(FFlightEdgeBothHeldMeter, "Test.Flight.Edge.BothHeldDoesNotDrainMeter")
bool FFlightEdgeBothHeldMeter::RunTest(const FString&)
{
	// ASSUME (follows from "airbrake wins"): ignored boost costs no meter.
	FShipFlightModel M;
	Settle(M);
	Run(M, 2.f, MakeInput(true, true));
	TestNearlyEqual(TEXT("Meter still full"), M.GetBoostMeter(), 1.f, 0.001f);
	return true;
}

FLIGHT_TEST(FFlightEdgeRepeatedHits, "Test.Flight.Edge.HazardEveryFrameKeepsShipMoving")
bool FFlightEdgeRepeatedHits::RunTest(const FString&)
{
	// Interrupted action: hits land while boosting and steering, every frame for 10 s.
	FShipFlightModel M;
	Settle(M);
	const FShipInput In = MakeInput(true, false, FVector2D(1, 0));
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

FLIGHT_TEST(FFlightEdgeBoostTapping, "Test.Flight.Edge.TappingInputsNeverBreaksLimits")
bool FFlightEdgeBoostTapping::RunTest(const FString&)
{
	// Input toggling every frame: speed stays within [AirbrakeSpeed, BoostSpeed], meter in 0..1.
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 1200; ++i)
	{
		M.Step(Dt, MakeInput((i % 2) == 0, (i % 7) == 0));
		const float S = M.GetSpeed();
		const float B = M.GetBoostMeter();
		if (S < M.AirbrakeSpeed - 1.f || S > M.BoostSpeed + 1.f || B < 0.f || B > 1.f)
		{
			AddError(FString::Printf(TEXT("Out of range at frame %d: speed %f meter %f"), i, S, B));
			break;
		}
	}
	return true;
}
