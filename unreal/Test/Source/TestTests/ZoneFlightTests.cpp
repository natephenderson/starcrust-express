// T-012 / T-013: pitch clamp and auto-level on FShipFlightModel. Written before the implementation exists.
// T-038 (code task T-039, Design Doc T-037): the 70 degree pitch limit is REMOVED (holding up or down flies a full loop). The four clamp tests below were
// rewritten to assert the opposite (pitch passes vertical, the model stays finite), the MaxPitchDeg default assert was dropped. Full loop tests are in LoopTests.cpp.
// T-024 (M2 playtest): pitch NO LONGER auto-levels (it holds); only roll auto-levels, at 32.5 deg/s (T-032: now 65 deg/s; tests here read AutoLevelRate or only need leveling to happen). Tests below were updated accordingly.
// New API the Programmer must add to FShipFlightModel (see work/T-012/handoff.md):
//   float MaxPitchDeg = 70.f;        // forward never points more than this many degrees above/below the horizon
//   float AutoLevelRate = <gentle>;  // max degrees per second that pitch and roll return to level when there is NO steering and NO roll input
//   float GetPitchDeg() const;       // elevation of GetForward() above the horizontal plane, degrees, nose up positive: asin(Forward.Z)
//   float GetRollDeg() const;        // signed bank angle of the ship's right axis relative to the horizon, degrees (tests use its magnitude)
// "No input" means Steer is zero AND Roll is zero. Boost and airbrake do not count as steering.

#include "Misc/AutomationTest.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"

#define ZONE_FLIGHT_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ZONE_FLIGHT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ZONE_FLIGHT_FLAGS)

using namespace FlightTest;

namespace ZoneFlight
{
	inline float HeadingYawDeg(const FShipFlightModel& M)
	{
		const FVector F = M.GetForward();
		return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(F.Y), static_cast<float>(F.X)));
	}

	inline float YawDelta(float A, float B)
	{
		return FMath::Abs(FMath::UnwindDegrees(A - B));
	}
}
using namespace ZoneFlight;

// ---------------------------------------------------------------- defaults

ZONE_FLIGHT_TEST(FZonePitchDefaults, "Test.Zone.Pitch.DefaultsHaveAGentleAutoLevel")
bool FZonePitchDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestTrue(TEXT("AutoLevelRate > 0"), M.AutoLevelRate > 0.f);
	TestTrue(TEXT("AutoLevelRate is gentler than the turn rate"), M.AutoLevelRate < M.TurnRate);
	TestTrue(TEXT("Starts level: pitch 0"), FMath::Abs(M.GetPitchDeg()) < 0.01f);
	TestTrue(TEXT("Starts level: roll 0"), FMath::Abs(M.GetRollDeg()) < 0.01f);
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchReadout, "Test.Zone.Pitch.GetPitchMatchesForwardElevation")
bool FZonePitchReadout::RunTest(const FString&)
{
	FShipFlightModel M;
	Run(M, 0.3f, MakeInput(false, false, FVector2D(0, 1)));   // nose up ~27 deg
	const float Expected = FMath::RadiansToDegrees(FMath::Asin(static_cast<float>(M.GetForward().Z)));
	TestTrue(FString::Printf(TEXT("GetPitchDeg %f vs asin(Forward.Z) %f"), M.GetPitchDeg(), Expected), FMath::IsNearlyEqual(M.GetPitchDeg(), Expected, 0.05f));
	TestTrue(TEXT("Nose up is positive"), M.GetPitchDeg() > 20.f);

	FShipFlightModel D;
	Run(D, 0.3f, MakeInput(false, false, FVector2D(0, -1)));
	TestTrue(TEXT("Nose down is negative"), D.GetPitchDeg() < -20.f);
	return true;
}

// ---------------------------------------------------------------- pitch clamp

ZONE_FLIGHT_TEST(FZonePitchClampUp, "Test.Zone.Pitch.NoLimitHoldingUpPassesVertical")
bool FZonePitchClampUp::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput In = MakeInput(false, false, FVector2D(0, 1));
	float Max = -1000.f;
	for (int32 i = 0; i < 60 * 10; ++i)   // 10 s of holding up: 900 deg, two and a half loops
	{
		M.Step(Dt, In);
		Max = FMath::Max(Max, M.GetPitchDeg());
		if (!IsFiniteVec(M.GetForward())) { AddError(FString::Printf(TEXT("Forward not finite at frame %d"), i)); return false; }
	}
	TestTrue(FString::Printf(TEXT("Pitch passes 70 deg and reaches vertical (max %f)"), Max), Max > 89.f);
	TestTrue(TEXT("Forward finite and unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetForward().Size()), 1.f, 0.001f));
	TestTrue(TEXT("Orientation stays unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetOrientation().Size()), 1.f, 0.001f));
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchClampDown, "Test.Zone.Pitch.NoLimitHoldingDownPassesVertical")
bool FZonePitchClampDown::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput In = MakeInput(false, false, FVector2D(0, -1));
	float Min = 1000.f;
	for (int32 i = 0; i < 60 * 10; ++i)
	{
		M.Step(Dt, In);
		Min = FMath::Min(Min, M.GetPitchDeg());
	}
	TestTrue(FString::Printf(TEXT("Pitch passes -70 deg and reaches straight down (min %f)"), Min), Min < -89.f);
	TestTrue(TEXT("Forward finite"), IsFiniteVec(M.GetForward()));
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchClampDiagonal, "Test.Zone.Pitch.DiagonalAndOverRangeInputWithRollStaysFiniteForTenSeconds")
bool FZonePitchClampDiagonal::RunTest(const FString&)
{
	const FVector2D Steers[] = { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(0, 10), FVector2D(-5, -5) };
	for (const FVector2D& Steer : Steers)
	{
		FShipFlightModel M;
		Settle(M);
		const FShipInput In = MakeInput(false, false, Steer, 1.f);   // rolling the whole time as well
		for (int32 i = 0; i < 60 * 10; ++i)
		{
			M.Step(Dt, In);
			if (!IsFiniteVec(M.GetForward()) || !FMath::IsFinite(M.GetPitchDeg())) { AddError(FString::Printf(TEXT("Steer (%g,%g): not finite at frame %d"), Steer.X, Steer.Y, i)); break; }
		}
		TestTrue(FString::Printf(TEXT("Steer (%g,%g): orientation unit length"), Steer.X, Steer.Y), FMath::IsNearlyEqual(static_cast<float>(M.GetOrientation().Size()), 1.f, 0.001f));
	}
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchClampStillYaws, "Test.Zone.Pitch.YawStillWorksWhilePitchedUp")
bool FZonePitchClampStillYaws::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeInput(false, false, FVector2D(0, 1)));   // nose up 45 deg
	const FVector Fwd0 = M.GetForward();
	Run(M, 1.f, MakeInput(false, false, FVector2D(1, 0)));
	// Yaw turns the nose about the ship's own up axis, so a pitched ship's nose swings round a cone: it must move a long way.
	TestTrue(FString::Printf(TEXT("Yaw still turns the nose (%f deg)"), AngleDeg(Fwd0, M.GetForward())), AngleDeg(Fwd0, M.GetForward()) > 40.f);
	TestTrue(TEXT("Forward finite"), IsFiniteVec(M.GetForward()));
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchNoEffectBelowClamp, "Test.Zone.Pitch.SmallPitchIsNotAltered")
bool FZonePitchNoEffectBelowClamp::RunTest(const FString&)
{
	// 0.4 s at TurnRate 90 = 36 deg: well inside the clamp, so the heading must match the unclamped rate (within the held-steer tolerance).
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.4f, MakeInput(false, false, FVector2D(0, 1)));
	TestTrue(FString::Printf(TEXT("Pitch %f ~ TurnRate*0.4 = %f"), M.GetPitchDeg(), M.TurnRate * 0.4f), FMath::IsNearlyEqual(M.GetPitchDeg(), M.TurnRate * 0.4f, 1.5f));
	return true;
}

// ---------------------------------------------------------------- auto-level

// T-024: replaces "PitchReturnsToLevelWithNoInput". Pitch must hold: the ship keeps its pitch and direction when the player lets go.
ZONE_FLIGHT_TEST(FZoneAutoLevelPitchUp, "Test.Zone.AutoLevel.PitchHoldsWithNoInput")
bool FZoneAutoLevelPitchUp::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.4f, MakeInput(false, false, FVector2D(0, Dir)));
		const float P0 = M.GetPitchDeg();
		if (!TestTrue(FString::Printf(TEXT("Dir %g: pitched away from level (%f)"), Dir, P0), FMath::Abs(P0) > 20.f)) { continue; }
		const FVector Fwd0 = M.GetForward();

		float MaxDrift = 0.f;
		for (int32 i = 0; i < 60 * 5; ++i)   // 5 s of no input
		{
			M.Step(Dt, MakeInput());
			MaxDrift = FMath::Max(MaxDrift, FMath::Abs(M.GetPitchDeg() - P0));
		}
		TestTrue(FString::Printf(TEXT("Dir %g: pitch held at %f over 5 s (max drift %f deg)"), Dir, P0, MaxDrift), MaxDrift < 0.1f);
		TestTrue(FString::Printf(TEXT("Dir %g: heading unchanged (%f deg)"), Dir, AngleDeg(Fwd0, M.GetForward())), AngleDeg(Fwd0, M.GetForward()) < 0.1f);
	}
	return true;
}

ZONE_FLIGHT_TEST(FZoneAutoLevelRoll, "Test.Zone.AutoLevel.RollReturnsToLevelWithNoInput")
bool FZoneAutoLevelRoll::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.5f, MakeInput(false, false, FVector2D::ZeroVector, Dir));   // ~60 deg of roll
		const float R0 = FMath::Abs(M.GetRollDeg());
		if (!TestTrue(FString::Printf(TEXT("Dir %g: rolled away from level (%f)"), Dir, R0), R0 > 20.f)) { continue; }

		float Prev = R0;
		for (int32 i = 0; i < 60 * 60; ++i)
		{
			M.Step(Dt, MakeInput());
			const float Cur = FMath::Abs(M.GetRollDeg());
			if (Cur > Prev + 0.01f)
			{
				AddError(FString::Printf(TEXT("Dir %g: roll moved away from level at frame %d (%f -> %f)"), Dir, i, Prev, Cur));
				break;
			}
			if (Prev - Cur > M.AutoLevelRate * Dt * 1.1f + 0.01f)
			{
				AddError(FString::Printf(TEXT("Dir %g: roll leveled faster than AutoLevelRate at frame %d"), Dir, i));
				break;
			}
			Prev = Cur;
		}
		TestTrue(FString::Printf(TEXT("Dir %g: roll level after 60 s (%f)"), Dir, Prev), Prev < 0.5f);
	}
	return true;
}

// T-024: was "pitch is level after 60 s". Now roll levels, pitch and heading are kept.
ZONE_FLIGHT_TEST(FZoneAutoLevelKeepsHeading, "Test.Zone.AutoLevel.KeepsHeadingPitchAndSpeed")
bool FZoneAutoLevelKeepsHeading::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.6f, MakeInput(false, false, FVector2D(0.7f, 0.7f), 0.f));   // yaw and pitch away from the start heading
	Run(M, 0.3f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));   // and roll
	TestTrue(TEXT("Pitched up"), M.GetPitchDeg() > 20.f);
	TestTrue(TEXT("Rolled"), FMath::Abs(M.GetRollDeg()) > 20.f);
	const float Yaw0 = HeadingYawDeg(M);
	const float Pitch0 = M.GetPitchDeg();
	const float Speed0 = M.GetSpeed();

	Run(M, 60.f, MakeInput());
	TestTrue(FString::Printf(TEXT("Roll level (%f)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Pitch held (%f -> %f)"), Pitch0, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg() - Pitch0) < 0.1f);
	TestTrue(FString::Printf(TEXT("Heading unchanged by leveling (%f deg)"), YawDelta(Yaw0, HeadingYawDeg(M))), YawDelta(Yaw0, HeadingYawDeg(M)) < 1.f);
	TestTrue(TEXT("Speed unchanged"), FMath::IsNearlyEqual(M.GetSpeed(), Speed0, 1.f));
	return true;
}

ZONE_FLIGHT_TEST(FZoneAutoLevelLevelStaysLevel, "Test.Zone.AutoLevel.LevelShipDoesNotDrift")
bool FZoneAutoLevelLevelStaysLevel::RunTest(const FString&)
{
	FShipFlightModel M;
	const FVector Start = M.GetForward();
	Run(M, 5.f, MakeInput());
	TestTrue(TEXT("Heading unchanged"), AngleDeg(Start, M.GetForward()) < 0.01f);
	TestTrue(TEXT("Pitch 0"), FMath::Abs(M.GetPitchDeg()) < 0.01f);
	TestTrue(TEXT("Roll 0"), FMath::Abs(M.GetRollDeg()) < 0.01f);
	return true;
}

ZONE_FLIGHT_TEST(FZoneAutoLevelNotWhileSteering, "Test.Zone.AutoLevel.DoesNotFightHeldSteering")
bool FZoneAutoLevelNotWhileSteering::RunTest(const FString&)
{
	// Gentle held steer: 0.2 * TurnRate = 18 deg/s. If auto-level were active during steering it would eat into this.
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, MakeInput(false, false, FVector2D(0, 0.2f)));
	const float Expected = 0.2f * M.TurnRate;
	TestTrue(FString::Printf(TEXT("Pitch after 1 s of held steer %f ~ %f"), M.GetPitchDeg(), Expected), M.GetPitchDeg() >= Expected - 1.5f);

	// Held roll is not leveled either (RollRate 120 deg/s, 0.5 s).
	FShipFlightModel R;
	Settle(R);
	Run(R, 0.5f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));
	TestTrue(FString::Printf(TEXT("Roll after 0.5 s of held roll %f ~ %f"), FMath::Abs(R.GetRollDeg()), 0.5f * R.RollRate), FMath::Abs(R.GetRollDeg()) >= 0.5f * R.RollRate - 1.5f);
	return true;
}

// T-024: was about pitch leveling under boost/airbrake. Now the same rule for roll; pitch must still hold.
ZONE_FLIGHT_TEST(FZoneAutoLevelBoostIsNotSteering, "Test.Zone.AutoLevel.BoostAndAirbrakeDoNotBlockRollLeveling")
bool FZoneAutoLevelBoostIsNotSteering::RunTest(const FString&)
{
	for (const bool bBoost : { true, false })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.4f, MakeInput(false, false, FVector2D(0, 1)));
		Run(M, 0.4f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));
		const float R0 = FMath::Abs(M.GetRollDeg());
		const float P0 = M.GetPitchDeg();
		TestTrue(FString::Printf(TEXT("Rolled (%f)"), R0), R0 > 20.f);
		Run(M, 1.f, MakeInput(bBoost, !bBoost));
		const TCHAR* Label = bBoost ? TEXT("Boost") : TEXT("Airbrake");
		TestTrue(FString::Printf(TEXT("%s: roll leveling continues (%f -> %f)"), Label, R0, FMath::Abs(M.GetRollDeg())), FMath::Abs(M.GetRollDeg()) < R0 - 0.5f);
		TestTrue(FString::Printf(TEXT("%s: pitch holds (%f -> %f)"), Label, P0, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg() - P0) < 0.1f);
	}
	return true;
}
