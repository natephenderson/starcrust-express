// T-024 (M2): flight model changes from the M1 playtest. Written before T-025.
//  - Pitch does NOT auto-level (it holds). T-038: the 70 deg limit is gone (Design Doc T-037): see FPlaytestPitchLimitStill70 below, rewritten.
//  - T-041 (code task T-042): roll auto-level is REMOVED (Nate: "it feels like the ship is doing something that you aren't controlling"). Roll holds like pitch.
//    Level Out (C, L3 + R3) is the only way back to flat; see LevelOutTests.cpp.
// Roll DIRECTION (Q left / E right) is tested through input in GamepadInputTests.cpp, because the fix may live in the
// pawn's input mapping or in the model's roll sign, and what matters is what the player's key does.
// API REMOVED by T-042: FShipFlightModel::AutoLevelRate and ACrustBucketPawn::AutoLevelRate (no test reads them any more).

#include "Misc/AutomationTest.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"

#define PLAYTEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define PLAYTEST_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, PLAYTEST_FLAGS)

using namespace FlightTest;

// ---------------------------------------------------------------- pitch holds

PLAYTEST_TEST(FPlaytestPitchHolds, "Test.Playtest.Pitch.HoldsForFiveSecondsAfterRelease")
bool FPlaytestPitchHolds::RunTest(const FString&)
{
	// Several amounts of pitch, up and down, plus pinned at the limit.
	const float HoldTimes[] = { 0.1f, 0.4f, 0.7f, 3.f };
	for (const float Dir : { 1.f, -1.f })
	{
		for (const float T : HoldTimes)
		{
			FShipFlightModel M;
			Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
			Settle(M);
			Run(M, T, MakeInput(false, FVector2D(0, Dir)));
			const float P0 = M.GetPitchDeg();
			const FVector Fwd0 = M.GetForward();
			float MaxDrift = 0.f;
			for (int32 i = 0; i < 60 * 5; ++i)
			{
				M.Step(Dt, MakeInput());
				MaxDrift = FMath::Max(MaxDrift, FMath::Abs(M.GetPitchDeg() - P0));
			}
			TestTrue(FString::Printf(TEXT("Dir %g, held %g s: pitch %f unchanged over 5 s (max drift %f)"), Dir, T, P0, MaxDrift), MaxDrift < 0.1f);
			TestTrue(FString::Printf(TEXT("Dir %g, held %g s: heading unchanged (%f deg)"), Dir, T, AngleDeg(Fwd0, M.GetForward())), AngleDeg(Fwd0, M.GetForward()) < 0.1f);
		}
	}
	return true;
}

PLAYTEST_TEST(FPlaytestPitchHoldsWithRoll, "Test.Playtest.Pitch.AndRollBothHoldWithNoInput")
bool FPlaytestPitchHoldsWithRoll::RunTest(const FString&)
{
	FShipFlightModel M;
	Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	Settle(M);
	Run(M, 0.5f, MakeInput(false, FVector2D(0, 1)));
	Run(M, 0.5f, MakeInput(false, FVector2D::ZeroVector, 1.f));
	const float P0 = M.GetPitchDeg();
	const float R0 = M.GetRollDeg();
	TestTrue(FString::Printf(TEXT("Pitched (%f) and rolled (%f)"), P0, M.GetRollDeg()), P0 > 20.f && FMath::Abs(M.GetRollDeg()) > 20.f);
	float MaxDrift = 0.f;
	for (int32 i = 0; i < 60 * 5; ++i)
	{
		M.Step(Dt, MakeInput());
		MaxDrift = FMath::Max(MaxDrift, FMath::Abs(M.GetPitchDeg() - P0));
	}
	TestTrue(FString::Printf(TEXT("Pitch held (max drift %f)"), MaxDrift), MaxDrift < 0.1f);
	TestTrue(FString::Printf(TEXT("Roll held too: still banked (%f)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg() - R0) < 0.1f);
	return true;
}

PLAYTEST_TEST(FPlaytestPitchHoldsBoostBrake, "Test.Playtest.Pitch.HoldsWhileBoostingCruisingOrBraking")
bool FPlaytestPitchHoldsBoostBrake::RunTest(const FString&)
{
	struct FMode { const TCHAR* Name; bool bBoost; bool bBrake; };
	for (const FMode& Mode : { FMode{ TEXT("Boost"), true, false }, FMode{ TEXT("Cruise"), false, false }, FMode{ TEXT("Brake"), false, true } })
	{
		FShipFlightModel M;
		Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
		Settle(M);
		Run(M, 0.5f, MakeInput(false, FVector2D(0, -1)));
		const float P0 = M.GetPitchDeg();
		Run(M, 5.f, (Mode.bBrake ? MakeBrake(Mode.bBoost) : MakeInput(Mode.bBoost)));
		TestTrue(FString::Printf(TEXT("%s: pitch %f -> %f"), Mode.Name, P0, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg() - P0) < 0.1f);
	}
	return true;
}

PLAYTEST_TEST(FPlaytestPitchLimitStill70, "Test.Playtest.Pitch.NoLimitAndPitchStillHoldsOnReleaseEvenPastVertical")
bool FPlaytestPitchLimitStill70::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
		Settle(M);
		float Worst = 0.f;
		for (int32 i = 0; i < 102; ++i)   // 1.7 s of holding: 107 degrees of pitch, over the top (T-071: TurnRate 63, was 1.2 s at 90)
		{
			M.Step(Dt, MakeInput(false, FVector2D(0, Dir)));
			Worst = FMath::Max(Worst, FMath::Abs(M.GetPitchDeg()));
		}
		TestTrue(FString::Printf(TEXT("Dir %g: went past 70 (%f)"), Dir, Worst), Worst > 85.f);
		const FVector Fwd = M.GetForward();
		Run(M, 5.f, MakeInput());
		TestTrue(FString::Printf(TEXT("Dir %g: attitude holds after release, even past vertical (%f deg drift)"), Dir, AngleDeg(Fwd, M.GetForward())), AngleDeg(Fwd, M.GetForward()) < 0.1f);
	}
	return true;
}

// ---------------------------------------------------------------- roll holds (T-041: auto-level removed)

PLAYTEST_TEST(FPlaytestRollHolds, "Test.Playtest.RollHolds.RollStaysWhereTheShipWasLeftForSeconds")
bool FPlaytestRollHolds::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		for (const float T : { 0.1f, 0.4f, 0.7f })
		{
			FShipFlightModel M;
			Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
			Settle(M);
			Run(M, T, MakeInput(false, FVector2D::ZeroVector, Dir));
			const float R0 = M.GetRollDeg();
			float MaxDrift = 0.f;
			for (int32 i = 0; i < 60 * 5; ++i)
			{
				M.Step(Dt, MakeInput());
				MaxDrift = FMath::Max(MaxDrift, FMath::Abs(M.GetRollDeg() - R0));
			}
			TestTrue(FString::Printf(TEXT("Dir %g, held %g s: roll %f unchanged over 5 s (max drift %f)"), Dir, T, R0, MaxDrift), MaxDrift < 0.1f);
		}
	}
	return true;
}

PLAYTEST_TEST(FPlaytestRollInputRolls, "Test.Playtest.RollHolds.HeldRollInputStillRollsAtRollRate")
bool FPlaytestRollInputRolls::RunTest(const FString&)
{
	FShipFlightModel M;
	Snappy(M);   // T-071: instant handling, this test is not about the turn ramp
	Settle(M);
	Run(M, 0.3f, MakeInput(false, FVector2D::ZeroVector, 1.f));
	const float R0 = FMath::Abs(M.GetRollDeg());
	Run(M, 0.2f, MakeInput(false, FVector2D::ZeroVector, 1.f));
	TestTrue(FString::Printf(TEXT("Held roll keeps rolling (%f -> %f)"), R0, FMath::Abs(M.GetRollDeg())), FMath::Abs(M.GetRollDeg()) > R0 + 15.f);
	return true;
}

PLAYTEST_TEST(FPlaytestPawnRollHolds, "Test.Playtest.RollHolds.PawnKeepsItsBankWithNoInput")
bool FPlaytestPawnRollHolds::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }

	W.Tick(0.2f);
	FShipInput In;
	In.Roll = 1.f;
	P->SetDebugInput(In);
	W.Tick(0.7f);
	const float R0 = P->GetFlightModel().GetRollDeg();
	TestTrue(FString::Printf(TEXT("Pawn rolled (%f)"), R0), FMath::Abs(R0) > 75.f);
	In.Roll = 0.f;
	P->SetDebugInput(In);
	W.Tick(3.f);
	TestTrue(FString::Printf(TEXT("Pawn still banked 3 s later (%f, was %f)"), P->GetFlightModel().GetRollDeg(), R0), FMath::Abs(P->GetFlightModel().GetRollDeg() - R0) < 0.5f);
	return true;
}
