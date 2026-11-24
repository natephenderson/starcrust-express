// T-059 (code task T-060): pure rules for the score, stars, pay, driver rating, review comments and tags. API contract: RatingTestHelpers.h.
// No world needed: these call FRunScoring and FDriverProfile directly.

#include "RatingTestHelpers.h"

namespace
{
	FRunScoreInput Base(ECustomerType C = ECustomerType::None)
	{
		FRunScoreInput In;
		In.SecondsLeft = 12.5f; In.StyleEarned = 40.f; In.HullLeft = 80.f; In.HeatStars = 2; In.CiviliansHit = 3; In.Customer = C;
		return In;
	}
	void CheckTotal(FAutomationTestBase& T, const FRunScoreTerms& S, const FString& N)
	{
		T.TestNearlyEqual(*(N + TEXT(": total = time + style + hull - heat - civilians")), S.Total, S.Time + S.Style + S.Hull - S.Heat - S.Civilians, 0.01f);
	}
}

// ---------------------------------------------------------------- score

RATING_TEST(FScoreDefault, "Test.Score.Terms.UseTheDesignDocWeightsAndAreExposedSeparately")
bool FScoreDefault::RunTest(const FString&)
{
	const FRunScoreTerms S = FRunScoring::ComputeScore(Base());
	TestNearlyEqual(TEXT("10 per second left"), S.Time, 125.f, 0.01f);
	TestNearlyEqual(TEXT("1 per style point"), S.Style, 40.f, 0.01f);
	TestNearlyEqual(TEXT("1 per hull left"), S.Hull, 80.f, 0.01f);
	TestNearlyEqual(TEXT("50 per heat star"), S.Heat, 100.f, 0.01f);
	TestNearlyEqual(TEXT("25 per civilian hit"), S.Civilians, 75.f, 0.01f);
	TestNearlyEqual(TEXT("Total"), S.Total, 70.f, 0.01f);
	return true;
}

RATING_TEST(FScoreZero, "Test.Score.Terms.ACleanEmptyRunScoresZeroAndEachTermStandsAlone")
bool FScoreZero::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("All zero"), FRunScoring::ComputeScore(FRunScoreInput()).Total, 0.f, 0.001f);
	FRunScoreInput In;
	In.SecondsLeft = 3.f;
	FRunScoreTerms S = FRunScoring::ComputeScore(In);
	TestNearlyEqual(TEXT("Time only"), S.Total, 30.f, 0.01f);
	In = FRunScoreInput(); In.StyleEarned = 7.f;
	TestNearlyEqual(TEXT("Style only"), FRunScoring::ComputeScore(In).Total, 7.f, 0.01f);
	In = FRunScoreInput(); In.HullLeft = 55.f;
	TestNearlyEqual(TEXT("Hull only"), FRunScoring::ComputeScore(In).Total, 55.f, 0.01f);
	In = FRunScoreInput(); In.HeatStars = 1;
	TestNearlyEqual(TEXT("One heat star is -50"), FRunScoring::ComputeScore(In).Total, -50.f, 0.01f);
	In = FRunScoreInput(); In.CiviliansHit = 1;
	TestNearlyEqual(TEXT("One civilian is -25"), FRunScoring::ComputeScore(In).Total, -25.f, 0.01f);
	return true;
}

RATING_TEST(FScoreTunable, "Test.Score.Terms.WeightsAreTunables")
bool FScoreTunable::RunTest(const FString&)
{
	FRunScoreTuning Tu;
	Tu.PointsPerSecond = 20.f; Tu.PointsPerStyle = 2.f; Tu.PointsPerHull = 3.f; Tu.PointsPerHeatStar = 10.f; Tu.PointsPerCivilian = 5.f;
	const FRunScoreTerms S = FRunScoring::ComputeScore(Base(), Tu);
	TestNearlyEqual(TEXT("Time"), S.Time, 250.f, 0.01f);
	TestNearlyEqual(TEXT("Style"), S.Style, 80.f, 0.01f);
	TestNearlyEqual(TEXT("Hull"), S.Hull, 240.f, 0.01f);
	TestNearlyEqual(TEXT("Heat"), S.Heat, 20.f, 0.01f);
	TestNearlyEqual(TEXT("Civilians"), S.Civilians, 15.f, 0.01f);
	return true;
}

RATING_TEST(FQuirkClock, "Test.Customer.Quirk.ClockWatcherDoublesTimeLeft")
bool FQuirkClock::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::ClockWatcher));
	TestNearlyEqual(TEXT("Time x2"), S.Time, B.Time * 2.f, 0.01f);
	TestNearlyEqual(TEXT("Style same"), S.Style, B.Style, 0.01f);
	TestNearlyEqual(TEXT("Hull same"), S.Hull, B.Hull, 0.01f);
	TestNearlyEqual(TEXT("Heat same"), S.Heat, B.Heat, 0.01f);
	TestNearlyEqual(TEXT("Civilians same"), S.Civilians, B.Civilians, 0.01f);
	CheckTotal(*this, S, TEXT("Clock-Watcher"));
	return true;
}

RATING_TEST(FQuirkSpender, "Test.Customer.Quirk.BigSpenderDoublesStyle")
bool FQuirkSpender::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::BigSpender));
	TestNearlyEqual(TEXT("Style x2"), S.Style, B.Style * 2.f, 0.01f);
	TestNearlyEqual(TEXT("Time same"), S.Time, B.Time, 0.01f);
	TestNearlyEqual(TEXT("Hull same"), S.Hull, B.Hull, 0.01f);
	TestNearlyEqual(TEXT("Heat same"), S.Heat, B.Heat, 0.01f);
	TestNearlyEqual(TEXT("Civilians same"), S.Civilians, B.Civilians, 0.01f);
	CheckTotal(*this, S, TEXT("Big Spender"));
	return true;
}

RATING_TEST(FQuirkCritic, "Test.Customer.Quirk.CriticDoublesHullLeftAndCiviliansHit")
bool FQuirkCritic::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::Critic));
	TestNearlyEqual(TEXT("Hull x2"), S.Hull, B.Hull * 2.f, 0.01f);
	TestNearlyEqual(TEXT("Civilians x2"), S.Civilians, B.Civilians * 2.f, 0.01f);
	TestNearlyEqual(TEXT("Time same"), S.Time, B.Time, 0.01f);
	TestNearlyEqual(TEXT("Style same"), S.Style, B.Style, 0.01f);
	TestNearlyEqual(TEXT("Heat same"), S.Heat, B.Heat, 0.01f);
	CheckTotal(*this, S, TEXT("Critic"));
	return true;
}

RATING_TEST(FQuirkHordes, "Test.Customer.Quirk.HangryHordesIgnoreHeatAndCiviliansHit")
bool FQuirkHordes::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::HangryHordes));
	TestNearlyEqual(TEXT("Heat ignored"), S.Heat, 0.f, 0.001f);
	TestNearlyEqual(TEXT("Civilians ignored"), S.Civilians, 0.f, 0.001f);
	TestNearlyEqual(TEXT("Time same"), S.Time, B.Time, 0.01f);
	TestNearlyEqual(TEXT("Style same"), S.Style, B.Style, 0.01f);
	TestNearlyEqual(TEXT("Hull same"), S.Hull, B.Hull, 0.01f);
	TestNearlyEqual(TEXT("Total"), S.Total, 125.f + 40.f + 80.f, 0.01f);
	return true;
}

RATING_TEST(FQuirkHermit, "Test.Customer.Quirk.SleepyHermitIgnoresHeatButNotCivilians")
bool FQuirkHermit::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::SleepyHermit));
	TestNearlyEqual(TEXT("Heat ignored"), S.Heat, 0.f, 0.001f);
	TestNearlyEqual(TEXT("Civilians still count"), S.Civilians, B.Civilians, 0.01f);
	TestNearlyEqual(TEXT("Time same"), S.Time, B.Time, 0.01f);
	TestNearlyEqual(TEXT("Total"), S.Total, 125.f + 40.f + 80.f - 75.f, 0.01f);
	return true;
}

RATING_TEST(FQuirkCheapScore, "Test.Customer.Quirk.CheapskateDoesNotChangeTheScoreTerms")
bool FQuirkCheapScore::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::Cheapskate));
	TestNearlyEqual(TEXT("Total same"), S.Total, B.Total, 0.01f);
	TestNearlyEqual(TEXT("Heat same"), S.Heat, B.Heat, 0.01f);
	return true;
}

// ---------------------------------------------------------------- stars

RATING_TEST(FStarsBounds, "Test.Stars.Thresholds.AScoreAtAThresholdEarnsThatStar")
bool FStarsBounds::RunTest(const FString&)
{
	const TArray<float> Th = { 100.f, 200.f, 300.f, 400.f };
	struct { float Score; int32 Stars; } Cases[] = {
		{ -500.f, 1 }, { 0.f, 1 }, { 99.f, 1 }, { 100.f, 2 }, { 199.f, 2 }, { 200.f, 3 }, { 299.f, 3 }, { 300.f, 4 }, { 399.f, 4 }, { 400.f, 5 }, { 99999.f, 5 } };
	for (const auto& C : Cases)
	{
		TestEqual(*FString::Printf(TEXT("Score %.0f"), C.Score), FRunScoring::ComputeStars(C.Score, Th, ECustomerType::None, 50.f), C.Stars);
	}
	return true;
}

RATING_TEST(FStarsPerTunnel, "Test.Stars.Thresholds.DifferentTunnelsCanHaveDifferentThresholds")
bool FStarsPerTunnel::RunTest(const FString&)
{
	const TArray<float> Easy = { 50.f, 100.f, 150.f, 200.f }, Hard = { 500.f, 900.f, 1300.f, 1700.f };
	TestEqual(TEXT("250 on the easy tunnel"), FRunScoring::ComputeStars(250.f, Easy, ECustomerType::None, 50.f), 5);
	TestEqual(TEXT("250 on the hard tunnel"), FRunScoring::ComputeStars(250.f, Hard, ECustomerType::None, 50.f), 1);
	return true;
}

RATING_TEST(FStarsCheap, "Test.Stars.Thresholds.CheapskateThresholdsAreTwentyPercentHarder")
bool FStarsCheap::RunTest(const FString&)
{
	const TArray<float> Th = { 100.f, 200.f, 300.f, 400.f };   // x1.2 = 120, 240, 360, 480
	struct { float Score; int32 Stars; } Cases[] = { { 110.f, 1 }, { 120.f, 2 }, { 239.f, 2 }, { 240.f, 3 }, { 359.f, 3 }, { 360.f, 4 }, { 479.f, 4 }, { 480.f, 5 } };
	for (const auto& C : Cases)
	{
		TestEqual(*FString::Printf(TEXT("Cheapskate, score %.0f"), C.Score), FRunScoring::ComputeStars(C.Score, Th, ECustomerType::Cheapskate, 50.f), C.Stars);
	}
	for (ECustomerType Other : AllCustomers())
	{
		if (Other == ECustomerType::Cheapskate) { continue; }
		TestEqual(FString::Printf(TEXT("%s: 100 still earns 2 stars"), CustomerName(Other)), FRunScoring::ComputeStars(100.f, Th, Other, 50.f), 2);
	}
	return true;
}

RATING_TEST(FStarsSpenderCap, "Test.Stars.Customer.BigSpenderWithNoStyleIsCappedAtThreeStars")
bool FStarsSpenderCap::RunTest(const FString&)
{
	const TArray<float> Th = { 100.f, 200.f, 300.f, 400.f };
	TestEqual(TEXT("No style, 1000 points"), FRunScoring::ComputeStars(1000.f, Th, ECustomerType::BigSpender, 0.f), 3);
	TestEqual(TEXT("No style, 150 points stays 2"), FRunScoring::ComputeStars(150.f, Th, ECustomerType::BigSpender, 0.f), 2);
	TestEqual(TEXT("A little style lifts the cap"), FRunScoring::ComputeStars(1000.f, Th, ECustomerType::BigSpender, 1.f), 5);
	TestEqual(TEXT("Other customers are not capped"), FRunScoring::ComputeStars(1000.f, Th, ECustomerType::Critic, 0.f), 5);
	return true;
}

// ---------------------------------------------------------------- pay

RATING_TEST(FPayMultiplier, "Test.Pay.Multiplier.RunsStraightFromPointSixToOnePointFour")
bool FPayMultiplier::RunTest(const FString&)
{
	struct { float R; float M; } Cases[] = { { 1.f, 0.6f }, { 2.f, 0.8f }, { 3.f, 1.0f }, { 4.f, 1.2f }, { 5.f, 1.4f }, { 4.5f, 1.3f }, { 2.5f, 0.9f } };
	for (const auto& C : Cases) { TestNearlyEqual(*FString::Printf(TEXT("Rating %.1f"), C.R), FRunScoring::RatingMultiplier(C.R), C.M, 0.0001f); }
	return true;
}

RATING_TEST(FPayTip, "Test.Pay.Tip.ShareOfFareByStars")
bool FPayTip::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("5 stars"), FRunScoring::TipShare(5), 1.0f, 0.0001f);
	TestNearlyEqual(TEXT("4 stars"), FRunScoring::TipShare(4), 0.6f, 0.0001f);
	TestNearlyEqual(TEXT("3 stars"), FRunScoring::TipShare(3), 0.3f, 0.0001f);
	TestNearlyEqual(TEXT("2 stars"), FRunScoring::TipShare(2), 0.1f, 0.0001f);
	TestNearlyEqual(TEXT("1 star"), FRunScoring::TipShare(1), 0.0f, 0.0001f);
	return true;
}

RATING_TEST(FPayFare, "Test.Pay.Fare.EasyMediumHard")
bool FPayFare::RunTest(const FString&)
{
	TestEqual(TEXT("Easy"), FRunScoring::FareFor(ETunnelDifficulty::Easy), 100);
	TestEqual(TEXT("Medium"), FRunScoring::FareFor(ETunnelDifficulty::Medium), 200);
	TestEqual(TEXT("Hard"), FRunScoring::FareFor(ETunnelDifficulty::Hard), 400);
	return true;
}

RATING_TEST(FPayCompute, "Test.Pay.Compute.FareAndTipTimesTheRatingMultiplier")
bool FPayCompute::RunTest(const FString&)
{
	struct { int32 Fare, Stars; float Rating; int32 Tip, Total; } Cases[] = {
		{ 200, 5, 4.f, 200, 480 },   // 400 x 1.2
		{ 100, 3, 3.f, 30, 130 },    // x 1.0
		{ 400, 1, 1.f, 0, 240 },     // 400 x 0.6
		{ 200, 2, 5.f, 20, 308 },    // 220 x 1.4
		{ 100, 4, 3.f, 60, 160 },
		{ 400, 5, 5.f, 400, 1120 },  // 800 x 1.4
	};
	for (const auto& C : Cases)
	{
		const FRunPay P = FRunScoring::ComputePay(C.Fare, C.Stars, C.Rating);
		const FString N = FString::Printf(TEXT("fare %d, %d stars, rating %.1f"), C.Fare, C.Stars, C.Rating);
		TestEqual(*(N + TEXT(": fare")), P.Fare, C.Fare);
		TestEqual(*(N + TEXT(": tip")), P.Tip, C.Tip);
		TestNearlyEqual(*(N + TEXT(": multiplier")), P.Multiplier, FRunScoring::RatingMultiplier(C.Rating), 0.0001f);
		TestEqual(*(N + TEXT(": total")), P.Total, C.Total);
	}
	return true;
}

// ---------------------------------------------------------------- driver rating

RATING_TEST(FProfileStart, "Test.Rating.Profile.StartsAtThreePointZeroFromFivePlaceholderReviews")
bool FProfileStart::RunTest(const FString&)
{
	FDriverProfile& D = FDriverProfile::Get();
	D.Reset();
	TestNearlyEqual(TEXT("Rating 3.0"), D.GetRating(), 3.f, 0.0001f);
	TestEqual(TEXT("Five reviews"), D.GetReviewStars().Num(), 5);
	for (int32 S : D.GetReviewStars()) { TestEqual(TEXT("Placeholder is 3 stars"), S, 3); }
	TestEqual(TEXT("No Cheddar"), D.GetCheddar(), 0);
	return true;
}

RATING_TEST(FProfileAverage, "Test.Rating.Profile.IsTheAverageOfTheLastTwentyReviewsFailsIncluded")
bool FProfileAverage::RunTest(const FString&)
{
	FDriverProfile& D = FDriverProfile::Get();
	D.Reset();
	for (int32 i = 0; i < 5; ++i) { D.AddReview(5); }
	TestNearlyEqual(TEXT("5 placeholders + five 5s = 4.0"), D.GetRating(), 4.f, 0.0001f);
	for (int32 i = 0; i < 10; ++i) { D.AddReview(5); }
	TestEqual(TEXT("20 reviews"), D.GetReviewStars().Num(), 20);
	TestNearlyEqual(TEXT("(15 + 75) / 20 = 4.5"), D.GetRating(), 4.5f, 0.0001f);
	D.AddReview(1);   // a fail: drops the oldest placeholder
	TestEqual(TEXT("Still 20 reviews"), D.GetReviewStars().Num(), 20);
	TestNearlyEqual(TEXT("(12 + 75 + 1) / 20 = 4.4"), D.GetRating(), 4.4f, 0.0001f);
	for (int32 i = 0; i < 20; ++i) { D.AddReview(2); }
	TestNearlyEqual(TEXT("Only the last 20 count"), D.GetRating(), 2.f, 0.0001f);
	D.Reset();
	return true;
}

RATING_TEST(FProfileCheddar, "Test.Rating.Profile.CheddarAccumulatesAndResets")
bool FProfileCheddar::RunTest(const FString&)
{
	FDriverProfile& D = FDriverProfile::Get();
	D.Reset();
	D.AddCheddar(130);
	D.AddCheddar(480);
	TestEqual(TEXT("Sum"), D.GetCheddar(), 610);
	D.Reset();
	TestEqual(TEXT("Reset"), D.GetCheddar(), 0);
	return true;
}

// ---------------------------------------------------------------- review comments

RATING_TEST(FCommentDelivered, "Test.Review.Comment.PoolMatchesCustomerTypeAndStarBand")
bool FCommentDelivered::RunTest(const FString&)
{
	const struct { ECustomerType C; const TCHAR* Code; } Types[] = {
		{ ECustomerType::ClockWatcher, TEXT("CLK") }, { ECustomerType::BigSpender, TEXT("SPN") }, { ECustomerType::Critic, TEXT("CRT") },
		{ ECustomerType::Cheapskate, TEXT("CHP") }, { ECustomerType::HangryHordes, TEXT("HRD") }, { ECustomerType::SleepyHermit, TEXT("HRM") } };
	for (const auto& T : Types)
	{
		for (int32 Stars = 1; Stars <= 5; ++Stars)
		{
			const TCHAR* Band = Stars <= 2 ? TEXT("LO") : (Stars == 3 ? TEXT("MID") : TEXT("HI"));
			const FString Want = FString::Printf(TEXT("REV_%s_%s_"), T.Code, Band);
			const TArray<FName> Pool = FRunScoring::GetCommentPool(T.C, Stars, ERunFailReason::None);
			TestTrue(*FString::Printf(TEXT("%s, %d stars: pool is %s*"), CustomerName(T.C), Stars, *Want), PoolIs(Pool, Want));
		}
	}
	for (int32 Stars = 1; Stars <= 5; ++Stars)
	{
		TestTrue(*FString::Printf(TEXT("No customer type, %d stars: generic pool"), Stars),
			PoolIs(FRunScoring::GetCommentPool(ECustomerType::None, Stars, ERunFailReason::None), FString::Printf(TEXT("REV_GEN%d_"), Stars)));
	}
	return true;
}

RATING_TEST(FCommentFail, "Test.Review.Comment.FailsUseTheFailPoolForTheKind")
bool FCommentFail::RunTest(const FString&)
{
	const struct { ERunFailReason R; const TCHAR* Suffix; const TCHAR* Generic; } Kinds[] = {
		{ ERunFailReason::BlownUp, TEXT("010"), TEXT("REV_FAILBOOM_") }, { ERunFailReason::Captured, TEXT("020"), TEXT("REV_FAILCAP_") }, { ERunFailReason::OutOfTime, TEXT("030"), TEXT("REV_FAILTIME_") } };
	const struct { ECustomerType C; const TCHAR* Code; } Types[] = {
		{ ECustomerType::ClockWatcher, TEXT("CLK") }, { ECustomerType::BigSpender, TEXT("SPN") }, { ECustomerType::Critic, TEXT("CRT") },
		{ ECustomerType::Cheapskate, TEXT("CHP") }, { ECustomerType::HangryHordes, TEXT("HRD") }, { ECustomerType::SleepyHermit, TEXT("HRM") } };
	for (const auto& K : Kinds)
	{
		TestTrue(FString::Printf(TEXT("No type, %s"), K.Generic), PoolIs(FRunScoring::GetCommentPool(ECustomerType::None, 1, K.R), K.Generic));
		for (const auto& T : Types)
		{
			const TArray<FName> Pool = FRunScoring::GetCommentPool(T.C, 1, K.R);
			TestEqual(*FString::Printf(TEXT("%s, %s: the one typed fail line"), CustomerName(T.C), K.Generic), Pool.Num(), 1);
			if (Pool.Num() == 1) { TestEqual(TEXT("Id"), Pool[0].ToString(), FString::Printf(TEXT("REV_%s_FAIL_%s"), T.Code, K.Suffix)); }
		}
	}
	return true;
}

RATING_TEST(FCommentText, "Test.Review.Comment.EveryPoolIdHasRealText")
bool FCommentText::RunTest(const FString&)
{
	int32 Checked = 0;
	for (ECustomerType C : AllCustomers())
	{
		for (int32 Stars = 1; Stars <= 5; ++Stars)
		{
			for (ERunFailReason R : { ERunFailReason::None, ERunFailReason::BlownUp, ERunFailReason::Captured, ERunFailReason::OutOfTime })
			{
				if (R != ERunFailReason::None && Stars != 1) { continue; }
				for (const FName& Id : FRunScoring::GetCommentPool(C, Stars, R))
				{
					const FString Text = FRunScoring::GetCommentText(Id);
					TestTrue(*FString::Printf(TEXT("%s has text"), *Id.ToString()), !Text.IsEmpty() && Text != Id.ToString());
					++Checked;
				}
			}
		}
	}
	TestTrue(TEXT("Checked many ids"), Checked > 60);
	TestTrue(TEXT("Unknown id has no text"), FRunScoring::GetCommentText(FName("REV_NOPE_999")).IsEmpty());
	return true;
}

// ---------------------------------------------------------------- tags

namespace
{
	FRunTagInput Delivered(float Left, float Style, float Hull, int32 Civ, int32 HeatStars)
	{
		FRunTagInput In;
		In.bDelivered = true; In.SecondsLeft = Left; In.TimerSec = 40.f; In.StyleEarned = Style; In.HullLeft = Hull; In.MaxHull = 100.f; In.CiviliansHit = Civ; In.HeatPeakStars = HeatStars;
		return In;
	}
	TArray<FName> Names(std::initializer_list<const TCHAR*> L)
	{
		TArray<FName> A;
		for (const TCHAR* S : L) { A.Add(FName(S)); }
		return A;
	}
}

RATING_TEST(FTagsDelivered, "Test.Review.Tags.AreDrivenByWhatHappened")
bool FTagsDelivered::RunTest(const FString&)
{
	auto Check = [this](const FString& N, const FRunTagInput& In, const TArray<FName>& Want)
	{
		const TArray<FName> Got = FRunScoring::PickTags(In);
		TestTrue(*FString::Printf(TEXT("%s: got [%s], want [%s]"), *N, *Join(Got), *Join(Want)), SameSet(Got, Want));
		TestTrue(*(N + TEXT(": 1 to 3 tags")), Got.Num() >= 1 && Got.Num() <= 3);
		TestTrue(*(N + TEXT(": every tag has UI text")), [&Got]() { for (const FName& G : Got) { if (Ui(*G.ToString()) == G.ToString()) { return false; } } return true; }());
	};
	Check(TEXT("Fast, stylish, clean"), Delivered(30.f, 120.f, 100.f, 0, 0), Names({ TEXT("UI_REVIEW_TAG_CLEAN"), TEXT("UI_REVIEW_TAG_FAST"), TEXT("UI_REVIEW_TAG_STYLISH") }));
	Check(TEXT("Late finish, no style, reckless"), Delivered(3.f, 0.f, 60.f, 2, 2), Names({ TEXT("UI_REVIEW_TAG_JUST_IN_TIME"), TEXT("UI_REVIEW_TAG_RECKLESS"), TEXT("UI_REVIEW_TAG_NO_FLAIR") }));
	Check(TEXT("Nothing stands out falls back"), Delivered(10.f, 50.f, 70.f, 0, 1), Names({ TEXT("UI_REVIEW_TAG_PEPPERONI") }));
	Check(TEXT("Heat 2 alone is reckless"), Delivered(25.f, 100.f, 90.f, 0, 2), Names({ TEXT("UI_REVIEW_TAG_RECKLESS"), TEXT("UI_REVIEW_TAG_FAST"), TEXT("UI_REVIEW_TAG_STYLISH") }));
	// Boundaries.
	Check(TEXT("Exactly half the timer is fast"), Delivered(20.f, 50.f, 70.f, 0, 1), Names({ TEXT("UI_REVIEW_TAG_FAST") }));
	Check(TEXT("Just under half is not"), Delivered(19.9f, 50.f, 70.f, 0, 1), Names({ TEXT("UI_REVIEW_TAG_PEPPERONI") }));
	Check(TEXT("4.9 s left is just in time"), Delivered(4.9f, 50.f, 70.f, 0, 1), Names({ TEXT("UI_REVIEW_TAG_JUST_IN_TIME") }));
	Check(TEXT("5.0 s left is not"), Delivered(5.f, 50.f, 70.f, 0, 1), Names({ TEXT("UI_REVIEW_TAG_PEPPERONI") }));
	Check(TEXT("99 style is not stylish"), Delivered(10.f, 99.f, 70.f, 0, 1), Names({ TEXT("UI_REVIEW_TAG_PEPPERONI") }));
	Check(TEXT("A dented clean run is not clean"), Delivered(10.f, 50.f, 99.f, 0, 0), Names({ TEXT("UI_REVIEW_TAG_PEPPERONI") }));
	Check(TEXT("One civilian is reckless"), Delivered(10.f, 50.f, 70.f, 1, 0), Names({ TEXT("UI_REVIEW_TAG_RECKLESS") }));
	return true;
}

RATING_TEST(FTagsFail, "Test.Review.Tags.AFailGetsExactlyTheFailTag")
bool FTagsFail::RunTest(const FString&)
{
	const struct { ERunFailReason R; const TCHAR* Tag; } Kinds[] = {
		{ ERunFailReason::BlownUp, TEXT("UI_REVIEW_TAG_EXPLODED") }, { ERunFailReason::Captured, TEXT("UI_REVIEW_TAG_ARRESTED") }, { ERunFailReason::OutOfTime, TEXT("UI_REVIEW_TAG_LATE") } };
	for (const auto& K : Kinds)
	{
		FRunTagInput In = Delivered(30.f, 120.f, 100.f, 2, 2);
		In.bDelivered = false;
		In.FailReason = K.R;
		const TArray<FName> Got = FRunScoring::PickTags(In);
		TestTrue(*FString::Printf(TEXT("%s only (got [%s])"), K.Tag, *Join(Got)), SameSet(Got, Names({ K.Tag })));
		TestTrue(TEXT("The tag has UI text"), Ui(K.Tag) != FString(K.Tag));
	}
	return true;
}
