// T-041 (code task T-042), Nate's T-039 playtest (work/T-040/spec.md section 1): "Have the camera stay fixed relative to the ship for barrel rolls only."
//
//   The chase camera still follows the ship's OWN up vector for loops, pitch and manual roll (Q / E, bumpers): see LoopTests.cpp (Test.Loop.Camera.*).
//   During a BARREL ROLL the camera ignores the roll's 360 degree spin: it keeps the up vector it had when the roll started. Any manual pitch or roll
//   that is applied during the roll still moves it. When the roll ends the ship is back at its starting roll, so the camera does not snap.
//   Visual lean stays mesh-only and never moves the camera.
//
// API the Programmer must provide: NOTHING NEW is needed by these tests beyond the real input path and the existing UCameraComponent (ACrustBucketPawn::Camera).
// They read Camera->GetUpVector() (the camera component's world up vector, after the spring arm's lag) and the ship's up (AActor::GetActorUpVector()).
// One possible way (QA does not prescribe it): the model reports its orientation WITHOUT the barrel roll's spin (it already takes the spin off before steering) and
// the pawn aims the spring arm with that. Also keep the roll's sideways slide: only the spin is excluded.
//
// Thresholds: the up vector may move at most 2 degrees from its pre-roll value at any sample during the roll ("within about 2 degrees at mid-roll", spec);
// a loop or a manual roll must still pull it round with the ship (within 30 degrees of the ship's up the whole time, like the loop tests).
//
// NOT AUTOMATED: how it looks and feels. The Director playtests that.

#include "ControlsTestHelpers.h"

#define BRC_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define BRC_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, BRC_FLAGS)

using namespace CtlTest;

namespace BarrelCam
{
	struct FRollRun
	{
		float MaxCameraUpDrift = 0.f;     // camera up vs its pre-roll value, over the whole run
		float MaxCameraUpDriftMid = 0.f;  // same, only the frames from 0.15 s to 0.45 s after the press (the middle of the 0.6 s roll)
		float MaxCameraStep = 0.f;        // largest change of the camera up in one frame (a snap shows here)
		float MinShipUpZ = 1.f;           // the ship really spun (goes upside down)
		float EndCameraVsShip = 999.f;    // camera up vs ship up after settling, minus the same angle before the roll (the camera looks 6 deg down, so it is never exactly 0)
		bool bFinite = true;
	};

	/** Settles the camera, barrel rolls (Dir -1 left, +1 right) with the gamepad, and samples every frame for Seconds. Optionally holds a key through the roll. */
	inline FRollRun FlyBarrelRoll(FAutomationTestBase& T, int32 Dir, float Seconds, const FKey* HoldKey = nullptr)
	{
		FRollRun R;
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return R; }
		FReleaseAll Guard(W);
		Wait(W, 1.5f);   // the camera has caught up with the (level) ship
		const FVector Up0 = P->Camera->GetUpVector();
		const float Base = FlightTest::AngleDeg(Up0, P->GetActorUpVector());
		T.TestTrue(FString::Printf(TEXT("Set up: camera up is level to start (%s)"), *Up0.ToString()), Up0.Z > 0.95);
		if (HoldKey) { W.Press(*HoldKey); }
		FVector Prev = Up0;
		auto Sample = [&](int32 FrameIndex)
		{
			const FVector CamUp = P->Camera->GetUpVector();
			R.bFinite = R.bFinite && FlightTest::IsFiniteVec(CamUp);
			const float Drift = FlightTest::AngleDeg(CamUp, Up0);
			R.MaxCameraUpDrift = FMath::Max(R.MaxCameraUpDrift, Drift);
			if (FrameIndex >= 9 && FrameIndex <= 27) { R.MaxCameraUpDriftMid = FMath::Max(R.MaxCameraUpDriftMid, Drift); }
			R.MaxCameraStep = FMath::Max(R.MaxCameraStep, FlightTest::AngleDeg(CamUp, Prev));
			Prev = CamUp;
			R.MinShipUpZ = FMath::Min(R.MinShipUpZ, static_cast<float>(P->GetActorUpVector().Z));
		};
		// The press frame and the next (the stick is pushed on both), then free ticks.
		PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, static_cast<float>(Dir), 0.f);
		W.Release(EKeys::Gamepad_FaceButton_Bottom);
		const int32 Frames = FMath::RoundToInt(Seconds * 60.f);
		for (int32 i = 0; i < Frames; ++i)
		{
			W.Tick(Frame);
			Sample(i);
		}
		if (HoldKey) { W.Release(*HoldKey); }
		Wait(W, 2.f);
		R.EndCameraVsShip = FMath::Abs(FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector()) - Base);
		return R;
	}
}
using namespace BarrelCam;

BRC_TEST(FBrcLeft, "Test.Camera.BarrelRoll.LeftRollKeepsTheCameraUpWithinTwoDegreesOfItsPreRollValue")
bool FBrcLeft::RunTest(const FString&)
{
	const FRollRun R = FlyBarrelRoll(*this, -1, 1.0f);
	TestTrue(TEXT("Finite"), R.bFinite);
	TestTrue(FString::Printf(TEXT("The ship really did spin over (min ship up.Z %f)"), R.MinShipUpZ), R.MinShipUpZ < -0.9f);
	TestTrue(FString::Printf(TEXT("Mid-roll the camera up is within 2 deg of where it was (max %f deg)"), R.MaxCameraUpDriftMid), R.MaxCameraUpDriftMid < 2.f);
	TestTrue(FString::Printf(TEXT("And at every frame of the roll and after (max %f deg)"), R.MaxCameraUpDrift), R.MaxCameraUpDrift < 2.f);
	return true;
}

BRC_TEST(FBrcRight, "Test.Camera.BarrelRoll.RightRollKeepsTheCameraUpWithinTwoDegreesOfItsPreRollValue")
bool FBrcRight::RunTest(const FString&)
{
	const FRollRun R = FlyBarrelRoll(*this, 1, 1.0f);
	TestTrue(TEXT("Finite"), R.bFinite);
	TestTrue(FString::Printf(TEXT("The ship really did spin over (min ship up.Z %f)"), R.MinShipUpZ), R.MinShipUpZ < -0.9f);
	TestTrue(FString::Printf(TEXT("Mid-roll the camera up is within 2 deg of where it was (max %f deg)"), R.MaxCameraUpDriftMid), R.MaxCameraUpDriftMid < 2.f);
	TestTrue(FString::Printf(TEXT("And at every frame of the roll and after (max %f deg)"), R.MaxCameraUpDrift), R.MaxCameraUpDrift < 2.f);
	return true;
}

BRC_TEST(FBrcNoSnap, "Test.Camera.BarrelRoll.TheCameraDoesNotSnapWhenTheRollEnds")
bool FBrcNoSnap::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FRollRun R = FlyBarrelRoll(*this, Dir, 1.5f);
		TestTrue(FString::Printf(TEXT("Dir %d: no frame moved the camera up by more than 1.5 deg (max step %f)"), Dir, R.MaxCameraStep), R.MaxCameraStep < 1.5f);
		TestTrue(FString::Printf(TEXT("Dir %d: afterwards the camera sits as it did before the roll (%f deg off)"), Dir, R.EndCameraVsShip), R.EndCameraVsShip < 3.f);
	}
	return true;
}

BRC_TEST(FBrcKeyboard, "Test.Camera.BarrelRoll.TheKeyboardRollSpaceWithDAlsoKeepsTheCameraFixed")
bool FBrcKeyboard::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 1.5f);
	const FVector Up0 = P->Camera->GetUpVector();
	W.Press(EKeys::D);
	W.Press(EKeys::SpaceBar);
	W.Tick(2 * Frame);
	W.Release(EKeys::D);
	W.Release(EKeys::SpaceBar);
	float MaxDrift = 0.f, MinShipUpZ = 1.f;
	for (int32 i = 0; i < 60; ++i)
	{
		W.Tick(Frame);
		MaxDrift = FMath::Max(MaxDrift, FlightTest::AngleDeg(P->Camera->GetUpVector(), Up0));
		MinShipUpZ = FMath::Min(MinShipUpZ, static_cast<float>(P->GetActorUpVector().Z));
	}
	TestTrue(FString::Printf(TEXT("The ship spun over (min up.Z %f)"), MinShipUpZ), MinShipUpZ < -0.9f);
	TestTrue(FString::Printf(TEXT("Camera up stayed within 2 deg (max %f)"), MaxDrift), MaxDrift < 2.f);
	return true;
}

BRC_TEST(FBrcLeanDoesNotMoveCamera, "Test.Camera.BarrelRoll.SteeringLeanIsMeshOnlyAndNeverMovesTheCamera")
bool FBrcLeanDoesNotMoveCamera::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 1.5f);
	// Yaw hard for a second: the mesh leans (visual lean), the ship's own up and the camera's up stay level.
	FSticks Right;
	Right.LX = 1.f;
	const FVector UpStart = P->Camera->GetUpVector();
	float MaxCamTilt = 0.f, MaxLean = 0.f;
	for (int32 i = 0; i < 60; ++i)
	{
		Feed(W, Right);
		W.Tick(Frame);
		// The camera looks 6 deg down, so its up is tilted 6 deg from world up and swings round with the yaw: compare the tilt from world up, not the direction.
		MaxCamTilt = FMath::Max(MaxCamTilt, FMath::Abs(FlightTest::AngleDeg(P->Camera->GetUpVector(), FVector::UpVector) - FlightTest::AngleDeg(UpStart, FVector::UpVector)));
		MaxLean = FMath::Max(MaxLean, FMath::Abs(P->GetVisualLeanDeg()));
	}
	TestTrue(FString::Printf(TEXT("Set up: the mesh leaned (%f deg)"), MaxLean), MaxLean > 10.f);
	TestTrue(FString::Printf(TEXT("The camera did not lean with it (max tilt from its start %f deg)"), MaxCamTilt), MaxCamTilt < 2.f);
	return true;
}

BRC_TEST(FBrcManualRollStillFollows, "Test.Camera.BarrelRoll.AManualRollWithQStillTurnsTheCameraWithTheShip")
bool FBrcManualRollStillFollows::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 1.5f);
	const FVector Up0 = P->Camera->GetUpVector();
	W.Press(EKeys::Q);
	float MaxAngleToShip = 0.f;
	for (int32 i = 0; i < 60; ++i)   // 1 s at 120 deg/s: a 120 degree bank
	{
		W.Tick(Frame);
		MaxAngleToShip = FMath::Max(MaxAngleToShip, FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector()));
	}
	W.Release(EKeys::Q);
	TestTrue(FString::Printf(TEXT("The ship is banked well over (%f deg from level)"), FlightTest::AngleDeg(P->GetActorUpVector(), Up0)), FlightTest::AngleDeg(P->GetActorUpVector(), Up0) > 90.f);
	TestTrue(FString::Printf(TEXT("The camera up followed it: within 30 deg of the ship's up the whole time (max %f)"), MaxAngleToShip), MaxAngleToShip < 30.f);
	TestTrue(FString::Printf(TEXT("And it really moved away from its start (%f deg)"), FlightTest::AngleDeg(P->Camera->GetUpVector(), Up0)), FlightTest::AngleDeg(P->Camera->GetUpVector(), Up0) > 50.f);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Settled level with the ship (%f deg)"), FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector())), FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector()) < 10.f);
	return true;
}

BRC_TEST(FBrcManualRollDuringBarrelRoll, "Test.Camera.BarrelRoll.AManualRollHeldDuringABarrelRollStillMovesTheCamera")
bool FBrcManualRollDuringBarrelRoll::RunTest(const FString&)
{
	// Q held from the start of the roll for the 0.6 s of it: the barrel roll spins the ship 360 and the manual roll banks it about 72 on top. The camera
	// ignores the 360, not the bank: it ends up banked with the ship (within 10 deg of the ship's up) and well away from where it started.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 1.5f);
	const FVector Up0 = P->Camera->GetUpVector();
	W.Press(EKeys::Q);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.7f);
	W.Release(EKeys::Q);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("The ship ended banked (%f deg from level)"), FlightTest::AngleDeg(P->GetActorUpVector(), Up0)), FlightTest::AngleDeg(P->GetActorUpVector(), Up0) > 40.f);
	TestTrue(FString::Printf(TEXT("The camera is banked with it (%f deg off the ship's up)"), FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector())), FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector()) < 10.f);
	TestTrue(FString::Printf(TEXT("And it moved from its start (%f deg)"), FlightTest::AngleDeg(P->Camera->GetUpVector(), Up0)), FlightTest::AngleDeg(P->Camera->GetUpVector(), Up0) > 40.f);
	return true;
}

BRC_TEST(FBrcLoopStillFollows, "Test.Camera.BarrelRoll.ALoopRightAfterABarrelRollStillFollowsTheShipUp")
bool FBrcLoopStillFollows::RunTest(const FString&)
{
	// The exclusion is for the barrel roll's spin only: once it is over, a loop pulls the camera round with the ship like before.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 1.5f);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 1.5f);   // roll over, camera settled
	W.Press(EKeys::W);
	float MaxAngleToShip = 0.f, MinShipUpZ = 1.f;
	for (int32 i = 0; i < 150; ++i)   // 2.5 s: 225 degrees round, upside down
	{
		W.Tick(Frame);
		MaxAngleToShip = FMath::Max(MaxAngleToShip, FlightTest::AngleDeg(P->Camera->GetUpVector(), P->GetActorUpVector()));
		MinShipUpZ = FMath::Min(MinShipUpZ, static_cast<float>(P->GetActorUpVector().Z));
	}
	W.Release(EKeys::W);
	TestTrue(FString::Printf(TEXT("Went over the top (min up.Z %f)"), MinShipUpZ), MinShipUpZ < -0.5f);
	TestTrue(FString::Printf(TEXT("The camera's up stayed within 30 deg of the ship's up through the loop (max %f)"), MaxAngleToShip), MaxAngleToShip < 30.f);
	return true;
}
