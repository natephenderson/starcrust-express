// T-024 addition: the Level Out action (Design Doc "Controls"/"Flight model"). Written before T-025.
// A tap of C, or L3 and R3 pressed together, smoothly returns pitch and roll to 0 at 120 deg/s, keeping the heading.
// T-035: updated to the T-034 scheme. L3 alone is Recentre camera now (and R3 alone is Look back); level out on the gamepad is the L3 + R3 chord
// (the chord window, 0.15 s, and the "does not also recentre / look back" rule are in LevelOutChordTests.cpp).
// Any pitch input cancels it. It is never automatic (pitch still holds with no input).
//
// API the Programmer is expected to provide (ASSUME, tell QA if different):
//   FShipInput::bLevelOut        bool. A tap (true for even a single frame) latches the maneuver in FShipFlightModel until
//                                level, or until Steer.Y != 0 (pitch input) cancels it. Holding it true also works.
//   FShipFlightModel::LevelOutRate = 120.f (deg/s, TUNE)   (tests measure behaviour, not the property)
//   Pawn: an Enhanced Input action named like IA_LevelOut mapped to EKeys::C that sets FShipInput::bLevelOut on press (Started) so a tap
//         is enough. The gamepad chord L3 + R3 does the same (timing in LevelOutChordTests.cpp).

#include "Misc/AutomationTest.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "InputAction.h"
#include "EnhancedActionKeyMapping.h"
#include "PlayerWorldHelpers.h"
#include "ControlsTestHelpers.h"   // T-035: CtlTest::FReleaseAll, so every test lets go of its buttons and axes

#define LEVELOUT_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define LEVELOUT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, LEVELOUT_FLAGS)

using namespace FlightTest;

namespace LevelOutTest
{
	inline FShipInput Tap()
	{
		FShipInput In;
		In.bLevelOut = true;
		return In;
	}

	// Yaws, pitches and rolls the model so there is something to level out and a heading to keep.
	inline void Attitude(FShipFlightModel& M, float PitchDir, float RollDir)
	{
		Settle(M);
		Run(M, 0.3f, MakeInput(false, FVector2D(1, 0)));
		Run(M, 0.6f, MakeInput(false, FVector2D(0, PitchDir)));
		Run(M, 0.5f, MakeInput(false, FVector2D::ZeroVector, RollDir));
	}

	inline float HeadingYaw(const FVector& F)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(F.Y), static_cast<float>(F.X)));
	}

	// World side: Pitch up with W and roll with Q for 0.5 s, then let go.
	inline void PitchAndRoll(FQaPlayerWorld& W)
	{
		W.Press(EKeys::W);
		W.Press(EKeys::Q);
		W.Tick(0.5f);
		W.Release(EKeys::W);
		W.Release(EKeys::Q);
	}

	inline bool Setup(FAutomationTestBase& T, FQaPlayerWorld& W, ACrustBucketPawn*& OutPawn)
	{
		if (!T.TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
		if (!T.TestNotNull(TEXT("Player controller created"), W.PC)) { return false; }
		OutPawn = W.SpawnAndPossess<ACrustBucketPawn>();
		if (!T.TestNotNull(TEXT("Pawn spawned"), OutPawn)) { return false; }
		if (!T.TestNotNull(TEXT("Enhanced player input"), W.GetEnhancedInput())) { return false; }
		W.Tick(0.1f);
		return true;
	}

	inline FString ActionNameForKey(const UEnhancedPlayerInput* Input, const FKey& Key)
	{
		for (const FEnhancedActionKeyMapping& M : Input->GetEnhancedActionMappingsView())
		{
			if (M.Key == Key && M.Action) { return M.Action->GetName(); }
		}
		return FString();
	}
}

// ---------------------------------------------------------------- model

LEVELOUT_TEST(FLevelOutReachesFlat, "Test.Playtest.LevelOut.TapReturnsPitchAndRollToZeroKeepingHeading")
bool FLevelOutReachesFlat::RunTest(const FString&)
{
	for (const float PitchDir : { 1.f, -1.f })
	{
		for (const float RollDir : { 1.f, -1.f })
		{
			FShipFlightModel M;
			FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
			LevelOutTest::Attitude(M, PitchDir, RollDir);
			const float P0 = M.GetPitchDeg();
			const float R0 = M.GetRollDeg();
			const float Yaw0 = LevelOutTest::HeadingYaw(M.GetForward());
			if (!TestTrue(FString::Printf(TEXT("Set up: pitch %f, roll %f"), P0, R0), FMath::Abs(P0) > 30.f && FMath::Abs(R0) > 30.f)) { continue; }

			M.Step(Dt, LevelOutTest::Tap());   // a single-frame tap
			Run(M, 1.5f, MakeInput());
			TestTrue(FString::Printf(TEXT("Dir %g/%g: pitch level (%f)"), PitchDir, RollDir, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg()) < 0.5f);
			TestTrue(FString::Printf(TEXT("Dir %g/%g: roll level (%f)"), PitchDir, RollDir, M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f);
			const float YawDelta = FMath::Abs(FMath::UnwindDegrees(LevelOutTest::HeadingYaw(M.GetForward()) - Yaw0));
			TestTrue(FString::Printf(TEXT("Dir %g/%g: heading kept (yaw changed %f deg)"), PitchDir, RollDir, YawDelta), YawDelta < 1.f);
			TestTrue(TEXT("Forward finite and unit"), IsFiniteVec(M.GetForward()) && FMath::IsNearlyEqual(static_cast<float>(M.GetForward().Size()), 1.f, 0.001f));
			Run(M, 3.f, MakeInput());
			TestTrue(FString::Printf(TEXT("Dir %g/%g: stays flat (pitch %f roll %f)"), PitchDir, RollDir, M.GetPitchDeg(), M.GetRollDeg()), FMath::Abs(M.GetPitchDeg()) < 0.5f && FMath::Abs(M.GetRollDeg()) < 0.5f);
		}
	}
	return true;
}

LEVELOUT_TEST(FLevelOutRate, "Test.Playtest.LevelOut.PitchLevelsAtOneHundredTwentyDegPerSecondSmoothly")
bool FLevelOutRate::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	Settle(M);
	Run(M, 1.2f, MakeInput(false, FVector2D(0, 1)));   // 76 deg (T-071: TurnRate 63; was 0.8 s to reach 72 at 90)
	const float P0 = M.GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Pitched (%f)"), P0), P0 > 60.f)) { return false; }
	M.Step(Dt, LevelOutTest::Tap());
	float Prev = M.GetPitchDeg();
	float AtHalfSec = -1000.f;
	for (int32 i = 1; i < 60 * 3; ++i)
	{
		M.Step(Dt, MakeInput());
		const float Cur = M.GetPitchDeg();
		if (Cur > Prev + 0.01f) { AddError(FString::Printf(TEXT("Pitch moved away from level at frame %d (%f -> %f)"), i, Prev, Cur)); break; }
		if (Prev - Cur > 120.f * Dt * 1.15f + 0.01f) { AddError(FString::Printf(TEXT("Leveled in a jump at frame %d (%f deg in one frame)"), i, Prev - Cur)); break; }
		Prev = Cur;
		if (i == 29) { AtHalfSec = Cur; }
	}
	TestTrue(FString::Printf(TEXT("After ~0.5 s: %f deg dropped, expected ~60 +- 6"), P0 - AtHalfSec), FMath::Abs((P0 - AtHalfSec) - 60.f) < 6.f);
	TestTrue(FString::Printf(TEXT("Level at the end (%f)"), Prev), FMath::Abs(Prev) < 0.5f);
	return true;
}

LEVELOUT_TEST(FLevelOutPitchCancels, "Test.Playtest.LevelOut.PitchInputCancelsIt")
bool FLevelOutPitchCancels::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
		Settle(M);
		Run(M, 0.8f, MakeInput(false, FVector2D(0, 1)));
		M.Step(Dt, LevelOutTest::Tap());
		Run(M, 0.2f, MakeInput());   // leveling for 0.2 s: ~24 deg off the top
		const float Mid = M.GetPitchDeg();
		TestTrue(FString::Printf(TEXT("Mid level-out (%f)"), Mid), Mid > 20.f && Mid < 60.f);
		Run(M, 0.1f, MakeInput(false, FVector2D(0, Dir)));   // the player touches pitch
		const float AfterTouch = M.GetPitchDeg();
		Run(M, 5.f, MakeInput());
		TestTrue(FString::Printf(TEXT("Dir %g: cancelled, pitch holds at %f instead of going to 0 (now %f)"), Dir, AfterTouch, M.GetPitchDeg()),
			FMath::Abs(M.GetPitchDeg() - AfterTouch) < 0.5f && FMath::Abs(M.GetPitchDeg()) > 5.f);
	}
	return true;
}

LEVELOUT_TEST(FLevelOutNotAutomatic, "Test.Playtest.LevelOut.NeverTriggersWithoutThePress")
bool FLevelOutNotAutomatic::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	Settle(M);
	Run(M, 0.5f, MakeInput(false, FVector2D(0, 1)));
	Run(M, 0.3f, MakeInput(false, FVector2D::ZeroVector, 1.f));
	const float P0 = M.GetPitchDeg();
	const float Roll0 = M.GetRollDeg();
	FShipInput Off;
	Off.bLevelOut = false;
	Run(M, 5.f, Off);
	TestTrue(FString::Printf(TEXT("Pitch held without a press (%f -> %f)"), P0, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg() - P0) < 0.1f);
	TestTrue(FString::Printf(TEXT("Roll is never levelled without a press either (%f)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg() - Roll0) < 0.1f);
	return true;
}

LEVELOUT_TEST(FLevelOutAlreadyLevel, "Test.Playtest.LevelOut.WhenAlreadyFlatChangesNothing")
bool FLevelOutAlreadyLevel::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	Settle(M);
	const FVector F0 = M.GetForward();
	M.Step(Dt, LevelOutTest::Tap());
	Run(M, 2.f, MakeInput());
	TestTrue(TEXT("Heading unchanged"), AngleDeg(F0, M.GetForward()) < 0.01f);
	TestTrue(TEXT("Still flat"), FMath::Abs(M.GetPitchDeg()) < 0.01f && FMath::Abs(M.GetRollDeg()) < 0.01f);
	return true;
}

// ---------------------------------------------------------------- input path

LEVELOUT_TEST(FLevelOutMapping, "Test.Input.LevelOut.MappingContextMapsCAndNotL3OrR3Alone")
bool FLevelOutMapping::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!LevelOutTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	const FString C = LevelOutTest::ActionNameForKey(W.GetEnhancedInput(), EKeys::C);
	TestTrue(FString::Printf(TEXT("C maps to the level-out action (got '%s')"), *C), C.Contains(TEXT("LevelOut")));
	for (const FKey& K : { EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick })
	{
		const FString Name = LevelOutTest::ActionNameForKey(W.GetEnhancedInput(), K);
		TestFalse(FString::Printf(TEXT("%s alone does not map to level out (got '%s'): it is Recentre / Look back"), *K.ToString(), *Name), Name.Contains(TEXT("LevelOut")));
	}
	return true;
}

LEVELOUT_TEST(FLevelOutKeyC, "Test.Input.LevelOut.TappingCLevelsPitchAndRollKeepingHeading")
bool FLevelOutKeyC::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!LevelOutTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	LevelOutTest::PitchAndRoll(W);
	const float P0 = P->GetFlightModel().GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Pitched up (%f)"), P0), P0 > 20.f)) { return false; }
	const float Yaw0 = LevelOutTest::HeadingYaw(P->GetFlightModel().GetForward());

	W.Press(EKeys::C);
	W.Tick(0.05f);
	W.Release(EKeys::C);   // a tap
	W.Tick(2.f);
	const FShipFlightModel& M = P->GetFlightModel();
	TestTrue(FString::Printf(TEXT("Pitch level (%f)"), M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Roll level (%f)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f);
	const float YawDelta = FMath::Abs(FMath::UnwindDegrees(LevelOutTest::HeadingYaw(M.GetForward()) - Yaw0));
	TestTrue(FString::Printf(TEXT("Heading kept (%f deg change)"), YawDelta), YawDelta < 1.f);
	return true;
}

LEVELOUT_TEST(FLevelOutL3, "Test.Input.LevelOut.PressingL3AndR3TogetherLevelsOut")
bool FLevelOutL3::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!LevelOutTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	LevelOutTest::PitchAndRoll(W);
	const float P0 = P->GetFlightModel().GetPitchDeg();
	if (!TestTrue(FString::Printf(TEXT("Pitched up (%f)"), P0), P0 > 20.f)) { return false; }
	W.Press(EKeys::Gamepad_LeftThumbstick);
	W.Press(EKeys::Gamepad_RightThumbstick);
	W.Tick(0.05f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	W.Release(EKeys::Gamepad_RightThumbstick);
	W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("Pitch level (%f)"), P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Roll level (%f)"), P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg()) < 0.5f);
	return true;
}

LEVELOUT_TEST(FLevelOutL3Alone, "Test.Input.LevelOut.L3OrR3AloneDoNotLevelOut")
bool FLevelOutL3Alone::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!LevelOutTest::Setup(*this, W, P)) { return false; }
		CtlTest::FReleaseAll ReleaseGuard(W);
		LevelOutTest::PitchAndRoll(W);
		const float P0 = P->GetFlightModel().GetPitchDeg();
		if (!TestTrue(FString::Printf(TEXT("Pitched up (%f)"), P0), P0 > 20.f)) { return false; }
		W.Press(K);
		W.Tick(0.4f);
		W.Release(K);
		W.Tick(2.f);
		TestTrue(FString::Printf(TEXT("%s alone: pitch held (%f -> %f)"), *K.ToString(), P0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - P0) < 0.5f);
	}
	return true;
}

LEVELOUT_TEST(FLevelOutNotWithoutPress, "Test.Input.LevelOut.NothingHappensWithoutThePress")
bool FLevelOutNotWithoutPress::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!LevelOutTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	LevelOutTest::PitchAndRoll(W);
	const float P0 = P->GetFlightModel().GetPitchDeg();
	W.Tick(5.f);
	TestTrue(FString::Printf(TEXT("Pitch held (%f -> %f)"), P0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - P0) < 0.1f);
	TestTrue(FString::Printf(TEXT("Roll held too, never automatic (%f)"), P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg()) > 20.f);
	return true;
}

LEVELOUT_TEST(FLevelOutCancelledByStick, "Test.Input.LevelOut.PitchingWithTheStickCancelsIt")
bool FLevelOutCancelledByStick::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!LevelOutTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Press(EKeys::W);
	W.Tick(0.8f);
	W.Release(EKeys::W);
	W.Press(EKeys::C);
	W.Tick(0.05f);
	W.Release(EKeys::C);
	W.Tick(0.2f);   // leveling
	W.HoldAxes(EKeys::Gamepad_LeftX, 0.f, EKeys::Gamepad_LeftY, -1.f, 0.1f);   // stick pushed down: cancels
	W.HoldAxes(EKeys::Gamepad_LeftX, 0.f, EKeys::Gamepad_LeftY, 0.f, 0.1f);   // stick returns to centre (zero samples)
	const float AfterTouch = P->GetFlightModel().GetPitchDeg();
	W.Tick(4.f);
	TestTrue(FString::Printf(TEXT("Cancelled: pitch holds at %f (now %f), not level"), AfterTouch, P->GetFlightModel().GetPitchDeg()),
		FMath::Abs(P->GetFlightModel().GetPitchDeg() - AfterTouch) < 0.5f && FMath::Abs(P->GetFlightModel().GetPitchDeg()) > 2.f);
	return true;
}
