// T-012 / T-013: pitch clamp and auto-level on FShipFlightModel. Written before the implementation exists.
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

ZONE_FLIGHT_TEST(FZonePitchDefaults, "Test.Zone.Pitch.DefaultsAreSeventyAndGentleAutoLevel")
bool FZonePitchDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("MaxPitchDeg"), M.MaxPitchDeg, 70.f);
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

ZONE_FLIGHT_TEST(FZonePitchClampUp, "Test.Zone.Pitch.ClampsAtPlusSeventyHoldingUp")
bool FZonePitchClampUp::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput In = MakeInput(false, false, FVector2D(0, 1));
	float Max = -1000.f;
	for (int32 i = 0; i < 60 * 10; ++i)   // 10 s of holding up: unclamped this would loop 900 deg
	{
		M.Step(Dt, In);
		Max = FMath::Max(Max, M.GetPitchDeg());
	}
	TestTrue(FString::Printf(TEXT("Never above 70 deg (max %f)"), Max), Max <= 70.01f);
	TestTrue(FString::Printf(TEXT("Reaches the clamp (final %f)"), M.GetPitchDeg()), M.GetPitchDeg() >= 69.f);
	TestTrue(TEXT("Forward finite and unit length"), IsFiniteVec(M.GetForward()) && FMath::IsNearlyEqual(static_cast<float>(M.GetForward().Size()), 1.f, 0.001f));
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchClampDown, "Test.Zone.Pitch.ClampsAtMinusSeventyHoldingDown")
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
	TestTrue(FString::Printf(TEXT("Never below -70 deg (min %f)"), Min), Min >= -70.01f);
	TestTrue(FString::Printf(TEXT("Reaches the clamp (final %f)"), M.GetPitchDeg()), M.GetPitchDeg() <= -69.f);
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchClampDiagonal, "Test.Zone.Pitch.ClampHoldsWithDiagonalAndOverRangeInput")
bool FZonePitchClampDiagonal::RunTest(const FString&)
{
	const FVector2D Steers[] = { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(0, 10), FVector2D(-5, -5) };
	for (const FVector2D& Steer : Steers)
	{
		FShipFlightModel M;
		Settle(M);
		const FShipInput In = MakeInput(false, false, Steer, 1.f);   // rolling the whole time as well
		float Worst = 0.f;
		for (int32 i = 0; i < 60 * 10; ++i)
		{
			M.Step(Dt, In);
			Worst = FMath::Max(Worst, FMath::Abs(M.GetPitchDeg()));
		}
		TestTrue(FString::Printf(TEXT("Steer (%g,%g): |pitch| max %f <= 70"), Steer.X, Steer.Y, Worst), Worst <= 70.01f);
		TestTrue(FString::Printf(TEXT("Steer (%g,%g): forward finite"), Steer.X, Steer.Y), IsFiniteVec(M.GetForward()));
	}
	return true;
}

ZONE_FLIGHT_TEST(FZonePitchClampStillYaws, "Test.Zone.Pitch.YawStillWorksAtTheClamp")
bool FZonePitchClampStillYaws::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 5.f, MakeInput(false, false, FVector2D(0, 1)));   // pinned at +70
	const float Yaw0 = HeadingYawDeg(M);
	Run(M, 1.f, MakeInput(false, false, FVector2D(1, 0)));
	TestTrue(FString::Printf(TEXT("Heading turned (%f deg)"), YawDelta(Yaw0, HeadingYawDeg(M))), YawDelta(Yaw0, HeadingYawDeg(M)) > 5.f);
	TestTrue(FString::Printf(TEXT("Still within the clamp (%f)"), M.GetPitchDeg()), M.GetPitchDeg() <= 70.01f);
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

ZONE_FLIGHT_TEST(FZoneAutoLevelPitchUp, "Test.Zone.AutoLevel.PitchReturnsToLevelWithNoInput")
bool FZoneAutoLevelPitchUp::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.4f, MakeInput(false, false, FVector2D(0, Dir)));
		const float P0 = FMath::Abs(M.GetPitchDeg());
		if (!TestTrue(FString::Printf(TEXT("Dir %g: pitched away from level (%f)"), Dir, P0), P0 > 20.f)) { continue; }

		// Never moves away from level, never faster than AutoLevelRate.
		float Prev = P0;
		float AtOneSec = P0;
		for (int32 i = 0; i < 60 * 60; ++i)
		{
			M.Step(Dt, MakeInput());
			const float Cur = FMath::Abs(M.GetPitchDeg());
			if (Cur > Prev + 0.01f)
			{
				AddError(FString::Printf(TEXT("Dir %g: pitch moved away from level at frame %d (%f -> %f)"), Dir, i, Prev, Cur));
				break;
			}
			if (Prev - Cur > M.AutoLevelRate * Dt * 1.1f + 0.01f)
			{
				AddError(FString::Printf(TEXT("Dir %g: leveled faster than AutoLevelRate at frame %d (%f deg in one frame, rate %f)"), Dir, i, Prev - Cur, M.AutoLevelRate));
				break;
			}
			Prev = Cur;
			if (i == 59) { AtOneSec = Cur; }
		}
		TestTrue(FString::Printf(TEXT("Dir %g: leveled some within 1 s (%f -> %f)"), Dir, P0, AtOneSec), AtOneSec < P0 - 0.5f);
		TestTrue(FString::Printf(TEXT("Dir %g: level after 60 s (%f)"), Dir, Prev), Prev < 0.5f);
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

ZONE_FLIGHT_TEST(FZoneAutoLevelKeepsHeading, "Test.Zone.AutoLevel.KeepsHeadingAndSpeed")
bool FZoneAutoLevelKeepsHeading::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.6f, MakeInput(false, false, FVector2D(0.7f, 0.7f)));   // yaw and pitch away from the start heading
	TestTrue(TEXT("Pitched up"), M.GetPitchDeg() > 20.f);
	const float Yaw0 = HeadingYawDeg(M);
	const float Speed0 = M.GetSpeed();

	Run(M, 60.f, MakeInput());
	TestTrue(FString::Printf(TEXT("Level (pitch %f)"), M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg()) < 0.5f);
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

ZONE_FLIGHT_TEST(FZoneAutoLevelBoostIsNotSteering, "Test.Zone.AutoLevel.BoostAndAirbrakeDoNotBlockLeveling")
bool FZoneAutoLevelBoostIsNotSteering::RunTest(const FString&)
{
	for (const bool bBoost : { true, false })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.4f, MakeInput(false, false, FVector2D(0, 1)));
		const float P0 = M.GetPitchDeg();
		Run(M, 1.f, MakeInput(bBoost, !bBoost));
		TestTrue(FString::Printf(TEXT("%s: leveling continues (%f -> %f)"), bBoost ? TEXT("Boost") : TEXT("Airbrake"), P0, M.GetPitchDeg()), M.GetPitchDeg() < P0 - 0.5f);
	}
	return true;
}
