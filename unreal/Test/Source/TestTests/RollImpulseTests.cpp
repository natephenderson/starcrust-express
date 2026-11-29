// T-087 (code task T-088, M2 round 6): the roll is about 40 percent bigger: settled ~3500 cm (+-15 percent), 2100-3500 cm in the first 0.6 s, 10 o'clock ~1750 up / 3030 left. Only the resulting distances are pinned, not RollImpulse.
// T-085 (code task T-086): THE BARREL ROLL AS A PHYSICAL IMPULSE (M2 round 5, spec work/T-069/m2_round5_spec.md section 1). Nate: "I want the movement to feel similar to rocket league, where an air dodge
// / barrel roll feels like it is grounded in physics... right now if the player is turning right then barrel rolls left, the direction and speed of the ship dont really change." The scripted slide
// (round 4: 2500 cm over the roll, then a 35 percent carry) is GONE. The roll adds an instant velocity change (RollImpulse) along the roll direction to the ship's ONE momentum vector, the grip
// is loosened (RollGripSec) during the roll and RollLooseSec after it, and the sideways part bleeds back to the nose. This file replaces RollSlideTests.cpp (retired, git rm). The direction of the roll
// (any stick angle, the thrust cone, keyboard) is in RollDirectionTests.cpp. API and the rules QA defined: Round5Helpers.h.
// Measured against a control model that gets the same stick and no button, so only the maneuver shows in the difference.

#include "Round5Helpers.h"
#include "StyleTestHelpers.h"

using namespace FlightTest;
using namespace R5;

namespace RollImp
{
	/** Hard right turn for 1 s on both models before the roll (the counter-turn case). */
	inline void TurnRight(FShipFlightModel& M) { Run(M, 1.f, MakeInput(false, FVector2D(1.0, 0.0))); }
}
using namespace RollImp;

R3_TEST(FImpDefaults, "Test.RollImpulse.Defaults.TheSpecNumbersAreTheTunableDefaultsAndTheCarryIsGone")
bool FImpDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestTrue(FString::Printf(TEXT("RollImpulse is a few thousand cm/s (%f)"), M.RollImpulse), M.RollImpulse > 3000.f && M.RollImpulse < 12000.f);
	TestEqual(TEXT("RollGripSec 0.55"), M.RollGripSec, 0.55f);
	TestEqual(TEXT("RollLooseSec 0.35"), M.RollLooseSec, 0.35f);
	TestEqual(TEXT("Normal grip VelocityLagSec 0.3"), M.VelocityLagSec, 0.3f);
	TestEqual(TEXT("Impulse tilt toward the nose stays 20 degrees"), M.BarrelRollForwardAngleDeg, 20.f);
	TestEqual(TEXT("Spin 0.6 s"), M.BarrelRollSec, 0.6f);
	TestEqual(TEXT("Cooldown 0.6 s"), M.BarrelRollCooldownSec, 0.6f);
	TestEqual(TEXT("Hitbox 0.7"), M.BarrelRollHitboxScale, 0.7f);
	TestEqual(TEXT("Cost 10 percent"), M.BarrelRollBoostCost, 0.10f);
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Pawn RollImpulse is the model's"), P->RollImpulse, M.RollImpulse);
	TestEqual(TEXT("Pawn RollGripSec"), P->RollGripSec, 0.55f);
	TestEqual(TEXT("Pawn RollLooseSec"), P->RollLooseSec, 0.35f);
	TestEqual(TEXT("Pawn BarrelRollForwardAngleDeg"), P->BarrelRollForwardAngleDeg, 20.f);
	TestFalse(TEXT("RollCarryFraction is gone from the flight model"), THasRollCarryFraction<FShipFlightModel>::value);
	TestFalse(TEXT("RollCarryFraction is gone from the pawn"), THasRollCarryFraction<ACrustBucketPawn>::value);
	return true;
}

R3_TEST(FImpOnThePressFrame, "Test.RollImpulse.Model.TheRollAddsAnInstantVelocityChangeOfRollImpulseAlongTheSideVectorTurnedTwentyDegreesToTheNose")
bool FImpOnThePressFrame::RunTest(const FString&)
{
	for (const bool bTurned : { false, true })
	{
		for (const int32 Dir : { -1, 1 })
		{
			FShipFlightModel M = Fresh();
			FShipFlightModel C = Fresh();
			if (bTurned) { TurnRight(M); TurnRight(C); }
			const float Impulse = M.RollImpulse;
			const float Ang = FMath::DegreesToRadians(M.BarrelRollForwardAngleDeg);
			const FRollRun T = TraceRollDir(M, C, FVector2D(static_cast<double>(Dir), 0.0), 20);
			const FVector Want = (T.Right0 * static_cast<double>(Dir) * FMath::Cos(Ang) + T.Fwd0 * FMath::Sin(Ang)).GetSafeNormal();
			const float Size = static_cast<float>(T.Diff[0].Size());
			const TCHAR* Label = bTurned ? TEXT("turning right") : TEXT("level");
			TestTrue(FString::Printf(TEXT("%s, dir %d: the press frame changes the velocity by about RollImpulse (%f of %f)"), Label, Dir, Size, Impulse), Size > 0.88f * Impulse && Size < 1.03f * Impulse);
			TestTrue(FString::Printf(TEXT("%s, dir %d: along the side vector turned 20 degrees toward the nose (%f degrees off)"), Label, Dir, AngleDeg(T.ImpulseDir(), Want)), AngleDeg(T.ImpulseDir(), Want) < 4.f);
			TestTrue(FString::Printf(TEXT("%s, dir %d: that frame already carries the change, not a ramp (%f cm/s sideways)"), Label, Dir, T.Side(0, Dir)), T.Side(0, Dir) > 0.8f * Impulse * FMath::Cos(Ang));
			TestTrue(FString::Printf(TEXT("%s, dir %d: the ship spins the way it rolls (%d)"), Label, Dir, M.GetLastBarrelRollDirection()), M.GetLastBarrelRollDirection() == Dir);
		}
	}
	return true;
}

R3_TEST(FImpNoScriptedSlide, "Test.RollImpulse.Model.AfterThePressFrameNothingPushesTheShipAgainTheSidewaysVelocityOnlyBleedsAway")
bool FImpNoScriptedSlide::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FRollRun T = TraceRollDefault(FVector2D(static_cast<double>(Dir), 0.0), 150);
		const float First = T.Side(0, Dir);
		bool bNeverRises = true;
		float Max = 0.f;
		for (int32 i = 0; i < T.Diff.Num(); ++i)
		{
			Max = FMath::Max(Max, T.Side(i, Dir));
			if (i > 0 && T.Side(i, Dir) > T.Side(i - 1, Dir) + 0.01f * First) { bNeverRises = false; }
		}
		TestTrue(FString::Printf(TEXT("Dir %d: the sideways velocity is never higher than on the press frame (%f vs %f): no ramp, no second push"), Dir, Max, First), Max <= First * 1.01f);
		TestTrue(FString::Printf(TEXT("Dir %d: and it never rises from one frame to the next"), Dir), bNeverRises);
		TestTrue(FString::Printf(TEXT("Dir %d: it is mostly gone after 2.5 s (%f)"), Dir, T.Side(149, Dir)), FMath::Abs(T.Side(149, Dir)) < 0.02f * First);
		TestTrue(FString::Printf(TEXT("Dir %d: the roll is not an overlay: GetManeuverVelocity() stays zero (max %f)"), Dir, T.MaxManeuver), T.MaxManeuver == 0.f);
	}
	return true;
}

R3_TEST(FImpDistance, "Test.RollImpulse.Model.AFromCruiseRollMovesTheShipAboutThirtyFiveHundredCentimetresSidewaysAndOverTwentyOneHundredInTheFirstSixTenths")
bool FImpDistance::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FRollRun T = TraceRollDefault(FVector2D(static_cast<double>(Dir), 0.0), 240);
		const float At06 = T.DispSide(35, Dir);
		const float Settled = T.DispSide(239, Dir);
		TestTrue(FString::Printf(TEXT("Dir %d: 0.6 s after the press it has moved %f cm sideways (2100 to 3500: it still dodges)"), Dir, At06), At06 >= 2100.f && At06 <= 3500.f);
		TestTrue(FString::Printf(TEXT("Dir %d: settled it has moved %f cm sideways (3500 +-15 percent, T-087)"), Dir, Settled), Settled >= 2975.f && Settled <= 4025.f);
		TestTrue(FString::Printf(TEXT("Dir %d: level: nothing up or down (%f)"), Dir, T.DispUp(239)), FMath::Abs(T.DispUp(239)) < 60.f);
		TestTrue(FString::Printf(TEXT("Dir %d: nothing is left pushing the ship at 4 s (%f cm/s)"), Dir, static_cast<float>(T.Diff[239].Size())), T.Diff[239].Size() < 60.0);
		bool bMonotonic = true;
		for (int32 i = 1; i < T.Disp.Num(); ++i) { bMonotonic = bMonotonic && T.DispSide(i, Dir) >= T.DispSide(i - 1, Dir) - 0.5f; }
		TestTrue(FString::Printf(TEXT("Dir %d: it only ever moves away from where it was"), Dir), bMonotonic);
	}
	return true;
}

R3_TEST(FImpGrip, "Test.RollImpulse.Model.TheGripIsLooseDuringTheRollAndForTheLooseTimeAfterItThenTheSidewaysVelocityBleedsAtTheNormalRate")
bool FImpGrip::RunTest(const FString&)
{
	const FRollRun T = TraceRollDefault(FVector2D(1.0, 0.0), 120);
	// Windows 0.3 s long: 0.2 -> 0.5 s (in the roll, grip 0.55 s), 1.0 -> 1.3 s (after the loose time, grip 0.3 s).
	const float InRoll = T.Side(30, 1) / T.Side(12, 1);
	const float Late = T.Side(78, 1) / T.Side(60, 1);
	TestTrue(FString::Printf(TEXT("During the roll 0.3 s keeps about half of the sideways velocity (loose grip 0.55 s: %f)"), InRoll), InRoll > 0.40f && InRoll < 0.72f);
	TestTrue(FString::Printf(TEXT("Well after the loose time 0.3 s keeps about a third (normal grip 0.3 s: %f)"), Late), Late > 0.26f && Late < 0.48f);
	TestTrue(FString::Printf(TEXT("The loose grip holds on to more than the normal one (%f vs %f)"), InRoll, Late), InRoll > Late + 0.1f);

	auto Window = [](float GripSec, float LooseSec, int32 A, int32 B)
	{
		const FRollRun R = TraceRollWith(FVector2D(1.0, 0.0), 80, [GripSec, LooseSec](FShipFlightModel& M) { M.RollGripSec = GripSec; M.RollLooseSec = LooseSec; });
		return R.Side(B, 1) / R.Side(A, 1);
	};
	const float Tight = Window(0.2f, 0.35f, 12, 30);
	const float Slack = Window(2.0f, 0.35f, 12, 30);
	TestTrue(FString::Printf(TEXT("RollGripSec 0.2 bleeds much faster in the roll (%f of the velocity kept)"), Tight), Tight < 0.40f && Tight < InRoll - 0.12f);
	TestTrue(FString::Printf(TEXT("RollGripSec 2.0 hardly bleeds in the roll (%f)"), Slack), Slack > 0.70f);
	const float NoLoose = Window(0.55f, 0.f, 36, 54);
	const float Loose = Window(0.55f, 0.35f, 36, 54);
	TestTrue(FString::Printf(TEXT("RollLooseSec 0: right after the roll (0.6 to 0.9 s) the normal grip applies (%f kept)"), NoLoose), NoLoose < 0.50f);
	TestTrue(FString::Printf(TEXT("RollLooseSec 0.35 keeps the loose grip in that window (%f against %f)"), Loose, NoLoose), Loose > 0.45f && Loose > NoLoose + 0.12f);
	return true;
}

R3_TEST(FImpForward, "Test.RollImpulse.Model.TheForwardPartOfTheImpulseAddsSpeedThatReturnsToTheTargetAtTheNormalRateNotInOneFrame")
bool FImpForward::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel C = Fresh();
		const float Want = M.RollImpulse * FMath::Sin(FMath::DegreesToRadians(M.BarrelRollForwardAngleDeg));
		const float Brake = M.BrakeDecel;
		const FRollRun T = TraceRollDir(M, C, FVector2D(static_cast<double>(Dir), 0.0), 150);
		TestTrue(FString::Printf(TEXT("Dir %d: the press frame adds about %f cm/s along the nose (%f)"), Dir, Want, T.FwdDiff[0]), T.FwdDiff[0] > 0.85f * Want && T.FwdDiff[0] < 1.1f * Want && T.FwdDiff[0] > 1000.f);
		TestTrue(FString::Printf(TEXT("Dir %d: 0.1 s later it is not clamped yet (%f of %f)"), Dir, T.FwdDiff[6], T.FwdDiff[0]), T.FwdDiff[6] > 0.25f * T.FwdDiff[0]);
		float MaxDrop = 0.f;
		for (int32 i = 1; i < T.FwdDiff.Num(); ++i) { MaxDrop = FMath::Max(MaxDrop, T.FwdDiff[i - 1] - T.FwdDiff[i]); }
		TestTrue(FString::Printf(TEXT("Dir %d: the extra speed falls at about the brake rate, never in one go (largest drop %f cm/s in a frame, brake %f cm/s^2)"), Dir, MaxDrop, Brake), MaxDrop < 3.f * Brake * Dt);
		TestTrue(FString::Printf(TEXT("Dir %d: 0.5 s after the press it is back to the target speed (%f)"), Dir, T.FwdDiff[29]), FMath::Abs(T.FwdDiff[29]) < 0.15f * Want);
		TestTrue(FString::Printf(TEXT("Dir %d: and 2 s after it is exactly there (%f)"), Dir, T.FwdDiff[119]), FMath::Abs(T.FwdDiff[119]) < 60.f);
		TestTrue(FString::Printf(TEXT("Dir %d: the ship's forward flight ends at the target speed (%f of %f)"), Dir, Along(M.GetVelocity(), M.GetForward()), M.TopSpeed), Near(Along(M.GetVelocity(), M.GetForward()), M.TopSpeed, 60.f));
	}
	return true;
}

R3_TEST(FImpCounterTurn, "Test.RollImpulse.Model.TurningHardRightForASecondThenRollingLeftSwingsTheVelocityLeftOfWhereItWouldHaveBeenAndItKeepsMovingLeftAfterTheRoll")
bool FImpCounterTurn::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FShipFlightModel C = Fresh();
	TurnRight(M);
	TurnRight(C);
	if (!TestTrue(TEXT("Set up: the velocity has swung right, the ship is turning"), AngleDeg(M.GetVelocityDirection(), FVector::ForwardVector) > 20.f)) { return false; }
	const FRollRun T = TraceRollDir(M, C, FVector2D(-1.0, 0.0), 150);
	if (!TestTrue(FString::Printf(TEXT("Set up: the roll ended (frame %d)"), T.EndIndex), T.EndIndex > 30 && T.EndIndex < 45)) { return false; }
	const int32 End = T.EndIndex;
	// Yaw grows to the right in this world (+Y is right): LEFT of the baseline is a SMALLER yaw.
	TestTrue(FString::Printf(TEXT("0.2 s into the roll the velocity heads %f degrees left of the no-roll baseline"), T.Heading[12]), T.Heading[12] < -3.f);
	TestTrue(FString::Printf(TEXT("When the roll ends the velocity direction is %f degrees left of the baseline (at least 4)"), T.Heading[End]), T.Heading[End] < -4.f);
	TestTrue(FString::Printf(TEXT("0.3 s after the roll ended it is still %f degrees left of the baseline (at least 2)"), T.Heading[End + 18]), T.Heading[End + 18] < -2.f);
	const float StillLeft = Along(T.Diff[End + 18], T.Right0);
	TestTrue(FString::Printf(TEXT("and it is still moving left relative to the baseline (%f cm/s along the old right vector, at least 400 to the left)"), StillLeft), StillLeft < -400.f);
	return true;
}

R3_TEST(FImpTunables, "Test.RollImpulse.Model.RollImpulseIsATunableAndZeroStillSpinsButMovesNothing")
bool FImpTunables::RunTest(const FString&)
{
	const FRollRun Base = TraceRollDefault(FVector2D(1.0, 0.0));
	const float BaseDist = Base.DispSide(239, 1);
	{
		FShipFlightModel Probe;
		const float Default = Probe.RollImpulse;
		const FRollRun T = TraceRollWith(FVector2D(1.0, 0.0), 240, [Default](FShipFlightModel& M) { M.RollImpulse = 2.f * Default; });
		const float Ratio = T.DispSide(239, 1) / BaseDist;
		TestTrue(FString::Printf(TEXT("A doubled impulse moves it about twice as far (%f times)"), Ratio), Ratio > 1.5f && Ratio < 2.3f);
		TestTrue(FString::Printf(TEXT("and the press frame changes the velocity twice as much (%f vs %f)"), static_cast<float>(T.Diff[0].Size()), static_cast<float>(Base.Diff[0].Size())), Near(static_cast<float>(T.Diff[0].Size()) / static_cast<float>(Base.Diff[0].Size()), 2.f, 0.1f));
	}
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel C = Fresh();
		M.RollImpulse = 0.f;
		C.RollImpulse = 0.f;
		const FRollRun T = TraceRollDir(M, C, FVector2D(1.0, 0.0), 240);
		TestEqual(TEXT("Impulse 0: the roll still happened"), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("Impulse 0: and it moved nothing (%f cm)"), T.DispSide(239, 1)), FMath::Abs(T.DispSide(239, 1)) < 10.f && FMath::Abs(T.FwdDiff[0]) < 1.f);
		TestTrue(TEXT("Impulse 0: it still spins for 0.6 s"), T.bRolling[30] && !T.bRolling[45]);
	}
	return true;
}

R3_TEST(FImpRollRulesUnchanged, "Test.RollImpulse.Model.SpinCostCooldownAndHitboxAreTheOldOnes")
bool FImpRollRulesUnchanged::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const float Before = M.GetBoostMeter();
	M.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
	TestTrue(FString::Printf(TEXT("10 percent of the meter at the start (%f -> %f)"), Before, M.GetBoostMeter()), Near(Before - M.GetBoostMeter(), 0.10f, 0.004f));
	TestTrue(FString::Printf(TEXT("Hitbox 0.7 while rolling (%f)"), M.GetHitboxScale()), Near(M.GetHitboxScale(), 0.7f, 0.001f));
	StepFor(M, 0.5f, Thr(false));
	TestTrue(TEXT("Still spinning at about 0.53 s"), M.IsBarrelRolling());
	StepFor(M, 0.15f, Thr(false));
	TestTrue(TEXT("The spin is over by about 0.68 s (0.6 s)"), !M.IsBarrelRolling());
	TestTrue(FString::Printf(TEXT("and the hitbox is back to 1.0 (%f)"), M.GetHitboxScale()), Near(M.GetHitboxScale(), 1.f, 0.001f));
	// The cooldown is 0.6 s after the roll: shortly after the end a press is refused, 0.8 s after it works.
	M.Step(Dt, Thr(true, FVector2D(-1.0, 0.0)));
	TestEqual(TEXT("A press inside the cooldown does not roll"), M.GetBarrelRollCount(), 1);
	M.Step(Dt, Thr(false));
	StepFor(M, 0.7f, Thr(false));
	M.Step(Dt, Thr(true, FVector2D(-1.0, 0.0)));
	TestEqual(TEXT("and one 0.8 s after the end does"), M.GetBarrelRollCount(), 2);
	// A refused press (not enough meter) adds no velocity either.
	FShipFlightModel Low = Fresh();
	DrainTo(Low, 0.02f);
	StepFor(Low, 0.5f, Thr(false));
	FShipFlightModel LowControl = Low;
	if (TestTrue(FString::Printf(TEXT("Set up: less than 10 percent of the meter (%f)"), Low.GetBoostMeter()), Low.GetBoostMeter() < Low.BarrelRollBoostCost - 0.01f))
	{
		Low.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
		LowControl.Step(Dt, Thr(false, FVector2D(1.0, 0.0)));
		TestEqual(TEXT("A press with too little boost does not roll"), Low.GetBarrelRollCount(), 0);
		TestTrue(FString::Printf(TEXT("and it changes no velocity (%f cm/s)"), static_cast<float>((Low.GetVelocity() - LowControl.GetVelocity()).Size())), (Low.GetVelocity() - LowControl.GetVelocity()).Size() < 1.0);
	}
	return true;
}

R3_TEST(FImpRobust, "Test.RollImpulse.Model.RandomRollsKeepEverythingFiniteAndTheVelocityBounded")
bool FImpRobust::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FRandomStream Rng(85);
	for (int32 i = 0; i < 4000; ++i)
	{
		FShipInput In;
		In.bThruster = Rng.FRand() < 0.2f;
		In.Steer = FVector2D(Rng.FRandRange(-1.f, 1.f), Rng.FRandRange(-1.f, 1.f));
		In.bBoost = Rng.FRand() < 0.2f;
		In.bBrake = Rng.FRand() < 0.2f;
		In.Roll = Rng.FRandRange(-1.f, 1.f) * (Rng.FRand() < 0.1f ? 1.f : 0.f);
		M.Step(Rng.FRand() < 0.05f ? 0.f : Dt, In);
		const FVector V = M.GetVelocity();
		if (!IsFiniteVec(V) || V.Size() > 40000.0 || !IsFiniteVec(M.GetManeuverVelocity()) || !FMath::IsFinite(M.GetCameraFOV()) || !FMath::IsFinite(M.GetSpeed()))
		{
			AddError(FString::Printf(TEXT("Step %d: velocity %s fov %f"), i, *V.ToString(), M.GetCameraFOV()));
			return false;
		}
	}
	TestTrue(TEXT("Orientation stays unit length"), FMath::IsNearlyEqual(static_cast<float>(M.GetOrientation().Size()), 1.f, 0.001f));
	return true;
}

// ---------------------------------------------------------------- the pawn

namespace RollImp
{
	/** A pawn flying free (no tunnel), settled, the thruster pressed once with the stick at Stick on one frame (or not, for the control), then 4 s of hands-off flight. Returns where it ended. */
	template <class TInit>
	inline bool FlyPawn(TInit Init, FVector2D Stick, bool bRoll, FVector& OutEnd)
	{
		FQaTestWorld W;
		if (!W.IsReady()) { return false; }
		ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>(Init);
		if (!P) { return false; }
		P->SetDebugInput(MakeInput());
		W.Tick(0.3f);
		FShipInput In = MakeInput();
		In.Steer = Stick;
		In.bThruster = bRoll;
		P->SetDebugInput(In);
		W.Tick(Dt);
		P->SetDebugInput(MakeInput());
		W.Tick(4.f);
		OutEnd = P->GetActorLocation();
		return true;
	}
}

R3_TEST(FImpPawnDistance, "Test.RollImpulse.Pawn.ARollFromCruiseMovesThePawnAboutThirtyFiveHundredCentimetresSideways")
bool FImpPawnDistance::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FVector Rolled, Control;
		if (!TestTrue(TEXT("The flights ran"), FlyPawn([](ACrustBucketPawn*) {}, FVector2D(static_cast<double>(Dir), 0.0), true, Rolled) && FlyPawn([](ACrustBucketPawn*) {}, FVector2D(static_cast<double>(Dir), 0.0), false, Control))) { return false; }
		const float Side = static_cast<float>((Rolled - Control).Y) * Dir;
		TestTrue(FString::Printf(TEXT("Dir %d: %f cm to the roll side after 4 s (2975 to 4025, T-087)"), Dir, Side), Side > 2975.f && Side < 4025.f);
		TestTrue(FString::Printf(TEXT("Dir %d: and nothing vertical (%f)"), Dir, static_cast<float>((Rolled - Control).Z)), FMath::Abs((Rolled - Control).Z) < 80.0);
		TestTrue(FString::Printf(TEXT("Dir %d: and it gained forward distance from the nose part of the impulse (%f)"), Dir, static_cast<float>((Rolled - Control).X)), (Rolled - Control).X > 100.0);
	}
	return true;
}

R3_TEST(FImpPawnTunables, "Test.RollImpulse.Pawn.TheRollTunablesOnThePawnReachTheModel")
bool FImpPawnTunables::RunTest(const FString&)
{
	FVector Control, Base, NoImpulse, TightGrip, NoLoose;
	const bool bRan = FlyPawn([](ACrustBucketPawn*) {}, FVector2D(1.0, 0.0), false, Control)
		&& FlyPawn([](ACrustBucketPawn*) {}, FVector2D(1.0, 0.0), true, Base)
		&& FlyPawn([](ACrustBucketPawn* P) { P->RollImpulse = 0.f; }, FVector2D(1.0, 0.0), true, NoImpulse)
		&& FlyPawn([](ACrustBucketPawn* P) { P->RollGripSec = 0.2f; }, FVector2D(1.0, 0.0), true, TightGrip)
		&& FlyPawn([](ACrustBucketPawn* P) { P->RollLooseSec = 0.f; }, FVector2D(1.0, 0.0), true, NoLoose);
	if (!TestTrue(TEXT("The flights ran"), bRan)) { return false; }
	const float BaseSide = static_cast<float>((Base - Control).Y);
	TestTrue(FString::Printf(TEXT("RollImpulse 0 on the pawn: no sideways movement (%f)"), static_cast<float>((NoImpulse - Control).Y)), FMath::Abs((NoImpulse - Control).Y) < 40.0);
	TestTrue(FString::Printf(TEXT("RollGripSec 0.2 on the pawn: it goes much less far (%f of %f)"), static_cast<float>((TightGrip - Control).Y), BaseSide), (TightGrip - Control).Y < 0.7f * BaseSide && (TightGrip - Control).Y > 200.0);
	TestTrue(FString::Printf(TEXT("RollLooseSec 0 on the pawn: it goes less far (%f of %f)"), static_cast<float>((NoLoose - Control).Y), BaseSide), (NoLoose - Control).Y < BaseSide - 100.f && (NoLoose - Control).Y > 200.0);
	return true;
}

// ---------------------------------------------------------------- restart

R3_TEST(FImpRestart, "Test.RollImpulse.Restart.RestartRunClearsTheRollsVelocityAndGrip")
bool FImpRestart::RunTest(const FString&)
{
	for (const bool bMidRoll : { false, true })
	{
		StyleTest::FStyleRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		TestTrue(TEXT("The roll started (set up)"), R.BarrelRoll());
		R.W.Tick(bMidRoll ? 0.15f : 0.7f);
		const float Lateral = static_cast<float>(FMath::Abs(R.P->GetFlightModel().GetVelocity().Y));
		TestTrue(FString::Printf(TEXT("%s: the ship is moving sideways (%f cm/s, set up)"), bMidRoll ? TEXT("Mid-roll") : TEXT("After the roll"), Lateral), Lateral > 400.f);
		R.T->RestartRun();
		const FVector V = R.P->GetFlightModel().GetVelocity();
		TestFalse(TEXT("Not rolling after the restart"), R.P->GetFlightModel().IsBarrelRolling());
		TestTrue(FString::Printf(TEXT("No sideways velocity at once (%s)"), *V.ToString()), FMath::Abs(V.Y) < 1.0 && FMath::Abs(V.Z) < 1.0);
		const float Y0 = static_cast<float>(R.P->GetActorLocation().Y);
		R.P->SetDebugInput(MakeInput());
		R.W.Tick(0.5f);
		TestTrue(FString::Printf(TEXT("and the ship does not drift sideways afterwards (%f cm)"), R.P->GetActorLocation().Y - Y0), FMath::Abs(static_cast<float>(R.P->GetActorLocation().Y) - Y0) < 5.f);
	}
	return true;
}
