// T-035 (code task T-036), reworked by T-073: the L3 / R3 chord (Design Doc "Controls", binding decisions).
//   R3 alone = Look back (hold).     L3 + R3 pressed together = Level out.     L3 alone = NOTHING (T-073: Recentre camera was removed with the camera pan).
//   To keep a Look back hold from firing first, it starts only after a 0.15 s delay (TUNE) in which L3 has not been pressed. Pressing both inside that
//   window fires Level out instead, and Look back does not fire. C is Level out on the keyboard, with no delay. Level out itself is unchanged.
//
// The rule the tests define where the Design Doc is silent (T-035 handoff, "open questions"):
//   - The window is measured from the first press: a second click 0.10 s later is a chord, one 0.25 s later is not.
//   - A chord fires Level out exactly once. Letting go of one click and holding the other afterwards starts nothing.
//   - L3 alone, held or tapped, does nothing at all (no level out, no look back, no turn), before or after a chord.
//
// T-073 changes: the Recentre event is gone (OnCameraRecentred, FPawnEvents::Recentre), so the "no recentre" checks were dropped and the three tests whose subject was
// the L3 recentre were rewritten: L3AloneRecentresOnceAfterThePointOneFiveSecondDelay -> L3AloneDoesNothingHeldForAWhile, AShortL3TapStillRecentresOnce ->
// AShortL3TapDoesNothing, and the L3 step of AfterAChordTheClicksWorkAloneAgain now expects nothing.
//
// ASSUME the pawn API listed in CameraControlTests.cpp, plus ACrustBucketPawn::OnLevelOutRequested (fired once each time a level out starts,
// whether from C or from the chord).

#include "ControlsTestHelpers.h"

using namespace CtlTest;

namespace ChordTest
{
	constexpr int32 InsideWindowFrames = 6;    // 0.10 s
	constexpr int32 OutsideWindowFrames = 15;  // 0.25 s

	inline void PitchAndRoll(FQaPlayerWorld& W)
	{
		W.Press(EKeys::W);
		W.Press(EKeys::Q);
		W.Tick(0.5f);
		W.Release(EKeys::W);
		W.Release(EKeys::Q);
		W.Tick(0.1f);
	}

	inline void Frames(FQaPlayerWorld& W, int32 N) { Run(W, FSticks(), N * Frame); }
}
using namespace ChordTest;

CONTROLS_TEST(FChordSameFrame, "Test.Input.Chord.L3AndR3TogetherLevelOutAndNothingElse")
bool FChordSameFrame::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Set up: pitched up (%f)"), Pitch0), Pitch0 > 20.f)) { return false; }
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());

	W.Press(EKeys::Gamepad_LeftThumbstick);
	W.Press(EKeys::Gamepad_RightThumbstick);
	bool bLookedBack = false;
	for (int32 i = 0; i < 90; ++i)   // 1.5 s with both clicks held
	{
		Wait(W, Frame);
		bLookedBack |= P->IsLookingBack();
	}
	W.Release(EKeys::Gamepad_LeftThumbstick);
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	TestEqual(TEXT("Level out fired exactly once"), Ev.LevelOut, 1);
	TestFalse(TEXT("Look back never started"), bLookedBack);
	TestTrue(FString::Printf(TEXT("Pitch level (%f)"), P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Roll level (%f)"), P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Heading kept (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) < 1.f);
	return true;
}

CONTROLS_TEST(FChordInsideWindow, "Test.Input.Chord.SecondClickWithinPointOneSecondStillLevelsOut")
bool FChordInsideWindow::RunTest(const FString&)
{
	for (const bool bL3First : { true, false })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		PitchAndRoll(W);
		const FKey First = bL3First ? EKeys::Gamepad_LeftThumbstick : EKeys::Gamepad_RightThumbstick;
		const FKey Second = bL3First ? EKeys::Gamepad_RightThumbstick : EKeys::Gamepad_LeftThumbstick;
		W.Press(First);
		Frames(W, InsideWindowFrames);
		W.Press(Second);
		bool bLookedBack = false;
		for (int32 i = 0; i < 90; ++i)
		{
			Wait(W, Frame);
			bLookedBack |= P->IsLookingBack();
		}
		W.Release(First);
		W.Release(Second);
		Wait(W, 0.5f);
		const TCHAR* Order = bL3First ? TEXT("L3 then R3") : TEXT("R3 then L3");
		TestEqual(FString::Printf(TEXT("%s 0.10 s apart: level out once"), Order), Ev.LevelOut, 1);
		TestFalse(FString::Printf(TEXT("%s 0.10 s apart: no look back"), Order), bLookedBack);
		TestTrue(FString::Printf(TEXT("%s: level (pitch %f)"), Order, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.5f);
	}
	return true;
}

CONTROLS_TEST(FChordOutsideWindowL3First, "Test.Input.Chord.R3AfterTheDelayFollowsAnL3AndDoesNotLevelOut")
bool FChordOutsideWindowL3First::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	W.Press(EKeys::Gamepad_LeftThumbstick);
	Frames(W, OutsideWindowFrames);
	TestEqual(TEXT("L3 alone had done nothing by 0.25 s"), Ev.LevelOut, 0);
	W.Press(EKeys::Gamepad_RightThumbstick);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	TestEqual(TEXT("0.25 s apart is not a chord: no level out"), Ev.LevelOut, 0);
	TestTrue(FString::Printf(TEXT("Attitude held (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	return true;
}

CONTROLS_TEST(FChordOutsideWindowR3First, "Test.Input.Chord.L3AfterTheDelayFollowsAnR3LookBackAndDoesNotLevelOut")
bool FChordOutsideWindowR3First::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	W.Press(EKeys::Gamepad_RightThumbstick);
	Frames(W, OutsideWindowFrames);
	TestTrue(TEXT("R3 alone was already looking back by 0.25 s"), P->IsLookingBack());
	W.Press(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	TestEqual(TEXT("0.25 s apart is not a chord: no level out"), Ev.LevelOut, 0);
	TestTrue(FString::Printf(TEXT("Attitude held (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	TestFalse(TEXT("Released: not looking back"), P->IsLookingBack());
	return true;
}

CONTROLS_TEST(FChordL3Alone, "Test.Input.Chord.L3AloneDoesNothingHeldForAWhile")
bool FChordL3Alone::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
	W.Press(EKeys::Gamepad_LeftThumbstick);
	bool bLookedBack = false;
	for (int32 i = 0; i < 100; ++i)   // 1.7 s, well past the 0.15 s delay
	{
		Wait(W, Frame);
		bLookedBack |= P->IsLookingBack();
	}
	W.Release(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 0.3f);
	TestEqual(TEXT("L3 alone is not level out"), Ev.LevelOut, 0);
	TestFalse(TEXT("L3 alone is not look back"), bLookedBack);
	TestTrue(FString::Printf(TEXT("Attitude held (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	TestTrue(FString::Printf(TEXT("Heading held (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) < 0.5f);
	return true;
}

CONTROLS_TEST(FChordL3Tap, "Test.Input.Chord.AShortL3TapDoesNothing")
bool FChordL3Tap::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	W.Press(EKeys::Gamepad_LeftThumbstick);
	Frames(W, 3);   // 0.05 s tap
	W.Release(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 0.5f);
	TestEqual(TEXT("A tap is not level out"), Ev.LevelOut, 0);
	TestFalse(TEXT("A tap is not look back"), P->IsLookingBack());
	TestTrue(FString::Printf(TEXT("Attitude held (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	return true;
}

CONTROLS_TEST(FChordR3Alone, "Test.Input.Chord.R3AloneLooksBackAfterTheDelayAndLetGoStops")
bool FChordR3Alone::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	W.Press(EKeys::Gamepad_RightThumbstick);
	Frames(W, 6);   // 0.10 s
	TestFalse(TEXT("0.10 s after the press it has not started yet (waiting for a possible L3)"), P->IsLookingBack());
	Wait(W, 0.25f);   // 0.35 s
	TestTrue(TEXT("0.35 s after the press it is looking back"), P->IsLookingBack());
	Wait(W, 1.f);
	TestTrue(TEXT("Still looking back while held"), P->IsLookingBack());
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.2f);
	TestFalse(TEXT("Released: not looking back"), P->IsLookingBack());
	Wait(W, 1.f);
	TestEqual(TEXT("R3 alone is not level out"), Ev.LevelOut, 0);
	TestTrue(FString::Printf(TEXT("Attitude held (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.5f);
	return true;
}

CONTROLS_TEST(FChordKeyboardC, "Test.Input.Chord.CLevelsOutAtOnceOnceAndNothingElse")
bool FChordKeyboardC::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PitchAndRoll(W);
	W.Press(EKeys::C);
	Frames(W, 3);
	TestEqual(TEXT("C has no delay: level out started within 0.05 s"), Ev.LevelOut, 1);
	Wait(W, 1.5f);   // C still held
	W.Release(EKeys::C);
	Wait(W, 0.3f);
	TestEqual(TEXT("Holding C does not repeat the level out"), Ev.LevelOut, 1);
	TestFalse(TEXT("C is not look back"), P->IsLookingBack());
	TestTrue(FString::Printf(TEXT("Pitch level (%f)"), P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.5f);
	return true;
}

CONTROLS_TEST(FChordResets, "Test.Input.Chord.AfterAChordTheClicksWorkAloneAgain")
bool FChordResets::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_LeftThumbstick);
	W.Press(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	TestEqual(TEXT("Chord: one level out"), Ev.LevelOut, 1);
	// L3 alone afterwards does nothing.
	W.Press(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 0.4f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 0.3f);
	TestEqual(TEXT("L3 alone after a chord does nothing"), Ev.LevelOut, 1);
	TestFalse(TEXT("L3 alone after a chord is not look back"), P->IsLookingBack());
	// R3 alone afterwards looks back.
	W.Press(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.5f);
	TestTrue(TEXT("R3 alone after a chord looks back"), P->IsLookingBack());
	W.Release(EKeys::Gamepad_RightThumbstick);
	Wait(W, 0.3f);
	TestEqual(TEXT("Still one level out"), Ev.LevelOut, 1);
	return true;
}

CONTROLS_TEST(FChordLetGoOne, "Test.Input.Chord.LettingGoOfOneClickAfterAChordStartsNothing")
bool FChordLetGoOne::RunTest(const FString&)
{
	for (const bool bReleaseR3First : { true, false })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		W.Press(EKeys::Gamepad_LeftThumbstick);
		W.Press(EKeys::Gamepad_RightThumbstick);
		Wait(W, 0.5f);
		W.Release(bReleaseR3First ? EKeys::Gamepad_RightThumbstick : EKeys::Gamepad_LeftThumbstick);
		bool bLookedBack = false;
		for (int32 i = 0; i < 90; ++i)
		{
			Wait(W, Frame);
			bLookedBack |= P->IsLookingBack();
		}
		W.Release(bReleaseR3First ? EKeys::Gamepad_LeftThumbstick : EKeys::Gamepad_RightThumbstick);
		Wait(W, 0.3f);
		const TCHAR* Which = bReleaseR3First ? TEXT("R3 released first") : TEXT("L3 released first");
		TestEqual(FString::Printf(TEXT("%s: one level out"), Which), Ev.LevelOut, 1);
		TestFalse(FString::Printf(TEXT("%s: the click still held does not look back"), Which), bLookedBack);
	}
	return true;
}
