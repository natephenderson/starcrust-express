// T-078 (code task T-079): THRUSTERS RETURN (spec work/T-069/m2_round3_spec.md section 1) and the barrel roll cost (section 2), at flight model level.
// T-081 (code task T-082, M2 round 4, spec section 4): THE THRUST IS REMAPPED. On the A press the stick's dominant axis decides: sideways = barrel roll, vertical = a held thrust up (stick up) or
// down (stick down), a neutral stick = nothing. While thrusting, stick Y is the thrust direction (flip it and the thrust flips, neutral ends it) and does not pitch the ship; yaw still works. X / Left
// Alt are gone, so the "down button" tests, the "up + down cancel" tests and "a plain press thrusts up" are RETIRED (see the T-081 handoff). API and the rules: Round4Helpers.h.
// T-085 (code task T-086, M2 round 5, spec section 2): the dominant-axis rule is REPLACED by the THRUST CONE: A + a stick within ThrustConeDeg (20 degrees) of straight up / down is the thrust, every other stick past
// the dead zone is a barrel roll (diagonals included), a neutral or weak stick is nothing. CHANGED here: FThrustDirectionRule (the 0.6, 0.7 diagonals are rolls now, the exact-50-percent case is gone). The cone
// itself is tested in RollDirectionTests.cpp (Test.RollDirection.Model.*). API: Round5Helpers.h.
// Speed 4000 cm/s along the ship's up axis, ramp in about 0.15 s, ease out about 0.2 s, drain 0.2 per second, nothing while the meter is empty or recharging: unchanged.

#include "Round4Helpers.h"

using namespace FlightTest;
using namespace R3;
using namespace R4;

#define THRUST_TEST(Class, Name) R3_TEST(Class, Name)

// ---------------------------------------------------------------- defaults

THRUST_TEST(FThrustDefaults, "Test.Thrust.Model.DefaultsMatchTheSpec")
bool FThrustDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("Thrust speed 4000 cm/s"), M.ThrustSpeed, 4000.f);
	TestEqual(TEXT("Ramp in 0.15 s"), M.ThrustRampInSec, 0.15f);
	TestEqual(TEXT("Ease out 0.2 s"), M.ThrustEaseOutSec, 0.2f);
	TestEqual(TEXT("Drain 0.2 per second"), M.ThrustDrainPerSec, 0.2f);
	TestTrue(TEXT("Thrust drains faster than boost (0.125)"), M.ThrustDrainPerSec > M.BoostDrainPerSec);
	TestEqual(TEXT("A barrel roll costs 10 percent of the meter"), M.BarrelRollBoostCost, 0.10f);
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Pawn ThrustSpeed"), P->ThrustSpeed, 4000.f);
	TestEqual(TEXT("Pawn ThrustRampInSec"), P->ThrustRampInSec, 0.15f);
	TestEqual(TEXT("Pawn ThrustEaseOutSec"), P->ThrustEaseOutSec, 0.2f);
	TestEqual(TEXT("Pawn ThrustDrainPerSec"), P->ThrustDrainPerSec, 0.2f);
	TestEqual(TEXT("Pawn BarrelRollBoostCost"), P->BarrelRollBoostCost, 0.10f);
	TestEqual(TEXT("Pawn EvadeWindowSec (T-081: 0.3, was 0.5)"), P->EvadeWindowSec, 0.3f);
	TestTrue(TEXT("Bullet time is on by default"), P->bSlowMoEnabled);
	return true;
}

// ---------------------------------------------------------------- motion

THRUST_TEST(FThrustUpSpeed, "Test.Thrust.Model.HoldingUpReachesFourThousandAlongTheShipsUpAxis")
bool FThrustUpSpeed::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	StepFor(M, 0.6f, ThrUp());
	TestTrue(FString::Printf(TEXT("Thrust speed 4000 (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 4000.f, 1.f));
	TestTrue(FString::Printf(TEXT("Maneuver velocity is straight up at 4000 (%s)"), *M.GetManeuverVelocity().ToString()),
		M.GetManeuverVelocity().Equals(FVector(0.0, 0.0, 4000.0), 2.0));
	TestTrue(FString::Printf(TEXT("Along the up axis (%f)"), UpAxisVel(M)), Near(UpAxisVel(M), 4000.f, 1.f));
	return true;
}

THRUST_TEST(FThrustDownSpeed, "Test.Thrust.Model.HoldingDownReachesMinusFourThousandAlongTheShipsUpAxis")
bool FThrustDownSpeed::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	StepFor(M, 0.6f, ThrDown());
	TestTrue(FString::Printf(TEXT("Thrust speed -4000 (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), -4000.f, 1.f));
	TestTrue(FString::Printf(TEXT("Maneuver velocity is straight down (%s)"), *M.GetManeuverVelocity().ToString()),
		M.GetManeuverVelocity().Equals(FVector(0.0, 0.0, -4000.0), 2.0));
	return true;
}

THRUST_TEST(FThrustRampIn, "Test.Thrust.Model.TheSpeedRampsInOverAboutAFifthOfASecondNotAtOnce")
bool FThrustRampIn::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	float Prev = 0.f, AtOneFrame = -1.f, AtFifty = -1.f, AtTwoHundred = -1.f, Over = 0.f;
	bool bMonotonic = true;
	for (int32 i = 0; i < 60; ++i)
	{
		M.Step(Dt, ThrUp());
		const float V = M.GetThrustSpeed();
		bMonotonic = bMonotonic && V >= Prev - 0.01f;
		Over = FMath::Max(Over, V - 4000.f);
		Prev = V;
		if (i == 0) { AtOneFrame = V; }
		if (i == 2) { AtFifty = V; }
		if (i == 11) { AtTwoHundred = V; }
	}
	TestTrue(FString::Printf(TEXT("Not at once: one frame in it is far from full (%f)"), AtOneFrame), AtOneFrame < 2000.f && AtOneFrame >= 0.f);
	TestTrue(FString::Printf(TEXT("0.05 s in it is under three quarters (%f)"), AtFifty), AtFifty > 50.f && AtFifty < 3000.f);
	TestTrue(FString::Printf(TEXT("0.2 s in it is at full speed (%f)"), AtTwoHundred), AtTwoHundred > 3960.f);
	TestTrue(TEXT("The speed never falls while the button is held"), bMonotonic);
	TestTrue(FString::Printf(TEXT("And never overshoots 4000 (by %f)"), Over), Over < 0.5f);
	return true;
}

THRUST_TEST(FThrustEaseOut, "Test.Thrust.Model.ReleasingEasesTheSpeedBackToZeroOverAboutTwoTenthsWithNoOvershoot")
bool FThrustEaseOut::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FShipFlightModel M = Fresh();
		StepFor(M, 0.6f, ThrDir(bDown));
		const float Sign = bDown ? -1.f : 1.f;
		float Prev = FMath::Abs(M.GetThrustSpeed()), AtFifty = -1.f, AtThree = -1.f;
		bool bFalling = true, bSameSide = true;
		for (int32 i = 0; i < 40; ++i)
		{
			M.Step(Dt, Thr(false));
			const float V = M.GetThrustSpeed();
			bFalling = bFalling && FMath::Abs(V) <= Prev + 0.01f;
			bSameSide = bSameSide && V * Sign >= -0.01f;
			Prev = FMath::Abs(V);
			if (i == 2) { AtFifty = FMath::Abs(V); }
			if (i == 17) { AtThree = FMath::Abs(V); }
		}
		TestTrue(FString::Printf(TEXT("%s: 0.05 s after the release it is still moving but slower (%f)"), bDown ? TEXT("Down") : TEXT("Up"), AtFifty), AtFifty > 400.f && AtFifty < 3900.f);
		TestTrue(FString::Printf(TEXT("%s: 0.3 s after the release it is stopped (%f)"), bDown ? TEXT("Down") : TEXT("Up"), AtThree), AtThree < 1.f);
		TestTrue(TEXT("It only ever falls"), bFalling);
		TestTrue(TEXT("It never crosses to the other side (no bounce)"), bSameSide);
		TestTrue(TEXT("And the maneuver velocity is zero at the end"), M.GetManeuverVelocity().Size() < 1.0);
	}
	return true;
}

THRUST_TEST(FThrustOwnUpAxis, "Test.Thrust.Model.TheThrustFollowsTheShipsOwnUpAxisNotWorldUp")
bool FThrustOwnUpAxis::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	Run(M, 0.4f, MakeInput(false, FVector2D::ZeroVector, 1.f));   // roll input: the ship banks about 48 degrees
	if (!TestTrue(FString::Printf(TEXT("Set up: banked (%f deg)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) > 30.f)) { return false; }
	StepFor(M, 0.6f, ThrUp());
	const FVector Up = M.GetOrientation().GetUpVector();
	TestTrue(FString::Printf(TEXT("The thrust points along the ship's up (%f deg off)"), AngleDeg(M.GetManeuverVelocity(), Up)), AngleDeg(M.GetManeuverVelocity(), Up) < 1.f);
	TestTrue(FString::Printf(TEXT("And that is not world up (%f)"), M.GetManeuverVelocity().GetSafeNormal().Z), M.GetManeuverVelocity().GetSafeNormal().Z < 0.95);
	TestTrue(FString::Printf(TEXT("Speed 4000 along it (%f)"), UpAxisVel(M)), Near(UpAxisVel(M), 4000.f, 2.f));
	return true;
}

THRUST_TEST(FThrustAddsToForward, "Test.Thrust.Model.ThrustIsAddedToForwardFlightItDoesNotReplaceIt")
bool FThrustAddsToForward::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	for (int32 i = 0; i < 90; ++i)
	{
		M.Step(Dt, ThrUp());
		C.Step(Dt, Thr(false));
	}
	TestTrue(FString::Printf(TEXT("Cruise speed is untouched (%f vs %f)"), M.GetSpeed(), C.GetSpeed()), Near(M.GetSpeed(), C.GetSpeed(), 0.01f));
	TestTrue(FString::Printf(TEXT("The velocity is forward flight plus the thrust (%s)"), *M.GetVelocity().ToString()),
		M.GetVelocity().Equals(M.GetVelocityDirection() * M.GetSpeed() + FVector(0.0, 0.0, 4000.0), 2.0));
	TestTrue(FString::Printf(TEXT("The forward component is the cruise speed (%f)"), M.GetVelocity().X), Near(static_cast<float>(M.GetVelocity().X), M.TopSpeed, 1.f));
	TestTrue(TEXT("Heading and pitch are not changed by the thrust"), M.GetOrientation().AngularDistance(C.GetOrientation()) < 1.0e-4f);
	return true;
}

THRUST_TEST(FThrustTunables, "Test.Thrust.Model.SpeedAndRampsAreTunables")
bool FThrustTunables::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.ThrustSpeed = 2500.f;
	M.ThrustRampInSec = 0.5f;
	StepFor(M, 0.25f, ThrUp());
	TestTrue(FString::Printf(TEXT("A 0.5 s ramp is only partway after 0.25 s (%f)"), M.GetThrustSpeed()), M.GetThrustSpeed() > 100.f && M.GetThrustSpeed() < 2000.f);
	StepFor(M, 0.6f, ThrUp());
	TestTrue(FString::Printf(TEXT("Then it sits at the new speed (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 2500.f, 1.f));
	return true;
}

// ---------------------------------------------------------------- boost cost

THRUST_TEST(FThrustDrain, "Test.Thrust.Model.HoldingDrainsPointTwoOfTheMeterPerSecond")
bool FThrustDrain::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FShipFlightModel M = Fresh();
		StepFor(M, 1.f, ThrDir(bDown));
		TestTrue(FString::Printf(TEXT("%s held 1 s: the meter went 1.0 -> 0.8 (%f)"), bDown ? TEXT("Down") : TEXT("Up"), M.GetBoostMeter()), Near(M.GetBoostMeter(), 0.8f, 0.012f));
		StepFor(M, 1.f, ThrDir(bDown));
		TestTrue(FString::Printf(TEXT("2 s: 0.6 (%f)"), M.GetBoostMeter()), Near(M.GetBoostMeter(), 0.6f, 0.02f));
		TestTrue(TEXT("Still ready"), M.GetBoostState() == EBoostState::Ready || M.GetBoostState() == EBoostState::Draining);
	}
	return true;
}

THRUST_TEST(FThrustFasterThanBoost, "Test.Thrust.Model.ThrustingDrainsFasterThanBoosting")
bool FThrustFasterThanBoost::RunTest(const FString&)
{
	FShipFlightModel T = Fresh();
	FShipFlightModel B = Fresh();
	StepFor(T, 1.f, ThrUp());
	StepFor(B, 1.f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("Thrust spent %f, boost %f"), 1.f - T.GetBoostMeter(), 1.f - B.GetBoostMeter()), (1.f - T.GetBoostMeter()) > (1.f - B.GetBoostMeter()) + 0.05f);
	return true;
}

THRUST_TEST(FThrustNoRefillWhileHeldRefillsAfter, "Test.Thrust.Model.TheMeterDoesNotRefillWhileThrustingAndRefillsAfterTheRelease")
bool FThrustNoRefillWhileHeldRefillsAfter::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	StepFor(M, 1.f, ThrUp());
	float Prev = M.GetBoostMeter();
	bool bFalling = true;
	for (int32 i = 0; i < 60; ++i) { M.Step(Dt, ThrUp()); bFalling = bFalling && M.GetBoostMeter() <= Prev + 1.0e-6f; Prev = M.GetBoostMeter(); }
	TestTrue(TEXT("It only falls while the button is held"), bFalling);
	const float AtRelease = M.GetBoostMeter();
	StepFor(M, 2.f, Thr(false));
	TestTrue(FString::Printf(TEXT("2 s after the release it refilled at 0.05 per second (%f -> %f)"), AtRelease, M.GetBoostMeter()), Near(M.GetBoostMeter(), AtRelease + 0.1f, 0.01f));
	return true;
}

THRUST_TEST(FThrustNoThrustWhenEmpty, "Test.Thrust.Model.NoThrustWhileTheMeterIsEmptyOrRecharging")
bool FThrustNoThrustWhenEmpty::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FShipFlightModel M = Fresh();
		if (!TestTrue(TEXT("Set up: boosted dry"), RunDry(M))) { return false; }
		StepFor(M, 0.1f, MakeInput());   // let go: now Recharging (meter above 0, under the 25 percent threshold)
		if (!TestTrue(TEXT("Set up: locked out"), M.GetBoostState() == EBoostState::Recharging || M.GetBoostState() == EBoostState::Empty)) { return false; }
		float MaxV = 0.f;
		const float Before = M.GetBoostMeter();
		for (int32 i = 0; i < 90; ++i)   // 1.5 s held, the meter refills from about 0.01 to 0.08: still under 0.25
		{
			M.Step(Dt, ThrDir(bDown));
			MaxV = FMath::Max(MaxV, FMath::Abs(M.GetThrustSpeed()));
		}
		TestTrue(FString::Printf(TEXT("%s: no thrust while locked out (max %f)"), bDown ? TEXT("Down") : TEXT("Up"), MaxV), MaxV < 0.5f);
		TestTrue(TEXT("No maneuver velocity"), M.GetManeuverVelocity().Size() < 0.5);
		TestTrue(FString::Printf(TEXT("The meter kept refilling, no drain (%f -> %f)"), Before, M.GetBoostMeter()), M.GetBoostMeter() >= Before);
	}
	return true;
}

THRUST_TEST(FThrustWorksAgainAfterTheLockout, "Test.Thrust.Model.ThrustWorksAgainOnceTheMeterRefillsToTheReuseThreshold")
bool FThrustWorksAgainAfterTheLockout::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	if (!TestTrue(TEXT("Set up: boosted dry"), RunDry(M))) { return false; }
	// Held the whole time: the button stays down through the lockout and the thrust starts by itself once the meter is back to the threshold.
	float Start = -1.f;
	for (int32 i = 0; i < 60 * 8; ++i)
	{
		M.Step(Dt, ThrUp());
		if (Start < 0.f && M.GetThrustSpeed() > 100.f) { Start = M.GetBoostMeter(); }
	}
	if (!TestTrue(TEXT("It did start thrusting"), Start >= 0.f)) { return false; }
	TestTrue(FString::Printf(TEXT("Only once the meter was back at the 25 percent reuse threshold (%f)"), Start), Start >= M.BoostReuseThreshold - 0.02f);
	return true;
}

THRUST_TEST(FThrustEmptiesTheMeterAndLocksIt, "Test.Thrust.Model.EmptyingTheMeterWithThrustTriggersTheLockoutAndTheThrustEasesOut")
bool FThrustEmptiesTheMeterAndLocksIt::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	int32 Frames = 0;
	while (M.GetBoostMeter() > 0.f && Frames < 60 * 8) { M.Step(Dt, ThrUp()); ++Frames; }
	TestTrue(FString::Printf(TEXT("The meter was emptied by thrust after about 5 s (%d frames)"), Frames), Frames > 270 && Frames < 330);
	TestTrue(TEXT("Locked out like a boost run-dry (Empty)"), M.GetBoostState() == EBoostState::Empty || M.GetBoostState() == EBoostState::Recharging);
	for (int32 i = 0; i < 30; ++i) { M.Step(Dt, ThrUp()); }   // still held
	TestTrue(FString::Printf(TEXT("The thrust stopped even though the button is still held (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 0.f, 1.f));
	// Boost is locked too: it works again only after the meter is back at the threshold.
	StepFor(M, 1.f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("Boost does not work in the lockout (speed %f)"), M.GetSpeed()), M.GetSpeed() <= M.TopSpeed + 1.f);
	return true;
}

THRUST_TEST(FThrustFlip, "Test.Thrust.Model.FlippingTheStickFlipsTheThrustThroughZeroWithoutAJump")
bool FThrustFlip::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	StepFor(M, 0.6f, ThrUp());
	if (!TestTrue(TEXT("Set up: climbing"), Near(M.GetThrustSpeed(), 4000.f, 1.f))) { return false; }
	float Prev = M.GetThrustSpeed(), MinAbs = 1.0e9f, MaxStep = 0.f;
	bool bFalling = true;
	for (int32 i = 0; i < 36; ++i)   // 0.6 s with the stick flipped down
	{
		M.Step(Dt, ThrDown());
		const float V = M.GetThrustSpeed();
		bFalling = bFalling && V <= Prev + 0.01f;
		MaxStep = FMath::Max(MaxStep, FMath::Abs(V - Prev));
		MinAbs = FMath::Min(MinAbs, FMath::Abs(V));
		Prev = V;
	}
	TestTrue(TEXT("The speed only ever falls during the flip (no jump back)"), bFalling);
	TestTrue(FString::Printf(TEXT("It goes through about zero on the way (%f)"), MinAbs), MinAbs < 450.f);
	TestTrue(FString::Printf(TEXT("and never jumps (largest step %f, a frame of the ramp is about 450)"), MaxStep), MaxStep < 460.f);
	TestTrue(FString::Printf(TEXT("0.6 s after the flip it is diving at full speed (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), -4000.f, 1.f));
	TestTrue(FString::Printf(TEXT("The thrust is down along the ship's up axis (%f)"), UpAxisVel(M)), Near(UpAxisVel(M), -4000.f, 2.f));
	StepFor(M, 0.6f, ThrUp());
	TestTrue(FString::Printf(TEXT("And back up again (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 4000.f, 1.f));
	TestEqual(TEXT("No roll came out of any of it"), M.GetBarrelRollCount(), 0);
	TestTrue(FString::Printf(TEXT("The drain went on all the time, 0.2 per second (%f)"), M.GetBoostMeter()), Near(M.GetBoostMeter(), 1.f - 0.2f * 1.8f, 0.03f));
	return true;
}

THRUST_TEST(FThrustNeutralEnds, "Test.Thrust.Model.ReturningTheStickToNeutralEndsTheThrustEvenWhileAIsHeld")
bool FThrustNeutralEnds::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FShipFlightModel M = Fresh();
		StepFor(M, 0.6f, ThrDir(bDown));
		if (!TestTrue(TEXT("Set up: thrusting"), FMath::Abs(M.GetThrustSpeed()) > 3990.f)) { return false; }
		const float Sign = bDown ? -1.f : 1.f;
		float Prev = FMath::Abs(M.GetThrustSpeed());
		bool bFalling = true, bSameSide = true;
		for (int32 i = 0; i < 24; ++i)   // 0.4 s: A still held, the stick let go
		{
			M.Step(Dt, Thr(true));
			bFalling = bFalling && FMath::Abs(M.GetThrustSpeed()) <= Prev + 0.01f;
			bSameSide = bSameSide && M.GetThrustSpeed() * Sign >= -0.01f;
			Prev = FMath::Abs(M.GetThrustSpeed());
		}
		TestTrue(TEXT("It eases out, no bounce"), bFalling && bSameSide);
		TestTrue(FString::Printf(TEXT("%s: stopped 0.4 s later (%f)"), bDown ? TEXT("Down") : TEXT("Up"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 0.f, 0.5f));
		const float Meter = M.GetBoostMeter();
		StepFor(M, 0.5f, Thr(true));
		TestTrue(FString::Printf(TEXT("and with A held and the stick neutral nothing drains (%f -> %f)"), Meter, M.GetBoostMeter()), M.GetBoostMeter() >= Meter - 0.001f);
		TestEqual(TEXT("No roll"), M.GetBarrelRollCount(), 0);
	}
	return true;
}

THRUST_TEST(FThrustDoesNotPitch, "Test.Thrust.Model.WhileThrustingStickYDrivesTheThrustAndDoesNotPitchTheShipButYawStillWorks")
bool FThrustDoesNotPitch::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FShipFlightModel M = Fresh();
		StepFor(M, 1.f, ThrDir(bDown));
		TestTrue(FString::Printf(TEXT("%s: no pitch at all after 1 s of full stick (%f deg; the same stick without the button pitches about 45)"), bDown ? TEXT("Down") : TEXT("Up"), M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg()) < 0.3f);
		TestTrue(TEXT("and the thrust is at full speed"), Near(FMath::Abs(M.GetThrustSpeed()), 4000.f, 1.f));
	}
	// Control: the same stick with no button does pitch (so the check above can fail).
	FShipFlightModel C = Fresh();
	StepFor(C, 1.f, Thr(false, FVector2D(0.0, 1.0)));
	TestTrue(FString::Printf(TEXT("Control: the stick alone pitches the nose (%f deg)"), C.GetPitchDeg()), C.GetPitchDeg() > 20.f);
	// Yaw: stick (0.4, 0.9) after an up press yaws as much as (0.4, 0) alone.
	FShipFlightModel Y = Fresh();
	FShipFlightModel Z = Fresh();
	Y.Step(Dt, ThrUp());
	for (int32 i = 0; i < 60; ++i) { Y.Step(Dt, Thr(true, FVector2D(0.4, 0.9))); Z.Step(Dt, Thr(false, FVector2D(0.4, 0.0))); }
	const float YawY = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Y.GetForward().Y), static_cast<float>(Y.GetForward().X)));
	const float YawZ = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Z.GetForward().Y), static_cast<float>(Z.GetForward().X)));
	TestTrue(FString::Printf(TEXT("Yaw still works while thrusting (%f deg against %f for the plain stick)"), YawY, YawZ), YawZ > 5.f && Near(YawY, YawZ, 0.15f * YawZ + 0.5f));
	TestTrue(FString::Printf(TEXT("and it is still thrusting up (%f)"), Y.GetThrustSpeed()), Near(Y.GetThrustSpeed(), 4000.f, 1.f));
	TestTrue(FString::Printf(TEXT("No pitch from that stick either (%f deg)"), Y.GetPitchDeg()), FMath::Abs(Y.GetPitchDeg()) < 0.3f);
	return true;
}

// ---------------------------------------------------------------- how the press chooses

namespace ThrustRemap
{
	enum class EPick : uint8 { Roll, Up, Down, Nothing };

	/** Presses A with the stick at (X, Y), holds both for 40 frames (the stick is NOT let go: a thrust needs it), reports what happened. */
	inline EPick Observe(float X, float Y, FShipFlightModel& Out)
	{
		FShipFlightModel M = Fresh();
		float MaxUp = 0.f, MaxDown = 0.f;
		for (int32 i = 0; i < 40; ++i)
		{
			M.Step(Dt, Thr(true, FVector2D(X, Y)));
			MaxUp = FMath::Max(MaxUp, M.GetThrustSpeed());
			MaxDown = FMath::Min(MaxDown, M.GetThrustSpeed());
		}
		Out = M;
		if (M.GetBarrelRollCount() == 1) { return MaxUp < 0.5f && MaxDown > -0.5f ? EPick::Roll : EPick::Nothing; }
		if (MaxUp > 3900.f && MaxDown > -0.5f) { return EPick::Up; }
		if (MaxDown < -3900.f && MaxUp < 0.5f) { return EPick::Down; }
		return EPick::Nothing;
	}
	inline const TCHAR* Name(EPick P)
	{
		switch (P) { case EPick::Roll: return TEXT("a roll"); case EPick::Up: return TEXT("thrust up"); case EPick::Down: return TEXT("thrust down"); default: return TEXT("nothing"); }
	}
}
using namespace ThrustRemap;

THRUST_TEST(FThrustDirectionRule, "Test.Thrust.Model.OnThePressTheThrustConePicksThrustUpOrDownEverythingElsePastTheDeadZoneRollsAndNeutralIsNothing")
bool FThrustDirectionRule::RunTest(const FString&)
{
	struct FCase { float X, Y; EPick Want; const TCHAR* Why; };
	const FCase Cases[] = {
		{ 0.f, 0.f, EPick::Nothing, TEXT("neutral") },
		{ 0.3f, 0.f, EPick::Nothing, TEXT("a weak sideways push") },
		{ 0.51f, 0.f, EPick::Roll, TEXT("just past 50 percent right") },
		{ -0.51f, 0.f, EPick::Roll, TEXT("just past 50 percent left") },
		{ 1.f, 0.f, EPick::Roll, TEXT("full right") },
		{ -1.f, 0.f, EPick::Roll, TEXT("full left") },
		{ 0.f, 1.f, EPick::Up, TEXT("stick up") },
		{ 0.f, -1.f, EPick::Down, TEXT("stick down") },
		{ 0.3f, 0.9f, EPick::Up, TEXT("mostly up") },
		{ -0.3f, -0.9f, EPick::Down, TEXT("mostly down") },
		{ 0.9f, 0.3f, EPick::Roll, TEXT("mostly right") },
		{ -0.9f, -0.3f, EPick::Roll, TEXT("mostly left") },
		{ 0.8f, 0.7f, EPick::Roll, TEXT("a diagonal, sideways larger") },
		{ 0.6f, 0.7f, EPick::Roll, TEXT("a diagonal 40 degrees off vertical: a roll now (the thrust cone is 20 degrees)") },
		{ -0.6f, -0.7f, EPick::Roll, TEXT("a diagonal 40 degrees off vertical, down: a roll now") },
		{ 0.4f, 0.9f, EPick::Roll, TEXT("24 degrees off vertical: outside the cone") },
		{ 0.9f, -0.2f, EPick::Roll, TEXT("right with a little down") },
	};
	for (const FCase& C : Cases)
	{
		FShipFlightModel M;
		const EPick Got = Observe(C.X, C.Y, M);
		TestTrue(FString::Printf(TEXT("Stick (%g,%g) %s: expected %s, got %s"), C.X, C.Y, C.Why, Name(C.Want), Name(Got)), Got == C.Want);
		if (C.Want == EPick::Nothing)
		{
			TestEqual(FString::Printf(TEXT("Stick (%g,%g): nothing was counted as refused"), C.X, C.Y), M.GetRollRefusedCount(), 0);
			TestTrue(FString::Printf(TEXT("Stick (%g,%g): nothing was drained (%f)"), C.X, C.Y, M.GetBoostMeter()), M.GetBoostMeter() >= 0.999f);
		}
	}
	return true;
}

THRUST_TEST(FThrustNeutralPressNoCooldown, "Test.Thrust.Model.ANeutralPressDoesNothingAtAllNotEvenACooldownSoARollRightAfterWorks")
bool FThrustNeutralPressNoCooldown::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	StepFor(M, 1.f, Thr(true));   // A held for a second with a neutral stick
	TestEqual(TEXT("No roll"), M.GetBarrelRollCount(), 0);
	TestTrue(TEXT("No thrust, no maneuver velocity"), FMath::Abs(M.GetThrustSpeed()) < 0.5f && M.GetManeuverVelocity().Size() < 0.5);
	TestFalse(TEXT("Not rolling"), M.IsBarrelRolling());
	M.Step(Dt, Thr(false));
	M.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
	TestEqual(TEXT("A real roll press right after rolls at once"), M.GetBarrelRollCount(), 1);
	return true;
}

THRUST_TEST(FThrustChosenOnlyAtThePress, "Test.Thrust.Model.TheStickIsOnlyReadAsAChoiceOnThePressFrame")
bool FThrustChosenOnlyAtThePress::RunTest(const FString&)
{
	{
		// Pressed neutral, the stick pushed up later: nothing.
		FShipFlightModel M = Fresh();
		for (int32 i = 0; i < 90; ++i) { M.Step(Dt, Thr(true, i < 10 ? FVector2D::ZeroVector : FVector2D(0.0, 1.0))); }
		TestTrue(FString::Printf(TEXT("Pressed neutral, stick up later: no thrust (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 0.f, 0.5f));
		TestEqual(TEXT("and no roll"), M.GetBarrelRollCount(), 0);
	}
	{
		// Pressed neutral, the stick pushed sideways later: no roll.
		FShipFlightModel M = Fresh();
		for (int32 i = 0; i < 90; ++i) { M.Step(Dt, Thr(true, i < 10 ? FVector2D::ZeroVector : FVector2D(-1.0, 0.0))); }
		TestEqual(TEXT("Pressed neutral, stick left later: no roll"), M.GetBarrelRollCount(), 0);
		TestTrue(TEXT("and no thrust"), Near(M.GetThrustSpeed(), 0.f, 0.5f));
	}
	{
		// Pressed up, then the stick pushed sideways while still mostly up: no roll, the thrust goes on.
		FShipFlightModel M = Fresh();
		for (int32 i = 0; i < 90; ++i) { M.Step(Dt, Thr(true, i < 10 ? FVector2D(0.0, 1.0) : FVector2D(-0.4, 0.9))); }
		TestEqual(TEXT("Pressed up, stick pushed left later: no roll"), M.GetBarrelRollCount(), 0);
		TestTrue(FString::Printf(TEXT("The thrust goes on (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 4000.f, 1.f));
	}
	return true;
}

THRUST_TEST(FThrustRollPressNeverThrusts, "Test.Thrust.Model.AButtonPressedForARollKeepsHeldButNeverThrustsWhateverTheStickDoesAfterwards")
bool FThrustRollPressNeverThrusts::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	float Max = 0.f;
	for (int32 i = 0; i < 240; ++i)   // 4 s held after a roll press: the roll, its cooldown, then 2.8 s more of the held button with the stick pushed up
	{
		M.Step(Dt, i == 0 ? Thr(true, FVector2D(1.0, 0.0)) : ThrUp());
		Max = FMath::Max(Max, FMath::Abs(M.GetThrustSpeed()));
	}
	TestEqual(TEXT("One roll"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("Never a thrust (max %f)"), Max), Max < 0.5f);
	return true;
}

THRUST_TEST(FThrustPressInCooldownRefusedRollDoesNotThrust, "Test.Thrust.Model.ASidewaysPressRefusedForTheCooldownDoesNotThrustEither")
bool FThrustPressInCooldownRefusedRollDoesNotThrust::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
	StepFor(M, 0.7f, Thr(false));   // 0.1 s into the cooldown
	float Max = 0.f;
	for (int32 i = 0; i < 20; ++i)
	{
		M.Step(Dt, i == 0 ? Thr(true, FVector2D(-1.0, 0.0)) : ThrUp());
		Max = FMath::Max(Max, FMath::Abs(M.GetThrustSpeed()));
	}
	TestEqual(TEXT("No second roll"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("No thrust from the refused sideways press (max %f)"), Max), Max < 0.5f);
	return true;
}

THRUST_TEST(FThrustPlainPressInCooldownThrusts, "Test.Thrust.Model.AStickUpPressDuringTheRollCooldownThrustsNormally")
bool FThrustPlainPressInCooldownThrusts::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
	StepFor(M, 0.7f, Thr(false));   // roll over, 0.1 s into the cooldown
	StepFor(M, 0.3f, ThrUp());
	TestTrue(FString::Printf(TEXT("Thrusting at full speed (%f)"), M.GetThrustSpeed()), Near(M.GetThrustSpeed(), 4000.f, 1.f));
	TestEqual(TEXT("Still one roll"), M.GetBarrelRollCount(), 1);
	return true;
}

THRUST_TEST(FThrustPressDuringRollIgnored, "Test.Thrust.Model.APressDuringTheSpinningRollIsIgnoredNoThrust")
bool FThrustPressDuringRollIgnored::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
	float Max = 0.f;
	for (int32 i = 0; i < 30; ++i)   // release, then press with the stick up in the middle of the spin, again and again
	{
		M.Step(Dt, (i % 10) >= 5 ? ThrUp() : Thr(false, FVector2D(0.0, 1.0)));
		Max = FMath::Max(Max, FMath::Abs(M.GetThrustSpeed()));
	}
	TestTrue(TEXT("The roll is still going (set up)"), M.IsBarrelRolling() || M.GetBarrelRollCount() == 1);
	TestTrue(FString::Printf(TEXT("No thrust from presses during the spin (max %f)"), Max), Max < 0.5f);
	return true;
}

// ---------------------------------------------------------------- safety

THRUST_TEST(FThrustRobust, "Test.Thrust.Model.RandomInputKeepsTheThrustBoundedAndTheMeterInRange")
bool FThrustRobust::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FRandomStream Rng(78);
	for (int32 i = 0; i < 4000; ++i)
	{
		FShipInput In;
		In.bThruster = Rng.FRand() < 0.5f;
		In.Steer = FVector2D(Rng.FRandRange(-1.f, 1.f), Rng.FRandRange(-1.f, 1.f));
		In.bBoost = Rng.FRand() < 0.3f;
		In.bBrake = Rng.FRand() < 0.3f;
		In.Roll = Rng.FRandRange(-1.f, 1.f);
		M.Step(Rng.FRand() < 0.05f ? 0.f : Dt, In);
		const float V = M.GetThrustSpeed(), B = M.GetBoostMeter();
		if (!FMath::IsFinite(V) || FMath::Abs(V) > M.ThrustSpeed + 0.5f || !FMath::IsFinite(B) || B < 0.f || B > 1.f || !IsFiniteVec(M.GetManeuverVelocity()))
		{
			AddError(FString::Printf(TEXT("Step %d: thrust %f meter %f"), i, V, B));
			return false;
		}
	}
	return true;
}

THRUST_TEST(FThrustZeroDt, "Test.Thrust.Model.AZeroLengthStepChangesNothing")
bool FThrustZeroDt::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.Step(0.f, ThrUp());
	TestEqual(TEXT("No thrust"), M.GetThrustSpeed(), 0.f);
	TestEqual(TEXT("No drain"), M.GetBoostMeter(), 1.f);
	return true;
}

// ================================================================ barrel roll cost (section 2)

THRUST_TEST(FRollCostAtTheStart, "Test.RollCost.Model.ARollTakesTenPercentOfTheMeterInTheStepItStarts")
bool FRollCostAtTheStart::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		const float Before = M.GetBoostMeter();
		M.Step(Dt, Thr(true, FVector2D(static_cast<float>(Dir), 0.f)));
		TestEqual(TEXT("A roll started"), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("Dir %d: 10 percent spent at the start (%f -> %f)"), Dir, Before, M.GetBoostMeter()), Near(Before - M.GetBoostMeter(), 0.10f, 0.004f));
		float Prev = M.GetBoostMeter();
		bool bNoFurtherSpend = true;
		for (int32 i = 0; i < 60; ++i) { M.Step(Dt, Thr(false)); bNoFurtherSpend = bNoFurtherSpend && M.GetBoostMeter() >= Prev - 1.0e-6f; Prev = M.GetBoostMeter(); }
		TestTrue(TEXT("Nothing more is taken during or after the roll"), bNoFurtherSpend);
	}
	return true;
}

THRUST_TEST(FRollCostEachRoll, "Test.RollCost.Model.EachRollCostsTenPercent")
bool FRollCostEachRoll::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	for (int32 n = 1; n <= 3; ++n)
	{
		StepFor(M, 1.5f, Thr(false));   // roll 0.6 + cooldown 0.6, margin
		const float Before = M.GetBoostMeter();
		M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
		TestEqual(FString::Printf(TEXT("Roll %d started"), n), M.GetBarrelRollCount(), n);
		TestTrue(FString::Printf(TEXT("Roll %d cost 10 percent (%f -> %f)"), n, Before, M.GetBoostMeter()), Near(Before - M.GetBoostMeter(), 0.10f, 0.004f));
	}
	return true;
}

THRUST_TEST(FRollCostRefusedBelow, "Test.RollCost.Model.BelowTenPercentTheRollIsRefusedAndCostsNothing")
bool FRollCostRefusedBelow::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	DrainTo(M, 0.06f);
	StepFor(M, 0.5f, MakeInput());   // let go; the meter refills a little but stays under 10 percent
	const float Before = M.GetBoostMeter();
	if (!TestTrue(FString::Printf(TEXT("Set up: meter %f is under 10 percent"), Before), Before > 0.f && Before < 0.095f)) { return false; }
	TestEqual(TEXT("No refusals yet"), M.GetRollRefusedCount(), 0);
	float MaxVel = 0.f;
	for (int32 i = 0; i < 40; ++i)
	{
		M.Step(Dt, Thr(true, i == 0 ? FVector2D(1.f, 0.f) : FVector2D::ZeroVector));
		MaxVel = FMath::Max(MaxVel, static_cast<float>(M.GetManeuverVelocity().Size()));
	}
	TestEqual(TEXT("No roll"), M.GetBarrelRollCount(), 0);
	TestFalse(TEXT("Not rolling"), M.IsBarrelRolling());
	TestTrue(FString::Printf(TEXT("No slide and no thrust (max %f)"), MaxVel), MaxVel < 0.5f);
	TestEqual(TEXT("The refusal is counted once (the cue)"), M.GetRollRefusedCount(), 1);
	TestTrue(FString::Printf(TEXT("Nothing was taken (%f -> %f)"), Before, M.GetBoostMeter()), M.GetBoostMeter() >= Before);
	return true;
}

THRUST_TEST(FRollCostRefusalNoCooldown, "Test.RollCost.Model.ARefusedRollDoesNotStartTheCooldownSoARefilledMeterRollsAtOnce")
bool FRollCostRefusalNoCooldown::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	DrainTo(M, 0.06f);
	StepFor(M, 0.3f, MakeInput());
	M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
	if (!TestEqual(TEXT("Set up: refused"), M.GetBarrelRollCount(), 0)) { return false; }
	M.Step(Dt, Thr(false));
	M.AddBoostMeter(0.2f);   // a ring, say
	M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
	TestEqual(TEXT("With enough meter the next press rolls at once"), M.GetBarrelRollCount(), 1);
	return true;
}

THRUST_TEST(FRollCostExactlyEnoughAndLockout, "Test.RollCost.Model.ARollThatEmptiesTheMeterIsAllowedAndTriggersTheLockout")
bool FRollCostExactlyEnoughAndLockout::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.BarrelRollBoostCost = 1.f;   // a full meter pays for it exactly
	M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
	TestEqual(TEXT("The roll started (meter 1.0 >= cost 1.0)"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("The meter is empty (%f)"), M.GetBoostMeter()), M.GetBoostMeter() < 0.01f);
	TestTrue(TEXT("Locked out (Empty or Recharging)"), M.GetBoostState() == EBoostState::Empty || M.GetBoostState() == EBoostState::Recharging);
	StepFor(M, 0.5f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("Boost is refused in the lockout (speed %f)"), M.GetSpeed()), M.GetSpeed() <= M.TopSpeed + 1.f);
	StepFor(M, 0.3f, ThrUp());   // the button pressed for a roll, held: no thrust either
	TestTrue(TEXT("And thrust is refused"), FMath::Abs(M.GetThrustSpeed()) < 0.5f);
	return true;
}

THRUST_TEST(FRollCostJustUnder, "Test.RollCost.Model.JustUnderTheCostIsRefused")
bool FRollCostJustUnder::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.BarrelRollBoostCost = 1.f;
	StepFor(M, 0.1f, ThrUp());   // thrust drains 0.02 first: the meter is 0.98
	M.Step(Dt, Thr(false));
	M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
	TestEqual(TEXT("A meter of 0.98 cannot pay a cost of 1.0"), M.GetBarrelRollCount(), 0);
	TestEqual(TEXT("It was counted as refused"), M.GetRollRefusedCount(), 1);
	return true;
}

THRUST_TEST(FRollCostRechargingDoesNotBlock, "Test.RollCost.Model.TheRechargingLockoutDoesNotBlockARollTheMeterCanPayFor")
bool FRollCostRechargingDoesNotBlock::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	if (!TestTrue(TEXT("Set up: boosted dry"), RunDry(M))) { return false; }
	StepFor(M, 3.f, MakeInput());   // 0.15: above the cost, under the 25 percent threshold
	if (!TestTrue(FString::Printf(TEXT("Set up: Recharging with %f"), M.GetBoostMeter()), M.GetBoostState() == EBoostState::Recharging && M.GetBoostMeter() > 0.11f && M.GetBoostMeter() < 0.2f)) { return false; }
	const float Before = M.GetBoostMeter();
	M.Step(Dt, Thr(true, FVector2D(-1.f, 0.f)));
	TestEqual(TEXT("The roll started in the lockout"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("And cost 10 percent (%f -> %f)"), Before, M.GetBoostMeter()), Near(Before - M.GetBoostMeter(), 0.10f, 0.004f));
	TestTrue(TEXT("Still locked out (boost is not back)"), M.GetBoostState() == EBoostState::Recharging || M.GetBoostState() == EBoostState::Empty);
	return true;
}

THRUST_TEST(FRollCostRechargingTooLow, "Test.RollCost.Model.InTheLockoutWithLessThanTenPercentTheRollIsRefused")
bool FRollCostRechargingTooLow::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	if (!TestTrue(TEXT("Set up: boosted dry"), RunDry(M))) { return false; }
	StepFor(M, 1.f, MakeInput());   // about 0.05
	M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
	TestEqual(TEXT("Refused"), M.GetBarrelRollCount(), 0);
	TestEqual(TEXT("Counted"), M.GetRollRefusedCount(), 1);
	return true;
}

THRUST_TEST(FRollCostTunable, "Test.RollCost.Model.TheCostIsATunable")
bool FRollCostTunable::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	M.BarrelRollBoostCost = 0.30f;
	M.Step(Dt, Thr(true, FVector2D(1.f, 0.f)));
	TestTrue(FString::Printf(TEXT("30 percent spent (%f)"), M.GetBoostMeter()), Near(M.GetBoostMeter(), 0.70f, 0.004f));
	return true;
}

THRUST_TEST(FRollCostLeavesCrispyAndSpeedAlone, "Test.RollCost.Model.ARollCostsBoostButStillLeavesExtraCrispyAndSpeedAlone")
bool FRollCostLeavesCrispyAndSpeedAlone::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	Run(M, 0.3f, MakeInput(true));
	Run(C, 0.3f, MakeInput(true));
	M.OnPepperoniRingHit();
	C.OnPepperoniRingHit();
	StepFor(M, 0.6f, MakeInput());   // the gate's speed ramp is over in both
	StepFor(C, 0.6f, MakeInput());
	float MaxHold = 0.f, MaxSpeed = 0.f;
	M.Step(Dt, Thr(true, FVector2D(-1.f, 0.f)));
	C.Step(Dt, Thr(false));
	const float Diff = C.GetBoostMeter() - M.GetBoostMeter();
	for (int32 i = 0; i < 60; ++i)
	{
		M.Step(Dt, Thr(false));
		C.Step(Dt, Thr(false));
		MaxHold = FMath::Max(MaxHold, FMath::Abs(M.GetExtraCrispyTimeRemaining() - C.GetExtraCrispyTimeRemaining()));
		MaxSpeed = FMath::Max(MaxSpeed, FMath::Abs(M.GetSpeed() - C.GetSpeed()));
	}
	TestEqual(TEXT("The roll happened"), M.GetBarrelRollCount(), 1);
	TestTrue(FString::Printf(TEXT("The meter is 10 percent lower than the run without a roll (%f)"), Diff), Near(Diff, 0.10f, 0.005f));
	TestTrue(FString::Printf(TEXT("Extra Crispy hold identical (max diff %f)"), MaxHold), MaxHold < 1.0e-3f);
	TestTrue(FString::Printf(TEXT("Speed identical (max diff %f)"), MaxSpeed), MaxSpeed < 0.01f);
	return true;
}
