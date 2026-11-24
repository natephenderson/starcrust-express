// T-035 (code task T-036): camera pan, recentre and look back through the real input path.
// Spec: Design Doc "Camera" (pan: right stick, or hold right mouse button and move the mouse; up to 120 degrees left or right, 30 down, 60 up;
// 10 percent dead zone; eases back over 0.4 s on release; L3 or middle mouse snaps back at once; never steers the ship) and "Controls".
//
// API the Programmer is expected to provide (ASSUME; see the T-035 handoff):
//   ACrustBucketPawn::GetCameraPanDeg()   FVector2D: X = pan yaw in degrees (stick right = positive), Y = pan pitch (stick up = positive).
//                                         The pan state itself (what the right stick or the mouse set), not the lagged camera transform.
//   ACrustBucketPawn::IsLookingBack()     true while the look-back hold is active.
//   ACrustBucketPawn::OnCameraRecentred   TMulticastDelegate<void()>, fired once each time a recentre fires.
//   Actions (names contain): IA_CameraPan on Gamepad_Right2D and RightMouseButton (the mouse delta only pans while RMB is held),
//   IA_Recentre on Gamepad_LeftThumbstick and MiddleMouseButton, IA_LookBack on Gamepad_RightThumbstick and V.
//   ACrustBucketPawn::Camera view direction (UCameraComponent forward) points back toward the ship's tail while looking back.
//
// L3 and R3 timing is covered in LevelOutChordTests.cpp.

#include "ControlsTestHelpers.h"

using namespace CtlTest;

namespace CameraTest
{
	constexpr float MaxYaw = 120.f;
	constexpr float MaxUp = 60.f;
	constexpr float MaxDown = 30.f;
	constexpr float PanSlack = 0.05f;

	inline float Fwd(const ACrustBucketPawn* P, const FVector& Dir) { return static_cast<float>(FVector::DotProduct(P->Camera->GetForwardVector(), Dir)); }

	// Holds the right stick at (X, Y) for Seconds and returns the largest and smallest pan seen.
	struct FPanRange { FVector2D Min = FVector2D(1.0e6, 1.0e6); FVector2D Max = FVector2D(-1.0e6, -1.0e6); };

	inline FPanRange HoldRightStick(FQaPlayerWorld& W, ACrustBucketPawn* P, float X, float Y, float Seconds)
	{
		FPanRange R;
		FSticks S;
		S.RX = X;
		S.RY = Y;
		const int32 N = FMath::RoundToInt(Seconds * 60.f);
		for (int32 i = 0; i < N; ++i)
		{
			Feed(W, S);
			W.Tick(Frame);
			const FVector2D Pan = P->GetCameraPanDeg();
			R.Min = FVector2D(FMath::Min(R.Min.X, Pan.X), FMath::Min(R.Min.Y, Pan.Y));
			R.Max = FVector2D(FMath::Max(R.Max.X, Pan.X), FMath::Max(R.Max.Y, Pan.Y));
		}
		return R;
	}
}
using namespace CameraTest;

// ---------------------------------------------------------------- right stick pan

CONTROLS_TEST(FPanRight, "Test.Camera.Pan.RightStickRightSwingsTheCameraRightUpTo120Degrees")
bool FPanRight::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	TestTrue(FString::Printf(TEXT("Starts centred (%f, %f)"), P->GetCameraPanDeg().X, P->GetCameraPanDeg().Y), P->GetCameraPanDeg().IsNearlyZero(0.01));
	const FPanRange R = HoldRightStick(W, P, 1.f, 0.f, 4.f);
	TestTrue(FString::Printf(TEXT("Reaches the limit (max yaw %f, expected about 120)"), R.Max.X), R.Max.X > MaxYaw - 1.f);
	TestTrue(FString::Printf(TEXT("Never past the limit (max yaw %f)"), R.Max.X), R.Max.X <= MaxYaw + PanSlack);
	TestTrue(FString::Printf(TEXT("Pure sideways stick does not pitch the pan (%f..%f)"), R.Min.Y, R.Max.Y), FMath::Abs(R.Min.Y) < 1.f && FMath::Abs(R.Max.Y) < 1.f);
	TestTrue(FString::Printf(TEXT("Never pans the wrong way (min yaw %f)"), R.Min.X), R.Min.X > -0.5f);
	return true;
}

CONTROLS_TEST(FPanLeft, "Test.Camera.Pan.RightStickLeftSwingsTheCameraLeftUpTo120Degrees")
bool FPanLeft::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FPanRange R = HoldRightStick(W, P, -1.f, 0.f, 4.f);
	TestTrue(FString::Printf(TEXT("Reaches the limit (min yaw %f, expected about -120)"), R.Min.X), R.Min.X < -MaxYaw + 1.f);
	TestTrue(FString::Printf(TEXT("Never past the limit (min yaw %f)"), R.Min.X), R.Min.X >= -MaxYaw - PanSlack);
	TestTrue(FString::Printf(TEXT("Never pans the wrong way (max yaw %f)"), R.Max.X), R.Max.X < 0.5f);
	return true;
}

CONTROLS_TEST(FPanUp, "Test.Camera.Pan.RightStickUpPansUpTo60Degrees")
bool FPanUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FPanRange R = HoldRightStick(W, P, 0.f, 1.f, 4.f);
	TestTrue(FString::Printf(TEXT("Reaches the limit (max pitch %f, expected about 60)"), R.Max.Y), R.Max.Y > MaxUp - 1.f);
	TestTrue(FString::Printf(TEXT("Never past the limit (max pitch %f)"), R.Max.Y), R.Max.Y <= MaxUp + PanSlack);
	TestTrue(FString::Printf(TEXT("Never pans down (min pitch %f)"), R.Min.Y), R.Min.Y > -0.5f);
	return true;
}

CONTROLS_TEST(FPanDown, "Test.Camera.Pan.RightStickDownPansDownTo30Degrees")
bool FPanDown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FPanRange R = HoldRightStick(W, P, 0.f, -1.f, 4.f);
	TestTrue(FString::Printf(TEXT("Reaches the limit (min pitch %f, expected about -30)"), R.Min.Y), R.Min.Y < -MaxDown + 1.f);
	TestTrue(FString::Printf(TEXT("Never past the limit (min pitch %f)"), R.Min.Y), R.Min.Y >= -MaxDown - PanSlack);
	TestTrue(FString::Printf(TEXT("Never pans up (max pitch %f)"), R.Max.Y), R.Max.Y < 0.5f);
	return true;
}

CONTROLS_TEST(FPanDiagonalLimits, "Test.Camera.Pan.DiagonalStickStaysInsideBothLimits")
bool FPanDiagonalLimits::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	for (const FVector2D S : { FVector2D(1.f, 1.f), FVector2D(-1.f, 1.f), FVector2D(1.f, -1.f), FVector2D(-1.f, -1.f) })
	{
		const FPanRange R = HoldRightStick(W, P, S.X, S.Y, 3.f);
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): yaw within +-120 (%f..%f)"), S.X, S.Y, R.Min.X, R.Max.X), R.Min.X >= -MaxYaw - PanSlack && R.Max.X <= MaxYaw + PanSlack);
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): pitch within -30..60 (%f..%f)"), S.X, S.Y, R.Min.Y, R.Max.Y), R.Min.Y >= -MaxDown - PanSlack && R.Max.Y <= MaxUp + PanSlack);
	}
	return true;
}

CONTROLS_TEST(FPanNeverSteers, "Test.Camera.Pan.PanningNeverSteersTheShip")
bool FPanNeverSteers::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FVector F0 = P->GetFlightModel().GetForward();
	const FVector Start = P->GetActorLocation();
	for (const FVector2D S : { FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f) })
	{
		HoldRightStick(W, P, S.X, S.Y, 1.f);
	}
	const FVector F1 = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Heading and pitch unchanged (%f deg)"), FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(F0 | F1), -1.f, 1.f)))), (F0 | F1) > 0.99999);
	TestTrue(FString::Printf(TEXT("Roll unchanged (%f)"), P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg()) < 0.1f);
	const FVector D = P->GetActorLocation() - Start;
	TestTrue(FString::Printf(TEXT("Flew straight ahead (Y %f, Z %f)"), D.Y, D.Z), FMath::Abs(D.Y) < 1.0 && FMath::Abs(D.Z) < 1.0 && D.X > 1000.0);
	return true;
}

CONTROLS_TEST(FPanDeadZone, "Test.Camera.Pan.RestingRightStickDriftDoesNotPan")
bool FPanDeadZone::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FPanRange R = HoldRightStick(W, P, 0.06f, -0.05f, 2.f);   // magnitude 0.08: inside the 10 percent dead zone
	TestTrue(FString::Printf(TEXT("Drift inside the dead zone: pan stays zero (yaw %f..%f, pitch %f..%f)"), R.Min.X, R.Max.X, R.Min.Y, R.Max.Y),
		FMath::Abs(R.Min.X) < 0.1f && FMath::Abs(R.Max.X) < 0.1f && FMath::Abs(R.Min.Y) < 0.1f && FMath::Abs(R.Max.Y) < 0.1f);
	const FPanRange Past = HoldRightStick(W, P, 0.5f, 0.f, 3.f);
	TestTrue(FString::Printf(TEXT("A real push (50 percent) does pan (%f)"), Past.Max.X), Past.Max.X > 10.f);
	return true;
}

CONTROLS_TEST(FPanEasesBack, "Test.Camera.Pan.ReleasingTheStickEasesTheCameraBackOverAboutPointFourSeconds")
bool FPanEasesBack::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	HoldRightStick(W, P, 1.f, 0.f, 3.f);
	const float Full = P->GetCameraPanDeg().X;
	if (!TestTrue(FString::Printf(TEXT("Set up: panned (%f)"), Full), Full > 100.f)) { return false; }
	float Prev = Full;
	float AtFiftyMs = 0.f;
	int32 SettledFrame = -1;
	for (int32 i = 0; i < 90; ++i)
	{
		Feed(W, FSticks());
		W.Tick(Frame);
		const float Cur = P->GetCameraPanDeg().X;
		if (Cur > Prev + 0.01f) { AddError(FString::Printf(TEXT("Pan moved away from centre at frame %d (%f -> %f)"), i, Prev, Cur)); break; }
		if (Cur < -0.01f) { AddError(FString::Printf(TEXT("Pan overshot centre at frame %d (%f)"), i, Cur)); break; }
		Prev = Cur;
		if (i == 2) { AtFiftyMs = Cur; }
		if (SettledFrame < 0 && Cur < 1.f) { SettledFrame = i; }
	}
	TestTrue(FString::Printf(TEXT("Not snapped: 0.05 s after release it is still at %f of %f"), AtFiftyMs, Full), AtFiftyMs > 0.5f * Full);
	TestTrue(FString::Printf(TEXT("Back to centre after 1.5 s (%f)"), Prev), FMath::Abs(Prev) < 0.5f);
	// About 0.4 s (frame 24): a generous band, the curve shape is not specified.
	TestTrue(FString::Printf(TEXT("Within 1 degree of centre between 0.2 s and 0.7 s after release (frame %d)"), SettledFrame), SettledFrame >= 12 && SettledFrame <= 42);
	return true;
}

CONTROLS_TEST(FPanWhileBoosting, "Test.Camera.Pan.PanStaysActiveWhileBoosting")
bool FPanWhileBoosting::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Right);
	const FPanRange R = HoldRightStick(W, P, 1.f, 0.f, 0.4f + 2.f);
	W.Release(EKeys::Gamepad_FaceButton_Right);
	TestTrue(FString::Printf(TEXT("Panned while boost was held (%f)"), R.Max.X), R.Max.X > 100.f);
	return true;
}

// ---------------------------------------------------------------- right mouse button pan

CONTROLS_TEST(FPanMouse, "Test.Camera.Pan.HoldingRightMouseAndMovingTheMousePansTheCamera")
bool FPanMouse::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FVector F0 = P->GetFlightModel().GetForward();
	W.Press(EKeys::RightMouseButton);
	FSticks S;
	S.MX = 10.f;   // mouse moving right
	Run(W, S, 1.f);
	const float Yaw = P->GetCameraPanDeg().X;
	TestTrue(FString::Printf(TEXT("Mouse right with RMB held pans right (%f)"), Yaw), Yaw > 5.f);
	TestTrue(FString::Printf(TEXT("Within the limit (%f)"), Yaw), Yaw <= MaxYaw + PanSlack);
	const FVector F1 = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("The mouse did not steer while RMB is held (%f deg)"), FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(F0 | F1), -1.f, 1.f)))), (F0 | F1) > 0.99999);
	W.Release(EKeys::RightMouseButton);
	Wait(W, 1.f);
	return true;
}

CONTROLS_TEST(FPanMouseLimits, "Test.Camera.Pan.MouseDragPanStaysInsideTheLimits")
bool FPanMouseLimits::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::RightMouseButton);
	float MinX = 1.0e6f, MaxX = -1.0e6f, MinY = 1.0e6f, MaxY = -1.0e6f;
	const FVector2D Moves[] = { FVector2D(400.f, 0.f), FVector2D(-400.f, 0.f), FVector2D(0.f, 400.f), FVector2D(0.f, -400.f) };
	for (const FVector2D& Mv : Moves)
	{
		FSticks S;
		S.MX = Mv.X;
		S.MY = Mv.Y;
		for (int32 i = 0; i < 120; ++i)   // 2 s of a huge, fast drag
		{
			Feed(W, S);
			W.Tick(Frame);
			const FVector2D Pan = P->GetCameraPanDeg();
			MinX = FMath::Min(MinX, Pan.X); MaxX = FMath::Max(MaxX, Pan.X);
			MinY = FMath::Min(MinY, Pan.Y); MaxY = FMath::Max(MaxY, Pan.Y);
		}
	}
	TestTrue(FString::Printf(TEXT("Yaw stays within +-120 (%f..%f)"), MinX, MaxX), MinX >= -MaxYaw - PanSlack && MaxX <= MaxYaw + PanSlack);
	TestTrue(FString::Printf(TEXT("Pitch stays within -30..60 (%f..%f)"), MinY, MaxY), MinY >= -MaxDown - PanSlack && MaxY <= MaxUp + PanSlack);
	TestTrue(FString::Printf(TEXT("The drag did reach far (yaw range %f)"), MaxX - MinX), MaxX - MinX > 150.f);
	W.Release(EKeys::RightMouseButton);
	return true;
}

CONTROLS_TEST(FPanMouseReleaseEases, "Test.Camera.Pan.ReleasingRightMouseEasesBackAndMouseSteeringReturns")
bool FPanMouseReleaseEases::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::RightMouseButton);
	FSticks S;
	S.MX = 20.f;
	Run(W, S, 1.f);
	if (!TestTrue(FString::Printf(TEXT("Set up: panned (%f)"), P->GetCameraPanDeg().X), P->GetCameraPanDeg().X > 20.f)) { return false; }
	W.Release(EKeys::RightMouseButton);
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("Eased back to centre (%f)"), P->GetCameraPanDeg().X), FMath::Abs(P->GetCameraPanDeg().X) < 0.5f);
	// Steering is back: the same mouse motion now turns the ship.
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
	Run(W, S, 0.3f);
	TestTrue(FString::Printf(TEXT("Mouse steers the ship again (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) > 3.f);   // T-071: TurnRate 63 (was 90), so 3.97 deg where it was 5.7
	TestTrue(FString::Printf(TEXT("And does not pan (%f)"), P->GetCameraPanDeg().X), FMath::Abs(P->GetCameraPanDeg().X) < 0.5f);
	return true;
}

CONTROLS_TEST(FMouseSteersWithoutRmb, "Test.Camera.Pan.MouseWithoutRightButtonSteersAndDoesNotPan")
bool FMouseSteersWithoutRmb::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
	FSticks S;
	S.MX = 20.f;
	Run(W, S, 0.3f);
	TestTrue(FString::Printf(TEXT("Mouse right steers the ship right (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) > 3.f);   // T-071: TurnRate 63 (was 90), so 3.97 deg where it was 5.7
	TestTrue(TEXT("Heading turned right"), FMath::UnwindDegrees(YawDeg(P->GetFlightModel().GetForward()) - Yaw0) > 0.f);
	TestTrue(FString::Printf(TEXT("No pan without the right button (%f, %f)"), P->GetCameraPanDeg().X, P->GetCameraPanDeg().Y), P->GetCameraPanDeg().IsNearlyZero(0.1));
	return true;
}

// ---------------------------------------------------------------- recentre (L3 alone and middle mouse; the L3 delay is in the chord tests)

namespace CameraTest
{
	// Pans fully right, lets the stick go, then clicks Button once (a 3 frame tap) and returns the pan 0.25 s after the click started
	// together with the pan a control run reaches in the same time without the click.
	inline void RecentreCase(FAutomationTestBase& T, const FKey& Button, const TCHAR* Label)
	{
		float WithClick = 0.f;
		float Control = 0.f;
		int32 Recentres = 0;
		for (const bool bClick : { true, false })
		{
			FQaPlayerWorld W;
			ACrustBucketPawn* P = nullptr;
			if (!Setup(T, W, P)) { return; }
			FReleaseAll Guard(W);
			FPawnEvents Ev(*P);
			HoldRightStick(W, P, 1.f, 0.f, 3.f);
			Feed(W, FSticks());
			if (bClick)
			{
				W.Press(Button);
				Wait(W, 3 * Frame);
				W.Release(Button);
				Wait(W, 0.25f - 3 * Frame);
			}
			else
			{
				Wait(W, 0.25f);
			}
			(bClick ? WithClick : Control) = P->GetCameraPanDeg().X;
			if (bClick) { Recentres = Ev.Recentre; }
		}
		T.TestTrue(FString::Printf(TEXT("%s: without the click the pan is still easing 0.25 s after the stick let go (%f), so the test can tell a snap from the ease"), Label, Control), Control > 1.f);
		T.TestTrue(FString::Printf(TEXT("%s: the camera snapped back at once (%f)"), Label, WithClick), FMath::Abs(WithClick) < 1.f);
		T.TestEqual(FString::Printf(TEXT("%s: one recentre"), Label), Recentres, 1);
	}
}

CONTROLS_TEST(FRecentreL3, "Test.Camera.Recentre.LeftStickClickSnapsTheCameraBack")
bool FRecentreL3::RunTest(const FString&)
{
	RecentreCase(*this, EKeys::Gamepad_LeftThumbstick, TEXT("L3"));
	return true;
}

CONTROLS_TEST(FRecentreMiddleMouse, "Test.Camera.Recentre.MiddleMouseButtonSnapsTheCameraBack")
bool FRecentreMiddleMouse::RunTest(const FString&)
{
	RecentreCase(*this, EKeys::MiddleMouseButton, TEXT("Middle mouse"));
	return true;
}

CONTROLS_TEST(FRecentreNoSteer, "Test.Camera.Recentre.RecentringDoesNotTurnOrLevelTheShip")
bool FRecentreNoSteer::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::W);
	W.Press(EKeys::Q);
	W.Tick(0.4f);
	W.Release(EKeys::W);
	W.Release(EKeys::Q);
	W.Tick(0.1f);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Set up: pitched (%f)"), Pitch0), Pitch0 > 15.f)) { return false; }
	W.Press(EKeys::Gamepad_LeftThumbstick);
	W.Tick(0.1f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Pitch held: L3 alone is not level out (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	return true;
}

// ---------------------------------------------------------------- look back (hold)

namespace CameraTest
{
	inline void LookBackCase(FAutomationTestBase& T, const FKey& Button, const TCHAR* Label)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		FReleaseAll Guard(W);
		const FVector Ahead = P->GetFlightModel().GetForward();
		T.TestFalse(FString::Printf(TEXT("%s: not looking back at the start"), Label), P->IsLookingBack());
		T.TestTrue(FString::Printf(TEXT("%s: camera looks ahead at the start (%f)"), Label, Fwd(P, Ahead)), Fwd(P, Ahead) > 0.5f);
		W.Press(Button);
		Wait(W, 1.f);
		T.TestTrue(FString::Printf(TEXT("%s: looking back while held"), Label), P->IsLookingBack());
		T.TestTrue(FString::Printf(TEXT("%s: the view points back at the tail of the ship (%f)"), Label, Fwd(P, Ahead)), Fwd(P, Ahead) < -0.5f);
		W.Release(Button);
		Wait(W, 0.1f);
		T.TestFalse(FString::Printf(TEXT("%s: released, no longer looking back"), Label), P->IsLookingBack());
		Wait(W, 1.5f);
		T.TestTrue(FString::Printf(TEXT("%s: the camera is back behind the ship (%f)"), Label, Fwd(P, Ahead)), Fwd(P, Ahead) > 0.5f);
	}
}

CONTROLS_TEST(FLookBackR3, "Test.Camera.LookBack.HoldingR3LooksBackAndReleasingReturns")
bool FLookBackR3::RunTest(const FString&)
{
	LookBackCase(*this, EKeys::Gamepad_RightThumbstick, TEXT("R3"));
	return true;
}

CONTROLS_TEST(FLookBackV, "Test.Camera.LookBack.HoldingVLooksBackAndReleasingReturns")
bool FLookBackV::RunTest(const FString&)
{
	LookBackCase(*this, EKeys::V, TEXT("V"));
	return true;
}

CONTROLS_TEST(FLookBackNoSteer, "Test.Camera.LookBack.LookingBackDoesNotSteerOrChangeSpeed")
bool FLookBackNoSteer::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FVector F0 = P->GetFlightModel().GetForward();
	W.Press(EKeys::Gamepad_RightThumbstick);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	TestTrue(TEXT("Heading unchanged"), (F0 | P->GetFlightModel().GetForward()) > 0.99999);
	TestTrue(FString::Printf(TEXT("Speed unchanged (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 0.5f));
	return true;
}

CONTROLS_TEST(FLookBackNotOnB, "Test.Camera.LookBack.BIsBoostNowNotLookBack")
bool FLookBackNotOnB::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Right);
	for (int32 i = 0; i < 24; ++i)   // 0.4 s: boost only, below Extra Crispy
	{
		Wait(W, Frame);
		if (P->IsLookingBack()) { AddError(FString::Printf(TEXT("B started a look back at frame %d"), i)); break; }
	}
	W.Release(EKeys::Gamepad_FaceButton_Right);
	return true;
}
