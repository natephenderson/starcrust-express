// T-059 (code task T-060): pure rules for the score, stars, pay, driver rating, review comments and tags. API contract: RatingTestHelpers.h.
// No world needed: these call FRunScoring and FDriverProfile directly.

#include "Round7AHelpers.h"
using namespace RatingTest;

namespace
{
	FRunScoreInput Base(ECustomerType C = ECustomerType::None)
	{
		FRunScoreInput In;
		In.SecondsLeft = 12.5f; In.PizzaCondition = 0.8f; In.Customer = C;
		return In;
	}
	FRunScoreInput With(float Left, float Condition)
	{
		FRunScoreInput In;
		In.SecondsLeft = Left; In.PizzaCondition = Condition;
		return In;
	}
}

// ---------------------------------------------------------------- score

RATING_TEST(FScoreDefault, "Test.Score.Terms.ScoreIsSixPerSecondLeftPlusThreeHundredTimesPizzaCondition")
bool FScoreDefault::RunTest(const FString&)
{
	const FRunScoreTuning Tu;
	TestEqual(TEXT("6 points per second"), Tu.TimePointsPerSec, 6.f);
	TestEqual(TEXT("300 points for a perfect pizza"), Tu.ConditionPoints, 300.f);
	const FRunScoreTerms S = FRunScoring::ComputeScore(Base());
	TestNearlyEqual(TEXT("Time term: 12.5 x 6"), S.Time, 75.f, 0.01f);
	TestNearlyEqual(TEXT("Condition term: 0.8 x 300"), S.Condition, 240.f, 0.01f);
	TestNearlyEqual(TEXT("Total = time + condition"), S.Total, 315.f, 0.01f);
	return true;
}

RATING_TEST(FScoreZero, "Test.Score.Terms.EachTermStandsAlone")
bool FScoreZero::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("No time left and a ruined pizza scores 0"), FRunScoring::ComputeScore(With(0.f, 0.f)).Total, 0.f, 0.001f);
	TestNearlyEqual(TEXT("Time only"), FRunScoring::ComputeScore(With(3.f, 0.f)).Total, 18.f, 0.01f);
	TestNearlyEqual(TEXT("A perfect pizza and no time"), FRunScoring::ComputeScore(With(0.f, 1.f)).Total, 300.f, 0.01f);
	TestNearlyEqual(TEXT("Half a pizza"), FRunScoring::ComputeScore(With(0.f, 0.5f)).Total, 150.f, 0.01f);
	TestNearlyEqual(TEXT("Condition above 1 is clamped"), FRunScoring::ComputeScore(With(0.f, 2.f)).Total, 300.f, 0.01f);
	TestNearlyEqual(TEXT("Condition below 0 is clamped"), FRunScoring::ComputeScore(With(0.f, -1.f)).Total, 0.f, 0.01f);
	return true;
}

RATING_TEST(FScoreTunable, "Test.Score.Terms.WeightsAreTunables")
bool FScoreTunable::RunTest(const FString&)
{
	FRunScoreTuning Tu;
	Tu.TimePointsPerSec = 10.f; Tu.ConditionPoints = 500.f;
	const FRunScoreTerms S = FRunScoring::ComputeScore(Base(), Tu);
	TestNearlyEqual(TEXT("Time"), S.Time, 125.f, 0.01f);
	TestNearlyEqual(TEXT("Condition"), S.Condition, 400.f, 0.01f);
	TestNearlyEqual(TEXT("Total"), S.Total, 525.f, 0.01f);
	return true;
}

RATING_TEST(FScoreMonotonic, "Test.Score.Terms.MoreTimeOrABetterPizzaNeverScoresLess")
bool FScoreMonotonic::RunTest(const FString&)
{
	float Prev = -1.f;
	for (int32 i = 0; i <= 40; ++i)
	{
		const float Now = FRunScoring::ComputeScore(With(i * 0.75f, 0.6f)).Total;
		TestTrue(FString::Printf(TEXT("More time never scores less (%.2f s)"), i * 0.75f), Now >= Prev);
		Prev = Now;
	}
	Prev = -1.f;
	for (int32 i = 0; i <= 20; ++i)
	{
		const float Now = FRunScoring::ComputeScore(With(8.f, i / 20.f)).Total;
		TestTrue(FString::Printf(TEXT("A better pizza never scores less (%.2f)"), i / 20.f), Now >= Prev);
		Prev = Now;
	}
	return true;
}

RATING_TEST(FScoreOnlyTimeAndCondition, "Test.Score.Terms.StyleHeatCiviliansAndKillsAreNotPartOfTheScoreAnyMore")
bool FScoreOnlyTimeAndCondition::RunTest(const FString&)
{
	// Compile-time: the removed weights are gone, so nothing can feed them. (The world-level check is Test.Score.Run.*.)
	static_assert(!R7A::THasPointsPerStyle<FRunScoreTuning>::value, "PointsPerStyle must be removed");
	static_assert(!R7A::THasPointsPerHeatStar<FRunScoreTuning>::value, "PointsPerHeatStar must be removed");
	static_assert(!R7A::THasPointsPerCivilian<FRunScoreTuning>::value, "PointsPerCivilian must be removed");
	TestNearlyEqual(TEXT("10 s and a perfect pizza is 60 + 300"), FRunScoring::ComputeScore(With(10.f, 1.f)).Total, 360.f, 0.01f);
	return true;
}

RATING_TEST(FPizzaConditionRule, "Test.Score.PizzaCondition.IsOneMinusHullDamageTakenOverMaxHullClamped")
bool FPizzaConditionRule::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("No damage"), FRunScoring::PizzaCondition(0.f, 100.f), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("25 of 100"), FRunScoring::PizzaCondition(25.f, 100.f), 0.75f, 0.0001f);
	TestNearlyEqual(TEXT("50 of 100"), FRunScoring::PizzaCondition(50.f, 100.f), 0.5f, 0.0001f);
	TestNearlyEqual(TEXT("A different max hull: 30 of 60"), FRunScoring::PizzaCondition(30.f, 60.f), 0.5f, 0.0001f);
	TestNearlyEqual(TEXT("All of it"), FRunScoring::PizzaCondition(100.f, 100.f), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("More than all of it is clamped to 0"), FRunScoring::PizzaCondition(250.f, 100.f), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("Negative damage is clamped to 1"), FRunScoring::PizzaCondition(-5.f, 100.f), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("A zero max hull does not divide by zero"), FRunScoring::PizzaCondition(10.f, 0.f), 1.f, 0.0001f);
	return true;
}

RATING_TEST(FQuirkClock, "Test.Customer.Quirk.ClockWatcherDoublesTimeLeftAndHalvesCondition")
bool FQuirkClock::RunTest(const FString&)
{
	// T-103: Clock-Watcher time x2 AND condition x0.5 (was: condition unchanged). Full numbers: M3QuirkTests.cpp.
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::ClockWatcher));
	TestNearlyEqual(TEXT("Time x2"), S.Time, B.Time * 2.f, 0.01f);
	TestNearlyEqual(TEXT("Condition x0.5"), S.Condition, B.Condition * 0.5f, 0.01f);
	TestNearlyEqual(TEXT("Total = time + condition"), S.Total, S.Time + S.Condition, 0.01f);
	return true;
}

RATING_TEST(FQuirkCheapScore, "Test.Customer.Quirk.CheapskateDoesNotChangeTheScoreTerms")
bool FQuirkCheapScore::RunTest(const FString&)
{
	const FRunScoreTerms B = FRunScoring::ComputeScore(Base()), S = FRunScoring::ComputeScore(Base(ECustomerType::Cheapskate));
	TestNearlyEqual(TEXT("Total same"), S.Total, B.Total, 0.01f);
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
		TestEqual(*FString::Printf(TEXT("Score %.0f"), C.Score), FRunScoring::ComputeStars(C.Score, Th, ECustomerType::None), C.Stars);
	}
	return true;
}

RATING_TEST(FStarsPerTunnel, "Test.Stars.Thresholds.DifferentTunnelsCanHaveDifferentThresholds")
bool FStarsPerTunnel::RunTest(const FString&)
{
	const TArray<float> Easy = { 50.f, 100.f, 150.f, 200.f }, Hard = { 500.f, 900.f, 1300.f, 1700.f };
	TestEqual(TEXT("250 on the easy tunnel"), FRunScoring::ComputeStars(250.f, Easy, ECustomerType::None), 5);
	TestEqual(TEXT("250 on the hard tunnel"), FRunScoring::ComputeStars(250.f, Hard, ECustomerType::None), 1);
	return true;
}

RATING_TEST(FStarsCheap, "Test.Stars.Thresholds.CheapskateThresholdsAreTenPercentHarder")
bool FStarsCheap::RunTest(const FString&)
{
	// T-101: the Design Doc says 10 percent (Director decision T-095: a 435 bar becomes about 480); this was 20 percent in M2.
	const TArray<float> Th = { 100.f, 200.f, 300.f, 400.f };   // x1.1 = 110, 220, 330, 440 (cases stay 1 away from the bars: float rounding)
	struct { float Score; int32 Stars; } Cases[] = { { 105.f, 1 }, { 111.f, 2 }, { 219.f, 2 }, { 221.f, 3 }, { 329.f, 3 }, { 331.f, 4 }, { 439.f, 4 }, { 441.f, 5 } };
	for (const auto& C : Cases)
	{
		TestEqual(*FString::Printf(TEXT("Cheapskate, score %.0f"), C.Score), FRunScoring::ComputeStars(C.Score, Th, ECustomerType::Cheapskate), C.Stars);
	}
	for (ECustomerType Other : AllCustomers())
	{
		if (Other == ECustomerType::Cheapskate) { continue; }
		TestEqual(FString::Printf(TEXT("%s: 100 still earns 2 stars"), CustomerName(Other)), FRunScoring::ComputeStars(100.f, Th, Other), 2);
	}
	return true;
}

RATING_TEST(FStarsMonotonic, "Test.Stars.Thresholds.MoreScoreNeverEarnsFewerStarsAndADeliveryIsAtLeastOne")
bool FStarsMonotonic::RunTest(const FString&)
{
	const TArray<float> Th = { 120.f, 240.f, 360.f, 480.f };
	for (const ECustomerType C : AllCustomers())
	{
		int32 Prev = 0;
		for (int32 i = 0; i <= 80; ++i)
		{
			const float Score = i * 8.f;
			const int32 Stars = FRunScoring::ComputeStars(Score, Th, C);
			TestTrue(FString::Printf(TEXT("%s, score %.0f: %d stars, never fewer than %d"), CustomerName(C), Score, Stars, Prev), Stars >= Prev);
			TestTrue(TEXT("a delivery is 1 to 5 stars"), Stars >= 1 && Stars <= 5);
			Prev = Stars;
		}
	}
	return true;
}

RATING_TEST(FStarsFromTimeAndCondition, "Test.Stars.Thresholds.FasterAndCleanerNeverEarnsFewerStars")
bool FStarsFromTimeAndCondition::RunTest(const FString&)
{
	// Through the real score: the same thresholds, a grid of time left and pizza condition. Stars never fall when either goes up.
	const TArray<float> Th = { 100.f, 200.f, 300.f, 400.f };
	int32 Grid[9][6];
	for (int32 t = 0; t < 9; ++t)
	{
		for (int32 c = 0; c < 6; ++c)
		{
			Grid[t][c] = FRunScoring::ComputeStars(FRunScoring::ComputeScore(With(t * 3.f, c / 5.f)).Total, Th, ECustomerType::None);
		}
	}
	for (int32 t = 0; t < 9; ++t)
	{
		for (int32 c = 0; c < 6; ++c)
		{
			if (t > 0) { TestTrue(FString::Printf(TEXT("%d s, condition %.1f: more time never earns fewer stars"), t * 3, c / 5.f), Grid[t][c] >= Grid[t - 1][c]); }
			if (c > 0) { TestTrue(FString::Printf(TEXT("%d s, condition %.1f: a better pizza never earns fewer stars"), t * 3, c / 5.f), Grid[t][c] >= Grid[t][c - 1]); }
		}
	}
	TestTrue(TEXT("The best corner earns more stars than the worst"), Grid[8][5] > Grid[0][0]);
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
	TestEqual(TEXT("Easy"), FRunScoring::FareFor(ETunnelDifficulty::Easy), 40);   // M3 (T-099): per-tunnel fares 40 / 70 / 110
	TestEqual(TEXT("Medium"), FRunScoring::FareFor(ETunnelDifficulty::Medium), 70);
	TestEqual(TEXT("Hard"), FRunScoring::FareFor(ETunnelDifficulty::Hard), 110);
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

RATING_TEST(FCommentDelivered, "Test.Review.Comment.TypedCustomerPoolsMatchTheStarBand")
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
		TestTrue(*FString::Printf(TEXT("No customer type, %d stars: a pool exists (its ids are time and condition lines since round 7, see Test.Review.Pool.*)"), Stars),
			FRunScoring::GetCommentPool(ECustomerType::None, Stars, ERunFailReason::None).Num() > 0);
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
	FRunTagInput Delivered(float Left, float Condition)
	{
		FRunTagInput In;
		In.bDelivered = true; In.SecondsLeft = Left; In.TimerSec = 40.f; In.PizzaCondition = Condition;
		return In;
	}
	TArray<FName> Names(std::initializer_list<const TCHAR*> L)
	{
		TArray<FName> A;
		for (const TCHAR* S : L) { A.Add(FName(S)); }
		return A;
	}
}

RATING_TEST(FTagsDelivered, "Test.Review.Tags.AreDrivenByTimeAndPizzaConditionOnly")
bool FTagsDelivered::RunTest(const FString&)
{
	const FName Banned[] = { FName("UI_REVIEW_TAG_STYLISH"), FName("UI_REVIEW_TAG_RECKLESS"), FName("UI_REVIEW_TAG_NO_FLAIR"), FName("UI_REVIEW_TAG_COUSIN"), FName("UI_REVIEW_TAG_TRIGGER"),
		FName("UI_REVIEW_TAG_PEACEFUL"), FName("UI_REVIEW_TAG_ESCORT"), FName("UI_REVIEW_TAG_ARRESTED"), FName("UI_REVIEW_TAG_EXPLODED"), FName("UI_REVIEW_TAG_LATE") };
	for (const float Left : { 0.f, 3.f, 4.9f, 5.f, 10.f, 19.9f, 20.f, 30.f, 40.f })
	{
		for (const float Cond : { 0.f, 0.3f, 0.7f, 0.99f, 1.f })
		{
			const FString N = FString::Printf(TEXT("%.1f s left, condition %.2f"), Left, Cond);
			const TArray<FName> Got = FRunScoring::PickTags(Delivered(Left, Cond));
			TestTrue(*(N + TEXT(": 1 to 3 tags")), Got.Num() >= 1 && Got.Num() <= 3);
			for (int32 i = 0; i < Got.Num(); ++i)
			{
				TestTrue(*FString::Printf(TEXT("%s: %s has UI text"), *N, *Got[i].ToString()), Ui(*Got[i].ToString()) != Got[i].ToString());
				TestEqual(*FString::Printf(TEXT("%s: %s only once"), *N, *Got[i].ToString()), Got.Find(Got[i]), i);
				for (const FName& B : Banned) { TestFalse(*FString::Printf(TEXT("%s: %s is not a delivery tag (style, heat, civilian and fail tags are gone)"), *N, *Got[i].ToString()), Got[i] == B); }
			}
			TestTrue(*(N + TEXT(": the same input gives the same tags")), SameSet(Got, FRunScoring::PickTags(Delivered(Left, Cond))));
		}
	}
	// The time rules are unchanged: JUST_IN_TIME under 5 s left, FAST at half the timer (40 s here) or more.
	const FName JustInTime("UI_REVIEW_TAG_JUST_IN_TIME"), Fast("UI_REVIEW_TAG_FAST");
	TestTrue(TEXT("4.9 s left is just in time"), FRunScoring::PickTags(Delivered(4.9f, 0.7f)).Contains(JustInTime));
	TestFalse(TEXT("5.0 s left is not"), FRunScoring::PickTags(Delivered(5.f, 0.7f)).Contains(JustInTime));
	TestTrue(TEXT("Exactly half the timer is fast"), FRunScoring::PickTags(Delivered(20.f, 0.7f)).Contains(Fast));
	TestFalse(TEXT("Just under half is not"), FRunScoring::PickTags(Delivered(19.9f, 0.7f)).Contains(Fast));
	// The pizza matters: a perfect pizza and a ruined one do not read alike, at the same time left.
	for (const float Left : { 3.f, 10.f, 30.f })
	{
		TestFalse(FString::Printf(TEXT("%.0f s left: a perfect pizza and a ruined one get different tags"), Left), SameSet(FRunScoring::PickTags(Delivered(Left, 1.f)), FRunScoring::PickTags(Delivered(Left, 0.05f))));
	}
	// And the time matters at the same condition.
	TestFalse(TEXT("A perfect pizza at 30 s left and at 3 s left get different tags"), SameSet(FRunScoring::PickTags(Delivered(30.f, 1.f)), FRunScoring::PickTags(Delivered(3.f, 1.f))));
	return true;
}

RATING_TEST(FTagsFail, "Test.Review.Tags.AFailGetsExactlyTheFailTag")
bool FTagsFail::RunTest(const FString&)
{
	const struct { ERunFailReason R; const TCHAR* Tag; } Kinds[] = {
		{ ERunFailReason::BlownUp, TEXT("UI_REVIEW_TAG_EXPLODED") }, { ERunFailReason::Captured, TEXT("UI_REVIEW_TAG_ARRESTED") }, { ERunFailReason::OutOfTime, TEXT("UI_REVIEW_TAG_LATE") } };
	for (const auto& K : Kinds)
	{
		FRunTagInput In = Delivered(30.f, 1.f);
		In.bDelivered = false;
		In.FailReason = K.R;
		const TArray<FName> Got = FRunScoring::PickTags(In);
		TestTrue(*FString::Printf(TEXT("%s only (got [%s])"), K.Tag, *Join(Got)), SameSet(Got, Names({ K.Tag })));
		TestTrue(TEXT("The tag has UI text"), Ui(K.Tag) != FString(K.Tag));
	}
	return true;
}
