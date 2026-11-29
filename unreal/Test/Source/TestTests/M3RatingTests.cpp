// T-099 (code task T-100): the driver rating (Design Doc: Payout and driver rating (M3), Driver rating) and the unlock rules (Progression). No world, no disk. API contract: M3Helpers.h.

#include "M3Helpers.h"
using namespace M3;

namespace
{
	UStarcrustSaveGame* NewProfile()
	{
		return NewObject<UStarcrustSaveGame>(GetTransientPackage());
	}
}

// ---------------------------------------------------------------- driver rating

M3_TEST(FM3NewGame, "Test.DriverRating.NewGame.StartsAtThreePointZeroWithFivePlaceholderReviews")
bool FM3NewGame::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	if (!TestNotNull(TEXT("Profile"), P)) { return false; }
	TestNearlyEqual(TEXT("Rating 3.0"), P->GetDriverRating(), 3.f, 0.0001f);
	TestEqual(TEXT("5 reviews in the history"), P->Reviews.Num(), 5);
	for (const FReviewRecord& R : P->Reviews)
	{
		TestEqual(TEXT("Each is 3 stars"), R.Stars, 3);
		TestTrue(TEXT("Each is a placeholder"), R.bPlaceholder);
	}
	TestNearlyEqual(TEXT("The multiplier is 1.0"), FRunScoring::RatingMultiplier(P->GetDriverRating()), 1.f, 0.0001f);
	return true;
}

M3_TEST(FM3RatingExamples, "Test.DriverRating.Average.TheDocExamplesFiveFivesThreeFivesAndAFail")
bool FM3RatingExamples::RunTest(const FString&)
{
	{
		UStarcrustSaveGame* P = NewProfile();
		AddReviews(*P, 5, 5);
		TestNearlyEqual(TEXT("Five 5-stars: (15 + 25) / 10 = 4.0"), P->GetDriverRating(), 4.f, 0.0001f);
		TestNearlyEqual(TEXT("Multiplier 1.2"), FRunScoring::RatingMultiplier(P->GetDriverRating()), 1.2f, 0.0001f);
	}
	{
		UStarcrustSaveGame* P = NewProfile();
		AddReviews(*P, 3, 5);
		TestNearlyEqual(TEXT("Three 5-stars: (15 + 15) / 8 = 3.75"), P->GetDriverRating(), 3.75f, 0.0001f);
		TestNearlyEqual(TEXT("Multiplier 1.15"), FRunScoring::RatingMultiplier(P->GetDriverRating()), 1.15f, 0.0001f);
	}
	{
		UStarcrustSaveGame* P = NewProfile();
		P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Failed(0));
		TestNearlyEqual(TEXT("A fail at 3.0: (15 + 1) / 6 = 2.67"), P->GetDriverRating(), 16.f / 6.f, 0.0001f);
		TestNearlyEqual(TEXT("Multiplier 0.93"), FRunScoring::RatingMultiplier(P->GetDriverRating()), 0.6f + 0.2f * (16.f / 6.f - 1.f), 0.0001f);
	}
	return true;
}

M3_TEST(FM3RatingWindow, "Test.DriverRating.Window.OnlyTheLastTwentyReviewsCountAndPlaceholdersDropOut")
bool FM3RatingWindow::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	AddReviews(*P, 15, 5);
	TestNearlyEqual(TEXT("15 five-stars with all 5 placeholders still in: (15 + 75) / 20 = 4.5"), P->GetDriverRating(), 4.5f, 0.0001f);
	AddReviews(*P, 1, 5);
	TestNearlyEqual(TEXT("The 16th pushes a placeholder out: (12 + 80) / 20 = 4.6"), P->GetDriverRating(), 4.6f, 0.0001f);
	AddReviews(*P, 4, 5);
	TestNearlyEqual(TEXT("20 five-stars: all placeholders gone, 5.0"), P->GetDriverRating(), 5.f, 0.0001f);
	AddReviews(*P, 1, 1);
	TestNearlyEqual(TEXT("A 1-star: the oldest 5 leaves, (19 x 5 + 1) / 20 = 4.8"), P->GetDriverRating(), 4.8f, 0.0001f);
	AddReviews(*P, 20, 2);
	TestNearlyEqual(TEXT("20 two-stars replace everything: 2.0"), P->GetDriverRating(), 2.f, 0.0001f);
	return true;
}

M3_TEST(FM3RatingOrder, "Test.DriverRating.Window.TheOldestOfTheTwentyLeavesFirst")
bool FM3RatingOrder::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Reviews.Reset();
	for (int32 i = 0; i < 20; ++i) { P->Reviews.Add(Review(i < 10 ? 1 : 5)); }   // ten 1s then ten 5s: 3.0
	TestNearlyEqual(TEXT("3.0"), P->GetDriverRating(), 3.f, 0.0001f);
	P->AddReview(Review(5));   // the oldest 1 leaves: (9 + 55) / 20 = 3.2
	TestNearlyEqual(TEXT("A 1 leaves, a 5 arrives: 3.2"), P->GetDriverRating(), 3.2f, 0.0001f);
	TestEqual(TEXT("The newest review is last"), P->Reviews.Last().Stars, 5);
	return true;
}

M3_TEST(FM3RatingClampsStars, "Test.DriverRating.Average.StarsAreClampedToOneToFive")
bool FM3RatingClampsStars::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->AddReview(Review(9));
	P->AddReview(Review(-4));
	TestEqual(TEXT("9 becomes 5"), P->Reviews[P->Reviews.Num() - 2].Stars, 5);
	TestEqual(TEXT("-4 becomes 1"), P->Reviews.Last().Stars, 1);
	return true;
}

M3_TEST(FM3HistoryCap, "Test.DriverRating.History.KeepsAtMostOneHundredReviewsNewestLast")
bool FM3HistoryCap::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	for (int32 i = 0; i < 130; ++i) { P->AddReview(Review(1 + (i % 5))); }
	TestEqual(TEXT("100 kept"), P->Reviews.Num(), 100);
	TestEqual(TEXT("Newest last (review 129 is 1 + 129 % 5 = 5)"), P->Reviews.Last().Stars, 5);
	TestEqual(TEXT("Oldest kept is review 30 (1 + 30 % 5 = 1)"), P->Reviews[0].Stars, 1);
	// The last 20 are reviews 110..129 (stars 1 + i % 5): four full cycles, average 3.0.
	TestNearlyEqual(TEXT("The rating still reads only the last 20"), P->GetDriverRating(), 3.f, 0.0001f);
	AddReviews(*P, 20, 4);
	TestNearlyEqual(TEXT("20 four-stars: 4.0"), P->GetDriverRating(), 4.f, 0.0001f);
	return true;
}

M3_TEST(FM3BestWorst, "Test.DriverRating.History.BestAndWorstReviewAreKept")
bool FM3BestWorst::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->AddReview(Review(4, ETunnelId::CheddarReachRun));
	P->AddReview(Review(1, ETunnelId::SauceNebulaBypass));
	P->AddReview(Review(5, ETunnelId::PepperoniRingsLoop));
	P->AddReview(Review(3));
	TestEqual(TEXT("Best is 5 stars"), P->BestReview.Stars, 5);
	TestTrue(TEXT("Best is from the Rings Loop"), P->BestReview.Tunnel == ETunnelId::PepperoniRingsLoop);
	TestEqual(TEXT("Worst is 1 star"), P->WorstReview.Stars, 1);
	TestTrue(TEXT("Worst is from the Sauce Nebula Bypass"), P->WorstReview.Tunnel == ETunnelId::SauceNebulaBypass);
	return true;
}

M3_TEST(FM3FailIsOneStar, "Test.DriverRating.Fail.AFailCountsAsAOneStarReviewWithTheRunsDetails")
bool FM3FailIsOneStar::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	const int32 Before = P->Reviews.Num();
	P->ApplyRunOutcome(ETunnelId::SauceNebulaBypass, Failed(7, ERunFailReason::OutOfTime));
	TestEqual(TEXT("One review added"), P->Reviews.Num(), Before + 1);
	TestEqual(TEXT("It is 1 star"), P->Reviews.Last().Stars, 1);
	TestFalse(TEXT("It is a real review, not a placeholder"), P->Reviews.Last().bPlaceholder);
	TestTrue(TEXT("It names the tunnel"), P->Reviews.Last().Tunnel == ETunnelId::SauceNebulaBypass);
	return true;
}

M3_TEST(FM3DeliveryReview, "Test.DriverRating.Delivery.TheReviewKeepsTheStarsTimePizzaCommentAndTags")
bool FM3DeliveryReview::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	FTunnelRunOutcome O = Delivered(4, 60, 3);
	O.SecondsRemaining = 12.5f;
	O.PizzaCondition = 0.7f;
	O.CustomerType = ECustomerType::Critic;
	O.CommentId = FName(TEXT("REV_TIME_FAST_010"));
	O.Tags = { FName(TEXT("UI_REVIEW_TAG_FAST")) };
	P->ApplyRunOutcome(ETunnelId::PepperoniRingsLoop, O);
	const FReviewRecord& R = P->Reviews.Last();
	TestEqual(TEXT("Stars"), R.Stars, 4);
	TestNearlyEqual(TEXT("Time left"), R.TimeLeftSec, 12.5f, 0.001f);
	TestNearlyEqual(TEXT("Pizza condition"), R.PizzaCondition, 0.7f, 0.001f);
	TestTrue(TEXT("Customer"), R.Customer == ECustomerType::Critic);
	TestTrue(TEXT("Tunnel"), R.Tunnel == ETunnelId::PepperoniRingsLoop);
	TestTrue(TEXT("Comment id kept"), R.CommentIds.Contains(FName(TEXT("REV_TIME_FAST_010"))));
	TestTrue(TEXT("Tag kept"), R.TagIds.Contains(FName(TEXT("UI_REVIEW_TAG_FAST"))));
	return true;
}

// ---------------------------------------------------------------- unlock rules

M3_TEST(FM3UnlockThresholds, "Test.Unlock.Rules.StarsNeededAre0And2And6")
bool FM3UnlockThresholds::RunTest(const FString&)
{
	TestEqual(TEXT("Cheddar Reach Run"), FMetaRules::UnlockStarsNeeded(ETunnelId::CheddarReachRun), 0);
	TestEqual(TEXT("Sauce Nebula Bypass"), FMetaRules::UnlockStarsNeeded(ETunnelId::SauceNebulaBypass), 2);
	TestEqual(TEXT("Pepperoni Rings Loop"), FMetaRules::UnlockStarsNeeded(ETunnelId::PepperoniRingsLoop), 6);
	return true;
}

M3_TEST(FM3UnlockNewGame, "Test.Unlock.Rules.ANewGameHasOnlyTheCheddarReachRunOpen")
bool FM3UnlockNewGame::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	TestEqual(TEXT("Three tunnel records"), P->Tunnels.Num(), 3);
	TestTrue(TEXT("Cheddar Reach Run open"), P->IsTunnelUnlocked(ETunnelId::CheddarReachRun));
	TestFalse(TEXT("Sauce Nebula Bypass locked"), P->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
	TestFalse(TEXT("Pepperoni Rings Loop locked"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
	TestEqual(TEXT("0 total stars"), P->GetTotalBestStars(), 0);
	return true;
}

M3_TEST(FM3UnlockSauce, "Test.Unlock.Rules.SauceNebulaBypassOpensAtTwoTotalStars")
bool FM3UnlockSauce::RunTest(const FString&)
{
	{
		UStarcrustSaveGame* P = NewProfile();
		const FRunApplyResult R = P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(1, 40, 0));
		TestFalse(TEXT("1 star is not enough"), P->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
		TestEqual(TEXT("Nothing newly unlocked"), R.NewlyUnlocked.Num(), 0);
	}
	{
		UStarcrustSaveGame* P = NewProfile();
		const FRunApplyResult R = P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(2, 44, 0));
		TestTrue(TEXT("2 stars unlocks it"), P->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
		TestTrue(TEXT("It is reported as newly unlocked"), R.NewlyUnlocked.Contains(ETunnelId::SauceNebulaBypass));
		TestFalse(TEXT("The Rings Loop is still locked"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
	}
	return true;
}

M3_TEST(FM3UnlockRings, "Test.Unlock.Rules.PepperoniRingsLoopOpensAtSixTotalStarsFromAnyMix")
bool FM3UnlockRings::RunTest(const FString&)
{
	{
		UStarcrustSaveGame* P = NewProfile();
		P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 0));
		FRunApplyResult R = P->ApplyRunOutcome(ETunnelId::SauceNebulaBypass, Delivered(3, 91, 0));
		TestEqual(TEXT("3 + 3 = 6 total"), P->GetTotalBestStars(), 6);
		TestTrue(TEXT("Rings Loop unlocked"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
		TestTrue(TEXT("Reported as newly unlocked"), R.NewlyUnlocked.Contains(ETunnelId::PepperoniRingsLoop));
	}
	{
		UStarcrustSaveGame* P = NewProfile();
		P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(2, 44, 0));
		P->ApplyRunOutcome(ETunnelId::SauceNebulaBypass, Delivered(2, 80, 0));
		TestEqual(TEXT("2 + 2 = 4 total"), P->GetTotalBestStars(), 4);
		TestFalse(TEXT("4 is not enough"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
		P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(4, 64, 0));
		TestEqual(TEXT("Improving a tunnel: 4 + 2 = 6"), P->GetTotalBestStars(), 6);
		TestTrue(TEXT("Now unlocked"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
	}
	{
		UStarcrustSaveGame* P = NewProfile();
		P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(5, 80, 0));
		TestEqual(TEXT("5 total"), P->GetTotalBestStars(), 5);
		TestTrue(TEXT("5 stars on one tunnel opens the Sauce Nebula Bypass"), P->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
		TestFalse(TEXT("but 5 is under 6: the Rings Loop stays locked"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
	}
	return true;
}

M3_TEST(FM3UnlockBestOnlyGoesUp, "Test.Unlock.Records.BestStarsScoreAndTimeOnlyEverImprove")
bool FM3UnlockBestOnlyGoesUp::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	const int32 Ix = static_cast<int32>(ETunnelId::CheddarReachRun);
	FRunApplyResult R = P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 0, 300.f, 10.f, 30.f));
	TestTrue(TEXT("The first delivery is a new best"), R.bNewBest);
	TestEqual(TEXT("Best stars 3"), P->Tunnels[Ix].BestStars, 3);
	TestNearlyEqual(TEXT("Best score 300"), P->Tunnels[Ix].BestScore, 300.f, 0.01f);
	TestNearlyEqual(TEXT("Best time 30 s"), P->Tunnels[Ix].BestTimeSec, 30.f, 0.01f);
	R = P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(2, 44, 0, 250.f, 5.f, 35.f));
	TestFalse(TEXT("A worse run is no new best"), R.bNewBest);
	TestEqual(TEXT("Best stars stays 3"), P->Tunnels[Ix].BestStars, 3);
	TestNearlyEqual(TEXT("Best score stays 300"), P->Tunnels[Ix].BestScore, 300.f, 0.01f);
	TestNearlyEqual(TEXT("Best time stays 30 s"), P->Tunnels[Ix].BestTimeSec, 30.f, 0.01f);
	R = P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 0, 280.f, 14.f, 26.f));
	TestTrue(TEXT("A faster run at the same stars is a new best"), R.bNewBest);
	TestNearlyEqual(TEXT("Best time 26 s"), P->Tunnels[Ix].BestTimeSec, 26.f, 0.01f);
	TestNearlyEqual(TEXT("Best score stays 300 (280 is lower)"), P->Tunnels[Ix].BestScore, 300.f, 0.01f);
	R = P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(4, 64, 0, 350.f, 6.f, 40.f));
	TestTrue(TEXT("More stars is a new best"), R.bNewBest);
	TestEqual(TEXT("Best stars 4"), P->Tunnels[Ix].BestStars, 4);
	TestNearlyEqual(TEXT("Best time stays 26 s (40 is slower)"), P->Tunnels[Ix].BestTimeSec, 26.f, 0.01f);
	TestEqual(TEXT("4 deliveries"), P->Tunnels[Ix].Deliveries, 4);
	TestEqual(TEXT("No fails"), P->Tunnels[Ix].Fails, 0);
	return true;
}

M3_TEST(FM3UnlockFailGivesNothing, "Test.Unlock.Records.AFailAddsNoStarsAndNeverLowersTheBest")
bool FM3UnlockFailGivesNothing::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	const int32 Ix = static_cast<int32>(ETunnelId::CheddarReachRun);
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Failed(5));
	TestEqual(TEXT("A fail leaves 0 best stars"), P->Tunnels[Ix].BestStars, 0);
	TestEqual(TEXT("0 total stars"), P->GetTotalBestStars(), 0);
	TestFalse(TEXT("Nothing unlocked by a fail"), P->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
	TestEqual(TEXT("1 fail counted"), P->Tunnels[Ix].Fails, 1);
	TestEqual(TEXT("No deliveries"), P->Tunnels[Ix].Deliveries, 0);
	TestNearlyEqual(TEXT("No best time"), P->Tunnels[Ix].BestTimeSec, 0.f, 0.001f);
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 0, 300.f, 10.f, 30.f));
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Failed(0, ERunFailReason::OutOfTime));
	TestEqual(TEXT("Best stars stays 3"), P->Tunnels[Ix].BestStars, 3);
	TestNearlyEqual(TEXT("Best time stays"), P->Tunnels[Ix].BestTimeSec, 30.f, 0.01f);
	TestEqual(TEXT("2 fails counted"), P->Tunnels[Ix].Fails, 2);
	return true;
}

M3_TEST(FM3UnlockStays, "Test.Unlock.Rules.AnUnlockedTunnelStaysUnlocked")
bool FM3UnlockStays::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 0));
	P->ApplyRunOutcome(ETunnelId::SauceNebulaBypass, Delivered(3, 91, 0));
	if (!TestTrue(TEXT("Set-up: the Rings Loop is open"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop))) { return false; }
	// The totals drop below the need (a hand edit): the flag is the truth, as it is saved.
	P->Tunnels[static_cast<int32>(ETunnelId::CheddarReachRun)].BestStars = 0;
	P->Tunnels[static_cast<int32>(ETunnelId::SauceNebulaBypass)].BestStars = 0;
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Failed(0));
	TestTrue(TEXT("Sauce Nebula Bypass is still open"), P->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
	TestTrue(TEXT("Rings Loop is still open"), P->IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
	return true;
}

M3_TEST(FM3Ranks, "Test.Unlock.Ranks.TitlesFollowTotalCheddarEarned")
bool FM3Ranks::RunTest(const FString&)
{
	const struct { int32 Total, Rank; } Rows[] = { { 0, 0 }, { 299, 0 }, { 300, 1 }, { 999, 1 }, { 1000, 2 }, { 2499, 2 }, { 2500, 3 }, { 5999, 3 }, { 6000, 4 }, { 99999, 4 } };
	for (const auto& Row : Rows)
	{
		TestEqual(*FString::Printf(TEXT("%d Cheddar earned"), Row.Total), FMetaRules::RankFor(Row.Total), Row.Rank);
	}
	return true;
}
