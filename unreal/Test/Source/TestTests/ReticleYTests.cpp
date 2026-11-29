// T-078 (code task T-079): RETICLE Y FIX (spec work/T-069/m2_round3_spec.md section 3): the debug / offset path pinned stick up = reticle up and passed at the T-077 baseline.
// T-085 (code task T-086, M2 round 5, spec section 4): NATE'S PAD IS THE GROUND TRUTH. "aiming with the right stick is definitely inverted along the vertical axis... moving it right and up will make the
// reticle go right and down." The tests inject the right stick through the real input path (Gamepad_RightY, which becomes Gamepad_Right2D's Y) and saw the reticle go UP for +1, but on his DualSense it goes
// DOWN, so the game's default is flipped where the pad enters (OnReticleInput): the same injected +1 now moves the reticle DOWN (offset Y < 0, aim below the nose, below it in the camera, HUD offset negative)
// and bReticleInvertY (CbReticleInvertY) is the user option that flips it back. X is unchanged; the mouse (RMB held) is unchanged: mouse up = reticle up; the debug input path (FShipInput::Reticle, used by the
// aim tests) is unchanged. These tests do not look at the sign of any internal field: they inject the axis and read the reticle offset, the aim and the camera view. API and contract: Round5Helpers.h.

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

CONTROLS_TEST(FRetYStickUp, "Test.Reticle.Y.TheInjectedRightStickYIsFlippedByDefaultSoTheReticleGoesTheOtherWayThanBeforeInTheOffsetTheAimAndOnScreen")
bool FRetYStickUp::RunTest(const FString&)
{
	for (const float Sign : { 1.f, -1.f })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		const TCHAR* Injected = Sign > 0.f ? TEXT("+1") : TEXT("-1");
		const TCHAR* Goes = Sign > 0.f ? TEXT("down") : TEXT("up");
		FSticks S;
		S.RY = Sign;
		Run(W, S, 0.8f);
		const FVector2D Off = P->GetReticleOffsetDeg();
		// T-085: the reticle goes the OTHER way than the injected sign (before the flip +1 raised it).
		TestTrue(FString::Printf(TEXT("Axis %s: the reticle offset Y goes %s (%f)"), Injected, Goes, Off.Y), Off.Y * Sign < -(P->ReticleConeDeg - 0.6f));
		TestTrue(FString::Printf(TEXT("Axis %s: and not sideways (%f)"), Injected, Off.X), FMath::Abs(Off.X) < 0.3f);
		const double AimUp = FVector::DotProduct(P->GetAimDirection(), P->GetActorUpVector());
		TestTrue(FString::Printf(TEXT("Axis %s: the aim direction points %s of the nose (%f)"), Injected, Goes, AimUp), AimUp * Sign < -0.15);
		const FVector2D Screen = OnScreenOffset(P);
		TestTrue(FString::Printf(TEXT("Axis %s: and it is %s the nose in the camera's view (%f)"), Injected, Goes, Screen.Y), Screen.Y * Sign < -0.05);
		TestTrue(FString::Printf(TEXT("Axis %s: and not to the side in the view (%f)"), Injected, Screen.X), FMath::Abs(Screen.X) < 0.05);
	}
	return true;
}

CONTROLS_TEST(FRetYOption, "Test.Reticle.Y.TheInvertOptionFlipsTheRightStickYBackAsItWasBeforeTheFlipAndTheConsoleCommandDoesToo")
bool FRetYOption::RunTest(const FString&)
{
	const bool bDefault = GetDefault<ACrustBucketPawn>()->bReticleInvertY;
	auto OffsetY = [&](TFunction<void(ACrustBucketPawn*)> Set, float& OutY) -> bool
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		Set(P);
		FSticks S;
		S.RY = 1.f;
		Run(W, S, 0.8f);
		OutY = static_cast<float>(P->GetReticleOffsetDeg().Y);
		return true;
	};
	float Default = 0.f, ByProperty = 0.f, ByConsole = 0.f, BackToDefault = 0.f;
	if (!OffsetY([](ACrustBucketPawn*) {}, Default)) { return false; }
	if (!OffsetY([bDefault](ACrustBucketPawn* P) { P->bReticleInvertY = !bDefault; }, ByProperty)) { return false; }
	if (!OffsetY([bDefault](ACrustBucketPawn* P) { P->CbReticleInvertY(bDefault ? 0 : 1); }, ByConsole)) { return false; }
	if (!OffsetY([bDefault](ACrustBucketPawn* P) { P->CbReticleInvertY(bDefault ? 0 : 1); P->CbReticleInvertY(bDefault ? 1 : 0); }, BackToDefault)) { return false; }
	TestTrue(FString::Printf(TEXT("By default the injected +1 moves the reticle down (%f)"), Default), Default < -3.f);
	TestTrue(FString::Printf(TEXT("With bReticleInvertY set to the opposite of its default it moves up again, as before the flip (%f)"), ByProperty), ByProperty > 3.f);
	TestTrue(FString::Printf(TEXT("CbReticleInvertY does the same (%f)"), ByConsole), ByConsole > 3.f);
	TestTrue(FString::Printf(TEXT("and sending the default value again restores the flip (%f)"), BackToDefault), BackToDefault < -3.f);
	return true;
}

CONTROLS_TEST(FRetYStickDiagonals, "Test.Reticle.Y.TheDiagonalsKeepXAndFlipYOnTheInjectedStick")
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
		TestTrue(FString::Printf(TEXT("Stick (%g,%g): reticle offset (%f, %f) has the sign of the stick on X and the opposite sign on Y (T-085)"), D.X, D.Y, Off.X, Off.Y), Off.X * D.X > 3.f && Off.Y * D.Y < -3.f);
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

CONTROLS_TEST(FRetYMouseAndStickAgree, "Test.Reticle.Y.TheMouseUpStillRaisesTheReticleWhileTheInjectedStickYNowLowersIt")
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
	TestTrue(FString::Printf(TEXT("The injected stick +1 lowers the reticle (%f, the flip) while the mouse up still raises it (%f)"), StickY, MouseY), StickY < -3.f && MouseY > 3.f);
	return true;
}

CONTROLS_TEST(FRetYHud, "Test.Reticle.Y.TheHudCarriesTheSameSignAsTheOffsetSoTheCrosshairIsDrawnWhereTheReticleIs")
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
	TestTrue(FString::Printf(TEXT("HUD reticle offset Y is negative (down) with the injected +1 (T-085, %f)"), Hud->GetHudData().ReticleOffsetDeg.Y), Hud->GetHudData().ReticleOffsetDeg.Y < -5.0);
	TestTrue(FString::Printf(TEXT("and it is the pawn's offset (%f vs %f)"), Hud->GetHudData().ReticleOffsetDeg.Y, P->GetReticleOffsetDeg().Y), FMath::Abs(Hud->GetHudData().ReticleOffsetDeg.Y - P->GetReticleOffsetDeg().Y) < 0.01);
	return true;
}

CONTROLS_TEST(FRetYBoltsGoUp, "Test.Reticle.Y.WithTheInjectedStickAtPlusOneTheBoltsAimBelowTheNose")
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
	TestTrue(FString::Printf(TEXT("Bolts fire along the aim direction, which is below the nose with the injected +1 (T-085; aim up %f, nose up %f)"), Aim.Z, Nose.Z), Aim.Z < Nose.Z - 0.15);
	return true;
}
