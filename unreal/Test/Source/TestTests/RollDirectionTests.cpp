// T-085 (code task T-086): THE DIRECTIONAL ROLL AND THE THRUST CONE (M2 round 5, spec work/T-069/m2_round5_spec.md section 2). Nate: "if you hold L3 at the 10 oclock position and roll, the ending
// position after the roll should be left and slightly above... 4 oclock... right and slightly lower." The roll direction is the left stick's angle in the ship's right / up plane (stick up = ship up),
// tilted 20 degrees toward the nose; A + a stick within ThrustConeDeg (20 degrees) of straight up or down is the held thrust, every other stick past the dead zone is a roll, a neutral stick does
// nothing. Keyboard: Space + A / D rolls sideways, Space + W / S + A / D rolls diagonally up / down, Space + W / S alone thrusts. How far a roll goes is in RollImpulseTests.cpp. API: Round5Helpers.h.

#include "ControlsTestHelpers.h"
#include "Round5Helpers.h"

using namespace R5;
using FlightTest::AngleDeg;

namespace RollDir
{
	/** The unit impulse direction the spec defines, in the ship's own axes at the press (the axes come from the trace). */
	inline FVector ExpectedDir(const FRollRun& T, FVector2D Stick, float VerticalScale, float AngleDegrees)
	{
		FVector P = T.Right0 * Stick.X + T.Up0 * (Stick.Y * VerticalScale);
		P = P.GetSafeNormal();
		const float A = FMath::DegreesToRadians(AngleDegrees);
		return (P * FMath::Cos(A) + T.Fwd0 * FMath::Sin(A)).GetSafeNormal();
	}

	/** The angle of the displacement in the right / up plane (degrees, 0 = right, 90 = up) and its length. */
	inline float PlaneAngleDeg(float Right, float Up) { return FMath::RadiansToDegrees(FMath::Atan2(Up, Right)); }
	inline float PlaneLength(float Right, float Up) { return FMath::Sqrt(Right * Right + Up * Up); }
	inline float AngleDiff(float A, float B) { return FMath::Abs(FMath::UnwindDegrees(A - B)); }

	inline const TCHAR* HourName(float Hour)
	{
		if (Hour == 10.f) { return TEXT("10 o'clock"); }
		if (Hour == 4.f) { return TEXT("4 o'clock"); }
		if (Hour == 3.f) { return TEXT("3 o'clock"); }
		if (Hour == 9.f) { return TEXT("9 o'clock"); }
		if (Hour == 2.f) { return TEXT("2 o'clock"); }
		if (Hour == 8.f) { return TEXT("8 o'clock"); }
		if (Hour == 1.5f) { return TEXT("1:30"); }
		if (Hour == 7.5f) { return TEXT("7:30"); }
		return TEXT("some other hour");
	}
}
using namespace RollDir;

// ================================================================ the model: the direction

R3_TEST(FDirTable, "Test.RollDirection.Model.TheImpulseGoesWhereTheStickPointsInTheShipsRightAndUpPlaneTiltedTwentyDegreesToTheNose")
bool FDirTable::RunTest(const FString&)
{
	struct FCase { FVector2D Stick; FString Name; };
	TArray<FCase> Cases;
	for (const float Hour : { 3.f, 9.f, 10.f, 4.f, 2.f, 8.f, 1.5f, 7.5f }) { Cases.Add(FCase{ Clock(Hour), FString(HourName(Hour)) }); }
	Cases.Add(FCase{ OffVertical(25.f, true, true), FString(TEXT("25 degrees right of up")) });
	Cases.Add(FCase{ OffVertical(25.f, true, false), FString(TEXT("25 degrees left of up")) });
	Cases.Add(FCase{ OffVertical(25.f, false, true), FString(TEXT("25 degrees right of down")) });
	Cases.Add(FCase{ OffVertical(25.f, false, false), FString(TEXT("25 degrees left of down")) });
	for (const FCase& C : Cases)
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel Ctl = Fresh();
		const float Impulse = M.RollImpulse;
		const FRollRun T = TraceRollDir(M, Ctl, C.Stick, 240);
		const FVector Want = ExpectedDir(T, C.Stick, M.RollVerticalScale, M.BarrelRollForwardAngleDeg);
		TestEqual(FString::Printf(TEXT("%s: it rolled"), *C.Name), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("%s: the press frame adds the impulse (%f of %f) along the stick's direction (%f degrees off the expected)"), *C.Name, static_cast<float>(T.Diff[0].Size()), Impulse, AngleDeg(T.ImpulseDir(), Want)),
			AngleDeg(T.ImpulseDir(), Want) < 4.f && T.Diff[0].Size() > 0.88f * Impulse && T.Diff[0].Size() < 1.03f * Impulse);
		const float Right = T.DispRight(239);
		const float Up = T.DispUp(239);
		TestTrue(FString::Printf(TEXT("%s: the ship ended %f cm right and %f cm up, at %f degrees in the plane (stick %f)"), *C.Name, Right, Up, PlaneAngleDeg(Right, Up), PlaneAngleDeg(C.Stick.X, C.Stick.Y)), AngleDiff(PlaneAngleDeg(Right, Up), PlaneAngleDeg(C.Stick.X, C.Stick.Y)) < 5.f);
		TestTrue(FString::Printf(TEXT("%s: about 3500 cm in that plane (%f)"), *C.Name, PlaneLength(Right, Up)), PlaneLength(Right, Up) > 2975.f && PlaneLength(Right, Up) < 4025.f);
		const int32 Spin = C.Stick.X > 0.0 ? 1 : -1;
		TestEqual(FString::Printf(TEXT("%s: the spin follows the sign of the horizontal part"), *C.Name), M.GetLastBarrelRollDirection(), Spin);
	}
	return true;
}

R3_TEST(FDirTenOClock, "Test.RollDirection.Model.TenOClockEndsLeftAndUpThirtyDegreesAboveTheHorizontalAndFourOClockRightAndDown")
bool FDirTenOClock::RunTest(const FString&)
{
	const FRollRun Ten = TraceRollDefault(Clock(10.f));
	const float Left = -Ten.DispRight(239);
	const float Up = Ten.DispUp(239);
	TestTrue(FString::Printf(TEXT("10 o'clock: about 3030 cm to the left (%f)"), Left), Left > 2575.f && Left < 3485.f);
	TestTrue(FString::Printf(TEXT("10 o'clock: about 1750 cm up (%f)"), Up), Up > 1400.f && Up < 2100.f);
	TestTrue(FString::Printf(TEXT("10 o'clock: 30 degrees above the horizontal (%f)"), PlaneAngleDeg(Left, Up)), Near(PlaneAngleDeg(Left, Up), 30.f, 4.f));
	const FRollRun Four = TraceRollDefault(Clock(4.f));
	TestTrue(FString::Printf(TEXT("4 o'clock: right (%f) and down (%f)"), Four.DispRight(239), Four.DispUp(239)), Four.DispRight(239) > 2575.f && Four.DispUp(239) < -1400.f);
	TestTrue(FString::Printf(TEXT("4 o'clock: 30 degrees below the horizontal (%f)"), PlaneAngleDeg(Four.DispRight(239), Four.DispUp(239))), Near(PlaneAngleDeg(Four.DispRight(239), Four.DispUp(239)), -30.f, 4.f));
	const FRollRun Three = TraceRollDefault(Clock(3.f));
	TestTrue(FString::Printf(TEXT("3 o'clock: straight right as before (%f right, %f up)"), Three.DispRight(239), Three.DispUp(239)), Three.DispRight(239) > 2975.f && FMath::Abs(Three.DispUp(239)) < 60.f);
	return true;
}

R3_TEST(FDirOwnAxes, "Test.RollDirection.Model.TheDirectionIsInTheShipsOwnRightAndUpAxesAtThePressNotTheWorldsAndAnInvertedPitchSettingDoesNotMatter")
bool FDirOwnAxes::RunTest(const FString&)
{
	// A banked and pitched ship: the impulse follows the ship's right and up, the stick up is the ship's up, whichever way that points in the world.
	for (const FVector2D& Stick : { FVector2D(0.707, 0.707), FVector2D(-1.0, 0.0), FVector2D(-0.707, -0.707) })
	{
		FShipFlightModel M = Fresh();
		FShipFlightModel Ctl = Fresh();
		const FQuat Q = FRotator(30.0, 20.0, 40.0).Quaternion();
		M.SetOrientation(Q);
		Ctl.SetOrientation(Q);
		const FRollRun T = TraceRollDir(M, Ctl, Stick, 20);
		const FVector Want = ExpectedDir(T, Stick, M.RollVerticalScale, M.BarrelRollForwardAngleDeg);
		TestTrue(FString::Printf(TEXT("Banked and pitched ship, stick (%g, %g): the impulse is along its own axes (%f degrees off)"), Stick.X, Stick.Y, AngleDeg(T.ImpulseDir(), Want)), AngleDeg(T.ImpulseDir(), Want) < 4.f);
		TestTrue(FString::Printf(TEXT("and it has the full size (%f)"), static_cast<float>(T.Diff[0].Size())), T.Diff[0].Size() > 0.88f * M.RollImpulse);
	}
	return true;
}

R3_TEST(FDirVerticalScale, "Test.RollDirection.Model.RollVerticalScaleScalesTheVerticalPartOfTheDirection")
bool FDirVerticalScale::RunTest(const FString&)
{
	const FRollRun Base = TraceRollDefault(Clock(10.f));
	FShipFlightModel Probe;
	TestEqual(TEXT("RollVerticalScale defaults to 1"), Probe.RollVerticalScale, 1.f);
	TestEqual(TEXT("and so does the pawn's"), GetDefault<ACrustBucketPawn>()->RollVerticalScale, 1.f);
	const FRollRun Flat = TraceRollWith(Clock(10.f), 240, [](FShipFlightModel& M) { M.RollVerticalScale = 0.f; });
	TestTrue(FString::Printf(TEXT("Scale 0: a 10 o'clock roll goes nowhere vertically (%f cm up) and still far left (%f)"), Flat.DispUp(239), -Flat.DispRight(239)), FMath::Abs(Flat.DispUp(239)) < 80.f && -Flat.DispRight(239) > 1800.f);
	const FRollRun Tall = TraceRollWith(Clock(10.f), 240, [](FShipFlightModel& M) { M.RollVerticalScale = 2.f; });
	TestTrue(FString::Printf(TEXT("Scale 2: it goes much higher (%f cm against %f)"), Tall.DispUp(239), Base.DispUp(239)), Tall.DispUp(239) > 1.3f * Base.DispUp(239));
	return true;
}

// ================================================================ the model: roll or thrust

R3_TEST(FDirCone, "Test.RollDirection.Model.WithinTwentyDegreesOfStraightUpOrDownIsThrustEverythingElseIsARollAndNeutralIsNothing")
bool FDirCone::RunTest(const FString&)
{
	// Inside the cone (the exact edge is not tested): thrust, whichever side the stick leans to.
	for (const float Deg : { 0.f, 10.f, 17.f })
	{
		for (const bool bUp : { true, false })
		{
			for (const bool bRight : { true, false })
			{
				const FVector2D S = OffVertical(Deg, bUp, bRight);
				FShipFlightModel M;
				const EPick Got = PickFor(static_cast<float>(S.X), static_cast<float>(S.Y), M);
				TestTrue(FString::Printf(TEXT("%g degrees %s of straight %s: expected %s, got %s"), Deg, bRight ? TEXT("right") : TEXT("left"), bUp ? TEXT("up") : TEXT("down"), PickName(bUp ? EPick::ThrustUp : EPick::ThrustDown), PickName(Got)), Got == (bUp ? EPick::ThrustUp : EPick::ThrustDown));
			}
		}
	}
	// Outside the cone: a roll, even when the stick is mostly vertical.
	for (const float Deg : { 23.f, 30.f, 45.f, 60.f, 80.f, 90.f })
	{
		for (const bool bUp : { true, false })
		{
			for (const bool bRight : { true, false })
			{
				const FVector2D S = OffVertical(Deg, bUp, bRight);
				FShipFlightModel M;
				const EPick Got = PickFor(static_cast<float>(S.X), static_cast<float>(S.Y), M);
				TestTrue(FString::Printf(TEXT("%g degrees %s of straight %s: expected a roll, got %s"), Deg, bRight ? TEXT("right") : TEXT("left"), bUp ? TEXT("up") : TEXT("down"), PickName(Got)), Got == EPick::Roll);
				if (Got == EPick::Roll) { TestEqual(FString::Printf(TEXT("%g degrees %s of %s: it spins to the stick's side"), Deg, bRight ? TEXT("right") : TEXT("left"), bUp ? TEXT("up") : TEXT("down")), M.GetLastBarrelRollDirection(), bRight ? 1 : -1); }
			}
		}
	}
	// The old dominant-axis rule is gone: (0.6, 0.7) was thrust up, it is a roll now; (0.4, 0.9) is 24 degrees off vertical.
	{
		FShipFlightModel M;
		TestTrue(TEXT("Stick (0.6, 0.7), 40 degrees off vertical: a roll (it was a thrust up)"), PickFor(0.6f, 0.7f, M) == EPick::Roll);
		TestTrue(TEXT("Stick (0.4, 0.9), 24 degrees off vertical: a roll (it was a thrust up)"), PickFor(0.4f, 0.9f, M) == EPick::Roll);
		TestTrue(TEXT("Stick (0.3, 0.9), 18 degrees off vertical: still a thrust up"), PickFor(0.3f, 0.9f, M) == EPick::ThrustUp);
	}
	// Neutral and a weak push: nothing at all.
	for (const FVector2D& S : { FVector2D(0.0, 0.0), FVector2D(0.3, 0.0) })
	{
		FShipFlightModel M;
		const EPick Got = PickFor(static_cast<float>(S.X), static_cast<float>(S.Y), M);
		TestTrue(FString::Printf(TEXT("Stick (%g, %g): nothing, got %s"), S.X, S.Y, PickName(Got)), Got == EPick::Nothing);
		TestEqual(TEXT("... no roll was counted as refused"), M.GetRollRefusedCount(), 0);
		TestTrue(FString::Printf(TEXT("... nothing was drained (%f)"), M.GetBoostMeter()), M.GetBoostMeter() >= 0.999f);
		TestEqual(TEXT("... no roll"), M.GetBarrelRollCount(), 0);
	}
	return true;
}

R3_TEST(FDirConeTunable, "Test.RollDirection.Model.ThrustConeDegIsATunable")
bool FDirConeTunable::RunTest(const FString&)
{
	const FShipFlightModel Probe;
	TestEqual(TEXT("ThrustConeDeg defaults to 20"), Probe.ThrustConeDeg, 20.f);
	TestEqual(TEXT("and so does the pawn's"), GetDefault<ACrustBucketPawn>()->ThrustConeDeg, 20.f);
	const FVector2D Thirty = OffVertical(30.f, true, true);
	const FVector2D Ten = OffVertical(10.f, true, true);
	FShipFlightModel M;
	TestTrue(TEXT("Cone 40: a stick 30 degrees off vertical thrusts"), PickFor(static_cast<float>(Thirty.X), static_cast<float>(Thirty.Y), [](FShipFlightModel& F) { F.ThrustConeDeg = 40.f; }, M) == EPick::ThrustUp);
	TestTrue(TEXT("Cone 5: a stick 10 degrees off vertical rolls"), PickFor(static_cast<float>(Ten.X), static_cast<float>(Ten.Y), [](FShipFlightModel& F) { F.ThrustConeDeg = 5.f; }, M) == EPick::Roll);
	TestTrue(TEXT("Cone 5: straight up still thrusts"), PickFor(0.f, 1.f, [](FShipFlightModel& F) { F.ThrustConeDeg = 5.f; }, M) == EPick::ThrustUp);
	return true;
}

R3_TEST(FDirDiagonalRollsAreStillOneRoll, "Test.RollDirection.Model.ADiagonalRollCostsTenPercentHasTheOldCooldownAndNeverThrusts")
bool FDirDiagonalRollsAreStillOneRoll::RunTest(const FString&)
{
	for (const FVector2D& S : { Clock(10.f), Clock(4.f), OffVertical(25.f, true, true) })
	{
		FShipFlightModel M = Fresh();
		const float Before = M.GetBoostMeter();
		float MaxThrust = 0.f;
		float AfterPress = Before;
		for (int32 i = 0; i < 60; ++i)   // A held on for a second with the stick kept where it was: one roll, never a thrust
		{
			M.Step(Dt, Thr(true, S));
			if (i == 0) { AfterPress = M.GetBoostMeter(); }   // the cost is taken on the press frame; the meter refills (0.05/s) afterwards
			MaxThrust = FMath::Max(MaxThrust, FMath::Abs(M.GetThrustSpeed()));
		}
		TestEqual(FString::Printf(TEXT("Stick (%g, %g): one roll"), S.X, S.Y), M.GetBarrelRollCount(), 1);
		TestTrue(FString::Printf(TEXT("Stick (%g, %g): 10 percent of the meter on the press frame (%f -> %f)"), S.X, S.Y, Before, AfterPress), Near(Before - AfterPress, 0.10f, 0.01f));
		TestTrue(FString::Printf(TEXT("Stick (%g, %g): and the held A never turned into a thrust (%f)"), S.X, S.Y, MaxThrust), MaxThrust < 0.5f);
	}
	return true;
}

// ================================================================ the pawn: the real input path

namespace RollDir
{
	struct FPawnFlight { FVector End = FVector::ZeroVector; int32 Rolls = 0; int32 LastDir = 0; bool bOk = false; };

	/** A weighty pawn, settled, the thruster button pressed once with the left stick at Stick (pushed on the press frame and one more, then neutral), 3 s of hands-off flight. bRoll false: the control (same stick, no button). */
	inline FPawnFlight FlyStick(FAutomationTestBase& T, FVector2D Stick, bool bRoll)
	{
		FPawnFlight F;
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!CtlTest::Setup(T, W, P, true)) { return F; }
		CtlTest::FReleaseAll Guard(W);
		CtlTest::FPawnEvents Ev(*P);
		if (bRoll)
		{
			CtlTest::PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, static_cast<float>(Stick.X), static_cast<float>(Stick.Y));
		}
		else
		{
			CtlTest::FSticks S;
			S.LX = static_cast<float>(Stick.X);
			S.LY = static_cast<float>(Stick.Y);
			CtlTest::Feed(W, S);
			W.Tick(CtlTest::Frame);
			CtlTest::Feed(W, S);
			W.Tick(CtlTest::Frame);
			CtlTest::Feed(W, CtlTest::FSticks());
		}
		W.Release(EKeys::Gamepad_FaceButton_Bottom);
		CtlTest::Wait(W, 3.f);
		F.End = P->GetActorLocation();
		F.Rolls = Ev.Rolls;
		F.LastDir = Ev.LastRollDirection;
		F.bOk = true;
		return F;
	}

	/** The same with keys: Keys are held for two frames (with Space for the roll, without for the control), then let go, 3 s of flight. */
	inline FPawnFlight FlyKeys(FAutomationTestBase& T, const TArray<FKey>& Keys, bool bRoll)
	{
		FPawnFlight F;
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!CtlTest::Setup(T, W, P, true)) { return F; }
		CtlTest::FReleaseAll Guard(W);
		CtlTest::FPawnEvents Ev(*P);
		for (const FKey& K : Keys) { W.Press(K); }
		if (bRoll) { W.Press(EKeys::SpaceBar); }
		W.Tick(2 * CtlTest::Frame);
		for (const FKey& K : Keys) { W.Release(K); }
		W.Release(EKeys::SpaceBar);
		CtlTest::Wait(W, 3.f);
		F.End = P->GetActorLocation();
		F.Rolls = Ev.Rolls;
		F.LastDir = Ev.LastRollDirection;
		F.bOk = true;
		return F;
	}

	/** Checks a rolled flight against its control: the displacement is in the stick's direction in the right / up plane (Y right, Z up for a pawn spawned at the origin), about 3500 cm (T-087). */
	inline void CheckPawnRoll(FAutomationTestBase& T, const FPawnFlight& Rolled, const FPawnFlight& Control, FVector2D Stick, const FString& Label)
	{
		const FVector D = Rolled.End - Control.End;
		const float Right = static_cast<float>(D.Y);
		const float Up = static_cast<float>(D.Z);
		T.TestEqual(FString::Printf(TEXT("%s: one roll"), *Label), Rolled.Rolls, 1);
		T.TestEqual(FString::Printf(TEXT("%s: the control did not roll"), *Label), Control.Rolls, 0);
		T.TestTrue(FString::Printf(TEXT("%s: it ended %f cm right and %f cm up (%f degrees in the plane, stick %f)"), *Label, Right, Up, PlaneAngleDeg(Right, Up), PlaneAngleDeg(static_cast<float>(Stick.X), static_cast<float>(Stick.Y))),
			AngleDiff(PlaneAngleDeg(Right, Up), PlaneAngleDeg(static_cast<float>(Stick.X), static_cast<float>(Stick.Y))) < 8.f);
		T.TestTrue(FString::Printf(TEXT("%s: about 3500 cm in that plane (%f)"), *Label, PlaneLength(Right, Up)), PlaneLength(Right, Up) > 2520.f && PlaneLength(Right, Up) < 4480.f);
		if (Stick.X != 0.0) { T.TestEqual(FString::Printf(TEXT("%s: the spin goes to the horizontal side"), *Label), Rolled.LastDir, Stick.X > 0.0 ? 1 : -1); }
	}
}

CONTROLS_TEST(FDirPawnStick, "Test.RollDirection.Input.AWithTheLeftStickAtAnyClockPositionRollsThatWayInTheRightAndUpPlane")
bool FDirPawnStick::RunTest(const FString&)
{
	for (const float Hour : { 10.f, 4.f, 3.f, 9.f, 1.5f, 7.5f })
	{
		const FVector2D Stick = Clock(Hour);
		const FPawnFlight Control = FlyStick(*this, Stick, false);
		const FPawnFlight Rolled = FlyStick(*this, Stick, true);
		if (!TestTrue(TEXT("The flights ran"), Control.bOk && Rolled.bOk)) { return false; }
		CheckPawnRoll(*this, Rolled, Control, Stick, FString::Printf(TEXT("Stick at %s"), HourName(Hour)));
	}
	// 10 o'clock: left and up; 4 o'clock: right and down: the signs, spelled out.
	{
		const FPawnFlight Ctl = FlyStick(*this, Clock(10.f), false);
		const FPawnFlight Roll = FlyStick(*this, Clock(10.f), true);
		TestTrue(FString::Printf(TEXT("10 o'clock ends left (%f) and above (%f)"), Roll.End.Y - Ctl.End.Y, Roll.End.Z - Ctl.End.Z), Roll.End.Y - Ctl.End.Y < -2100.0 && Roll.End.Z - Ctl.End.Z > 840.0);
	}
	{
		const FPawnFlight Ctl = FlyStick(*this, Clock(4.f), false);
		const FPawnFlight Roll = FlyStick(*this, Clock(4.f), true);
		TestTrue(FString::Printf(TEXT("4 o'clock ends right (%f) and below (%f)"), Roll.End.Y - Ctl.End.Y, Roll.End.Z - Ctl.End.Z), Roll.End.Y - Ctl.End.Y > 2100.0 && Roll.End.Z - Ctl.End.Z < -840.0);
	}
	return true;
}

CONTROLS_TEST(FDirPawnKeys, "Test.RollDirection.Input.SpaceWithAOrDRollsSidewaysWithWOrSAlsoDiagonallyUpOrDown")
bool FDirPawnKeys::RunTest(const FString&)
{
	struct FKeys { TArray<FKey> Keys; FVector2D Stick; const TCHAR* Name; };
	const TArray<FKeys> Cases = {
		{ { EKeys::A }, FVector2D(-1.0, 0.0), TEXT("Space + A") },
		{ { EKeys::D }, FVector2D(1.0, 0.0), TEXT("Space + D") },
		{ { EKeys::W, EKeys::A }, FVector2D(-1.0, 1.0), TEXT("Space + W + A") },
		{ { EKeys::W, EKeys::D }, FVector2D(1.0, 1.0), TEXT("Space + W + D") },
		{ { EKeys::S, EKeys::A }, FVector2D(-1.0, -1.0), TEXT("Space + S + A") },
		{ { EKeys::S, EKeys::D }, FVector2D(1.0, -1.0), TEXT("Space + S + D") } };
	for (const FKeys& C : Cases)
	{
		const FPawnFlight Control = FlyKeys(*this, C.Keys, false);
		const FPawnFlight Rolled = FlyKeys(*this, C.Keys, true);
		if (!TestTrue(TEXT("The flights ran"), Control.bOk && Rolled.bOk)) { return false; }
		CheckPawnRoll(*this, Rolled, Control, C.Stick, C.Name);
	}
	return true;
}

CONTROLS_TEST(FDirPawnCone, "Test.RollDirection.Input.AWithTheStickInsideTheConeThrustsAndOutsideItRolls")
bool FDirPawnCone::RunTest(const FString&)
{
	for (const bool bInside : { true, false })
	{
		const FVector2D Stick = OffVertical(bInside ? 15.f : 25.f, true, true);
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!CtlTest::Setup(*this, W, P)) { return false; }
		CtlTest::FReleaseAll Guard(W);
		CtlTest::FPawnEvents Ev(*P);
		CtlTest::FSticks S;
		S.LX = static_cast<float>(Stick.X);
		S.LY = static_cast<float>(Stick.Y);
		CtlTest::Feed(W, S);
		W.Press(EKeys::Gamepad_FaceButton_Bottom);
		float MaxThrust = 0.f;
		for (int32 i = 0; i < 60; ++i)
		{
			CtlTest::Feed(W, S);
			W.Tick(CtlTest::Frame);
			MaxThrust = FMath::Max(MaxThrust, FMath::Abs(P->GetFlightModel().GetThrustSpeed()));
		}
		if (bInside)
		{
			TestEqual(TEXT("15 degrees off straight up: no roll"), Ev.Rolls, 0);
			TestTrue(FString::Printf(TEXT("15 degrees off straight up: it thrusts (%f cm/s)"), MaxThrust), MaxThrust > 3900.f);
		}
		else
		{
			TestEqual(TEXT("25 degrees off straight up: a roll"), Ev.Rolls, 1);
			TestTrue(FString::Printf(TEXT("25 degrees off straight up: no thrust (%f cm/s)"), MaxThrust), MaxThrust < 0.5f);
		}
		W.Release(EKeys::Gamepad_FaceButton_Bottom);
	}
	return true;
}

CONTROLS_TEST(FDirPawnTunable, "Test.RollDirection.Pawn.RollVerticalScaleOnThePawnReachesTheModel")
bool FDirPawnTunable::RunTest(const FString&)
{
	auto Fly = [](bool bRoll, float Scale, FVector& Out)
	{
		FQaTestWorld W;
		if (!W.IsReady()) { return false; }
		ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([Scale](ACrustBucketPawn* Pawn) { Pawn->RollVerticalScale = Scale; });
		if (!P) { return false; }
		P->SetDebugInput(FlightTest::MakeInput());
		W.Tick(0.3f);
		FShipInput In = FlightTest::MakeInput();
		In.Steer = Clock(10.f);
		In.bThruster = bRoll;
		P->SetDebugInput(In);
		W.Tick(FlightTest::Dt);
		P->SetDebugInput(FlightTest::MakeInput());
		W.Tick(3.f);
		Out = P->GetActorLocation();
		return true;
	};
	FVector Control, Full, Flat;
	if (!TestTrue(TEXT("The flights ran"), Fly(false, 1.f, Control) && Fly(true, 1.f, Full) && Fly(true, 0.f, Flat))) { return false; }
	TestTrue(FString::Printf(TEXT("Scale 1: the 10 o'clock roll climbs (%f cm)"), Full.Z - Control.Z), Full.Z - Control.Z > 600.0);
	TestTrue(FString::Printf(TEXT("Scale 0 on the pawn: it does not (%f cm)"), Flat.Z - Control.Z), FMath::Abs(Flat.Z - Control.Z) < 80.0);
	return true;
}
