// T-035 (code task T-036), reworked by T-073 (code task T-074): the camera after the T-069 playtest ("Being able to pan the camera is less important. R3 should
// instead allow the player to adjust (not freely control) the reticle").
// REMOVED from the game: camera pan (right stick, hold right mouse button and move the mouse), the 120 / 60 / 30 degree limits, the dead zone and the 0.4 s ease back,
// and Recentre camera (L3, middle mouse). The right stick and the right mouse button nudge the RETICLE now (ReticleLockTests.cpp). What stays here: look back (R3 hold, V)
// and "the camera follows the ship and nothing else moves it". Level out (L3 + R3, C) is unchanged (LevelOutChordTests.cpp).
//
// API the Programmer removes (the compile-time probes below fail the build of these tests if they are still there):
//   ACrustBucketPawn::GetCameraPanDeg(), ACrustBucketPawn::OnCameraRecentred, and the actions IA_CameraPan and IA_Recentre.
// API that stays: ACrustBucketPawn::IsLookingBack(); actions IA_LookBack on Gamepad_RightThumbstick and V.
//
// RETIRED in T-073 (every Test.Camera.Pan.* test except the two below, and both Test.Camera.Recentre.*SnapsTheCameraBack tests):
//   RightStickRightSwingsTheCameraRightUpTo120Degrees, RightStickLeftSwingsTheCameraLeftUpTo120Degrees, RightStickUpPansUpTo60Degrees, RightStickDownPansDownTo30Degrees,
//   DiagonalStickStaysInsideBothLimits, PanningNeverSteersTheShip (now Test.Reticle.Nudge.NudgingNeverSteersTheShipOrMovesTheCamera), RestingRightStickDriftDoesNotPan (now
//   Test.Reticle.Input.RestingRightStickDriftDoesNotNudge), ReleasingTheStickEasesTheCameraBackOverAboutPointFourSeconds, PanStaysActiveWhileBoosting,
//   HoldingRightMouseAndMovingTheMousePansTheCamera (now Test.Reticle.Input.HoldingRightMouseAndMovingTheMouseNudgesTheReticleWithoutSteering), MouseDragPanStaysInsideTheLimits
//   (now Test.Reticle.Input.AMouseDragStaysInsideTheCone), ReleasingRightMouseEasesBackAndMouseSteeringReturns (folded into the mouse nudge test),
//   MouseWithoutRightButtonSteersAndDoesNotPan (now Test.Reticle.Input.TheMouseWithoutTheRightButtonSteersAndDoesNotNudge),
//   LeftStickClickSnapsTheCameraBack and MiddleMouseButtonSnapsTheCameraBack.
// REWRITTEN: Test.Camera.Recentre.RecentringDoesNotTurnOrLevelTheShip -> Test.Camera.Recentre.L3AloneAndTheMiddleMouseButtonDoNothingNow.

#include "ControlsTestHelpers.h"
#include <type_traits>

using namespace CtlTest;

namespace CameraTest
{
	inline float Fwd(const ACrustBucketPawn* P, const FVector& Dir) { return static_cast<float>(FVector::DotProduct(P->Camera->GetForwardVector(), Dir)); }

	// Compile-time probes: true if the pawn still has the removed API.
	template <class T, class = void> struct THasCameraPanDeg : std::false_type {};
	template <class T> struct THasCameraPanDeg<T, std::void_t<decltype(std::declval<T&>().GetCameraPanDeg())>> : std::true_type {};
	template <class T, class = void> struct THasOnCameraRecentred : std::false_type {};
	template <class T> struct THasOnCameraRecentred<T, std::void_t<decltype(std::declval<T&>().OnCameraRecentred)>> : std::true_type {};
}
using namespace CameraTest;

// ---------------------------------------------------------------- the pan is gone

CONTROLS_TEST(FPanGoneApi, "Test.Camera.Pan.TheCameraPanAndRecentreApiAndActionsAreRemoved")
bool FPanGoneApi::RunTest(const FString&)
{
	TestFalse(TEXT("The pawn has no GetCameraPanDeg any more"), THasCameraPanDeg<ACrustBucketPawn>::value);
	TestFalse(TEXT("The pawn has no OnCameraRecentred any more"), THasOnCameraRecentred<ACrustBucketPawn>::value);
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	int32 Count = 0;
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (!M.Action) { continue; }
		++Count;
		TestFalse(FString::Printf(TEXT("%s on %s is not a camera pan action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("CameraPan")));
		TestFalse(FString::Printf(TEXT("%s on %s is not a recentre action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("Recentre")));
	}
	TestTrue(TEXT("There are mappings to look at"), Count > 10);
	return true;
}

CONTROLS_TEST(FPanGoneNoPan, "Test.Camera.Pan.TheRightStickAndTheRightMouseButtonNoLongerMoveTheCamera")
bool FPanGoneNoPan::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 0.5f);
	const FVector Ship0 = P->GetFlightModel().GetForward();
	const float Rel0 = FlightTest::AngleDeg(P->Camera->GetForwardVector(), Ship0);
	for (const FVector2D S : { FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f) })
	{
		FSticks Stick;
		Stick.RX = static_cast<float>(S.X);
		Stick.RY = static_cast<float>(S.Y);
		Run(W, Stick, 1.5f);
		const float Rel = FlightTest::AngleDeg(P->Camera->GetForwardVector(), P->GetFlightModel().GetForward());
		TestTrue(FString::Printf(TEXT("Right stick (%g,%g): the camera keeps its place behind the ship (%f vs %f deg off the nose)"), S.X, S.Y, Rel, Rel0), FMath::Abs(Rel - Rel0) < 0.5f);
	}
	W.Press(EKeys::RightMouseButton);
	FSticks Mouse;
	Mouse.MX = 10.f;
	Run(W, Mouse, 1.5f);
	W.Release(EKeys::RightMouseButton);
	const float RelEnd = FlightTest::AngleDeg(P->Camera->GetForwardVector(), P->GetFlightModel().GetForward());
	TestTrue(FString::Printf(TEXT("RMB and mouse: the camera did not pan (%f vs %f deg)"), RelEnd, Rel0), FMath::Abs(RelEnd - Rel0) < 0.5f);
	TestTrue(FString::Printf(TEXT("And the ship was not steered (%f deg)"), FlightTest::AngleDeg(Ship0, P->GetFlightModel().GetForward())), FlightTest::AngleDeg(Ship0, P->GetFlightModel().GetForward()) < 0.01f);
	return true;
}

// ---------------------------------------------------------------- recentre is gone (L3 alone, middle mouse)

CONTROLS_TEST(FRecentreNoSteer, "Test.Camera.Recentre.L3AloneAndTheMiddleMouseButtonDoNothingNow")
bool FRecentreNoSteer::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::W);
	W.Press(EKeys::Q);
	W.Tick(0.4f);
	W.Release(EKeys::W);
	W.Release(EKeys::Q);
	W.Tick(0.1f);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Set up: pitched (%f)"), Pitch0), Pitch0 > 15.f)) { return false; }
	const float Roll0 = P->GetFlightModel().GetRollDeg();
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
	W.Press(EKeys::Gamepad_LeftThumbstick);
	bool bLookedBack = false;
	for (int32 i = 0; i < 90; ++i) { Wait(W, Frame); bLookedBack |= P->IsLookingBack(); }   // 1.5 s, well past the chord delay
	W.Release(EKeys::Gamepad_LeftThumbstick);
	W.Press(EKeys::MiddleMouseButton);
	Wait(W, 1.f);
	W.Release(EKeys::MiddleMouseButton);
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("Pitch held: L3 alone is not level out (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	TestTrue(FString::Printf(TEXT("Roll held (%f -> %f)"), Roll0, P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg() - Roll0) < 0.5f);
	TestTrue(FString::Printf(TEXT("Heading held (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) < 0.5f);
	TestEqual(TEXT("No level out was requested"), Ev.LevelOut, 0);
	TestFalse(TEXT("L3 alone is not look back"), bLookedBack);
	TestFalse(TEXT("Not looking back now"), P->IsLookingBack());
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
