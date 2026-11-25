// T-078 (code task T-079): RETICLE Y FIX (spec work/T-069/m2_round3_spec.md section 3). Nate (build 2): "Flip the direction that R3 moves the reticle. Moving the stick up should move
// the reticle up." Right stick up moves the reticle UP; the mouse with the right button held moves it up when the mouse moves up. Left, right and down follow.
//
// The bug is NOT visible through the debug input path or the plain offset sign: the existing ReticleLockTests.cpp already pinned stick up = +Y and passes at the T-077 baseline (no existing
// test pins the inverted sign; the old tests were checked for it, see the handoff). So these tests pin the sign at every level the player can see: the input events, the pawn's offset,
// the aim direction in world space, where it points in the CAMERA's view (above the nose = up on screen), and the HUD data. If they all pass at baseline the flip lives in something a
// headless test cannot inject: the Programmer should check how a real device reports the right stick Y (the GameInput plugin, a DualSense) and the mouse Y, and tell QA.
// API: nothing new (GetReticleOffsetDeg Y up positive, GetAimDirection, Camera, FCrustBucketHudData::ReticleOffsetDeg).

#include "ControlsTestHelpers.h"
#include "Round3Helpers.h"

using namespace CtlTest;
using namespace R3;

namespace ReticleY
{
	/** The aim direction minus the nose, seen in the camera: > 0 is above the nose on screen, < 0 below, along X right / left. */
	inline FVector2D OnScreenOffset(const ACrustBucketPawn* P)
	{
		const FTransform Cam = P->Camera->GetComponentTransform();
		const FVector Aim = Cam.InverseTransformVectorNoScale(P->GetAimDirection());
		const FVector Nose = Cam.InverseTransformVectorNoScale(P->GetFlightModel().GetForward());
		// Camera local axes: X forward, Y right, Z up. Divide by the forward part so it is the offset on a screen plane one unit ahead.
		return FVector2D(Aim.Y / FMath::Max(Aim.X, 0.1) - Nose.Y / FMath::Max(Nose.X, 0.1), Aim.Z / FMath::Max(Aim.X, 0.1) - Nose.Z / FMath::Max(Nose.X, 0.1));
	}
}
using namespace ReticleY;

CONTROLS_TEST(FRetYStickUp, "Test.Reticle.Y.TheRightStickUpMovesTheReticleUpInTheOffsetTheAimAndOnScreen")
bool FRetYStickUp::RunTest(const FString&)
{
	for (const float Sign : { 1.f, -1.f })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		const TCHAR* Dir = Sign > 0.f ? TEXT("up") : TEXT("down");
		FSticks S;
		S.RY = Sign;   // a gamepad reports stick up as +Y
		Run(W, S, 0.8f);
		const FVector2D Off = P->GetReticleOffsetDeg();
		TestTrue(FString::Printf(TEXT("Stick %s: the reticle offset Y is %s (%f)"), Dir, Dir, Off.Y), Off.Y * Sign > P->ReticleConeDeg - 0.6f);
		TestTrue(FString::Printf(TEXT("Stick %s: and not sideways (%f)"), Dir, Off.X), FMath::Abs(Off.X) < 0.3f);
		const double AimUp = FVector::DotProduct(P->GetAimDirection(), P->GetActorUpVector());
		TestTrue(FString::Printf(TEXT("Stick %s: the aim direction points %s of the nose (%f)"), Dir, Dir, AimUp), AimUp * Sign > 0.15);
		const FVector2D Screen = OnScreenOffset(P);
		TestTrue(FString::Printf(TEXT("Stick %s: and it is %s the nose in the camera's view (%f)"), Dir, Dir, Screen.Y), Screen.Y * Sign > 0.05);
		TestTrue(FString::Printf(TEXT("Stick %s: and not to the side in the view (%f)"), Dir, Screen.X), FMath::Abs(Screen.X) < 0.05);
	}
	return true;
}

CONTROLS_TEST(FRetYStickDiagonals, "Test.Reticle.Y.TheDiagonalsMoveBothAxesTheRightWay")
bool FRetYStickDiagonals::RunTest(const FString&)
{
	struct FDiag { float X, Y; };
	for (const FDiag& D : { FDiag{ 1.f, 1.f }, FDiag{ -1.f, 1.f }, FDiag{ 1.f, -1.f }, FDiag{ -1.f, -1.f } })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FSticks S;
		S.RX = D.X;
		S.RY = D.Y;
		Run(W, S, 0.8f);
		const FVector2D Off = P->GetReticleOffsetDeg();
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): reticle offset (%f, %f) has the sign of the stick on both axes"), D.X, D.Y, Off.X, Off.Y), Off.X * D.X > 3.f && Off.Y * D.Y > 3.f);
	}
	return true;
}

CONTROLS_TEST(FRetYMouse, "Test.Reticle.Y.TheMouseMovedUpWithTheRightButtonHeldMovesTheReticleUp")
bool FRetYMouse::RunTest(const FString&)
{
	for (const float Sign : { 1.f, -1.f })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		const TCHAR* Dir = Sign > 0.f ? TEXT("up") : TEXT("down");
		const FVector F0 = P->GetFlightModel().GetForward();
		W.Press(EKeys::RightMouseButton);
		FSticks S;
		S.MY = 10.f * Sign;   // Unreal reports the mouse moving up (away from the player) as +Y
		Run(W, S, 0.5f);
		const FVector2D Off = P->GetReticleOffsetDeg();
		TestTrue(FString::Printf(TEXT("Mouse %s with RMB held: the reticle offset Y is %s (%f)"), Dir, Dir, Off.Y), Off.Y * Sign >= 4.f && Off.Y * Sign <= P->ReticleConeDeg + 0.05f);
		TestTrue(FString::Printf(TEXT("Mouse %s: not sideways (%f)"), Dir, Off.X), FMath::Abs(Off.X) < 0.3f);
		const double AimUp = FVector::DotProduct(P->GetAimDirection(), P->GetActorUpVector());
		TestTrue(FString::Printf(TEXT("Mouse %s: the aim direction points %s (%f)"), Dir, Dir, AimUp), AimUp * Sign > 0.05);
		const FVector2D Screen = OnScreenOffset(P);
		TestTrue(FString::Printf(TEXT("Mouse %s: and it is %s the nose in the camera's view (%f)"), Dir, Dir, Screen.Y), Screen.Y * Sign > 0.02);
		TestTrue(FString::Printf(TEXT("Mouse %s: the ship did not pitch (%f deg)"), Dir, FlightTest::AngleDeg(F0, P->GetFlightModel().GetForward())), FlightTest::AngleDeg(F0, P->GetFlightModel().GetForward()) < 0.01f);
		W.Release(EKeys::RightMouseButton);
	}
	return true;
}

CONTROLS_TEST(FRetYMouseAndStickAgree, "Test.Reticle.Y.TheMouseAndTheStickMoveTheReticleTheSameWayForTheSameDirection")
bool FRetYMouseAndStickAgree::RunTest(const FString&)
{
	float StickY = 0.f, MouseY = 0.f;
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FSticks S;
		S.RY = 1.f;
		Run(W, S, 0.8f);
		StickY = P->GetReticleOffsetDeg().Y;
	}
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		W.Press(EKeys::RightMouseButton);
		FSticks S;
		S.MY = 10.f;
		Run(W, S, 0.5f);
		MouseY = P->GetReticleOffsetDeg().Y;
		W.Release(EKeys::RightMouseButton);
	}
	TestTrue(FString::Printf(TEXT("Stick up (%f) and mouse up (%f) both raise the reticle"), StickY, MouseY), StickY > 3.f && MouseY > 3.f);
	return true;
}

CONTROLS_TEST(FRetYHud, "Test.Reticle.Y.TheHudCarriesTheSameSignSoTheCrosshairIsDrawnAboveTheNose")
bool FRetYHud::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	FSticks S;
	S.RY = 1.f;
	Run(W, S, 0.8f);
	Hud->UpdateHudData(P, nullptr);
	TestTrue(FString::Printf(TEXT("HUD reticle offset Y is positive (up) with the stick up (%f)"), Hud->GetHudData().ReticleOffsetDeg.Y), Hud->GetHudData().ReticleOffsetDeg.Y > 5.0);
	return true;
}

CONTROLS_TEST(FRetYBoltsGoUp, "Test.Reticle.Y.WithTheStickUpTheBoltsFlyAboveTheNose")
bool FRetYBoltsGoUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FSticks S;
	S.RY = 1.f;
	Run(W, S, 0.8f);
	const FVector Aim = P->GetAimDirection();
	const FVector Nose = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Bolts fire along the aim direction, which is above the nose (aim up %f, nose up %f)"), Aim.Z, Nose.Z), Aim.Z > Nose.Z + 0.15);
	return true;
}
