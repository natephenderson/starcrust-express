// T-090 (code task T-091): the round 7 driver rating (spec work/T-069/m2_round7_spec.md section 2): score = time left x 6 + pizza condition x 300, stars by tunable thresholds, 0 stars = failed,
// review lines picked by time and pizza condition only, the "Pizza condition" HUD. The pure formula and the world-level score are also in RatingRulesTests.cpp / RatingRunTests.cpp.
// API and rules: Round7AHelpers.h. The star thresholds themselves are the Programmer's calibration: they are NOT pinned here (only that they exist, are tunable and monotonic).
// The review pool ids are the Writer's (dialogue.csv, T-089): nothing here spells one; the selection logic is tested through FRunScoring::TimeBand / ConditionBand / GetTimePool / GetConditionPool.
// NOT AUTOMATED: whether the comments are funny and match the bands, the pizza-themed damage cues on the HUD, the calibrated star thresholds (the Programmer reports the measured scores).

#include "Round7AHelpers.h"
using namespace RatingTest;
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace R7A;

namespace
{
	TArray<FName> Union(const TArray<FName>& A, const TArray<FName>& B)
	{
		TArray<FName> Out = A;
		for (const FName& N : B) { Out.AddUnique(N); }
		return Out;
	}
}

// ---------------------------------------------------------------- review pools: bands

RATING_TEST(FPoolBands, "Test.Review.Pool.TheTimeAndConditionBandsAreMonotonicAndSpanTheRange")
bool FPoolBands::RunTest(const FString&)
{
	const int32 NumT = FRunScoring::NumTimeBands(), NumC = FRunScoring::NumConditionBands();
	TestTrue(TEXT("At least two time bands"), NumT >= 2);
	TestTrue(TEXT("At least two condition bands"), NumC >= 2);
	for (const float Timer : { 20.f, 37.f, 90.f })
	{
		int32 Prev = -1;
		for (int32 i = 0; i <= 100; ++i)
		{
			const int32 Band = FRunScoring::TimeBand(Timer * i / 100.f, Timer);
			TestTrue(FString::Printf(TEXT("Timer %.0f, %d percent left: band %d is in range"), Timer, i, Band), Band >= 0 && Band < NumT);
			TestTrue(FString::Printf(TEXT("Timer %.0f, %d percent left: band %d never below %d"), Timer, i, Band, Prev), Band >= Prev);
			Prev = Band;
		}
		TestEqual(FString::Printf(TEXT("Timer %.0f: nothing left is the worst band"), Timer), FRunScoring::TimeBand(0.f, Timer), 0);
		TestEqual(FString::Printf(TEXT("Timer %.0f: the whole timer left is the best band"), Timer), FRunScoring::TimeBand(Timer, Timer), NumT - 1);
	}
	int32 Prev = -1;
	for (int32 i = 0; i <= 100; ++i)
	{
		const int32 Band = FRunScoring::ConditionBand(i / 100.f);
		TestTrue(FString::Printf(TEXT("Condition %d percent: band %d is in range"), i, Band), Band >= 0 && Band < NumC);
		TestTrue(FString::Printf(TEXT("Condition %d percent: band %d never below %d"), i, Band, Prev), Band >= Prev);
		Prev = Band;
	}
	TestEqual(TEXT("A ruined pizza is the worst band"), FRunScoring::ConditionBand(0.f), 0);
	TestEqual(TEXT("A perfect pizza is the best band"), FRunScoring::ConditionBand(1.f), NumC - 1);
	TestEqual(TEXT("Out of range inputs clamp (below)"), FRunScoring::ConditionBand(-3.f), 0);
	TestEqual(TEXT("and above"), FRunScoring::ConditionBand(7.f), NumC - 1);
	return true;
}

RATING_TEST(FPoolContents, "Test.Review.Pool.EveryBandHasRealLinesAndDifferentBandsShareNone")
bool FPoolContents::RunTest(const FString&)
{
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		const int32 Num = Kind == 0 ? FRunScoring::NumTimeBands() : FRunScoring::NumConditionBands();
		const TCHAR* Name = Kind == 0 ? TEXT("Time") : TEXT("Condition");
		TArray<TArray<FName>> Pools;
		for (int32 B = 0; B < Num; ++B)
		{
			const TArray<FName> Pool = Kind == 0 ? FRunScoring::GetTimePool(B) : FRunScoring::GetConditionPool(B);
			TestTrue(FString::Printf(TEXT("%s band %d: the pool is not empty"), Name, B), Pool.Num() > 0);
			for (const FName& Id : Pool)
			{
				const FString Text = FRunScoring::GetCommentText(Id);
				TestTrue(FString::Printf(TEXT("%s band %d: %s has text in dialogue.csv"), Name, B, *Id.ToString()), !Text.IsEmpty() && Text != Id.ToString());
			}
			Pools.Add(Pool);
		}
		for (int32 A = 0; A < Num; ++A)
		{
			for (int32 B = A + 1; B < Num; ++B)
			{
				for (const FName& Id : Pools[A]) { TestFalse(FString::Printf(TEXT("%s bands %d and %d share no line (%s)"), Name, A, B, *Id.ToString()), Pools[B].Contains(Id)); }
			}
		}
	}
	// The time pools and the condition pools are different lines too (a slow run and a smashed pizza do not read alike).
	const TArray<FName> BestTime = FRunScoring::GetTimePool(FRunScoring::NumTimeBands() - 1), WorstCond = FRunScoring::GetConditionPool(0);
	for (const FName& Id : BestTime) { TestFalse(FString::Printf(TEXT("The best time pool and the worst condition pool share no line (%s)"), *Id.ToString()), WorstCond.Contains(Id)); }
	return true;
}

RATING_TEST(FPoolRun, "Test.Review.Pool.ADeliveredRunWithNoCustomerTypePicksFromItsTimeAndConditionPoolsOnly")
bool FPoolRun::RunTest(const FString&)
{
	for (const float Damage : { 0.f, 30.f, 75.f, 100.f - 1.f })
	{
		for (const float RestSec : { 0.5f, 28.f })
		{
			FRunRig R;
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			const FTunnelRunOutcome O = DeliverAfter(R, Damage, RestSec);
			const FString N = FString::Printf(TEXT("Damage %.0f, %.1f s later"), Damage, RestSec);
			if (!TestTrue(*(N + TEXT(": delivered (set up)")), O.bDelivered)) { continue; }
			const float Timer = R.T->GetActiveOrder()->GetTimerSec();
			const TArray<FName> Pools = Union(FRunScoring::GetTimePool(FRunScoring::TimeBand(O.SecondsRemaining, Timer)), FRunScoring::GetConditionPool(FRunScoring::ConditionBand(O.PizzaCondition)));
			TestTrue(FString::Printf(TEXT("%s: the comment %s is from the time or the condition pool"), *N, *O.CommentId.ToString()), Pools.Contains(O.CommentId));
			TestEqual(*(N + TEXT(": the text is the csv line")), O.CommentText, FRunScoring::GetCommentText(O.CommentId));
			TestFalse(*(N + TEXT(": and not empty")), O.CommentText.IsEmpty());
		}
	}
	return true;
}

RATING_TEST(FPoolNoOldPools, "Test.Review.Pool.NoStyleHeatOrCivilianPoolsAreLeftInTheCsv")
bool FPoolNoOldPools::RunTest(const FString&)
{
	// The Writer replaces them (T-089); this checks the file the game reads. The generic star pools REV_GEN<n>_* and the typed ones are not named here.
	FString Csv;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/dialogue.csv")));
	if (!TestTrue(FString::Printf(TEXT("Read %s"), *Path), FFileHelper::LoadFileToString(Csv, *Path))) { return false; }
	for (const TCHAR* Banned : { TEXT("REV_STYLE"), TEXT("REV_HEAT"), TEXT("REV_CIV"), TEXT("REV_KILL") })
	{
		TestFalse(FString::Printf(TEXT("dialogue.csv has no %s* lines (style, heat and civilian review pools are removed)"), Banned), Csv.Contains(Banned));
	}
	return true;
}

// ---------------------------------------------------------------- stars

RATING_TEST(FStarDefaults, "Test.Stars.Defaults.TheTunnelStartsWithFourPositiveAscendingThresholds")
bool FStarDefaults::RunTest(const FString&)
{
	const TArray<float>& Th = GetDefault<ATunnelTrack>()->StarThresholds;
	if (!TestEqual(TEXT("Four thresholds (2, 3, 4 and 5 stars)"), Th.Num(), 4)) { return false; }
	TestTrue(TEXT("The first is above 0"), Th[0] > 0.f);
	for (int32 i = 1; i < 4; ++i) { TestTrue(FString::Printf(TEXT("Threshold %d is above threshold %d (%f vs %f)"), i + 2, i + 1, Th[i], Th[i - 1]), Th[i] > Th[i - 1]); }
	return true;
}

RATING_TEST(FStarDefaultsRun, "Test.Stars.Defaults.WithTheDefaultThresholdsAFastCleanRunBeatsASlowWreckedOne")
bool FStarDefaultsRun::RunTest(const FString&)
{
	const TArray<float> Th = GetDefault<ATunnelTrack>()->StarThresholds;
	if (!TestEqual(TEXT("Four default thresholds (set up)"), Th.Num(), 4)) { return false; }
	int32 Good = 0, Bad = 0, Mid = 0;
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.T->StarThresholds = Th;
		Good = DeliverAfter(R, 0.f, 0.5f).Stars;
	}
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.T->StarThresholds = Th;
		Mid = DeliverAfter(R, 50.f, 0.5f).Stars;
	}
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.T->StarThresholds = Th;
		Bad = DeliverAfter(R, 95.f, 30.f).Stars;
	}
	TestTrue(FString::Printf(TEXT("A delivery is 1 to 5 stars (%d, %d, %d)"), Good, Mid, Bad), Good >= 1 && Good <= 5 && Mid >= 1 && Bad >= 1);
	TestTrue(FString::Printf(TEXT("Clean and fast (%d) is not worse than half-ruined (%d)"), Good, Mid), Good >= Mid);
	TestTrue(FString::Printf(TEXT("Half-ruined (%d) is not worse than slow and wrecked (%d)"), Mid, Bad), Mid >= Bad);
	TestTrue(FString::Printf(TEXT("Clean and fast (%d) beats slow and wrecked (%d)"), Good, Bad), Good > Bad);
	return true;
}

RATING_TEST(FStarsZeroMeansFailed, "Test.Stars.Run.ZeroStarsMeansFailedAndADeliveryIsNeverZero")
bool FStarsZeroMeansFailed::RunTest(const FString&)
{
	for (const ERunFailReason Reason : { ERunFailReason::BlownUp, ERunFailReason::OutOfTime })
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Start();
		R.W.Tick(1.f);
		R.T->FailRun(Reason);
		const FTunnelRunOutcome& O = R.T->GetRunOutcome();
		TestTrue(TEXT("Failed"), O.bFailed && !O.bDelivered);
		TestEqual(TEXT("A failed run has 0 stars"), O.Stars, 0);
	}
	for (const bool bWrecked : { false, true })
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.T->StarThresholds = { 1.0e7f, 1.0e7f, 1.0e7f, 1.0e7f };   // out of reach: the lowest delivered result
		R.Start();
		R.W.Tick(1.f);
		if (bWrecked) { R.P->ApplyHullDamage(95.f); }
		R.W.Tick(1.f);
		const FTunnelRunOutcome O = R.Deliver();
		TestTrue(TEXT("Delivered"), O.bDelivered);
		TestEqual(bWrecked ? TEXT("A delivery with a nearly ruined pizza and an out of reach bar is still 1 star") : TEXT("A delivery with an out of reach bar is 1 star"), O.Stars, 1);
	}
	return true;
}

// ---------------------------------------------------------------- the HUD

RATING_TEST(FPizzaHud, "Test.Hud.Pizza.TheHullBarIsThePizzaConditionAndFollowsTheDamageTaken")
bool FPizzaHud::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	R.Start();
	R.W.Tick(0.5f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("A fresh pizza: condition 1"), Hud->GetHudData().PizzaCondition, 1.f, 0.0001f);
	TestEqual(TEXT("The label is the hull bar's text id"), Hud->GetHudData().PizzaLabel, RatingTest::Ui(TEXT("UI_HUD_HULL")));
	TestTrue(FString::Printf(TEXT("and it says Pizza condition (got '%s'; the Writer changes the row, T-089)"), *Hud->GetHudData().PizzaLabel), Hud->GetHudData().PizzaLabel.Contains(TEXT("pizza"), ESearchCase::IgnoreCase));
	R.P->ApplyHullDamage(25.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("25 damage: 0.75"), Hud->GetHudData().PizzaCondition, 0.75f, 0.0001f);
	R.W.Tick(1.5f);
	R.P->ApplyHullDamage(25.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("50 damage: 0.5"), Hud->GetHudData().PizzaCondition, 0.5f, 0.0001f);
	R.T->RestartRun();
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("A restart makes a fresh pizza"), Hud->GetHudData().PizzaCondition, 1.f, 0.0001f);
	Hud->UpdateHudData(nullptr, nullptr);
	TestNearlyEqual(TEXT("No pawn: 1, no crash"), Hud->GetHudData().PizzaCondition, 1.f, 0.0001f);
	return true;
}
