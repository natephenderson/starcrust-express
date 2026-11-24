// T-038 (code task T-039): full loops. Spec: Design Doc "Controls" (T-037): the 70 degree pitch limit is removed, holding up or down flies a full loop,
// the chase camera follows the ship's own up vector so the ship never flips relative to the camera mid-loop, Level Out (C, L3 + R3) still returns to flat
// from any attitude, including upside down.
// T-041 (code task T-042): roll auto-level is REMOVED, so an upside-down ship with no input STAYS upside down (only Level Out rights it). The camera still
// follows the ship's up in loops and manual rolls; only a BARREL ROLL is excluded (see BarrelRollCameraTests.cpp).
//
// Numbers: TurnRate 63 deg/s (T-071, was 90), so a full loop with the stick held takes 5.7 s (343 frames at 60 Hz). The loop tests run with the instant
// handling (no turn ramp, no velocity lag: FlightTest::Snappy and the pawn helpers' default) so these numbers stay exact; the ramp is tested in WeightyHandlingTests.cpp.
//
// API the Programmer is expected to provide: nothing new for these tests. They use FShipFlightModel::Step, SetOrientation, GetForward, GetOrientation,
// GetPitchDeg, GetRollDeg, IsLevelingOut, and on the pawn the Camera component (UCameraComponent) and the real input path (W / S keys, left stick Y).
// FShipFlightModel::MaxPitchDeg may be deleted or left unused: no test reads it.
//
// Camera check: the angle between the camera component's world up vector and the ship's up vector is under 30 degrees on every frame of the loop
// (the spring arm has rotation lag, so some angle is expected; a flip is 180).

#include "ControlsTestHelpers.h"

#define LOOP_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define LOOP_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, LOOP_FLAGS)

namespace LoopT
{
	/** Tracks how far the nose has turned in the vertical plane of the start heading (degrees, unwrapped, nose up positive). */
	struct FLoopAngle
	{
		FVector Level0 = FVector::ForwardVector;   // the start heading, horizontal
		float PrevDeg = 0.f;
		float TotalDeg = 0.f;

		static float PlaneDeg(const FVector& Fwd, const FVector& Level)
		{
			return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Fwd.Z), static_cast<float>(FVector::DotProduct(Fwd, Level))));
		}
		void Start(const FVector& Fwd)
		{
			Level0 = FVector(Fwd.X, Fwd.Y, 0.0).GetSafeNormal();
			PrevDeg = PlaneDeg(Fwd, Level0);
			TotalDeg = 0.f;
		}
		void Update(const FVector& Fwd)
		{
			const float Now = PlaneDeg(Fwd, Level0);
			TotalDeg += FMath::UnwindDegrees(Now - PrevDeg);
			PrevDeg = Now;
		}
	};

	struct FLoopStats
	{
		float MaxFwdZ = -2.f;
		float MinFwdZ = 2.f;
		float MinFwdAlongStart = 2.f;
		float MinUpZ = 2.f;
		float MaxSideDrift = 0.f;
		bool bAllFinite = true;
	};

	inline void LoopAccumulate(FLoopStats& S, const FVector& Fwd, const FVector& Up, const FVector& Start)
	{
		S.MaxFwdZ = FMath::Max(S.MaxFwdZ, static_cast<float>(Fwd.Z));
		S.MinFwdZ = FMath::Min(S.MinFwdZ, static_cast<float>(Fwd.Z));
		S.MinFwdAlongStart = FMath::Min(S.MinFwdAlongStart, static_cast<float>(FVector::DotProduct(Fwd, Start)));
		S.MinUpZ = FMath::Min(S.MinUpZ, static_cast<float>(Up.Z));
		const FVector Side = FVector::CrossProduct(Start, FVector::UpVector).GetSafeNormal();
		S.MaxSideDrift = FMath::Max(S.MaxSideDrift, FMath::Abs(static_cast<float>(FVector::DotProduct(Fwd, Side))));
		S.bAllFinite = S.bAllFinite && FlightTest::IsFiniteVec(Fwd) && FlightTest::IsFiniteVec(Up);
	}

	/** An upside-down level ship: rolled 180 degrees about its own forward axis. */
	inline FQuat LoopInvertedLevel() { return FQuat(FVector::ForwardVector, PI); }
}

using namespace LoopT;

// ---------------------------------------------------------------- model: loops

LOOP_TEST(FLoopModelUp, "Test.Loop.Model.HoldingPitchUpFliesAFullLoopThroughVerticalAndInvertedAndBackToTheStartHeading")
bool FLoopModelUp::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	const FVector Start = M.GetForward();
	FLoopAngle Angle;
	Angle.Start(Start);
	FLoopStats S;
	const FShipInput In = FlightTest::MakeInput(false, FVector2D(0, 1));
	for (int32 i = 0; i < 343; ++i)   // 5.7 s at 63 deg/s
	{
		M.Step(FlightTest::Dt, In);
		Angle.Update(M.GetForward());
		LoopAccumulate(S, M.GetForward(), M.GetOrientation().GetUpVector(), Start);
	}
	TestTrue(TEXT("Everything stayed finite"), S.bAllFinite);
	TestTrue(FString::Printf(TEXT("The nose went through straight up (max forward.Z %f)"), S.MaxFwdZ), S.MaxFwdZ > 0.999f);
	TestTrue(FString::Printf(TEXT("The ship went inverted (min up.Z %f)"), S.MinUpZ), S.MinUpZ < -0.99f);
	TestTrue(FString::Printf(TEXT("The nose pointed back the way it came (min forward along the start heading %f)"), S.MinFwdAlongStart), S.MinFwdAlongStart < -0.99f);
	TestTrue(FString::Printf(TEXT("The nose turned a full 360 degrees in pitch (%f)"), Angle.TotalDeg), Angle.TotalDeg > 355.f && Angle.TotalDeg < 365.f);
	TestTrue(FString::Printf(TEXT("Heading never drifted sideways (max %f)"), S.MaxSideDrift), S.MaxSideDrift < 0.01f);
	TestTrue(FString::Printf(TEXT("Back near the start heading and level (%f deg off)"), FlightTest::AngleDeg(Start, M.GetForward())), FlightTest::AngleDeg(Start, M.GetForward()) < 3.f);
	TestTrue(FString::Printf(TEXT("Right way up again (up.Z %f)"), M.GetOrientation().GetUpVector().Z), M.GetOrientation().GetUpVector().Z > 0.99);
	return true;
}

LOOP_TEST(FLoopModelDown, "Test.Loop.Model.HoldingPitchDownFliesAFullLoopTheOtherWay")
bool FLoopModelDown::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	const FVector Start = M.GetForward();
	FLoopAngle Angle;
	Angle.Start(Start);
	FLoopStats S;
	const FShipInput In = FlightTest::MakeInput(false, FVector2D(0, -1));
	for (int32 i = 0; i < 343; ++i)
	{
		M.Step(FlightTest::Dt, In);
		Angle.Update(M.GetForward());
		LoopAccumulate(S, M.GetForward(), M.GetOrientation().GetUpVector(), Start);
	}
	TestTrue(TEXT("Everything stayed finite"), S.bAllFinite);
	TestTrue(FString::Printf(TEXT("The nose went through straight down (min forward.Z %f)"), S.MinFwdZ), S.MinFwdZ < -0.999f);
	TestTrue(FString::Printf(TEXT("The ship went inverted (min up.Z %f)"), S.MinUpZ), S.MinUpZ < -0.99f);
	TestTrue(FString::Printf(TEXT("The nose turned a full -360 degrees in pitch (%f)"), Angle.TotalDeg), Angle.TotalDeg < -355.f && Angle.TotalDeg > -365.f);
	TestTrue(FString::Printf(TEXT("Heading never drifted sideways (max %f)"), S.MaxSideDrift), S.MaxSideDrift < 0.01f);
	TestTrue(FString::Printf(TEXT("Back near the start heading (%f deg off)"), FlightTest::AngleDeg(Start, M.GetForward())), FlightTest::AngleDeg(Start, M.GetForward()) < 3.f);
	return true;
}

LOOP_TEST(FLoopModelKeepsGoing, "Test.Loop.Model.PitchKeepsTurningAfterOneLoopWithNoClampTwoLoopsInEightSeconds")
bool FLoopModelKeepsGoing::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	const FVector Start = M.GetForward();
	FLoopAngle Angle;
	Angle.Start(Start);
	const FShipInput In = FlightTest::MakeInput(false, FVector2D(0, 1));
	float Prev = 0.f;
	for (int32 i = 0; i < 686; ++i)   // 11.4 s: two loops
	{
		M.Step(FlightTest::Dt, In);
		Angle.Update(M.GetForward());
		if (i > 0 && Angle.TotalDeg < Prev - 0.01f) { AddError(FString::Printf(TEXT("The nose turned back at frame %d (%f -> %f)"), i, Prev, Angle.TotalDeg)); break; }
		Prev = Angle.TotalDeg;
	}
	TestTrue(FString::Printf(TEXT("Two full loops in 11.4 s (%f deg)"), Angle.TotalDeg), Angle.TotalDeg > 715.f && Angle.TotalDeg < 725.f);
	TestTrue(FString::Printf(TEXT("Back at the start heading (%f deg off)"), FlightTest::AngleDeg(Start, M.GetForward())), FlightTest::AngleDeg(Start, M.GetForward()) < 3.f);
	return true;
}

LOOP_TEST(FLoopModelBoostLoop, "Test.Loop.Model.LoopWorksWhileBoosting")
bool FLoopModelBoostLoop::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	FLoopAngle Angle;
	Angle.Start(M.GetForward());
	const FShipInput In = FlightTest::MakeInput(true, FVector2D(0, 1));
	for (int32 i = 0; i < 343; ++i)
	{
		M.Step(FlightTest::Dt, In);
		Angle.Update(M.GetForward());
	}
	TestTrue(FString::Printf(TEXT("Full loop while boosting (%f deg)"), Angle.TotalDeg), Angle.TotalDeg > 355.f && Angle.TotalDeg < 365.f);
	TestTrue(FString::Printf(TEXT("Speed is a boost speed, not clamped by the loop (%f)"), M.GetSpeed()), M.GetSpeed() > M.TopSpeed + 1000.f);
	return true;
}

// ---------------------------------------------------------------- model: auto-level and level out from upside down

LOOP_TEST(FLoopAutoLevelNotWhileSteering, "Test.Loop.Model.UpsideDownShipStaysUpsideDownWhileSteering")
bool FLoopAutoLevelNotWhileSteering::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	M.SetOrientation(LoopInvertedLevel());
	float MaxUpZ = -2.f;
	for (int32 i = 0; i < 60; ++i)   // 1 s of yaw: the ship stays upside down
	{
		M.Step(FlightTest::Dt, FlightTest::MakeInput(false, FVector2D(1, 0)));
		MaxUpZ = FMath::Max(MaxUpZ, static_cast<float>(M.GetOrientation().GetUpVector().Z));
	}
	TestTrue(FString::Printf(TEXT("Still upside down while yawing (max up.Z %f)"), MaxUpZ), MaxUpZ < -0.99f);
	// Same with a pitch input.
	FShipFlightModel P;
	FlightTest::Snappy(P);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(P);
	P.SetOrientation(LoopInvertedLevel());
	float MaxUpZPitch = -2.f;
	for (int32 i = 0; i < 20; ++i)   // 0.33 s of pitch: 21 degrees, still mostly upside down
	{
		P.Step(FlightTest::Dt, FlightTest::MakeInput(false, FVector2D(0, 1)));
		MaxUpZPitch = FMath::Max(MaxUpZPitch, static_cast<float>(P.GetOrientation().GetUpVector().Z));
	}
	TestTrue(FString::Printf(TEXT("Not rolled upright while pitching (max up.Z %f)"), MaxUpZPitch), MaxUpZPitch < -0.8f);
	return true;
}

LOOP_TEST(FLoopAutoLevelFromUpsideDown, "Test.Loop.Model.NoInputKeepsAnUpsideDownShipUpsideDownNothingRightsItButLevelOut")
bool FLoopAutoLevelFromUpsideDown::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	M.SetOrientation(LoopInvertedLevel());
	const FVector Fwd0 = M.GetForward();
	for (int32 i = 0; i < 60 * 5; ++i)
	{
		M.Step(FlightTest::Dt, FlightTest::MakeInput());
		if (!FlightTest::IsFiniteVec(M.GetForward())) { AddError(TEXT("Not finite")); return false; }
	}
	TestTrue(FString::Printf(TEXT("Still upside down after 5 s of no input (up.Z %f)"), M.GetOrientation().GetUpVector().Z), M.GetOrientation().GetUpVector().Z < -0.999);
	TestTrue(FString::Printf(TEXT("Nose direction unchanged (%f deg)"), FlightTest::AngleDeg(Fwd0, M.GetForward())), FlightTest::AngleDeg(Fwd0, M.GetForward()) < 0.5f);
	return true;
}

LOOP_TEST(FLoopLevelOutFromUpsideDown, "Test.Loop.Model.LevelOutStillReturnsToFlatFromUpsideDown")
bool FLoopLevelOutFromUpsideDown::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	M.SetOrientation(LoopInvertedLevel());
	FShipInput Tap = FlightTest::MakeInput();
	Tap.bLevelOut = true;
	M.Step(FlightTest::Dt, Tap);
	TestTrue(TEXT("Level Out is latched"), M.IsLevelingOut());
	for (int32 i = 0; i < 60 * 4; ++i) { M.Step(FlightTest::Dt, FlightTest::MakeInput()); }
	TestFalse(TEXT("Level Out finished"), M.IsLevelingOut());
	TestTrue(FString::Printf(TEXT("Level: roll %f, pitch %f"), M.GetRollDeg(), M.GetPitchDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f && FMath::Abs(M.GetPitchDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Right way up (up.Z %f)"), M.GetOrientation().GetUpVector().Z), M.GetOrientation().GetUpVector().Z > 0.9999);
	return true;
}

LOOP_TEST(FLoopLevelOutMidLoop, "Test.Loop.Model.LevelOutStillReturnsToFlatFromTheBackOfALoop")
bool FLoopLevelOutMidLoop::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	FlightTest::Settle(M);
	FlightTest::Run(M, 3.5f, FlightTest::MakeInput(false, FVector2D(0, 1)));   // 220 degrees round: upside down, nose pointing back and down
	TestTrue(FString::Printf(TEXT("Set up: upside down (up.Z %f)"), M.GetOrientation().GetUpVector().Z), M.GetOrientation().GetUpVector().Z < -0.5);
	FShipInput Tap = FlightTest::MakeInput();
	Tap.bLevelOut = true;
	M.Step(FlightTest::Dt, Tap);
	for (int32 i = 0; i < 60 * 5; ++i) { M.Step(FlightTest::Dt, FlightTest::MakeInput()); }
	TestFalse(TEXT("Level Out finished"), M.IsLevelingOut());
	TestTrue(FString::Printf(TEXT("Level: roll %f, pitch %f"), M.GetRollDeg(), M.GetPitchDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f && FMath::Abs(M.GetPitchDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Right way up (up.Z %f)"), M.GetOrientation().GetUpVector().Z), M.GetOrientation().GetUpVector().Z > 0.9999);
	return true;
}

LOOP_TEST(FLoopLevelOutStraightUp, "Test.Loop.Model.LevelOutWorksWhenPointingExactlyStraightUpOrDown")
bool FLoopLevelOutStraightUp::RunTest(const FString&)
{
	// The top of a loop (nose exactly vertical) is where the horizon-relative maths is degenerate: Level Out must still get the ship flat.
	for (const float PitchDegrees : { 90.f, -90.f })
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
		FlightTest::Settle(M);
		// Rotating about the right axis (+Y) by a positive angle lowers the nose, so negate for nose up.
		M.SetOrientation(FQuat(FVector::RightVector, FMath::DegreesToRadians(-static_cast<double>(PitchDegrees))));
		TestTrue(FString::Printf(TEXT("Set up: pitch %f"), M.GetPitchDeg()), FMath::Abs(FMath::Abs(M.GetPitchDeg()) - 90.f) < 0.01f);
		FShipInput Tap = FlightTest::MakeInput();
		Tap.bLevelOut = true;
		M.Step(FlightTest::Dt, Tap);
		for (int32 i = 0; i < 60 * 5; ++i) { M.Step(FlightTest::Dt, FlightTest::MakeInput()); }
		TestTrue(FString::Printf(TEXT("Start pitch %g: ends level (pitch %f, roll %f)"), PitchDegrees, M.GetPitchDeg(), M.GetRollDeg()), FMath::Abs(M.GetPitchDeg()) < 1.f && FMath::Abs(M.GetRollDeg()) < 1.f);
		TestTrue(TEXT("Finite"), FlightTest::IsFiniteVec(M.GetForward()));
	}
	return true;
}

// ---------------------------------------------------------------- pawn: loops through the real input path, camera never flips

namespace LoopT
{
	struct FPawnLoopResult
	{
		float TotalDeg = 0.f;
		float MaxCameraUpAngle = 0.f;       // camera up vs ship up, degrees
		float MaxCameraFwdAngle = 0.f;      // camera view direction vs ship forward, degrees
		float MinBehind = 1.0e9f;           // (ship - camera) . ship forward, cm: positive = the camera is behind the ship
		float MaxFwdZ = -2.f;
		float MinFwdZ = 2.f;
		float MinUpZ = 2.f;
		float MaxSideDrift = 0.f;
		int32 FrameAtFullLoop = -1;
		float AngleToStartAtFullLoop = 999.f;
		bool bFinite = true;
	};

	/** Holds the loop input for up to MaxSeconds (a key or a stick, set by the caller) and samples every frame. Stops a frame after the nose has turned 360 degrees. */
	inline FPawnLoopResult FlyLoop(FQaPlayerWorld& W, ACrustBucketPawn* P, const CtlTest::FSticks& Sticks, float MaxSeconds)
	{
		FPawnLoopResult R;
		const FVector Start = P->GetFlightModel().GetForward();
		FLoopAngle Angle;
		Angle.Start(Start);
		const int32 Frames = FMath::RoundToInt(MaxSeconds * 60.f);
		for (int32 i = 0; i < Frames; ++i)
		{
			CtlTest::Feed(W, Sticks);
			W.Tick(CtlTest::Frame);
			const FVector Fwd = P->GetFlightModel().GetForward();
			const FVector ShipUp = P->GetActorUpVector();
			Angle.Update(Fwd);
			R.TotalDeg = Angle.TotalDeg;
			if (!FlightTest::IsFiniteVec(P->GetActorLocation()) || !FlightTest::IsFiniteVec(Fwd)) { R.bFinite = false; break; }
			R.MaxCameraUpAngle = FMath::Max(R.MaxCameraUpAngle, FlightTest::AngleDeg(P->Camera->GetUpVector(), ShipUp));
			R.MaxCameraFwdAngle = FMath::Max(R.MaxCameraFwdAngle, FlightTest::AngleDeg(P->Camera->GetForwardVector(), P->GetActorForwardVector()));
			R.MinBehind = FMath::Min(R.MinBehind, static_cast<float>(FVector::DotProduct(P->GetActorLocation() - P->Camera->GetComponentLocation(), P->GetActorForwardVector())));
			R.MaxFwdZ = FMath::Max(R.MaxFwdZ, static_cast<float>(Fwd.Z));
			R.MinFwdZ = FMath::Min(R.MinFwdZ, static_cast<float>(Fwd.Z));
			R.MinUpZ = FMath::Min(R.MinUpZ, static_cast<float>(ShipUp.Z));
			const FVector Side = FVector::CrossProduct(Start, FVector::UpVector).GetSafeNormal();
			R.MaxSideDrift = FMath::Max(R.MaxSideDrift, FMath::Abs(static_cast<float>(FVector::DotProduct(Fwd, Side))));
			if (R.FrameAtFullLoop < 0 && FMath::Abs(Angle.TotalDeg) >= 358.f)
			{
				R.FrameAtFullLoop = i;
				R.AngleToStartAtFullLoop = FlightTest::AngleDeg(Start, Fwd);
				break;
			}
		}
		return R;
	}

	inline void CheckLoopResult(FAutomationTestBase& T, const TCHAR* Label, const FPawnLoopResult& R, bool bUp)
	{
		T.TestTrue(FString::Printf(TEXT("%s: stayed finite"), Label), R.bFinite);
		T.TestTrue(FString::Printf(TEXT("%s: completed a full loop within 6 s (turned %f deg, frame %d)"), Label, R.TotalDeg, R.FrameAtFullLoop), R.FrameAtFullLoop >= 0 && R.FrameAtFullLoop < 360);
		T.TestTrue(FString::Printf(TEXT("%s: the nose went through vertical (fwd.Z max %f, min %f)"), Label, R.MaxFwdZ, R.MinFwdZ), bUp ? R.MaxFwdZ > 0.99f : R.MinFwdZ < -0.99f);
		T.TestTrue(FString::Printf(TEXT("%s: the ship went inverted (min up.Z %f)"), Label, R.MinUpZ), R.MinUpZ < -0.9f);
		T.TestTrue(FString::Printf(TEXT("%s: back near the start heading when the loop closed (%f deg off)"), Label, R.AngleToStartAtFullLoop), R.AngleToStartAtFullLoop < 10.f);
		T.TestTrue(FString::Printf(TEXT("%s: no sideways drift (%f)"), Label, R.MaxSideDrift), R.MaxSideDrift < 0.05f);
		T.TestTrue(FString::Printf(TEXT("%s: the camera's up stays within 30 deg of the ship's up the whole loop (max %f deg)"), Label, R.MaxCameraUpAngle), R.MaxCameraUpAngle < 30.f);
		T.TestTrue(FString::Printf(TEXT("%s: the camera keeps looking along the ship (max %f deg between view and ship forward)"), Label, R.MaxCameraFwdAngle), R.MaxCameraFwdAngle < 60.f);
		T.TestTrue(FString::Printf(TEXT("%s: the camera stays behind the ship (min distance behind %f cm)"), Label, R.MinBehind), R.MinBehind > 0.f);
	}
}

LOOP_TEST(FLoopPawnKeyboardUp, "Test.Loop.Camera.HoldingWFliesAFullLoopAndTheCameraNeverFlips")
bool FLoopPawnKeyboardUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	W.Press(EKeys::W);
	const FPawnLoopResult R = FlyLoop(W, P, CtlTest::FSticks(), 6.3f);
	W.Release(EKeys::W);
	CheckLoopResult(*this, TEXT("W"), R, true);
	return true;
}

LOOP_TEST(FLoopPawnKeyboardDown, "Test.Loop.Camera.HoldingSFliesAFullLoopDownAndTheCameraNeverFlips")
bool FLoopPawnKeyboardDown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	W.Press(EKeys::S);
	const FPawnLoopResult R = FlyLoop(W, P, CtlTest::FSticks(), 6.3f);
	W.Release(EKeys::S);
	CheckLoopResult(*this, TEXT("S"), R, false);
	return true;
}

LOOP_TEST(FLoopPawnStickUp, "Test.Loop.Camera.HoldingTheLeftStickUpFliesAFullLoopAndTheCameraNeverFlips")
bool FLoopPawnStickUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	CtlTest::FSticks Up;
	Up.LY = 1.f;
	const FPawnLoopResult R = FlyLoop(W, P, Up, 6.3f);
	CtlTest::Feed(W, CtlTest::FSticks());
	CheckLoopResult(*this, TEXT("Stick up"), R, true);
	return true;
}

LOOP_TEST(FLoopPawnStickDown, "Test.Loop.Camera.HoldingTheLeftStickDownFliesAFullLoopAndTheCameraNeverFlips")
bool FLoopPawnStickDown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	CtlTest::FSticks Down;
	Down.LY = -1.f;
	const FPawnLoopResult R = FlyLoop(W, P, Down, 6.3f);
	CtlTest::Feed(W, CtlTest::FSticks());
	CheckLoopResult(*this, TEXT("Stick down"), R, false);
	return true;
}

LOOP_TEST(FLoopPawnCameraKeepsFollowingAfterTheLoop, "Test.Loop.Camera.AfterTheLoopTheCameraSettlesBehindTheShipWithUpMatching")
bool FLoopPawnCameraKeepsFollowingAfterTheLoop::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	W.Press(EKeys::W);
	FlyLoop(W, P, CtlTest::FSticks(), 6.3f);
	W.Release(EKeys::W);
	CtlTest::Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Camera up matches the ship up after settling (%f deg)"), FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector())), FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector()) < 10.f);
	TestTrue(FString::Printf(TEXT("Camera is behind the ship (%f cm)"), FVector::DotProduct(P->GetActorLocation() - P->Camera->GetComponentLocation(), P->GetActorForwardVector())), FVector::DotProduct(P->GetActorLocation() - P->Camera->GetComponentLocation(), P->GetActorForwardVector()) > 0.0);
	return true;
}
