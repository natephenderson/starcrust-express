// T-071 (code task T-072): M2 round 2, section 2 "Weighty handling" (work/T-069/m2_round2_spec.md). Nate: "Ship handling feels too responsive and arcade-y, the flight
// should feel more weighty and realistic to make it harder to navigate the traffic and the tunnel." Written before the code exists.
//
// Behaviour pinned (all values TUNE):
//   1. Turn inertia: yaw and pitch rates RAMP toward the stick target at a finite angular acceleration (full rate in about TurnRampSec = 0.35 s) and ramp down the same
//      way: letting go of the stick does not stop the nose at once.
//   2. Momentum: the VELOCITY DIRECTION lags the nose, blending toward it with a time constant VelocityLagSec = 0.3 s. The ship drifts wide in a turn and keeps
//      carrying sideways after the stick is released, until the velocity catches up with the nose.
//   3. Top yaw and pitch rates are 70 percent of the old: TurnRate 90 -> 63 deg/s. SharpTurnMultiplier 1.75 and the barrel roll (and roll rate 120 deg/s) are unchanged.
//
// API the Programmer provides (QA's names):
//   FShipFlightModel::TurnRate            63.f    (was 90)
//   FShipFlightModel::TurnRampSec         0.35f   Seconds for the yaw / pitch rate to go from 0 to TurnRate (a constant angular acceleration of TurnRate / TurnRampSec
//                                                 deg/s^2, used both to ramp up and down). TurnRampSec <= 0 switches the ramp off (the old instant response): the other
//                                                 test files use that through FlightTest::Snappy(M). Dt <= 0 must not advance the ramp.
//   FShipFlightModel::VelocityLagSec      0.3f    Time constant (s) of the velocity direction following the nose. <= 0 switches the lag off (velocity direction == nose).
//   FVector FShipFlightModel::GetVelocityDirection() const   Unit vector the ship is MOVING along (the nose direction is GetForward()). Starts equal to GetForward().
//   FVector FShipFlightModel::GetVelocity() const            GetVelocityDirection() * GetSpeed() + GetManeuverVelocity().
//   SetOrientation(...) also snaps the velocity direction to the new nose (a teleport or a setup call has no momentum).
//   ACrustBucketPawn::TurnRate (63), TurnRampSec (0.35) and VelocityLagSec (0.3), UPROPERTY(EditAnywhere), copied into the flight model at BeginPlay like TurnRate.
//   The pawn MOVES along GetVelocityDirection() * Speed (+ maneuver velocity); its actor rotation is the nose.
// Not specified, so not tested: whether the ramp time scales with the stick deflection or the sharp turn target (only the steady rates are checked for those), what
// the wall bounce or Level Out do to the velocity direction, and the feel (the Director playtests whether it is weighty enough).

#include <limits>
#include "Misc/AutomationTest.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"

#define WEIGHTY_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define WEIGHTY_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, WEIGHTY_FLAGS)

using namespace FlightTest;

namespace WeightyT
{
	/** Heading of a horizontal-ish vector, degrees (right turn = positive, as the ship yaws from +X toward +Y). */
	inline float HeadingDeg(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(V.Y), static_cast<float>(V.X))); }
	inline float YawStep(const FVector& A, const FVector& B) { return FMath::UnwindDegrees(HeadingDeg(B) - HeadingDeg(A)); }

	/** Yaw rate (deg/s, right positive) of the nose for each of Frames frames of a held input. */
	inline TArray<float> YawRates(FShipFlightModel& M, const FShipInput& In, int32 Frames)
	{
		TArray<float> R;
		for (int32 i = 0; i < Frames; ++i)
		{
			const FVector Prev = M.GetForward();
			M.Step(Dt, In);
			R.Add(YawStep(Prev, M.GetForward()) / Dt);
		}
		return R;
	}

	/** Pitch rate (deg/s, nose up positive) for each of Frames frames of a held input. */
	inline TArray<float> PitchRates(FShipFlightModel& M, const FShipInput& In, int32 Frames)
	{
		TArray<float> R;
		for (int32 i = 0; i < Frames; ++i)
		{
			const float Prev = M.GetPitchDeg();
			M.Step(Dt, In);
			R.Add((M.GetPitchDeg() - Prev) / Dt);
		}
		return R;
	}

	inline FShipInput SteerIn(float X, float Y) { return MakeInput(false, FVector2D(X, Y)); }

	/** Seconds until the (signed, direction-corrected) rate first reaches Fraction of Full, or -1. */
	inline float TimeToRate(const TArray<float>& Rates, float Sign, float Full, float Fraction)
	{
		for (int32 i = 0; i < Rates.Num(); ++i)
		{
			if (Rates[i] * Sign >= Full * Fraction) { return (i + 1) * Dt; }
		}
		return -1.f;
	}
}
using namespace WeightyT;

// ---------------------------------------------------------------- defaults

WEIGHTY_TEST(FWeightyDefaults, "Test.Weighty.Defaults.SeventyPercentTurnRateRampAndLag")
bool FWeightyDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestNearlyEqual(TEXT("TurnRate is 70 percent of the old 90 deg/s"), M.TurnRate, 63.f, 0.01f);
	TestEqual(TEXT("TurnRampSec (full rate in about 0.35 s)"), M.TurnRampSec, 0.35f);
	TestEqual(TEXT("VelocityLagSec (0.3 s time constant)"), M.VelocityLagSec, 0.3f);
	TestEqual(TEXT("Sharp turn multiplier is unchanged"), M.SharpTurnMultiplier, 1.75f);
	TestEqual(TEXT("Roll rate is unchanged"), M.RollRate, 120.f);
	TestEqual(TEXT("Barrel roll time is unchanged"), M.BarrelRollSec, 0.6f);
	TestEqual(TEXT("Barrel roll cooldown is unchanged"), M.BarrelRollCooldownSec, 0.6f);

	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestNearlyEqual(TEXT("Pawn TurnRate"), P->TurnRate, 63.f, 0.01f);
	TestEqual(TEXT("Pawn TurnRampSec"), P->TurnRampSec, 0.35f);
	TestEqual(TEXT("Pawn VelocityLagSec"), P->VelocityLagSec, 0.3f);
	return true;
}

WEIGHTY_TEST(FWeightyFreshVelocity, "Test.Weighty.Velocity.AFreshShipMovesAlongItsNoseAndKeepsDoingSoFlyingStraight")
bool FWeightyFreshVelocity::RunTest(const FString&)
{
	FShipFlightModel M;
	TestTrue(TEXT("Velocity direction starts at the nose"), AngleDeg(M.GetVelocityDirection(), M.GetForward()) < 0.001f);
	TestNearlyEqual(TEXT("Unit length"), static_cast<float>(M.GetVelocityDirection().Size()), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("GetVelocity is direction * speed"), static_cast<float>(M.GetVelocity().Size()), M.GetSpeed(), 0.5f);
	Run(M, 5.f, MakeInput(true));
	TestTrue(TEXT("Flying straight (boosting, braking) the two stay together"), AngleDeg(M.GetVelocityDirection(), M.GetForward()) < 0.001f);
	Run(M, 2.f, MakeBrake());
	TestTrue(TEXT("Braking too"), AngleDeg(M.GetVelocityDirection(), M.GetForward()) < 0.001f);
	return true;
}

// ---------------------------------------------------------------- turn inertia: ramp up

WEIGHTY_TEST(FWeightyYawRampsUp, "Test.Weighty.Yaw.TheRateRampsUpToTurnRateInAboutAThirdOfASecond")
bool FWeightyYawRampsUp::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		const TArray<float> R = YawRates(M, SteerIn(Dir, 0.f), 60);
		const FString L = FString::Printf(TEXT("Dir %g: "), Dir);
		TestTrue(FString::Printf(TEXT("%sthe first frame is a fraction of full rate, not full (%f of %f deg/s)"), *L, R[0] * Dir, M.TurnRate), R[0] * Dir > 0.f && R[0] * Dir < 0.3f * M.TurnRate);
		bool bMonotonic = true;
		float Max = 0.f;
		for (int32 i = 0; i < R.Num(); ++i)
		{
			if (i > 0 && R[i] * Dir < R[i - 1] * Dir - 0.05f) { bMonotonic = false; }
			Max = FMath::Max(Max, R[i] * Dir);
		}
		TestTrue(*(L + TEXT("the rate only rises while the stick is held")), bMonotonic);
		TestTrue(FString::Printf(TEXT("%sthe rate never exceeds TurnRate (max %f)"), *L, Max), Max <= M.TurnRate + 0.1f);
		const float Reached = TimeToRate(R, Dir, M.TurnRate, 0.98f);
		TestTrue(FString::Printf(TEXT("%sfull rate after about 0.35 s (%f s)"), *L, Reached), Reached >= 0.28f && Reached <= 0.45f);
		TestNearlyEqual(*(L + TEXT("steady rate is TurnRate")), R.Last() * Dir, M.TurnRate, 0.5f);
		TestTrue(FString::Printf(TEXT("%shalf way through the ramp it is about half of full (%f)"), *L, R[10] * Dir), R[10] * Dir > 0.3f * M.TurnRate && R[10] * Dir < 0.7f * M.TurnRate);
	}
	return true;
}

WEIGHTY_TEST(FWeightyPitchRampsUp, "Test.Weighty.Pitch.TheRateRampsUpToTurnRateInAboutAThirdOfASecond")
bool FWeightyPitchRampsUp::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		const TArray<float> R = PitchRates(M, SteerIn(0.f, Dir), 45);   // 0.75 s: well short of 90 degrees of pitch
		const FString L = FString::Printf(TEXT("Dir %g: "), Dir);
		TestTrue(FString::Printf(TEXT("%sthe first frame is a fraction of full rate (%f)"), *L, R[0] * Dir), R[0] * Dir > 0.f && R[0] * Dir < 0.3f * M.TurnRate);
		const float Reached = TimeToRate(R, Dir, M.TurnRate, 0.98f);
		TestTrue(FString::Printf(TEXT("%sfull rate after about 0.35 s (%f s)"), *L, Reached), Reached >= 0.28f && Reached <= 0.45f);
		TestNearlyEqual(*(L + TEXT("steady rate is TurnRate")), R.Last() * Dir, M.TurnRate, 0.5f);
	}
	return true;
}

WEIGHTY_TEST(FWeightyYawAngle, "Test.Weighty.Yaw.HalfASecondOfFullStickTurnsWellUnderTheOldInstantAngle")
bool FWeightyYawAngle::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FVector Start = M.GetForward();
	Run(M, 0.5f, SteerIn(1.f, 0.f));
	const float Half = AngleDeg(Start, M.GetForward());
	const float Expected = RampedTurnDeg(M.TurnRate, M.TurnRampSec, 0.5f);   // 63 * (0.5 - 0.175) = 20.5
	TestNearlyEqual(TEXT("0.5 s: TurnRate * (0.5 - ramp / 2)"), Half, Expected, 2.5f);
	TestTrue(FString::Printf(TEXT("Well under the instant angle TurnRate * 0.5 = %f (got %f)"), M.TurnRate * 0.5f, Half), Half < 0.8f * M.TurnRate * 0.5f);
	Run(M, 0.5f, SteerIn(1.f, 0.f));
	TestNearlyEqual(TEXT("1.0 s: TurnRate * (1.0 - ramp / 2)"), AngleDeg(Start, M.GetForward()), RampedTurnDeg(M.TurnRate, M.TurnRampSec, 1.f), 3.f);
	return true;
}

WEIGHTY_TEST(FWeightyTopRateIsSeventyPercent, "Test.Weighty.Yaw.TheSteadyRateIs63NotTheOld90")
bool FWeightyTopRateIsSeventyPercent::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const float Rate = SteadyTurnRate(M, SteerIn(1.f, 0.f));
	TestNearlyEqual(TEXT("Yaw rate with the stick held"), Rate, 63.f, 0.8f);
	FShipFlightModel P;
	Settle(P);
	TestNearlyEqual(TEXT("Pitch rate with the stick held"), SteadyTurnRate(P, SteerIn(0.f, 1.f), 0.6f, 0.2f), 63.f, 0.8f);
	FShipFlightModel D;
	Settle(D);
	const float Diagonal = SteadyTurnRate(D, SteerIn(1.f, 1.f), 0.6f, 0.2f);
	TestTrue(FString::Printf(TEXT("A diagonal stick does not turn faster than TurnRate (%f)"), Diagonal), Diagonal <= 63.f + 0.8f);
	return true;
}

WEIGHTY_TEST(FWeightyHalfStick, "Test.Weighty.Yaw.AHalfStickSettlesAtHalfTheRate")
bool FWeightyHalfStick::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	TestNearlyEqual(TEXT("Half stick, steady"), SteadyTurnRate(M, SteerIn(0.5f, 0.f)), 0.5f * M.TurnRate, 1.f);
	FShipFlightModel Q;
	Settle(Q);
	TestNearlyEqual(TEXT("A quarter stick, steady"), SteadyTurnRate(Q, SteerIn(0.f, 0.25f), 0.8f, 0.2f), 0.25f * Q.TurnRate, 1.f);
	return true;
}

WEIGHTY_TEST(FWeightySharpTurn, "Test.Weighty.Yaw.SharpTurnStillTurnsOnePointSevenFiveTimesFasterAndStillRamps")
bool FWeightySharpTurn::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	FShipInput In = SteerIn(1.f, 0.f);
	In.bSharpTurnRight = true;
	const TArray<float> R = YawRates(M, In, 90);
	TestTrue(FString::Printf(TEXT("The first frame is not the full sharp rate (%f of %f)"), R[0], 1.75f * M.TurnRate), R[0] < 0.5f * 1.75f * M.TurnRate);
	TestNearlyEqual(TEXT("Steady sharp rate is 1.75 x TurnRate"), R.Last(), 1.75f * M.TurnRate, 1.5f);
	FShipFlightModel L;
	Settle(L);
	FShipInput InL = SteerIn(-1.f, 0.f);
	InL.bSharpTurnLeft = true;
	TestNearlyEqual(TEXT("Steady sharp rate to the left"), SteadyTurnRate(L, InL, 1.5f, 0.2f), 1.75f * L.TurnRate, 1.5f);
	return true;
}

// ---------------------------------------------------------------- turn inertia: ramp down and interruptions

WEIGHTY_TEST(FWeightyYawRampsDown, "Test.Weighty.Yaw.LettingGoOfTheStickDoesNotStopTheNoseAtOnce")
bool FWeightyYawRampsDown::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 1.f, SteerIn(Dir, 0.f));
		const FString L = FString::Printf(TEXT("Dir %g: "), Dir);
		const FVector AtRelease = M.GetForward();
		const TArray<float> R = YawRates(M, MakeInput(), 60);
		TestTrue(FString::Printf(TEXT("%sthe first frame after release still turns at close to full rate (%f of %f)"), *L, R[0] * Dir, M.TurnRate), R[0] * Dir > 0.7f * M.TurnRate);
		bool bFalling = true;
		for (int32 i = 1; i < R.Num(); ++i) { if (R[i] * Dir > R[i - 1] * Dir + 0.05f) { bFalling = false; } }
		TestTrue(*(L + TEXT("the rate only falls once the stick is released")), bFalling);
		float MostReversed = 0.f;
		for (const float Rate : R) { MostReversed = FMath::Min(MostReversed, Rate * Dir); }
		TestTrue(FString::Printf(TEXT("%sit never reverses by itself (%f)"), *L, MostReversed), MostReversed > -0.05f);
		const float Coast = AngleDeg(AtRelease, M.GetForward());
		TestTrue(FString::Printf(TEXT("%sthe nose coasts on by about TurnRate * ramp / 2 = %f deg (got %f)"), *L, 0.5f * M.TurnRate * M.TurnRampSec, Coast), Coast > 6.f && Coast < 16.f);
		TestTrue(FString::Printf(TEXT("%sand has stopped within 0.6 s of release (frame 37: %f deg/s)"), *L, R[36]), FMath::Abs(R[36]) < 0.05f);
		const FVector Rest = M.GetForward();
		Run(M, 2.f, MakeInput());
		TestTrue(*(L + TEXT("with no input it stays put")), AngleDeg(Rest, M.GetForward()) < 0.01f);
	}
	return true;
}

WEIGHTY_TEST(FWeightyPitchRampsDown, "Test.Weighty.Pitch.LettingGoOfTheStickDoesNotStopTheNoseAtOnceButPitchStillHolds")
bool FWeightyPitchRampsDown::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.6f, SteerIn(0.f, Dir));
		const float AtRelease = M.GetPitchDeg();
		const TArray<float> R = PitchRates(M, MakeInput(), 60);
		const FString L = FString::Printf(TEXT("Dir %g: "), Dir);
		TestTrue(FString::Printf(TEXT("%sstill pitching right after release (%f deg/s)"), *L, R[0] * Dir), R[0] * Dir > 0.7f * M.TurnRate);
		TestTrue(FString::Printf(TEXT("%sit coasts a few degrees (%f)"), *L, (M.GetPitchDeg() - AtRelease) * Dir), (M.GetPitchDeg() - AtRelease) * Dir > 6.f && (M.GetPitchDeg() - AtRelease) * Dir < 16.f);
		const float Rest = M.GetPitchDeg();
		Run(M, 3.f, MakeInput());
		TestTrue(*(L + TEXT("then the attitude holds as before")), FMath::Abs(M.GetPitchDeg() - Rest) < 0.05f);
	}
	return true;
}

WEIGHTY_TEST(FWeightyReversal, "Test.Weighty.Yaw.ReversingTheStickPassesThroughZeroGradually")
bool FWeightyReversal::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, SteerIn(1.f, 0.f));
	const TArray<float> R = YawRates(M, SteerIn(-1.f, 0.f), 90);
	TestTrue(FString::Printf(TEXT("The frame after the flick the nose is still turning right (%f deg/s)"), R[0]), R[0] > 0.6f * M.TurnRate);
	const float ToFullLeft = TimeToRate(R, -1.f, M.TurnRate, 0.98f);
	TestTrue(FString::Printf(TEXT("Getting from full right to full left takes about two ramps (%f s)"), ToFullLeft), ToFullLeft >= 0.5f && ToFullLeft <= 1.0f);
	TestNearlyEqual(TEXT("It ends at full rate left"), R.Last(), -M.TurnRate, 0.5f);
	return true;
}

WEIGHTY_TEST(FWeightyTap, "Test.Weighty.Yaw.AShortTapOfTheStickOnlyNudgesTheNose")
bool FWeightyTap::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FVector Start = M.GetForward();
	Run(M, 0.1f, SteerIn(1.f, 0.f));
	Run(M, 1.5f, MakeInput());
	const float Total = AngleDeg(Start, M.GetForward());
	TestTrue(FString::Printf(TEXT("A 0.1 s tap does turn the ship (%f deg)"), Total), Total > 0.5f);
	TestTrue(FString::Printf(TEXT("...but far less than the instant TurnRate * 0.1 = %f deg (%f)"), M.TurnRate * 0.1f, Total), Total < 0.6f * M.TurnRate * 0.1f);
	return true;
}

WEIGHTY_TEST(FWeightyFlicking, "Test.Weighty.Yaw.FlickingTheStickBackAndForthBarelyMovesTheShip")
bool FWeightyFlicking::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const float Start = HeadingDeg(M.GetForward());
	float MaxExcursion = 0.f;
	for (int32 i = 0; i < 120; ++i)   // 2 s, the stick changes sign every 0.1 s (the first half-period is 0.05 s so the swing is centred on the start heading)
	{
		M.Step(Dt, SteerIn((((i + 3) / 6) % 2) == 0 ? 1.f : -1.f, 0.f));
		MaxExcursion = FMath::Max(MaxExcursion, FMath::Abs(FMath::UnwindDegrees(HeadingDeg(M.GetForward()) - Start)));
	}
	TestTrue(FString::Printf(TEXT("The heading stays within a couple of degrees (%f); an instant ship swings 3 deg each way and keeps going wherever it started"), MaxExcursion), MaxExcursion < 2.f);
	return true;
}

WEIGHTY_TEST(FWeightyAnySpeed, "Test.Weighty.Yaw.TheRampIsTheSameBoostingCruisingAndDrifting")
bool FWeightyAnySpeed::RunTest(const FString&)
{
	float First[3] = { 0.f, 0.f, 0.f };
	float Final[3] = { 0.f, 0.f, 0.f };
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FShipFlightModel M;
		Settle(M);
		if (Mode == 2) { SlowToDrift(M); }
		const FShipInput In = Mode == 2 ? MakeBrake(false, FVector2D(1, 0)) : MakeInput(Mode == 0, FVector2D(1, 0));
		const TArray<float> R = YawRates(M, In, 60);
		First[Mode] = R[5];
		Final[Mode] = R.Last();
	}
	TestNearlyEqual(TEXT("Same ramp boosting and cruising"), First[0], First[1], 0.5f);
	TestNearlyEqual(TEXT("Same ramp drifting and cruising"), First[2], First[1], 0.5f);
	TestNearlyEqual(TEXT("Same steady rate boosting"), Final[0], 63.f, 0.8f);
	TestNearlyEqual(TEXT("Same steady rate drifting"), Final[2], 63.f, 0.8f);
	return true;
}

WEIGHTY_TEST(FWeightyRollUnchanged, "Test.Weighty.Roll.TheManualRollIsStillInstantAtRollRate")
bool FWeightyRollUnchanged::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.1f, MakeInput(false, FVector2D::ZeroVector, 1.f));
	TestNearlyEqual(TEXT("0.1 s of roll input: RollRate * 0.1 = 12 deg, no ramp"), FMath::Abs(M.GetRollDeg()), 12.f, 0.6f);
	return true;
}

// ---------------------------------------------------------------- the ramp and the edge cases

WEIGHTY_TEST(FWeightySwitchOff, "Test.Weighty.Edge.ZeroRampAndZeroLagGiveTheOldInstantResponse")
bool FWeightySwitchOff::RunTest(const FString&)
{
	FShipFlightModel M;
	Snappy(M);
	Settle(M);
	const FVector Prev = M.GetForward();
	M.Step(Dt, SteerIn(1.f, 0.f));
	TestNearlyEqual(TEXT("The first frame turns the full TurnRate * Dt"), AngleDeg(Prev, M.GetForward()), M.TurnRate * Dt, 0.01f);
	Run(M, 1.f, SteerIn(1.f, 0.f));
	TestTrue(TEXT("Velocity is the nose with the lag off"), AngleDeg(M.GetVelocityDirection(), M.GetForward()) < 0.001f);
	const FVector Rest = M.GetForward();
	M.Step(Dt, MakeInput());
	TestTrue(TEXT("With the ramp off it stops the moment the stick is released"), AngleDeg(Rest, M.GetForward()) < 0.001f);
	return true;
}

WEIGHTY_TEST(FWeightyZeroDt, "Test.Weighty.Edge.ADtOfZeroDoesNotAdvanceTheRampOrTheLag")
bool FWeightyZeroDt::RunTest(const FString&)
{
	FShipFlightModel A;
	FShipFlightModel B;
	Settle(A);
	Settle(B);
	for (int32 i = 0; i < 30; ++i)
	{
		A.Step(Dt, SteerIn(1.f, 0.f));
		B.Step(Dt, SteerIn(1.f, 0.f));
		B.Step(0.f, SteerIn(1.f, 0.f));   // must change nothing
		B.Step(-1.f, MakeInput());         // nor a negative one
	}
	TestTrue(FString::Printf(TEXT("Nose identical (%f deg apart)"), AngleDeg(A.GetForward(), B.GetForward())), AngleDeg(A.GetForward(), B.GetForward()) < 0.001f);
	TestTrue(FString::Printf(TEXT("Velocity identical (%f deg apart)"), AngleDeg(A.GetVelocityDirection(), B.GetVelocityDirection())), AngleDeg(A.GetVelocityDirection(), B.GetVelocityDirection()) < 0.001f);
	return true;
}

WEIGHTY_TEST(FWeightyHugeDt, "Test.Weighty.Edge.HugeAndNonsenseInputsStayFiniteAndUnit")
bool FWeightyHugeDt::RunTest(const FString&)
{
	for (const float BigDt : { 1.f, 10.f, 1000.f, 1.0e6f })
	{
		FShipFlightModel M;
		M.Step(BigDt, SteerIn(1.f, 0.5f));
		M.Step(BigDt, MakeInput());
		TestTrue(FString::Printf(TEXT("Dt %g: finite"), BigDt), IsFiniteVec(M.GetForward()) && IsFiniteVec(M.GetVelocityDirection()) && IsFiniteVec(M.GetVelocity()));
		TestNearlyEqual(FString::Printf(TEXT("Dt %g: nose is unit"), BigDt), static_cast<float>(M.GetForward().Size()), 1.f, 1e-3f);
		TestNearlyEqual(FString::Printf(TEXT("Dt %g: velocity direction is unit"), BigDt), static_cast<float>(M.GetVelocityDirection().Size()), 1.f, 1e-3f);
	}
	// A NaN stick for one frame must not poison the ramp.
	FShipFlightModel N;
	Settle(N);
	N.Step(Dt, SteerIn(std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()));
	Run(N, 1.f, SteerIn(1.f, 0.f));
	TestTrue(TEXT("Finite after a NaN stick"), IsFiniteVec(N.GetForward()) && IsFiniteVec(N.GetVelocityDirection()));
	TestNearlyEqual(TEXT("And it steers normally again"), SteadyTurnRate(N, SteerIn(1.f, 0.f), 0.5f, 0.2f), N.TurnRate, 0.8f);
	return true;
}

// ---------------------------------------------------------------- momentum: the velocity lags the nose

WEIGHTY_TEST(FWeightyVelocityLags, "Test.Weighty.Velocity.InATurnTheShipMovesLessFarRoundThanTheNoseIsPointing")
bool FWeightyVelocityLags::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		const float Start = HeadingDeg(M.GetForward());
		Run(M, 0.6f, SteerIn(Dir, 0.f));
		const float Nose = FMath::UnwindDegrees(HeadingDeg(M.GetForward()) - Start) * Dir;
		const float Vel = FMath::UnwindDegrees(HeadingDeg(M.GetVelocityDirection()) - Start) * Dir;
		const FString L = FString::Printf(TEXT("Dir %g: nose %f, velocity %f deg round: "), Dir, Nose, Vel);
		TestTrue(L + TEXT("the velocity has started to turn (same way)"), Vel > 1.f);
		TestTrue(L + TEXT("but trails the nose by several degrees"), Nose - Vel > 4.f);
		TestTrue(L + TEXT("and is not behind the start heading"), Vel > 0.f && Vel < Nose);
		TestNearlyEqual(*(L + TEXT("its length is the speed")), static_cast<float>(M.GetVelocity().Size()), M.GetSpeed(), 1.f);
	}
	return true;
}

WEIGHTY_TEST(FWeightySteadyLag, "Test.Weighty.Velocity.InASteadyTurnTheLagIsTurnRateTimesTheTimeConstant")
bool FWeightySteadyLag::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 2.5f, SteerIn(1.f, 0.f));
	const float Lag = FMath::UnwindDegrees(HeadingDeg(M.GetForward()) - HeadingDeg(M.GetVelocityDirection()));
	const float Expected = M.TurnRate * M.VelocityLagSec;   // 63 deg/s * 0.3 s = 18.9 deg
	TestTrue(FString::Printf(TEXT("Lag %f deg is about TurnRate * VelocityLagSec = %f"), Lag, Expected), Lag > 0.75f * Expected && Lag < 1.25f * Expected);
	FShipFlightModel S;
	Settle(S);
	FShipInput In = SteerIn(1.f, 0.f);
	In.bSharpTurnRight = true;
	Run(S, 2.5f, In);
	const float SharpLag = FMath::UnwindDegrees(HeadingDeg(S.GetForward()) - HeadingDeg(S.GetVelocityDirection()));
	TestTrue(FString::Printf(TEXT("A sharp turn drags further behind (%f deg, more than %f)"), SharpLag, Lag), SharpLag > Lag + 5.f);
	return true;
}

WEIGHTY_TEST(FWeightyMomentumCarries, "Test.Weighty.Velocity.AfterLettingGoTheShipKeepsDriftingTowardTheNoseUntilItCatchesUp")
bool FWeightyMomentumCarries::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const float Start = HeadingDeg(M.GetForward());
	Run(M, 1.f, SteerIn(1.f, 0.f));
	Run(M, 0.6f, MakeInput());   // the nose has come to rest
	const float Nose = FMath::UnwindDegrees(HeadingDeg(M.GetForward()) - Start);
	const float Vel0 = FMath::UnwindDegrees(HeadingDeg(M.GetVelocityDirection()) - Start);
	const float Lag0 = Nose - Vel0;
	TestTrue(FString::Printf(TEXT("With the stick released the nose is at rest but the ship is still moving less far round (lag %f deg)"), Lag0), Lag0 > 1.f);
	Run(M, M.VelocityLagSec, MakeInput());
	const float Lag1 = Nose - FMath::UnwindDegrees(HeadingDeg(M.GetVelocityDirection()) - Start);
	TestTrue(FString::Printf(TEXT("One time constant later the lag has fallen to about 37 percent (%f of %f)"), Lag1, Lag0), Lag1 > 0.25f * Lag0 && Lag1 < 0.5f * Lag0);
	TestTrue(TEXT("The heading it moves along keeps swinging toward the nose, never past it"), Lag1 > 0.f && Lag1 < Lag0);
	Run(M, 5.f * M.VelocityLagSec, MakeInput());
	TestTrue(FString::Printf(TEXT("Five time constants later it moves along the nose (%f deg)"), AngleDeg(M.GetVelocityDirection(), M.GetForward())), AngleDeg(M.GetVelocityDirection(), M.GetForward()) < 0.5f);
	return true;
}

WEIGHTY_TEST(FWeightyDriftsWide, "Test.Weighty.Velocity.TheShipDriftsWideOfTheLineAShipWithoutMomentumWouldTake")
bool FWeightyDriftsWide::RunTest(const FString&)
{
	// Same stick for 1.5 s, once with the real lag and once with the lag switched off (the ramp is the same in both). The lagged ship ends up on the outside of the turn.
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel Lag;
		FShipFlightModel Free;
		Free.VelocityLagSec = 0.f;
		Settle(Lag);
		Settle(Free);
		FVector PosLag = FVector::ZeroVector;
		FVector PosFree = FVector::ZeroVector;
		for (int32 i = 0; i < 90; ++i)
		{
			Lag.Step(Dt, SteerIn(Dir, 0.f));
			Free.Step(Dt, SteerIn(Dir, 0.f));
			PosLag += Lag.GetVelocity() * Dt;
			PosFree += Free.GetVelocity() * Dt;
		}
		const float Wide = static_cast<float>((PosFree.Y - PosLag.Y) * Dir);   // the lagged ship has gone less far toward the turn
		TestTrue(FString::Printf(TEXT("Dir %g: the lagged ship is %f cm wide of the unlagged line (at least 5 m)"), Dir, Wide), Wide > 500.f);
		TestTrue(FString::Printf(TEXT("Dir %g: and has gone further down the original heading (%f vs %f)"), Dir, PosLag.X, PosFree.X), PosLag.X > PosFree.X);
	}
	return true;
}

// T-085 (round 5): the barrel roll is an impulse in the momentum vector now (RollImpulseTests.cpp); this test keeps the identity for flight WITHOUT a roll: velocity = direction * speed + the thrust.
WEIGHTY_TEST(FWeightyVelocityWithManeuver, "Test.Weighty.Velocity.TheVelocityIsTheDirectionTimesTheSpeedPlusTheThrust")
bool FWeightyVelocityWithManeuver::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, SteerIn(1.f, 0.f));   // some momentum first
	FShipInput Press = MakeInput();
	Press.bThruster = true;
	Press.Steer = FVector2D(0.0, 1.0);   // A + stick up: a held thrust up
	for (int32 i = 0; i < 30; ++i)
	{
		M.Step(Dt, Press);
		const FVector Expected = M.GetVelocityDirection() * M.GetSpeed() + M.GetManeuverVelocity();
		if (!M.GetVelocity().Equals(Expected, 1.0))
		{
			AddError(FString::Printf(TEXT("Frame %d: velocity %s, expected direction * speed + maneuver %s"), i, *M.GetVelocity().ToString(), *Expected.ToString()));
			break;
		}
	}
	TestTrue(TEXT("The thrust is on"), M.GetThrustSpeed() > 3000.f);
	TestTrue(TEXT("It adds vertical velocity"), M.GetManeuverVelocity().SizeSquared() > 1.0);
	return true;
}

WEIGHTY_TEST(FWeightySetOrientationSnaps, "Test.Weighty.Velocity.SetOrientationHasNoMomentum")
bool FWeightySetOrientationSnaps::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 1.f, SteerIn(1.f, 0.f));
	TestTrue(TEXT("Set up: there is lag"), AngleDeg(M.GetVelocityDirection(), M.GetForward()) > 5.f);
	M.SetOrientation(FQuat(FVector::UpVector, FMath::DegreesToRadians(135.0)));
	TestTrue(TEXT("A set orientation (teleport, spawn, retry) moves along the new nose at once"), AngleDeg(M.GetVelocityDirection(), M.GetForward()) < 0.01f);
	return true;
}

// ---------------------------------------------------------------- the pawn

namespace WeightyT
{
	inline ACrustBucketPawn* SpawnPawn(FQaTestWorld& W, float Ramp, float Lag, float Rate = 63.f)
	{
		return W.SpawnWith<ACrustBucketPawn>([Ramp, Lag, Rate](ACrustBucketPawn* P)
		{
			P->TurnRampSec = Ramp;
			P->VelocityLagSec = Lag;
			P->TurnRate = Rate;
		});
	}
}

WEIGHTY_TEST(FWeightyPawnMovesAlongVelocity, "Test.Weighty.Pawn.TheShipFliesAlongItsVelocityNotItsNose")
bool FWeightyPawnMovesAlongVelocity::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = SpawnPawn(W, 0.35f, 0.3f);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.1f);
	P->SetDebugInput(MakeInput(false, FVector2D(1, 0)));
	W.Tick(0.8f);
	FVector Before = P->GetActorLocation();
	W.Tick(1.f / 60.f);
	const FVector Moved = (P->GetActorLocation() - Before).GetSafeNormal();
	const FVector Nose = P->GetFlightModel().GetForward();
	const FVector Vel = P->GetFlightModel().GetVelocityDirection();
	TestTrue(FString::Printf(TEXT("The last step went along the velocity direction (%f deg off)"), AngleDeg(Moved, Vel)), AngleDeg(Moved, Vel) < 1.5f);
	TestTrue(FString::Printf(TEXT("...which is several degrees off the nose (%f)"), AngleDeg(Moved, Nose)), AngleDeg(Moved, Nose) > 5.f);
	TestTrue(FString::Printf(TEXT("The actor itself faces the nose (%f deg off)"), AngleDeg(P->GetActorForwardVector(), Nose)), AngleDeg(P->GetActorForwardVector(), Nose) < 0.5f);
	TestNearlyEqual(TEXT("Still at cruise speed"), static_cast<float>((P->GetActorLocation() - Before).Size() * 60.0), P->GetFlightModel().GetSpeed(), 200.f);
	return true;
}

WEIGHTY_TEST(FWeightyPawnTunables, "Test.Weighty.Pawn.TheTunablesReachTheFlightModelAtBeginPlay")
bool FWeightyPawnTunables::RunTest(const FString&)
{
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ACrustBucketPawn* P = SpawnPawn(W, 0.f, 0.f, 40.f);   // instant, no lag, a slow turn rate
		if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
		W.Tick(0.1f);
		P->SetDebugInput(MakeInput(false, FVector2D(1, 0)));
		const FVector Fwd0 = P->GetFlightModel().GetForward();
		W.Tick(1.f / 60.f);
		TestNearlyEqual(TEXT("No ramp: the first frame turns TurnRate * Dt (TurnRate 40)"), AngleDeg(Fwd0, P->GetFlightModel().GetForward()), 40.f / 60.f, 0.02f);
		W.Tick(0.5f);
		TestTrue(TEXT("No lag: the pawn moves along the nose"), AngleDeg(P->GetFlightModel().GetVelocityDirection(), P->GetFlightModel().GetForward()) < 0.001f);
	}
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ACrustBucketPawn* P = SpawnPawn(W, 0.7f, 0.6f);   // twice as sluggish
		if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
		W.Tick(0.1f);
		P->SetDebugInput(MakeInput(false, FVector2D(1, 0)));
		const FVector Fwd0 = P->GetFlightModel().GetForward();
		W.Tick(0.35f);
		const FVector Fwd1 = P->GetFlightModel().GetForward();
		TestNearlyEqual(TEXT("A 0.7 s ramp: after 0.35 s of full stick the nose has turned only a quarter of the rate budget (about 5.5 deg)"), AngleDeg(Fwd0, Fwd1), RampedTurnDeg(63.f, 0.7f, 0.35f), 2.f);
		W.Tick(2.f);
		const float Lag = FMath::UnwindDegrees(HeadingDeg(P->GetFlightModel().GetForward()) - HeadingDeg(P->GetFlightModel().GetVelocityDirection()));
		TestTrue(FString::Printf(TEXT("A 0.6 s lag: about twice the 18.9 deg (%f)"), Lag), Lag > 28.f && Lag < 48.f);
	}
	return true;
}

WEIGHTY_TEST(FWeightyPawnRealInput, "Test.Weighty.Pawn.TheDefaultPawnRampsItsTurnLikeTheModel")
bool FWeightyPawnRealInput::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);   // plain defaults
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.1f);
	const FVector Start = P->GetFlightModel().GetForward();
	P->SetDebugInput(MakeInput(false, FVector2D(1, 0)));
	W.Tick(0.5f);
	TestNearlyEqual(TEXT("0.5 s of full stick turns the same angle as the model"), AngleDeg(Start, P->GetFlightModel().GetForward()), RampedTurnDeg(63.f, 0.35f, 0.5f), 2.5f);
	P->SetDebugInput(MakeInput());
	const FVector AtRelease = P->GetFlightModel().GetForward();
	W.Tick(0.1f);
	TestTrue(TEXT("It keeps turning after the stick is released"), AngleDeg(AtRelease, P->GetFlightModel().GetForward()) > 2.f);
	return true;
}
