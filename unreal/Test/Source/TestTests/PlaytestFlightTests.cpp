// T-024 (M2): flight model changes from the M1 playtest. Written before T-025.
//  - Pitch does NOT auto-level (it holds); 70 deg limit unchanged.
//  - Roll auto-levels at 32.5 deg/s (was 25). T-032: now 65 deg/s; the roll-rate tests below measure 65.
// Roll DIRECTION (Q left / E right) is tested through input in GamepadInputTests.cpp, because the fix may live in the
// pawn's input mapping or in the model's roll sign, and what matters is what the player's key does.
// ASSUME: FShipFlightModel::AutoLevelRate stays the (now roll-only) auto-level rate and defaults to 65 (T-032); ACrustBucketPawn::AutoLevelRate too.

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
			Settle(M);
			Run(M, T, MakeInput(false, false, FVector2D(0, Dir)));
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

PLAYTEST_TEST(FPlaytestPitchHoldsWithRoll, "Test.Playtest.Pitch.HoldsWhileRollLevelsOut")
bool FPlaytestPitchHoldsWithRoll::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.5f, MakeInput(false, false, FVector2D(0, 1)));
	Run(M, 0.5f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));
	const float P0 = M.GetPitchDeg();
	TestTrue(FString::Printf(TEXT("Pitched (%f) and rolled (%f)"), P0, M.GetRollDeg()), P0 > 20.f && FMath::Abs(M.GetRollDeg()) > 20.f);
	float MaxDrift = 0.f;
	for (int32 i = 0; i < 60 * 5; ++i)
	{
		M.Step(Dt, MakeInput());
		MaxDrift = FMath::Max(MaxDrift, FMath::Abs(M.GetPitchDeg() - P0));
	}
	TestTrue(FString::Printf(TEXT("Pitch held while roll leveled (max drift %f)"), MaxDrift), MaxDrift < 0.1f);
	TestTrue(FString::Printf(TEXT("Roll level (%f)"), M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f);
	return true;
}

PLAYTEST_TEST(FPlaytestPitchHoldsBoostBrake, "Test.Playtest.Pitch.HoldsWhileBoostingOrAirbraking")
bool FPlaytestPitchHoldsBoostBrake::RunTest(const FString&)
{
	for (const bool bBoost : { true, false })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.5f, MakeInput(false, false, FVector2D(0, -1)));
		const float P0 = M.GetPitchDeg();
		Run(M, 5.f, MakeInput(bBoost, !bBoost));
		TestTrue(FString::Printf(TEXT("%s: pitch %f -> %f"), bBoost ? TEXT("Boost") : TEXT("Airbrake"), P0, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg() - P0) < 0.1f);
	}
	return true;
}

PLAYTEST_TEST(FPlaytestPitchLimitStill70, "Test.Playtest.Pitch.SeventyDegreeLimitStillEnforcedAndHeld")
bool FPlaytestPitchLimitStill70::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		TestEqual(TEXT("MaxPitchDeg default"), M.MaxPitchDeg, 70.f);
		float Worst = 0.f;
		for (int32 i = 0; i < 60 * 10; ++i)
		{
			M.Step(Dt, MakeInput(false, false, FVector2D(0, Dir)));
			Worst = FMath::Max(Worst, FMath::Abs(M.GetPitchDeg()));
		}
		TestTrue(FString::Printf(TEXT("Dir %g: never beyond 70 (%f)"), Dir, Worst), Worst <= 70.01f);
		TestTrue(FString::Printf(TEXT("Dir %g: reaches the limit (%f)"), Dir, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg()) >= 69.f);
		const float AtLimit = M.GetPitchDeg();
		Run(M, 5.f, MakeInput());
		TestTrue(FString::Printf(TEXT("Dir %g: stays at the limit after release (%f -> %f)"), Dir, AtLimit, M.GetPitchDeg()), FMath::Abs(M.GetPitchDeg() - AtLimit) < 0.1f);
	}
	return true;
}

// ---------------------------------------------------------------- roll auto-level rate

PLAYTEST_TEST(FPlaytestRollRateDefault, "Test.Playtest.RollLevel.DefaultRateIs65")
bool FPlaytestRollRateDefault::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("Flight model AutoLevelRate"), M.AutoLevelRate, 65.f);
	return true;
}

PLAYTEST_TEST(FPlaytestRollRateMeasured, "Test.Playtest.RollLevel.ReturnsAtSixtyFiveDegPerSecond")
bool FPlaytestRollRateMeasured::RunTest(const FString&)
{
	// Measured behaviour, independent of the property name: roll 0.7 s at RollRate (~84 deg), release, check the drop over 1 s.
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.7f, MakeInput(false, false, FVector2D::ZeroVector, Dir));
		const float R0 = FMath::Abs(M.GetRollDeg());
		if (!TestTrue(FString::Printf(TEXT("Dir %g: rolled (%f)"), Dir, R0), R0 > 75.f)) { continue; }
		Run(M, 1.f, MakeInput());
		const float Dropped = R0 - FMath::Abs(M.GetRollDeg());
		TestTrue(FString::Printf(TEXT("Dir %g: leveled %f deg in 1 s, expected 65 +- 1"), Dir, Dropped), FMath::Abs(Dropped - 65.f) < 1.f);
	}
	return true;
}

PLAYTEST_TEST(FPlaytestRollRateReachesLevel, "Test.Playtest.RollLevel.ReachesLevelWithoutOvershoot")
bool FPlaytestRollRateReachesLevel::RunTest(const FString&)
{
	for (const float Dir : { 1.f, -1.f })
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.7f, MakeInput(false, false, FVector2D::ZeroVector, Dir));
		const float R0 = FMath::Abs(M.GetRollDeg());
		// ~84 deg at 65 deg/s is ~1.3 s: level by 1.5 s (32.5 deg/s would still be 35 deg off), and then it stays level.
		Run(M, 1.5f, MakeInput());
		TestTrue(FString::Printf(TEXT("Dir %g: level within 1.5 s of %f deg (%f)"), Dir, R0, M.GetRollDeg()), FMath::Abs(M.GetRollDeg()) < 0.5f);
		float Worst = 0.f;
		for (int32 i = 0; i < 60 * 3; ++i)
		{
			M.Step(Dt, MakeInput());
			Worst = FMath::Max(Worst, FMath::Abs(M.GetRollDeg()));
		}
		TestTrue(FString::Printf(TEXT("Dir %g: stays level, no overshoot (%f)"), Dir, Worst), Worst < 0.5f);
	}
	return true;
}

PLAYTEST_TEST(FPlaytestRollInputOverrides, "Test.Playtest.RollLevel.RollInputOverridesAutoLevel")
bool FPlaytestRollInputOverrides::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.3f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));
	const float R0 = FMath::Abs(M.GetRollDeg());
	Run(M, 0.2f, MakeInput(false, false, FVector2D::ZeroVector, 1.f));
	TestTrue(FString::Printf(TEXT("Held roll keeps rolling (%f -> %f)"), R0, FMath::Abs(M.GetRollDeg())), FMath::Abs(M.GetRollDeg()) > R0 + 15.f);
	return true;
}

PLAYTEST_TEST(FPlaytestPawnRollRate, "Test.Playtest.RollLevel.PawnUsesSixtyFiveToo")
bool FPlaytestPawnRollRate::RunTest(const FString&)
{
	// The pawn copies its own AutoLevelRate into the model at BeginPlay, so its default must be updated as well.
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }
	TestEqual(TEXT("Pawn AutoLevelRate default"), P->AutoLevelRate, 65.f);

	W.Tick(0.2f);
	FShipInput In;
	In.Roll = 1.f;
	P->SetDebugInput(In);
	W.Tick(0.7f);
	const float R0 = FMath::Abs(P->GetFlightModel().GetRollDeg());
	TestTrue(FString::Printf(TEXT("Pawn rolled (%f)"), R0), R0 > 75.f);
	P->SetDebugInput(FShipInput());
	W.Tick(1.f);
	const float Dropped = R0 - FMath::Abs(P->GetFlightModel().GetRollDeg());
	TestTrue(FString::Printf(TEXT("Pawn leveled %f deg in 1 s, expected 65 +- 1.5"), Dropped), FMath::Abs(Dropped - 65.f) < 1.5f);
	return true;
}
