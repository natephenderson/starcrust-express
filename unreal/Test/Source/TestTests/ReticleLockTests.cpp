// T-073 (code task T-074): the reticle nudge and lock-on (spec work/T-069/m2_round2_spec.md section 5; Design Doc: Laser, Controls, Camera, HUD).
// The API and the rules these tests define where the Design Doc is silent are listed in AimTestHelpers.h. Camera pan and Recentre are gone: their old tests were
// retired or rewritten (CameraControlTests.cpp, ControlSchemeTests.cpp, LevelOutChordTests.cpp, see the T-073 handoff).
//
// Defined here (the Design Doc leaves it open): the reticle offset is a circular cone of ReticleConeDeg; the mouse (RMB held) adds to it and it stays until RMB is released;
// the lock candidate is the NEAREST live object within LockToleranceDeg of the aim direction (an indestructible one blocks the lock on what is behind it); the lock progress
// resets the moment the candidate goes away; a lock persists while the reticle moves away and breaks when the target dies, goes out of range or leaves the cone around the NOSE.

#include "AimTestHelpers.h"
#include "ControlsTestHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace AimTest;

namespace ReticleTest
{
	struct FDir { FVector2D Stick; const TCHAR* Name; };
	const FDir Dirs[4] = {
		{ FVector2D(1.0, 0.0), TEXT("right") }, { FVector2D(-1.0, 0.0), TEXT("left") },
		{ FVector2D(0.0, 1.0), TEXT("up") }, { FVector2D(0.0, -1.0), TEXT("down") } };

	inline ETunnelLane LaneFor(const FVector2D& Stick)
	{
		if (Stick.X > 0.5) { return ETunnelLane::Right; }
		if (Stick.X < -0.5) { return ETunnelLane::Left; }
		return Stick.Y > 0.0 ? ETunnelLane::Top : ETunnelLane::Bottom;
	}
}
using namespace ReticleTest;

// ================================================================ defaults

AIM_TEST(FRetDefaults, "Test.Reticle.Defaults.ConeTwelveDegreesNudgeOnAndTheReticleStartsCentred")
bool FRetDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* Cdo = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("The cone is 12 degrees"), Cdo->ReticleConeDeg, 12.f);
	TestEqual(TEXT("Lock-on takes 0.4 s"), Cdo->LockOnSeconds, 0.4f);
	TestTrue(FString::Printf(TEXT("The lock tolerance is small (%f degrees)"), Cdo->LockToleranceDeg), Cdo->LockToleranceDeg >= 0.5f && Cdo->LockToleranceDeg <= 5.f);
	TestTrue(TEXT("The nudge is on by default"), Cdo->bReticleNudgeEnabled);
	TestTrue(FString::Printf(TEXT("The right stick has a dead zone (%f)"), Cdo->ReticleDeadZone), Cdo->ReticleDeadZone > 0.f && Cdo->ReticleDeadZone <= 0.3f);
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("The reticle starts centred"), R.P->GetReticleOffsetDeg().IsNearlyZero(0.001));
	TestTrue(TEXT("With the reticle centred the aim is along the nose"), FlightTest::AngleDeg(R.P->GetAimDirection(), R.P->GetFlightModel().GetForward()) < 0.01f);
	TestFalse(TEXT("Nothing is locked at the start"), R.P->IsLockedOn());
	TestTrue(TEXT("No lock target"), R.P->GetLockTarget() == nullptr);
	TestEqual(TEXT("No lock progress"), R.P->GetLockProgress(), 0.f);
	return true;
}

// ================================================================ the nudge (debug input: the stick without the input system)

AIM_TEST(FRetDirections, "Test.Reticle.Nudge.TheStickOffsetsTheReticleUpToTheConeInEveryDirection")
bool FRetDirections::RunTest(const FString&)
{
	for (const FDir& D : Dirs)
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const float Cone = R.P->ReticleConeDeg;
		R.SetStick(D.Stick);
		R.Run(0.6f);
		const FVector2D Off = R.P->GetReticleOffsetDeg();
		const float Along = static_cast<float>(FVector2D::DotProduct(Off, D.Stick));
		const float Across = FMath::Abs(static_cast<float>(Off.X * D.Stick.Y - Off.Y * D.Stick.X));
		TestTrue(FString::Printf(TEXT("Stick %s: reaches the cone (%f of %f)"), D.Name, Along, Cone), Along >= Cone - 0.6f);
		TestTrue(FString::Printf(TEXT("Stick %s: never past the cone (%f)"), D.Name, Along), Along <= Cone + 0.05f);
		TestTrue(FString::Printf(TEXT("Stick %s: stays on its own axis (%f off)"), D.Name, Across), Across < 0.1f);
		const FVector Expect = R.P->GetActorRightVector() * D.Stick.X + R.P->GetActorUpVector() * D.Stick.Y;
		const FVector Aim = R.P->GetAimDirection();
		TestTrue(FString::Printf(TEXT("Stick %s: the aim direction is a unit vector %f degrees off the nose"), D.Name, FlightTest::AngleDeg(Aim, R.P->GetFlightModel().GetForward())),
			Aim.IsNormalized() && FMath::Abs(FlightTest::AngleDeg(Aim, R.P->GetFlightModel().GetForward()) - Mag(Off)) < 0.2f);
		TestTrue(FString::Printf(TEXT("Stick %s: and it leans the right way (right is +X, up is +Y)"), D.Name), FVector::DotProduct(Aim, Expect) > FMath::Sin(FMath::DegreesToRadians(Cone)) * 0.95f);
	}
	return true;
}

AIM_TEST(FRetDiagonal, "Test.Reticle.Nudge.ADiagonalPushStaysInsideTheCircularCone")
bool FRetDiagonal::RunTest(const FString&)
{
	for (const FVector2D S : { FVector2D(1.0, 1.0), FVector2D(-1.0, 1.0), FVector2D(1.0, -1.0), FVector2D(-1.0, -1.0), FVector2D(0.7, 0.7) })
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const float Cone = R.P->ReticleConeDeg;
		R.SetStick(S);
		float Largest = 0.f;
		for (int32 i = 0; i < 60; ++i)
		{
			R.W.Tick(Frame);
			Largest = FMath::Max(Largest, Mag(R.P->GetReticleOffsetDeg()));
		}
		const FVector2D Off = R.P->GetReticleOffsetDeg();
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): never past the cone (%f)"), S.X, S.Y, Largest), Largest <= Cone + 0.05f);
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): reaches it (%f)"), S.X, S.Y, Mag(Off)), Mag(Off) >= Cone - 1.f);
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): leans toward the push (%f, %f)"), S.X, S.Y, Off.X, Off.Y), Off.X * S.X > 1.0 && Off.Y * S.Y > 1.0);
	}
	return true;
}

AIM_TEST(FRetPartial, "Test.Reticle.Nudge.HalfAStickNudgesPartWayAndLessThanAFullStick")
bool FRetPartial::RunTest(const FString&)
{
	float Half = 0.f;
	float Full = 0.f;
	for (const float Push : { 0.5f, 1.f })
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.SetStick(FVector2D(Push, 0.0));
		R.Run(0.6f);
		(Push < 1.f ? Half : Full) = R.P->GetReticleOffsetDeg().X;
	}
	TestTrue(FString::Printf(TEXT("A half push moves it a fair way (%f)"), Half), Half > 2.f);
	TestTrue(FString::Printf(TEXT("A half push stops short of the cone (%f of %f)"), Half, Full), Half < Full - 1.f);
	return true;
}

AIM_TEST(FRetSpringBack, "Test.Reticle.Nudge.ReleasingTheStickSpringsTheReticleBackToCentre")
bool FRetSpringBack::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.SetStick(FVector2D(1.0, 1.0));
	R.Run(0.6f);
	if (!TestTrue(FString::Printf(TEXT("Set up: nudged (%f)"), Mag(R.P->GetReticleOffsetDeg())), Mag(R.P->GetReticleOffsetDeg()) > R.P->ReticleConeDeg - 1.f)) { return false; }
	R.SetStick(FVector2D::ZeroVector);
	float Prev = Mag(R.P->GetReticleOffsetDeg());
	float AtEight = -1.f;
	for (int32 i = 0; i < 90; ++i)
	{
		R.W.Tick(Frame);
		const float Cur = Mag(R.P->GetReticleOffsetDeg());
		if (Cur > Prev + 0.01f) { AddError(FString::Printf(TEXT("The reticle moved away from centre at frame %d (%f -> %f)"), i, Prev, Cur)); break; }
		Prev = Cur;
		if (i == 47) { AtEight = Cur; }
	}
	TestTrue(FString::Printf(TEXT("Back near centre 0.8 s after release (%f degrees)"), AtEight), AtEight >= 0.f && AtEight < 0.5f);
	TestTrue(FString::Printf(TEXT("Dead centre after 1.5 s (%f)"), Prev), Prev < 0.05f);
	TestTrue(TEXT("The aim is along the nose again"), FlightTest::AngleDeg(R.P->GetAimDirection(), R.P->GetFlightModel().GetForward()) < 0.1f);
	return true;
}

AIM_TEST(FRetNeverSteers, "Test.Reticle.Nudge.NudgingNeverSteersTheShipOrMovesTheCamera")
bool FRetNeverSteers::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const FVector F0 = R.P->GetFlightModel().GetForward();
	const FVector Cam0 = R.P->Camera->GetForwardVector();
	const FVector Start = R.P->GetActorLocation();
	for (const FDir& D : Dirs)
	{
		R.SetStick(D.Stick);
		R.Run(0.7f);
	}
	const FVector F1 = R.P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Heading unchanged (%f deg)"), FlightTest::AngleDeg(F0, F1)), FlightTest::AngleDeg(F0, F1) < 0.01f);
	TestTrue(FString::Printf(TEXT("Roll unchanged (%f)"), R.P->GetFlightModel().GetRollDeg()), FMath::Abs(R.P->GetFlightModel().GetRollDeg()) < 0.1f);
	const FVector D = R.P->GetActorLocation() - Start;
	TestTrue(FString::Printf(TEXT("Flew straight ahead (Y %f, Z %f)"), D.Y, D.Z), FMath::Abs(D.Y) < 1.0 && FMath::Abs(D.Z) < 1.0 && D.X > 1000.0);
	R.SetStick(FVector2D(1.0, 0.0));
	R.Run(1.0f);
	TestTrue(FString::Printf(TEXT("The camera does not pan with the reticle (%f deg)"), FlightTest::AngleDeg(Cam0, R.P->Camera->GetForwardVector())), FlightTest::AngleDeg(Cam0, R.P->Camera->GetForwardVector()) < 0.5f);
	return true;
}

AIM_TEST(FRetOptionOff, "Test.Reticle.Nudge.TurnedOffTheStickDoesNothingAndBoltsFollowTheNose")
bool FRetOptionOff::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->bReticleNudgeEnabled = false;
	R.SetStick(FVector2D(1.0, 0.0));
	R.Run(0.6f);
	TestTrue(FString::Printf(TEXT("The reticle stays centred (%f)"), Mag(R.P->GetReticleOffsetDeg())), Mag(R.P->GetReticleOffsetDeg()) < 0.01f);
	ATrafficObject* Side = R.PlaceAtAngle(ETrafficType::MediumAsteroid, R.P->ReticleConeDeg, ETunnelLane::Right);
	ATrafficObject* Ahead = R.Place(ETrafficType::MediumAsteroid, 9000.f);
	if (!TestTrue(TEXT("Targets"), Side && Ahead)) { return false; }
	TestTrue(TEXT("Fired"), R.FireBolts(3));
	TestEqual(TEXT("Nothing was hit off to the side"), R.Hits(Side), 0);
	TestEqual(TEXT("The bolts went along the nose"), R.Hits(Ahead), 3);
	return true;
}

// ================================================================ bolts follow the reticle

AIM_TEST(FRetBoltsFollow, "Test.Reticle.Aim.BoltsFireTowardTheReticleNotTheNose")
bool FRetBoltsFollow::RunTest(const FString&)
{
	for (const FDir& D : Dirs)
	{
		const ETunnelLane Lane = LaneFor(D.Stick);
		{
			// Nudged toward the target: the first bolt hits it (it is fired before a lock could build).
			FAimRig R;
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			R.SetStick(D.Stick);
			R.Run(0.6f);
			ATrafficObject* O = R.PlaceAtAngle(ETrafficType::MediumAsteroid, R.P->ReticleConeDeg, Lane);
			if (!TestNotNull(TEXT("Object at the edge of the cone"), O)) { return false; }
			TestNearlyEqual(FString::Printf(TEXT("%s: set up, the object is at the cone angle"), D.Name), R.AngleToDeg(O), R.P->ReticleConeDeg, 0.4f);
			TestTrue(TEXT("Fired"), R.FireBolts(1));
			TestEqual(FString::Printf(TEXT("%s: the bolt went to the reticle and hit the object"), D.Name), R.Hits(O), 1);
		}
		{
			// Reticle centred: the same object is far off the nose and is missed.
			FAimRig R;
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			ATrafficObject* O = R.PlaceAtAngle(ETrafficType::MediumAsteroid, R.P->ReticleConeDeg, Lane);
			if (!TestNotNull(TEXT("Object"), O)) { return false; }
			TestTrue(TEXT("Fired"), R.FireBolts(3));
			TestEqual(FString::Printf(TEXT("%s: with the reticle centred the bolts miss it"), D.Name), R.Hits(O), 0);
		}
		{
			// Reticle nudged the other way: missed as well.
			FAimRig R;
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			R.SetStick(-D.Stick);
			R.Run(0.6f);
			ATrafficObject* O = R.PlaceAtAngle(ETrafficType::MediumAsteroid, R.P->ReticleConeDeg, Lane);
			if (!TestNotNull(TEXT("Object"), O)) { return false; }
			TestTrue(TEXT("Fired"), R.FireBolts(3));
			TestEqual(FString::Printf(TEXT("%s: nudged the opposite way the bolts miss it"), D.Name), R.Hits(O), 0);
		}
	}
	return true;
}

AIM_TEST(FRetCentred, "Test.Reticle.Aim.WithTheReticleCentredBoltsStillFollowTheNose")
bool FRetCentred::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 9000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	TestTrue(TEXT("Fired"), R.FireBolts(3));
	TestEqual(TEXT("Three hits dead ahead"), R.Hits(O), 3);
	return true;
}

// ================================================================ the real input path

AIM_TEST(FRetMapStickAndMouse, "Test.Reticle.Input.TheRightStickAndTheRightMouseButtonMapToTheReticleOnly")
bool FRetMapStickAndMouse::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	for (const FKey& K : { FKey(EKeys::Gamepad_Right2D), FKey(EKeys::RightMouseButton) })
	{
		const TArray<FString> Names = CtlTest::ActionNamesForKey(W.GetEnhancedInput(), K);
		TestTrue(FString::Printf(TEXT("%s maps to the reticle (got: %s)"), *K.ToString(), *CtlTest::Join(Names)), CtlTest::AnyNameContains(Names, TEXT("Reticle")));
		TestEqual(FString::Printf(TEXT("%s maps to nothing else (got: %s)"), *K.ToString(), *CtlTest::Join(Names)), Names.Num(), 1);
	}
	return true;
}

AIM_TEST(FRetStickInput, "Test.Reticle.Input.TheRightStickNudgesTheReticleInEveryDirectionAndNeverMovesTheCameraOrTheShip")
bool FRetStickInput::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	const float Cone = P->ReticleConeDeg;
	const FVector F0 = P->GetFlightModel().GetForward();
	const FVector Cam0 = P->Camera->GetForwardVector();
	for (const FDir& D : Dirs)
	{
		CtlTest::FSticks S;
		S.RX = static_cast<float>(D.Stick.X);
		S.RY = static_cast<float>(D.Stick.Y);   // injected through the real input path: T-085 flips the Y of the pad by default, so the reticle goes to (X, -Y)
		CtlTest::Run(W, S, 0.8f);
		const FVector2D Off = P->GetReticleOffsetDeg();
		const FVector2D Want(D.Stick.X, -D.Stick.Y);
		TestTrue(FString::Printf(TEXT("Right stick %s: the reticle went to the cone, X as pushed and Y flipped (%f, %f)"), D.Name, Off.X, Off.Y), FVector2D::DotProduct(Off, Want) >= Cone - 0.6f && Mag(Off) <= Cone + 0.05f);
		CtlTest::Wait(W, 1.f);
		TestTrue(FString::Printf(TEXT("Right stick %s: and sprang back (%f)"), D.Name, Mag(P->GetReticleOffsetDeg())), Mag(P->GetReticleOffsetDeg()) < 0.1f);
	}
	TestTrue(FString::Printf(TEXT("The ship's heading is unchanged (%f deg)"), FlightTest::AngleDeg(F0, P->GetFlightModel().GetForward())), FlightTest::AngleDeg(F0, P->GetFlightModel().GetForward()) < 0.01f);
	TestTrue(FString::Printf(TEXT("The camera never panned (%f deg)"), FlightTest::AngleDeg(Cam0, P->Camera->GetForwardVector())), FlightTest::AngleDeg(Cam0, P->Camera->GetForwardVector()) < 0.5f);
	return true;
}

AIM_TEST(FRetStickDeadZone, "Test.Reticle.Input.RestingRightStickDriftDoesNotNudge")
bool FRetStickDeadZone::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	CtlTest::FSticks Drift;
	Drift.RX = 0.06f;
	Drift.RY = -0.05f;   // magnitude 0.08: inside the 10 percent dead zone
	CtlTest::Run(W, Drift, 1.f);
	TestTrue(FString::Printf(TEXT("Drift inside the dead zone: the reticle stays centred (%f, %f)"), P->GetReticleOffsetDeg().X, P->GetReticleOffsetDeg().Y), Mag(P->GetReticleOffsetDeg()) < 0.05f);
	CtlTest::FSticks Push;
	Push.RX = 0.5f;
	CtlTest::Run(W, Push, 1.f);
	TestTrue(FString::Printf(TEXT("A real push (50 percent) does nudge (%f)"), P->GetReticleOffsetDeg().X), P->GetReticleOffsetDeg().X > 1.f);
	return true;
}

AIM_TEST(FRetMouse, "Test.Reticle.Input.HoldingRightMouseAndMovingTheMouseNudgesTheReticleWithoutSteering")
bool FRetMouse::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	const float Cone = P->ReticleConeDeg;
	const FVector F0 = P->GetFlightModel().GetForward();
	const FVector Cam0 = P->Camera->GetForwardVector();
	W.Press(EKeys::RightMouseButton);
	CtlTest::FSticks S;
	S.MX = 10.f;   // mouse moving right
	CtlTest::Run(W, S, 1.f);
	const float X = P->GetReticleOffsetDeg().X;
	TestTrue(FString::Printf(TEXT("Mouse right with RMB held nudges the reticle right, inside the cone (%f of %f)"), X, Cone), X >= 5.f && X <= Cone + 0.05f);
	TestTrue(FString::Printf(TEXT("The mouse did not steer while RMB is held (%f deg)"), FlightTest::AngleDeg(F0, P->GetFlightModel().GetForward())), FlightTest::AngleDeg(F0, P->GetFlightModel().GetForward()) < 0.01f);
	TestTrue(FString::Printf(TEXT("The camera did not pan (%f deg)"), FlightTest::AngleDeg(Cam0, P->Camera->GetForwardVector())), FlightTest::AngleDeg(Cam0, P->Camera->GetForwardVector()) < 0.5f);
	CtlTest::Wait(W, 0.5f);
	TestTrue(FString::Printf(TEXT("RMB still held and the mouse still: the reticle stays where it was put (%f, was %f)"), P->GetReticleOffsetDeg().X, X), FMath::Abs(P->GetReticleOffsetDeg().X - X) < 0.1f);
	W.Release(EKeys::RightMouseButton);
	CtlTest::Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("RMB released: the reticle sprang back (%f)"), Mag(P->GetReticleOffsetDeg())), Mag(P->GetReticleOffsetDeg()) < 0.5f);
	// Steering is back: the same mouse motion now turns the ship and does not nudge.
	const float Yaw0 = CtlTest::YawDeg(P->GetFlightModel().GetForward());
	CtlTest::Run(W, S, 0.5f);
	TestTrue(FString::Printf(TEXT("The mouse steers the ship again (%f deg)"), CtlTest::YawDeltaDeg(P, Yaw0)), CtlTest::YawDeltaDeg(P, Yaw0) > 2.f);
	TestTrue(FString::Printf(TEXT("And does not nudge the reticle (%f)"), Mag(P->GetReticleOffsetDeg())), Mag(P->GetReticleOffsetDeg()) < 0.5f);
	return true;
}

AIM_TEST(FRetMouseLimits, "Test.Reticle.Input.AMouseDragStaysInsideTheCone")
bool FRetMouseLimits::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	const float Cone = P->ReticleConeDeg;
	W.Press(EKeys::RightMouseButton);
	float Largest = 0.f;
	const FVector2D Moves[] = { FVector2D(400.0, 0.0), FVector2D(-400.0, 0.0), FVector2D(0.0, 400.0), FVector2D(0.0, -400.0), FVector2D(300.0, 300.0) };
	for (const FVector2D& Mv : Moves)
	{
		CtlTest::FSticks S;
		S.MX = static_cast<float>(Mv.X);
		S.MY = static_cast<float>(Mv.Y);
		for (int32 i = 0; i < 90; ++i)
		{
			CtlTest::Feed(W, S);
			W.Tick(CtlTest::Frame);
			Largest = FMath::Max(Largest, Mag(P->GetReticleOffsetDeg()));
		}
	}
	TestTrue(FString::Printf(TEXT("Never past the cone (%f of %f)"), Largest, Cone), Largest <= Cone + 0.05f);
	TestTrue(FString::Printf(TEXT("The drag did reach it (%f)"), Largest), Largest >= Cone - 0.6f);
	W.Release(EKeys::RightMouseButton);
	return true;
}

AIM_TEST(FRetMouseNoRmb, "Test.Reticle.Input.TheMouseWithoutTheRightButtonSteersAndDoesNotNudge")
bool FRetMouseNoRmb::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	const float Yaw0 = CtlTest::YawDeg(P->GetFlightModel().GetForward());
	CtlTest::FSticks S;
	S.MX = 20.f;
	CtlTest::Run(W, S, 0.3f);
	TestTrue(FString::Printf(TEXT("Mouse right steers the ship right (%f deg)"), CtlTest::YawDeltaDeg(P, Yaw0)), CtlTest::YawDeltaDeg(P, Yaw0) > 3.f);
	TestTrue(TEXT("Heading turned right"), FMath::UnwindDegrees(CtlTest::YawDeg(P->GetFlightModel().GetForward()) - Yaw0) > 0.f);
	TestTrue(FString::Printf(TEXT("No nudge without the right button (%f, %f)"), P->GetReticleOffsetDeg().X, P->GetReticleOffsetDeg().Y), Mag(P->GetReticleOffsetDeg()) < 0.05f);
	return true;
}

// ================================================================ lock-on: building the lock

AIM_TEST(FLockBuild, "Test.LockOn.Build.HoldingTheReticleOnADestructibleTargetLocksItAfterPointFourSeconds")
bool FLockBuild::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::Cargo })
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Type, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		const int32 N = static_cast<int32>(Type);
		R.Run(0.2f);
		TestFalse(FString::Printf(TEXT("Type %d: not locked at 0.2 s"), N), R.P->IsLockedOn());
		TestTrue(FString::Printf(TEXT("Type %d: halfway there at 0.2 s (progress %f)"), N, R.P->GetLockProgress()), R.P->GetLockProgress() > 0.3f && R.P->GetLockProgress() < 0.7f);
		R.Run(0.1f);
		TestFalse(FString::Printf(TEXT("Type %d: still not locked at 0.3 s (progress %f)"), N, R.P->GetLockProgress()), R.P->IsLockedOn());
		TestTrue(FString::Printf(TEXT("Type %d: progress rose (%f)"), N, R.P->GetLockProgress()), R.P->GetLockProgress() > 0.5f && R.P->GetLockProgress() < 1.f);
		R.Run(0.2f);
		TestTrue(FString::Printf(TEXT("Type %d: locked at 0.5 s"), N), R.P->IsLockedOn());
		TestTrue(FString::Printf(TEXT("Type %d: the lock target is the object"), N), R.P->GetLockTarget() == O);
		TestEqual(FString::Printf(TEXT("Type %d: progress is 1 while locked"), N), R.P->GetLockProgress(), 1.f);
	}
	return true;
}

AIM_TEST(FLockTunable, "Test.LockOn.Build.TheLockTimeIsATunable")
bool FLockTunable::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->LockOnSeconds = 1.0f;
	ATrafficObject* O = R.Place(ETrafficType::Civilian, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.7f);
	TestFalse(TEXT("Not locked at 0.7 s of a 1.0 s lock"), R.P->IsLockedOn());
	R.Run(0.5f);
	TestTrue(TEXT("Locked at 1.2 s"), R.P->IsLockedOn() && R.P->GetLockTarget() == O);
	return true;
}

AIM_TEST(FLockIndestructible, "Test.LockOn.Rules.LargeAsteroidsAndStarCruisersCanNeverBeLocked")
bool FLockIndestructible::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::LargeAsteroid, ETrafficType::StarCruiser })
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Type, 9000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestTrue(TEXT("It is indestructible data"), O->IsIndestructible());
		bool bEverLocked = false;
		float MaxProgress = 0.f;
		for (int32 i = 0; i < 90; ++i)
		{
			R.W.Tick(Frame);
			bEverLocked |= R.P->IsLockedOn();
			MaxProgress = FMath::Max(MaxProgress, R.P->GetLockProgress());
		}
		TestFalse(FString::Printf(TEXT("Type %d: never locked in 1.5 s under the reticle"), static_cast<int32>(Type)), bEverLocked);
		TestEqual(FString::Printf(TEXT("Type %d: no progress either"), static_cast<int32>(Type)), MaxProgress, 0.f);
		TestTrue(TEXT("No lock target"), R.P->GetLockTarget() == nullptr);
		TestTrue(TEXT("Firing at it changes nothing: every bolt is blocked"), R.FireBolts(6));
		TestFalse(TEXT("Still not locked after firing"), R.P->IsLockedOn());
		int32 Blocked = 0;
		for (const FLaserBoltEvent& E : R.Bolts) { if (E.Target == O && E.bBlocked) { ++Blocked; } }
		TestEqual(TEXT("Six blocked bolts"), Blocked, 6);
	}
	return true;
}

AIM_TEST(FLockBlocked, "Test.LockOn.Rules.AnIndestructibleObjectInFrontBlocksTheLockOnWhatIsBehindIt")
bool FLockBlocked::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* Wall = R.Place(ETrafficType::LargeAsteroid, 8000.f);
	ATrafficObject* Back = R.Place(ETrafficType::SmallDebris, 14000.f);
	if (!TestTrue(TEXT("Objects"), Wall && Back)) { return false; }
	R.Run(1.5f);
	TestFalse(TEXT("The debris behind the wall is not locked"), R.P->IsLockedOn());
	TestEqual(TEXT("No progress on it"), R.P->GetLockProgress(), 0.f);
	TestTrue(TEXT("Fired"), R.FireBolts(4));
	TestEqual(TEXT("The wall took every bolt (no homing round it)"), R.Hits(Wall), 4);
	TestEqual(TEXT("Nothing reached the debris"), R.Hits(Back), 0);
	return true;
}

AIM_TEST(FLockOffReticle, "Test.LockOn.Rules.ATargetOutsideTheToleranceIsNotLocked")
bool FLockOffReticle::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float Off = R.P->LockToleranceDeg + 3.f;
	ATrafficObject* O = R.PlaceAtAngle(ETrafficType::Civilian, Off, ETunnelLane::Right);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	TestNearlyEqual(TEXT("Set up: the target is off the nose by the tolerance plus 3 degrees"), R.AngleToDeg(O), Off, 0.4f);
	bool bEverLocked = false;
	float MaxProgress = 0.f;
	for (int32 i = 0; i < 72; ++i)
	{
		R.W.Tick(Frame);
		bEverLocked |= R.P->IsLockedOn();
		MaxProgress = FMath::Max(MaxProgress, R.P->GetLockProgress());
	}
	TestFalse(TEXT("Not locked"), bEverLocked);
	TestEqual(TEXT("No progress"), MaxProgress, 0.f);
	return true;
}

AIM_TEST(FLockOutOfRange, "Test.LockOn.Rules.ATargetBeyondTheLaserRangeIsNotLocked")
bool FLockOutOfRange::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, R.P->LaserRangeCm + 3000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(1.2f);
	TestFalse(TEXT("A target out of range is not locked"), R.P->IsLockedOn());
	TestEqual(TEXT("No progress"), R.P->GetLockProgress(), 0.f);
	return true;
}

AIM_TEST(FLockInterrupted, "Test.LockOn.Build.LeavingTheTargetResetsTheBuildAndItNeedsAFullFreshHold")
bool FLockInterrupted::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.3f);
	TestTrue(FString::Printf(TEXT("Set up: building (%f)"), R.P->GetLockProgress()), R.P->GetLockProgress() > 0.4f && !R.P->IsLockedOn());
	R.SetStick(FVector2D(1.0, 0.0));
	R.Run(0.5f);
	TestTrue(FString::Printf(TEXT("The reticle left the target (%f)"), R.P->GetReticleOffsetDeg().X), R.P->GetReticleOffsetDeg().X > R.P->LockToleranceDeg + 2.f);
	TestEqual(TEXT("The build was reset"), R.P->GetLockProgress(), 0.f);
	TestFalse(TEXT("Not locked"), R.P->IsLockedOn());
	R.SetStick(FVector2D::ZeroVector);
	R.Run(0.3f);
	TestFalse(TEXT("0.3 s after coming back it is not locked: the earlier 0.3 s did not count"), R.P->IsLockedOn());
	R.Run(0.6f);
	TestTrue(TEXT("A full fresh hold locks it"), R.P->IsLockedOn() && R.P->GetLockTarget() == O);
	return true;
}

AIM_TEST(FLockNudgeOnto, "Test.LockOn.Build.NudgingTheReticleOntoAnOffAxisTargetLocksIt")
bool FLockNudgeOnto::RunTest(const FString&)
{
	float Angle = 0.f;
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.SetStick(FVector2D(1.0, 0.0));
		R.Run(0.6f);
		Angle = R.P->GetReticleOffsetDeg().X;
		if (!TestTrue(FString::Printf(TEXT("Set up: the reticle is out at %f"), Angle), Angle > R.P->ReticleConeDeg - 1.f)) { return false; }
		ATrafficObject* O = R.PlaceAtAngle(ETrafficType::Civilian, Angle, ETunnelLane::Right);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		R.Run(0.6f);
		TestTrue(TEXT("The reticle held on the off-axis target locks it"), R.P->IsLockedOn() && R.P->GetLockTarget() == O);
	}
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.PlaceAtAngle(ETrafficType::Civilian, Angle, ETunnelLane::Right);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		R.Run(1.f);
		TestFalse(TEXT("With the reticle centred the same target is not locked"), R.P->IsLockedOn());
	}
	return true;
}

// ================================================================ lock-on: homing

AIM_TEST(FLockPersists, "Test.LockOn.Locked.TheLockStaysWhenTheReticleMovesAwayWhileTheTargetIsInTheCone")
bool FLockPersists::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.6f);
	if (!TestTrue(TEXT("Set up: locked"), R.P->IsLockedOn())) { return false; }
	R.SetStick(FVector2D(1.0, 0.0));
	bool bDropped = false;
	for (int32 i = 0; i < 36; ++i)
	{
		R.W.Tick(Frame);
		bDropped |= !R.P->IsLockedOn();
	}
	TestTrue(FString::Printf(TEXT("The reticle moved away (%f)"), R.P->GetReticleOffsetDeg().X), R.P->GetReticleOffsetDeg().X > R.P->ReticleConeDeg - 1.f);
	TestFalse(TEXT("The lock never dropped (the target is still in the cone)"), bDropped);
	TestTrue(TEXT("Same target"), R.P->GetLockTarget() == O);
	TestEqual(TEXT("Progress stays 1"), R.P->GetLockProgress(), 1.f);
	return true;
}

AIM_TEST(FLockHoming, "Test.LockOn.Locked.BoltsHomeOntoTheLockedTargetEvenWithTheReticleAway")
bool FLockHoming::RunTest(const FString&)
{
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		R.Run(0.6f);
		R.SetStick(FVector2D(1.0, 0.0));
		R.Run(0.6f);
		if (!TestTrue(TEXT("Set up: locked with the reticle at the edge of the cone"), R.P->IsLockedOn() && R.P->GetReticleOffsetDeg().X > R.P->ReticleConeDeg - 1.f)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(3));
		TestEqual(TEXT("All three bolts homed onto the locked target"), R.Hits(O), 3);
		TestEqual(TEXT("It took three hits"), O->GetLaserHitsTaken(), 3);
		TestFalse(TEXT("Three bolts do not kill a medium asteroid"), O->IsDestroyed());
		TestTrue(TEXT("The lock holds through damage"), R.P->IsLockedOn() && R.P->GetLockTarget() == O);
		R.Idle(0.3f);
		TestTrue(TEXT("Fired the fourth"), R.FireBolts(1));
		TestTrue(TEXT("It dies on the fourth hit"), O->IsDestroyed());
	}
	{
		// Control: the same reticle position without a lock misses the target dead ahead.
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.SetStick(FVector2D(1.0, 0.0));
		R.Run(0.6f);
		ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(3));
		TestEqual(TEXT("Without a lock the bolts go where the reticle points and miss"), R.Hits(O), 0);
		TestFalse(TEXT("Not locked"), R.P->IsLockedOn());
	}
	return true;
}

AIM_TEST(FLockHomingHeat, "Test.LockOn.Locked.HomingBoltsKeepTheSameCoilHeatAndOffenceRules")
bool FLockHomingHeat::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::Civilian, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.6f);
	R.SetStick(FVector2D(1.0, 0.0));
	R.Run(0.5f);
	if (!TestTrue(TEXT("Set up: locked, reticle away"), R.P->IsLockedOn())) { return false; }
	const float PerBolt = 1.f / (R.P->LaserFireRate * R.P->LaserFullSeconds);
	const float Coil0 = R.P->GetLaserCoil();
	TestTrue(TEXT("Fired the two bolts"), R.FireBolts(2));
	TestTrue(TEXT("The civilian is destroyed by the second homing bolt"), O->IsDestroyed());
	TestEqual(TEXT("One kill event"), R.Kills.Num(), 1);
	TestTrue(TEXT("It raises heat"), R.Kills.Num() == 1 && R.Kills[0].bRaisesHeat && R.Kills[0].Object == O);
	TestNearlyEqual(TEXT("Heat is one offence"), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
	TestNearlyEqual(TEXT("The coil took two bolts of heat"), R.P->GetLaserCoil() - Coil0, 2.f * PerBolt, PerBolt * 0.4f);
	return true;
}

// ================================================================ lock-on: breaking

AIM_TEST(FLockLeavesCone, "Test.LockOn.Break.TheLockBreaksWhenTheTargetLeavesTheCone")
bool FLockLeavesCone::RunTest(const FString&)
{
	FAimRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	const float Cone = R.P->ReticleConeDeg;
	// A half stick puts the reticle part of the way out; the target is placed under it, and it then falls behind the ship slowly, so its angle off the nose grows.
	R.SetStick(FVector2D(0.5, 0.0));
	R.Run(0.6f);
	const float A = R.P->GetReticleOffsetDeg().X;
	if (!TestTrue(FString::Printf(TEXT("Set up: half stick offset %f"), A), A > 2.5f && A < Cone - 2.5f)) { return false; }
	ATrafficObject* O = R.PlaceAtAngle(ETrafficType::Civilian, A, ETunnelLane::Right, -2500.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	TestNearlyEqual(TEXT("Set up: the target is under the reticle"), R.AngleToDeg(O), A, 0.4f);
	R.Run(0.6f);
	if (!TestTrue(TEXT("Set up: locked"), R.P->IsLockedOn() && R.P->GetLockTarget() == O)) { return false; }
	float BrokeAt = -1.f;
	for (int32 i = 0; i < 8 * 60; ++i)
	{
		R.W.Tick(Frame);
		if (!R.P->IsLockedOn()) { BrokeAt = R.AngleToDeg(O); break; }
	}
	if (!TestTrue(TEXT("The lock broke as the target drifted out"), BrokeAt >= 0.f)) { return false; }
	TestTrue(FString::Printf(TEXT("It held while the target was inside the cone and broke at its edge (%f of %f degrees)"), BrokeAt, Cone), BrokeAt >= Cone - 1.5f && BrokeAt <= Cone + 2.5f);
	TestTrue(TEXT("The target is alive"), !O->IsDestroyed());
	TestEqual(TEXT("Progress is 0"), R.P->GetLockProgress(), 0.f);
	TestTrue(TEXT("No lock target"), R.P->GetLockTarget() == nullptr);
	R.Run(0.3f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(FString::Printf(TEXT("A lock-lost timer started (%f)"), R.P->GetSecondsSinceLockLost()), R.P->GetSecondsSinceLockLost() < 1.f);
	TestEqual(TEXT("The HUD flickers UI_HUD_LOCK_LOST"), Hud->GetHudData().LockLostText, Ui(TEXT("UI_HUD_LOCK_LOST")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().LockLostText.IsEmpty() || Hud->GetHudData().LockLostText == TEXT("UI_HUD_LOCK_LOST"));
	TestFalse(TEXT("The HUD is not locked"), Hud->GetHudData().bLockedOn);
	TestTrue(TEXT("No lock text"), Hud->GetHudData().LockText.IsEmpty());
	R.Run(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The flicker is gone after 3 s"), Hud->GetHudData().LockLostText.IsEmpty());
	TestFalse(TEXT("And it did not re-lock the far target"), R.P->IsLockedOn());
	return true;
}

AIM_TEST(FLockLeavesRange, "Test.LockOn.Break.TheLockBreaksWhenTheTargetGoesOutOfRange")
bool FLockLeavesRange::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float Range = R.P->LaserRangeCm;
	ATrafficObject* O = R.Place(ETrafficType::Civilian, Range - 5000.f, ETunnelLane::Centre, 4000.f);   // pulls away at 40 m/s
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.5f);
	if (!TestTrue(FString::Printf(TEXT("Set up: locked at %f cm"), R.DistTo(O)), R.P->IsLockedOn() && R.P->GetLockTarget() == O)) { return false; }
	float BrokeAt = -1.f;
	for (int32 i = 0; i < 4 * 60; ++i)
	{
		R.W.Tick(Frame);
		if (!R.P->IsLockedOn()) { BrokeAt = R.DistTo(O); break; }
	}
	if (!TestTrue(TEXT("The lock broke as the target pulled away"), BrokeAt >= 0.f)) { return false; }
	TestTrue(FString::Printf(TEXT("It held inside the range and broke at its edge (%f of %f cm)"), BrokeAt, Range), BrokeAt >= Range - 600.f && BrokeAt <= Range + 1500.f);
	TestTrue(TEXT("The target is alive"), !O->IsDestroyed());
	TestEqual(TEXT("Progress is 0"), R.P->GetLockProgress(), 0.f);
	R.Run(1.f);
	TestFalse(TEXT("It does not lock it again out of range"), R.P->IsLockedOn());
	return true;
}

AIM_TEST(FLockTargetDies, "Test.LockOn.Break.TheLockBreaksWhenTheTargetDiesAndTheNextTargetLocksAfterAFreshHold")
bool FLockTargetDies::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* Front = R.Place(ETrafficType::SmallDebris, 8000.f);
	ATrafficObject* Back = R.Place(ETrafficType::Civilian, 14000.f);
	if (!TestTrue(TEXT("Objects"), Front && Back)) { return false; }
	R.Run(0.6f);
	TestTrue(TEXT("Set up: the nearest object under the reticle (the debris) is locked"), R.P->IsLockedOn() && R.P->GetLockTarget() == Front);
	TestTrue(TEXT("Fired"), R.FireBolts(1));
	TestTrue(TEXT("The debris is dead"), Front->IsDestroyed());
	R.Run(Frame * 2.f);
	TestFalse(TEXT("The lock broke with the target"), R.P->IsLockedOn());
	TestTrue(TEXT("No lock target"), R.P->GetLockTarget() == nullptr);
	TestTrue(FString::Printf(TEXT("The build restarted from nothing (%f)"), R.P->GetLockProgress()), R.P->GetLockProgress() < 0.3f);
	R.Run(0.6f);
	TestTrue(TEXT("After a fresh hold the civilian behind it is locked"), R.P->IsLockedOn() && R.P->GetLockTarget() == Back);
	return true;
}

AIM_TEST(FLockClearedByRestart, "Test.LockOn.Restart.RestartRunClearsTheLockAndTheReticleOffset")
bool FLockClearedByRestart::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StartRun(100);
	ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.6f);
	R.SetStick(FVector2D(1.0, 0.0));
	R.Run(0.6f);
	if (!TestTrue(TEXT("Set up: locked with the reticle nudged"), R.P->IsLockedOn() && R.P->GetReticleOffsetDeg().X > R.P->ReticleConeDeg - 1.f)) { return false; }
	R.T->RestartRun();   // synchronous: the state is back when the call returns, even with the stick still pushed
	TestTrue(FString::Printf(TEXT("The reticle offset is cleared (%f, %f)"), R.P->GetReticleOffsetDeg().X, R.P->GetReticleOffsetDeg().Y), R.P->GetReticleOffsetDeg().IsNearlyZero(0.001));
	TestFalse(TEXT("The lock is cleared"), R.P->IsLockedOn());
	TestTrue(TEXT("No lock target"), R.P->GetLockTarget() == nullptr);
	TestEqual(TEXT("No progress"), R.P->GetLockProgress(), 0.f);
	TestTrue(TEXT("The aim is along the nose"), FlightTest::AngleDeg(R.P->GetAimDirection(), R.P->GetFlightModel().GetForward()) < 0.01f);
	return true;
}

// ================================================================ HUD data

AIM_TEST(FLockHud, "Test.Hud.LockOn.ProgressLockedFlagTargetReticleAndTheNewStrings")
bool FLockHud::RunTest(const FString&)
{
	FAimRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("No progress"), Hud->GetHudData().LockProgress, 0.f);
	TestFalse(TEXT("Not locked"), Hud->GetHudData().bLockedOn);
	TestTrue(TEXT("No target"), Hud->GetHudData().LockTarget == nullptr);
	TestTrue(TEXT("No lock text"), Hud->GetHudData().LockText.IsEmpty());
	TestTrue(TEXT("No lost text"), Hud->GetHudData().LockLostText.IsEmpty());
	TestTrue(TEXT("Reticle centred"), Hud->GetHudData().ReticleOffsetDeg.IsNearlyZero(0.001));

	ATrafficObject* O = R.Place(ETrafficType::Cargo, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	R.Run(0.2f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("The bracket progress follows the pawn"), Hud->GetHudData().LockProgress, R.P->GetLockProgress(), 0.001f);
	TestTrue(FString::Printf(TEXT("Partway (%f)"), Hud->GetHudData().LockProgress), Hud->GetHudData().LockProgress > 0.3f && Hud->GetHudData().LockProgress < 0.7f);
	TestFalse(TEXT("Not locked yet"), Hud->GetHudData().bLockedOn);
	TestEqual(TEXT("Building: UI_HUD_LOCK_ON"), Hud->GetHudData().LockText, Ui(TEXT("UI_HUD_LOCK_ON")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().LockText.IsEmpty() || Hud->GetHudData().LockText == TEXT("UI_HUD_LOCK_ON"));

	R.Run(0.4f);
	R.SetStick(FVector2D(0.0, 1.0));
	R.Run(0.4f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Progress 1"), Hud->GetHudData().LockProgress, 1.f);
	TestTrue(TEXT("Locked"), Hud->GetHudData().bLockedOn);
	TestTrue(TEXT("The target is the cargo ship"), Hud->GetHudData().LockTarget == O);
	TestEqual(TEXT("Locked: UI_HUD_LOCKED"), Hud->GetHudData().LockText, Ui(TEXT("UI_HUD_LOCKED")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().LockText.IsEmpty() || Hud->GetHudData().LockText == TEXT("UI_HUD_LOCKED"));
	TestTrue(FString::Printf(TEXT("The HUD carries the reticle offset (%f, %f)"), Hud->GetHudData().ReticleOffsetDeg.X, Hud->GetHudData().ReticleOffsetDeg.Y),
		Hud->GetHudData().ReticleOffsetDeg.Equals(R.P->GetReticleOffsetDeg(), 0.001) && Hud->GetHudData().ReticleOffsetDeg.Y > 5.0);

	FAimRig Indestructible;
	ACrustBucketHUD* Hud2 = Indestructible.Valid() ? Indestructible.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Second rig"), Indestructible.Valid() && Hud2)) { return false; }
	Indestructible.Place(ETrafficType::StarCruiser, 9000.f);
	Indestructible.Run(1.f);
	Hud2->UpdateHudData(Indestructible.P, nullptr);
	TestTrue(TEXT("An indestructible object under the reticle shows no bracket"), Hud2->GetHudData().LockProgress == 0.f && !Hud2->GetHudData().bLockedOn && Hud2->GetHudData().LockText.IsEmpty());
	return true;
}

AIM_TEST(FLockHudRows, "Test.Hud.LockOn.UiTextRowsExistAndTheHudSourceUsesThem")
bool FLockHudRows::RunTest(const FString&)
{
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_LOCK_ON"), TEXT("UI_HUD_LOCKED"), TEXT("UI_HUD_LOCK_LOST"), TEXT("UI_HUD_BOOST_REFILL"), TEXT("UI_HUD_CARGO_CLOUD"), TEXT("UI_HUD_SPEED_LOST"), TEXT("UI_OPT_RETICLE_NUDGE") })
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(","), ESearchCase::CaseSensitive));
	}
	FString Hud;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/CrustBucketHUD.cpp")));
	if (!TestTrue(TEXT("HUD source loads"), FFileHelper::LoadFileToString(Hud, *Path))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_LOCK_ON"), TEXT("UI_HUD_LOCKED"), TEXT("UI_HUD_LOCK_LOST"), TEXT("UI_HUD_BOOST_REFILL"), TEXT("UI_HUD_CARGO_CLOUD"), TEXT("UI_HUD_SPEED_LOST") })
	{
		TestTrue(FString::Printf(TEXT("HUD source uses %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}
