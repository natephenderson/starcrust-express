// T-059 (code task T-060): the rating system wired into a run: outcome terms, stars, fails, customers, driver rating, pay, review card data, HUD timer and
// review card, continue / retry, restart. API contract: RatingTestHelpers.h. Delivery is simulated with ATunnelTrack::NotifyRingCrossed(), as the drop ring does.

#include "Round7AHelpers.h"
using namespace RatingTest;
#include "EngineUtils.h"

namespace
{
	/** Plays the standard run for a customer and returns its outcome. */
	FTunnelRunOutcome StandardOutcome(ECustomerType C)
	{
		FRunRig R(C);
		if (!R.Valid()) { return FTunnelRunOutcome(); }
		R.Start();
		return R.PlayStandardRun();
	}

	/** A delivery after 1 s with the given thresholds and nothing else happening. */
	FTunnelRunOutcome CleanDelivery(const TArray<float>& Thresholds, ECustomerType C = ECustomerType::None, ETunnelDifficulty D = ETunnelDifficulty::Easy)
	{
		FRunRig R(C, 120000.f, D);
		if (!R.Valid()) { return FTunnelRunOutcome(); }
		R.T->StarThresholds = Thresholds;
		R.Start();
		R.W.Tick(1.f);
		return R.Deliver();
	}

	/** Thresholds that make a positive score land on exactly N stars. */
	TArray<float> ThresholdsFor(int32 Stars)
	{
		const float Big = 1.0e7f;
		TArray<float> T;
		for (int32 i = 2; i <= 5; ++i) { T.Add(i <= Stars ? 0.f : Big); }
		return T;
	}
}

// ---------------------------------------------------------------- score in the outcome

RATING_TEST(FRunTerms, "Test.Score.Run.DeliveryExposesTimeAndConditionTermsForTheReviewCard")
bool FRunTerms::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	R.PlaceAt(ETrafficType::Civilian, 16000.f);
	R.W.Tick(4.f);
	R.W.Tick(0.3f);
	const FTunnelRunOutcome O = R.Deliver();
	TestTrue(TEXT("Delivered"), O.bFinished && O.bDelivered && !O.bFailed);
	TestTrue(TEXT("The hull took the civilian hit (set up)"), O.HullLeft < 100.f && O.HullLeft > 0.f);
	TestTrue(TEXT("Seconds left is positive and below the timer"), O.SecondsRemaining > 0.f && O.SecondsRemaining < R.T->GetTimerSeconds());
	TestNearlyEqual(TEXT("Hull damage taken is what the hull lost"), O.HullDamageTaken, R.P->GetMaxHull() - O.HullLeft, 0.01f);
	TestNearlyEqual(TEXT("Pizza condition = 1 - damage / max hull"), O.PizzaCondition, 1.f - O.HullDamageTaken / R.P->GetMaxHull(), 0.0001f);
	TestNearlyEqual(TEXT("Time term = 6 x seconds left"), O.ScoreTime, 6.f * O.SecondsRemaining, 0.05f);
	TestNearlyEqual(TEXT("Condition term = 300 x condition"), O.ScoreCondition, 300.f * O.PizzaCondition, 0.05f);
	TestNearlyEqual(TEXT("Score is the sum and nothing else"), O.Score, O.ScoreTime + O.ScoreCondition, 0.05f);
	TestTrue(TEXT("Customer recorded"), O.CustomerType == ECustomerType::None);
	return true;
}

RATING_TEST(FRunWeightsLive, "Test.Score.Run.TunnelTuningIsReadLive")
bool FRunWeightsLive::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->ScoreTuning.TimePointsPerSec = 20.f;
	R.T->ScoreTuning.ConditionPoints = 100.f;
	R.Start();
	R.W.Tick(1.f);
	R.P->ApplyHullDamage(40.f);
	R.W.Tick(0.2f);
	const FTunnelRunOutcome O = R.Deliver();
	TestNearlyEqual(TEXT("20 per second"), O.ScoreTime, 20.f * O.SecondsRemaining, 0.05f);
	TestNearlyEqual(TEXT("100 for a perfect pizza, 0.6 of it left"), O.ScoreCondition, 60.f, 0.05f);
	return true;
}

RATING_TEST(FRunDamageIsTheOnlyConditionInput, "Test.Score.Run.PizzaConditionFollowsTheHullDamageTakenThisRun")
bool FRunDamageIsTheOnlyConditionInput::RunTest(const FString&)
{
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		TestNearlyEqual(TEXT("A fresh ship: condition 1"), R.P->GetPizzaCondition(), 1.f, 0.0001f);
		TestNearlyEqual(TEXT("and no damage taken"), R.P->GetHullDamageTaken(), 0.f, 0.0001f);
		TestTrue(TEXT("25 damage applies (set up)"), R.P->ApplyHullDamage(25.f));
		TestNearlyEqual(TEXT("Damage taken 25"), R.P->GetHullDamageTaken(), 25.f, 0.001f);
		TestNearlyEqual(TEXT("Condition 0.75"), R.P->GetPizzaCondition(), 0.75f, 0.0001f);
		TestFalse(TEXT("A second hit inside the invulnerability window is refused (set up)"), R.P->ApplyHullDamage(25.f));
		TestNearlyEqual(TEXT("A refused hit costs nothing: still 25"), R.P->GetHullDamageTaken(), 25.f, 0.001f);
		R.W.Tick(1.5f);
		TestTrue(TEXT("Past the window another 25 applies"), R.P->ApplyHullDamage(25.f));
		TestNearlyEqual(TEXT("Condition 0.5"), R.P->GetPizzaCondition(), 0.5f, 0.0001f);
		R.W.Tick(1.5f);
		TestTrue(TEXT("and a killing blow applies (set up)"), R.P->ApplyHullDamage(500.f));
		TestNearlyEqual(TEXT("Only what the hull had left counts: 100 taken"), R.P->GetHullDamageTaken(), 100.f, 0.001f);
		TestNearlyEqual(TEXT("Condition 0, never below"), R.P->GetPizzaCondition(), 0.f, 0.0001f);
	}
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Start();
		R.W.Tick(1.f);
		TestTrue(TEXT("30 damage (set up)"), R.P->ApplyHullDamage(30.f));
		R.T->RestartRun();
		TestNearlyEqual(TEXT("A restart clears the damage taken"), R.P->GetHullDamageTaken(), 0.f, 0.0001f);
		TestNearlyEqual(TEXT("and the condition is 1 again"), R.P->GetPizzaCondition(), 1.f, 0.0001f);
	}
	return true;
}

RATING_TEST(FRunScoreIsTheFormula, "Test.Score.Run.TheOutcomeScoreIsExactlyTimeLeftTimesSixPlusConditionTimesThreeHundred")
bool FRunScoreIsTheFormula::RunTest(const FString&)
{
	for (const float Damage : { 0.f, 10.f, 50.f, 90.f })
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const FTunnelRunOutcome O = R7A::DeliverAfter(R, Damage);
		const FString N = FString::Printf(TEXT("Damage %.0f"), Damage);
		TestTrue(*(N + TEXT(": delivered")), O.bDelivered);
		TestNearlyEqual(*(N + TEXT(": condition")), O.PizzaCondition, 1.f - Damage / 100.f, 0.0001f);
		TestNearlyEqual(*(N + TEXT(": score = 6 x left + 300 x condition")), O.Score, O.SecondsRemaining * 6.f + O.PizzaCondition * 300.f, 0.1f);
	}
	return true;
}

RATING_TEST(FRunScoreIgnoresStyleKillsAndCivilians, "Test.Score.Run.StyleKillsAndCivilianShipsDoNotMoveTheScore")
bool FRunScoreIgnoresStyleKillsAndCivilians::RunTest(const FString&)
{
	// Two identical runs (the same ticks, the same damage); the second one earns style, destroys a civilian, a cargo ship and debris with the laser call, and bags Warp charges.
	auto Play = [](bool bBusy)
	{
		FRunRig R;
		FTunnelRunOutcome Out;
		if (!R.Valid()) { return Out; }
		R.Start();
		ATrafficObject* Civ = R.PlaceAt(ETrafficType::Civilian, 40000.f);
		ATrafficObject* Cargo = R.PlaceAt(ETrafficType::Cargo, 50000.f, ETunnelLane::Left);
		ATrafficObject* Debris = R.PlaceAt(ETrafficType::SmallDebris, 60000.f, ETunnelLane::Right);
		R.W.Tick(1.f);
		if (bBusy)
		{
			R.P->StyleDrive->DebugPerfectDodge();
			R.P->StyleDrive->DebugPerfectParry();
			R.P->StyleDrive->AddStyleCharge(100.f);
			R7A::Kill(Civ);
			R7A::Kill(Cargo);
			R7A::Kill(Debris);
		}
		R.W.Tick(1.f);
		R.P->ApplyHullDamage(20.f);
		R.W.Tick(1.f);
		return R.Deliver();
	};
	const FTunnelRunOutcome Quiet = Play(false), Busy = Play(true);
	if (!TestTrue(TEXT("Both delivered (set up)"), Quiet.bDelivered && Busy.bDelivered)) { return false; }
	TestNearlyEqual(TEXT("The same time left (set up)"), Busy.SecondsRemaining, Quiet.SecondsRemaining, 0.05f);
	TestNearlyEqual(TEXT("The same condition"), Busy.PizzaCondition, Quiet.PizzaCondition, 0.0001f);
	TestNearlyEqual(TEXT("The same score: kills and style neither add nor cost anything"), Busy.Score, Quiet.Score, 0.05f);
	TestEqual(TEXT("The same stars"), Busy.Stars, Quiet.Stars);
	return true;
}

// ---------------------------------------------------------------- stars

RATING_TEST(FRunStarsFromThresholds, "Test.Stars.Run.TheTunnelThresholdsDecideTheStars")
bool FRunStarsFromThresholds::RunTest(const FString&)
{
	for (int32 Stars = 1; Stars <= 5; ++Stars)
	{
		const FTunnelRunOutcome O = CleanDelivery(ThresholdsFor(Stars));
		TestTrue(*FString::Printf(TEXT("%d: delivered"), Stars), O.bDelivered);
		TestEqual(*FString::Printf(TEXT("Thresholds for %d stars"), Stars), O.Stars, Stars);
	}
	return true;
}

RATING_TEST(FRunCheapskateThresholds, "Test.Stars.Run.CheapskateNeedsTwentyPercentMore")
bool FRunCheapskateThresholds::RunTest(const FString&)
{
	// A clean run after 1 s scores about 6 x (timer - 1) + 300. The top threshold sits 6 below that (5 stars for anyone), x1.2 puts it far above.
	FRunRig Probe;
	if (!TestTrue(TEXT("Rig"), Probe.Valid())) { return false; }
	const float Top = 6.f * (Probe.T->GetTimerSeconds() - 2.f) + 300.f;
	const TArray<float> Th = { 10.f, 20.f, 30.f, Top };
	const FTunnelRunOutcome Plain = CleanDelivery(Th);
	if (!TestTrue(TEXT("The plain customer reaches the top threshold (set up)"), Plain.Score >= Top)) { return false; }
	TestEqual(TEXT("Plain: 5 stars"), Plain.Stars, 5);
	const FTunnelRunOutcome Cheap = CleanDelivery(Th, ECustomerType::Cheapskate);
	TestTrue(TEXT("Cheapskate: below the raised 5-star bar (set up)"), Cheap.Score < Top * 1.2f);
	TestEqual(TEXT("Cheapskate: 4 stars"), Cheap.Stars, 4);
	return true;
}

RATING_TEST(FRunFails, "Test.Stars.Run.AFailIsZeroStarsWithNoScorePayoutOrTipForEveryCustomer")
bool FRunFails::RunTest(const FString&)
{
	for (ECustomerType C : AllCustomers())
	{
		for (ERunFailReason Reason : { ERunFailReason::BlownUp, ERunFailReason::Captured, ERunFailReason::OutOfTime })
		{
			FRunRig R(C);
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			R.T->StarThresholds = ThresholdsFor(5);
			R.Start();
			R.W.Tick(1.f);
			R.T->FailRun(Reason);
			const FTunnelRunOutcome& O = R.T->GetRunOutcome();
			const FString N = FString::Printf(TEXT("%s, reason %d"), CustomerName(C), (int32)Reason);
			TestTrue(*(N + TEXT(": failed")), O.bFailed && !O.bDelivered);
			TestEqual(*(N + TEXT(": 0 stars, not delivered")), O.Stars, 0);
			TestNearlyEqual(*(N + TEXT(": no score")), O.Score, 0.f, 0.001f);
			TestEqual(*(N + TEXT(": no payout")), O.Payout, 0);
			TestEqual(*(N + TEXT(": no fare")), O.Fare, 0);
			TestEqual(*(N + TEXT(": no tip")), O.Tip, 0);
			TestEqual(*(N + TEXT(": no Cheddar")), FDriverProfile::Get().GetCheddar(), 0);
			TestEqual(*(N + TEXT(": the 1-star review counts")), FDriverProfile::Get().GetReviewStars().Last(), 1);
			TestEqual(*(N + TEXT(": six reviews")), FDriverProfile::Get().GetReviewStars().Num(), 6);
			// A later delivery changes nothing.
			R.T->NotifyRingCrossed();
			TestEqual(*(N + TEXT(": still 0 stars")), R.T->GetRunOutcome().Stars, 0);
			TestEqual(*(N + TEXT(": still six reviews")), FDriverProfile::Get().GetReviewStars().Num(), 6);
		}
	}
	return true;
}

RATING_TEST(FRunOneStarDelivery, "Test.Stars.Run.ADeliveredOneStarRunStillPaysTheFare")
bool FRunOneStarDelivery::RunTest(const FString&)
{
	const FTunnelRunOutcome O = CleanDelivery(ThresholdsFor(1));
	TestEqual(TEXT("1 star"), O.Stars, 1);
	TestEqual(TEXT("Fare 100, no tip, rating 3.0 pays x1.0"), O.Payout, 100);
	TestEqual(TEXT("Tip 0"), O.Tip, 0);
	return true;
}

// ---------------------------------------------------------------- customers

RATING_TEST(FRunQuirks, "Test.Customer.Run.EveryTypeAppliesItsQuirkToTheRunTerms")
bool FRunQuirks::RunTest(const FString&)
{
	for (ECustomerType C : AllCustomers())
	{
		const FTunnelRunOutcome O = StandardOutcome(C);
		const FString N = CustomerName(C);
		if (!TestTrue(*(N + TEXT(": delivered")), O.bDelivered)) { continue; }
		TestTrue(*(N + TEXT(": customer on the outcome")), O.CustomerType == C);
		FRunScoreInput In;
		In.SecondsLeft = O.SecondsRemaining; In.PizzaCondition = O.PizzaCondition; In.Customer = C;
		const FRunScoreTerms E = FRunScoring::ComputeScore(In);
		TestNearlyEqual(*(N + TEXT(": time term")), O.ScoreTime, E.Time, 0.05f);
		TestNearlyEqual(*(N + TEXT(": condition term")), O.ScoreCondition, E.Condition, 0.05f);
		TestNearlyEqual(*(N + TEXT(": score")), O.Score, E.Total, 0.1f);
	}
	return true;
}

RATING_TEST(FRunHermitTimer, "Test.Customer.Run.SleepyHermitGetsTenExtraSecondsOnTheTimer")
bool FRunHermitTimer::RunTest(const FString&)
{
	FRunRig Plain, Hermit(ECustomerType::SleepyHermit);
	if (!TestTrue(TEXT("Rigs"), Plain.Valid() && Hermit.Valid())) { return false; }
	UDeliveryOrder* A = Plain.Start();
	UDeliveryOrder* B = Hermit.Start();
	if (!TestTrue(TEXT("Orders"), A && B)) { return false; }
	TestNearlyEqual(TEXT("+10 s"), B->GetTimerSec(), A->GetTimerSec() + 10.f, 0.01f);
	TestNearlyEqual(TEXT("Full remaining at the start"), B->GetRemaining(), B->GetTimerSec(), 0.01f);
	Hermit.T->RestartRun();
	TestNearlyEqual(TEXT("Still +10 s after a restart"), Hermit.T->GetActiveOrder()->GetTimerSec(), A->GetTimerSec() + 10.f, 0.01f);
	return true;
}

RATING_TEST(FRunNoQuirkTimer, "Test.Customer.Run.OtherCustomersKeepThePlainTimer")
bool FRunNoQuirkTimer::RunTest(const FString&)
{
	FRunRig Plain;
	if (!TestTrue(TEXT("Rig"), Plain.Valid())) { return false; }
	const float Base = Plain.Start()->GetTimerSec();
	TestNearlyEqual(TEXT("Par + grace"), Base, Plain.T->GetTimerSeconds(), 0.01f);
	for (ECustomerType C : AllCustomers())
	{
		if (C == ECustomerType::SleepyHermit) { continue; }
		FRunRig R(C);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		TestNearlyEqual(*FString::Printf(TEXT("%s: plain timer"), CustomerName(C)), R.Start()->GetTimerSec(), Base, 0.01f);
	}
	return true;
}

// ---------------------------------------------------------------- pay and driver rating

RATING_TEST(FRunPayRatingBefore, "Test.Pay.Run.UsesTheRatingBeforeThisReviewAndAddsCheddar")
bool FRunPayRatingBefore::RunTest(const FString&)
{
	FRunRig R(ECustomerType::None, 120000.f, ETunnelDifficulty::Medium);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StarThresholds = ThresholdsFor(5);
	for (int32 i = 0; i < 5; ++i) { FDriverProfile::Get().AddReview(5); }   // rating 4.0
	R.Start();
	R.W.Tick(1.f);
	const FTunnelRunOutcome O = R.Deliver();
	TestEqual(TEXT("5 stars"), O.Stars, 5);
	TestNearlyEqual(TEXT("Rating before"), O.RatingBefore, 4.f, 0.0001f);
	TestNearlyEqual(TEXT("Rating after: (40 + 5) / 11"), O.RatingAfter, 45.f / 11.f, 0.001f);
	TestNearlyEqual(TEXT("The profile holds the new rating"), FDriverProfile::Get().GetRating(), O.RatingAfter, 0.0001f);
	TestEqual(TEXT("Medium fare 200"), O.Fare, 200);
	TestEqual(TEXT("5 stars tips 100 percent"), O.Tip, 200);
	TestNearlyEqual(TEXT("Multiplier from the rating before: 1.2"), O.PayMultiplier, 1.2f, 0.0001f);
	TestEqual(TEXT("Pay = 400 x 1.2"), O.Payout, 480);
	TestEqual(TEXT("Cheddar goes up by the pay"), FDriverProfile::Get().GetCheddar(), 480);
	return true;
}

RATING_TEST(FRunPayOnce, "Test.Pay.Run.OneReviewAndOnePaymentPerRunEvenIfDeliveredTwiceOrRestarted")
bool FRunPayOnce::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StarThresholds = ThresholdsFor(3);
	R.Start();
	R.W.Tick(1.f);
	const FTunnelRunOutcome O = R.Deliver();
	const int32 Cheddar = FDriverProfile::Get().GetCheddar();
	TestEqual(TEXT("Paid"), Cheddar, O.Payout);
	TestEqual(TEXT("One review added"), FDriverProfile::Get().GetReviewStars().Num(), 6);
	R.Deliver();
	TestEqual(TEXT("A second crossing pays nothing more"), FDriverProfile::Get().GetCheddar(), Cheddar);
	TestEqual(TEXT("Nor adds a review"), FDriverProfile::Get().GetReviewStars().Num(), 6);
	R.T->RestartRun();
	TestEqual(TEXT("A restart pays nothing"), FDriverProfile::Get().GetCheddar(), Cheddar);
	TestEqual(TEXT("A restart adds no review"), FDriverProfile::Get().GetReviewStars().Num(), 6);
	return true;
}

RATING_TEST(FRunPayStars, "Test.Pay.Run.TipFollowsTheStarsAtFirstRating")
bool FRunPayStars::RunTest(const FString&)
{
	const int32 Expect[6] = { 0, 100, 110, 130, 160, 200 };   // Easy fare 100, rating 3.0 (x1.0), tip 0 / 10 / 30 / 60 / 100 percent
	for (int32 Stars = 1; Stars <= 5; ++Stars)
	{
		const FTunnelRunOutcome O = CleanDelivery(ThresholdsFor(Stars));
		TestEqual(*FString::Printf(TEXT("%d stars"), Stars), O.Payout, Expect[Stars]);
	}
	return true;
}

RATING_TEST(FRunPayFare, "Test.Pay.Run.FareFollowsTheTunnelDifficulty")
bool FRunPayFare::RunTest(const FString&)
{
	const struct { ETunnelDifficulty D; int32 Fare; } Cases[] = { { ETunnelDifficulty::Easy, 100 }, { ETunnelDifficulty::Medium, 200 }, { ETunnelDifficulty::Hard, 400 } };
	for (const auto& C : Cases)
	{
		const FTunnelRunOutcome O = CleanDelivery(ThresholdsFor(1), ECustomerType::None, C.D);
		TestEqual(*FString::Printf(TEXT("Fare %d"), C.Fare), O.Fare, C.Fare);
		TestEqual(*FString::Printf(TEXT("1 star at rating 3.0 pays the fare (%d)"), C.Fare), O.Payout, C.Fare);
	}
	return true;
}

RATING_TEST(FRunRatingMoves, "Test.Rating.Run.EachRunMovesTheDriverRating")
bool FRunRatingMoves::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StarThresholds = ThresholdsFor(5);
	R.Start();
	R.W.Tick(1.f);
	R.Deliver();
	TestNearlyEqual(TEXT("(15 + 5) / 6"), FDriverProfile::Get().GetRating(), 20.f / 6.f, 0.001f);
	R.T->RestartRun();
	R.W.Tick(1.f);
	R.T->FailRun(ERunFailReason::BlownUp);
	TestNearlyEqual(TEXT("A fail adds a 1: (20 + 1) / 7"), FDriverProfile::Get().GetRating(), 21.f / 7.f, 0.001f);
	return true;
}

// ---------------------------------------------------------------- review card data

RATING_TEST(FRunCard, "Test.Review.Run.CardHasStarsCustomerCommentAndTags")
bool FRunCard::RunTest(const FString&)
{
	for (ECustomerType C : AllCustomers())
	{
		for (int32 Mode = 0; Mode < 2; ++Mode)
		{
			FRunRig R(C);
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			R.T->StarThresholds = ThresholdsFor(4);
			R.Start();
			R.W.Tick(1.f);
			if (Mode == 1) { R.T->FailRun(ERunFailReason::OutOfTime); } else { R.Deliver(); }
			const FTunnelRunOutcome& O = R.T->GetRunOutcome();
			const FString N = FString::Printf(TEXT("%s, %s"), CustomerName(C), Mode ? TEXT("fail") : TEXT("delivery"));
			const int32 WantStars = Mode ? 0 : 4;   // a fail is 0 stars (T-091)
			TestEqual(*(N + TEXT(": stars")), O.Stars, WantStars);
			if (Mode == 1 || C != ECustomerType::None)
			{
				TestTrue(*(N + TEXT(": comment is from the pool")), FRunScoring::GetCommentPool(C, Mode ? 1 : O.Stars, Mode ? ERunFailReason::OutOfTime : ERunFailReason::None).Contains(O.CommentId));
			}
			else
			{
				const float Timer = R.T->GetActiveOrder()->GetTimerSec();
				const TArray<FName> TimePool = FRunScoring::GetTimePool(FRunScoring::TimeBand(O.SecondsRemaining, Timer));
				const TArray<FName> CondPool = FRunScoring::GetConditionPool(FRunScoring::ConditionBand(O.PizzaCondition));
				TestTrue(*(N + TEXT(": the generic comment is from the time or the condition pool")), TimePool.Contains(O.CommentId) || CondPool.Contains(O.CommentId));
			}
			TestEqual(*(N + TEXT(": comment text")), O.CommentText, FRunScoring::GetCommentText(O.CommentId));
			TestFalse(*(N + TEXT(": comment text not empty")), O.CommentText.IsEmpty());
			TestTrue(*(N + TEXT(": 1 to 3 tags")), O.Tags.Num() >= 1 && O.Tags.Num() <= 3);
			FRunTagInput In;
			In.bDelivered = !Mode; In.FailReason = Mode ? ERunFailReason::OutOfTime : ERunFailReason::None;
			In.SecondsLeft = O.SecondsRemaining; In.TimerSec = R.T->GetActiveOrder()->GetTimerSec(); In.PizzaCondition = O.PizzaCondition;
			const TArray<FName> Want = FRunScoring::PickTags(In);
			TestTrue(*FString::Printf(TEXT("%s: tags [%s] follow the rules [%s]"), *N, *Join(O.Tags), *Join(Want)), SameSet(O.Tags, Want));
		}
	}
	return true;
}

RATING_TEST(FRunCardTagsShowWhatHappened, "Test.Review.Run.TagsReflectTheRun")
bool FRunCardTagsShowWhatHappened::RunTest(const FString&)
{
	FTunnelRunOutcome Dented, Untouched;
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Start();
		R.W.Tick(1.f);
		R.P->ApplyHullDamage(80.f);
		R.W.Tick(0.2f);
		Dented = R.Deliver();
	}
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Start();
		R.W.Tick(1.f);
		R.W.Tick(0.2f);
		Untouched = R.Deliver();
		TestTrue(TEXT("Nearly all the time left: Fast"), Untouched.Tags.Contains(FName("UI_REVIEW_TAG_FAST")));
	}
	TestFalse(TEXT("A dented run and an untouched one at the same time get different tags"), SameSet(Dented.Tags, Untouched.Tags));
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Start();
		R.P->ApplyHullDamage(10.f);
		R.W.Tick(1.f);
		R.T->FailRun(ERunFailReason::BlownUp);
		TestTrue(TEXT("Blown up: Exploded only"), SameSet(R.T->GetRunOutcome().Tags, { FName("UI_REVIEW_TAG_EXPLODED") }));
	}
	return true;
}

// ---------------------------------------------------------------- restart

RATING_TEST(FRestartResetsTerms, "Test.Run.Restart.ResetsTheRunScoreTerms")
bool FRestartResetsTerms::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	R.PlaceAt(ETrafficType::Civilian, 16000.f);
	R.W.Tick(4.f);
	TestTrue(TEXT("The ship took damage (set up)"), R.P->GetHullDamageTaken() > 0.f);
	R.P->StyleDrive->AddStyleCharge(100.f);
	R.W.Tick(0.2f);
	R.T->RestartRun();
	TestNearlyEqual(TEXT("Style earned 0"), R.P->StyleDrive->GetStyleEarned(), 0.f, 0.001f);
	TestFalse(TEXT("Outcome cleared"), R.T->GetRunOutcome().bFinished);
	R.W.Tick(1.f);
	const FTunnelRunOutcome O = R.Deliver();
	TestNearlyEqual(TEXT("No damage carried over: the pizza is untouched"), O.PizzaCondition, 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Hull back to full"), O.HullLeft, 100.f, 0.01f);
	TestNearlyEqual(TEXT("Condition term 300"), O.ScoreCondition, 300.f, 0.01f);
	return true;
}

RATING_TEST(FRestartCancelsWarp, "Test.Run.Restart.CancelsAWarpInProgressAndClearsTheEarnedStyle")
bool FRestartCancelsWarp::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	R.P->StyleDrive->AddStyleCharge(100.f);
	if (!TestTrue(TEXT("Warp fired"), R.P->StyleDrive->FireWarp())) { return false; }
	R.W.Tick(0.2f);
	TestTrue(TEXT("The warp runs (set up)"), R.P->StyleDrive->IsWarpActive());
	R.T->RestartRun();
	TestFalse(TEXT("The warp ended at once"), R.P->StyleDrive->IsWarpActive());
	TestFalse(TEXT("Steering is not locked"), R.P->StyleDrive->IsSteeringLocked());
	TestFalse(TEXT("The ship is not invulnerable"), R.P->StyleDrive->GrantsInvulnerability());
	TestNearlyEqual(TEXT("Earned style reset"), R.P->StyleDrive->GetStyleEarned(), 0.f, 0.001f);
	R.W.Tick(2.f);
	TestTrue(TEXT("The ship did not jump on after the restart"), R.T->GetClosestDistanceAlongTunnel(R.P->GetActorLocation()) < 45000.f);   // T-071: 2 s of cruise is 22000; a warp (800 m) would be past 80000
	return true;
}

// ---------------------------------------------------------------- HUD timer

RATING_TEST(FHudTimerCounts, "Test.Hud.Timer.ShowsTheTimeLeftFromStartRunCountingDown")
bool FHudTimerCounts::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("No timer before StartRun"), Hud->GetHudData().bTunnelTimerActive);
	UDeliveryOrder* O = R.Start();
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Active after StartRun"), Hud->GetHudData().bTunnelTimerActive);
	TestNearlyEqual(TEXT("Full time at the start"), Hud->GetHudData().TunnelTimerSec, O->GetTimerSec(), 0.1f);
	TestEqual(TEXT("Label"), Hud->GetHudData().TunnelTimerLabel, Ui(TEXT("UI_HUD_TIMER")));
	R.W.Tick(5.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("5 s later"), Hud->GetHudData().TunnelTimerSec, O->GetTimerSec() - 5.f, 0.15f);
	TestNearlyEqual(TEXT("Matches the order"), Hud->GetHudData().TunnelTimerSec, O->GetRemaining(), 0.05f);
	return true;
}

RATING_TEST(FHudTimerLow, "Test.Hud.Timer.WarnsAtOrUnderTheLowTimeThreshold")
bool FHudTimerLow::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	TestTrue(TEXT("Default threshold is positive"), R.T->LowTimeWarnSec > 0.f);
	UDeliveryOrder* O = R.Start();
	R.T->LowTimeWarnSec = O->GetTimerSec() - 6.f;   // warns once 6 s have run
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("No warning at the start"), Hud->GetHudData().bTunnelTimerLow);
	TestTrue(TEXT("No warning text"), Hud->GetHudData().TunnelTimerLowText.IsEmpty());
	R.W.Tick(4.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("Still above the threshold at 4 s"), Hud->GetHudData().bTunnelTimerLow);
	R.W.Tick(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Warning under the threshold at 7 s"), Hud->GetHudData().bTunnelTimerLow);
	TestEqual(TEXT("Warning text"), Hud->GetHudData().TunnelTimerLowText, Ui(TEXT("UI_HUD_TIMER_LOW")));
	TestFalse(TEXT("The text is a real string"), Hud->GetHudData().TunnelTimerLowText == TEXT("UI_HUD_TIMER_LOW"));
	return true;
}

RATING_TEST(FHudTimerFreezes, "Test.Hud.Timer.FreezesOnDeliveryAndOnFail")
bool FHudTimerFreezes::RunTest(const FString&)
{
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
		if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
		R.Start();
		R.W.Tick(2.f);
		const TCHAR* N = Mode == 0 ? TEXT("delivery") : (Mode == 1 ? TEXT("blown up") : TEXT("out of time"));
		if (Mode == 0) { R.Deliver(); } else { R.T->FailRun(Mode == 1 ? ERunFailReason::BlownUp : ERunFailReason::OutOfTime); }
		Hud->UpdateHudData(R.P, nullptr);
		const float Frozen = Hud->GetHudData().TunnelTimerSec;
		TestTrue(*FString::Printf(TEXT("%s: still shown"), N), Hud->GetHudData().bTunnelTimerActive);
		TestNearlyEqual(*FString::Printf(TEXT("%s: shows the outcome's time"), N), Frozen, R.T->GetRunOutcome().SecondsRemaining, 0.05f);
		TestTrue(*FString::Printf(TEXT("%s: not negative"), N), Frozen >= 0.f);
		R.W.Tick(3.f);
		Hud->UpdateHudData(R.P, nullptr);
		TestNearlyEqual(*FString::Printf(TEXT("%s: frozen 3 s later"), N), Hud->GetHudData().TunnelTimerSec, Frozen, 0.001f);
		TestFalse(*FString::Printf(TEXT("%s: no low warning once ended"), N), Hud->GetHudData().bTunnelTimerLow);
	}
	return true;
}

RATING_TEST(FHudTimerRestart, "Test.Hud.Timer.RestartRunsItAgainFromFull")
bool FHudTimerRestart::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	R.Start();
	R.W.Tick(3.f);
	R.T->FailRun(ERunFailReason::BlownUp);
	R.T->RestartRun();
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("Full again"), Hud->GetHudData().TunnelTimerSec, R.T->GetActiveOrder()->GetTimerSec(), 0.1f);
	R.W.Tick(1.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Counting down again"), Hud->GetHudData().TunnelTimerSec < R.T->GetActiveOrder()->GetTimerSec() - 0.8f);
	return true;
}

// ---------------------------------------------------------------- HUD review card

RATING_TEST(FHudReviewDelivered, "Test.Hud.Review.ShowsTheCardAfterADelivery")
bool FHudReviewDelivered::RunTest(const FString&)
{
	for (ECustomerType C : AllCustomers())
	{
		FRunRig R(C);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
		if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
		R.Start();
		R.W.Tick(1.f);
		Hud->UpdateHudData(R.P, nullptr);
		TestFalse(TEXT("No card while flying"), Hud->GetHudData().bReviewShown);
		R.Deliver();
		Hud->UpdateHudData(R.P, nullptr);
		const FCrustBucketHudData& D = Hud->GetHudData();
		const FTunnelRunOutcome& O = R.T->GetRunOutcome();
		const FString N = CustomerName(C);
		TestTrue(*(N + TEXT(": card shown")), D.bReviewShown);
		TestEqual(*(N + TEXT(": stars")), D.ReviewStars, O.Stars);
		TestNearlyEqual(*(N + TEXT(": score")), D.ReviewScore, O.Score, 0.01f);
		TestEqual(*(N + TEXT(": payout")), D.ReviewPayout, O.Payout);
		TestEqual(*(N + TEXT(": comment")), D.ReviewComment, O.CommentText);
		TestEqual(*(N + TEXT(": customer name")), D.ReviewCustomerName, C == ECustomerType::None ? FString() : Ui(CustomerUiId(C)));
		TestEqual(*(N + TEXT(": tag count")), D.ReviewTags.Num(), O.Tags.Num());
		for (int32 i = 0; i < O.Tags.Num() && i < D.ReviewTags.Num(); ++i) { TestEqual(*(N + TEXT(": tag text")), D.ReviewTags[i], Ui(*O.Tags[i].ToString())); }
		TestEqual(*(N + TEXT(": Continue text")), D.ReviewContinueText, Ui(TEXT("UI_REVIEW_CONTINUE")));
		TestFalse(*(N + TEXT(": Continue is a real string")), D.ReviewContinueText.IsEmpty() || D.ReviewContinueText == TEXT("UI_REVIEW_CONTINUE"));
	}
	return true;
}

RATING_TEST(FHudReviewFail, "Test.Hud.Review.ShowsAZeroStarCardOnAFailWithoutContinue")
bool FHudReviewFail::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	R.Start();
	R.W.Tick(1.f);
	R.T->FailRun(ERunFailReason::BlownUp);
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("Card shown"), D.bReviewShown);
	TestEqual(TEXT("0 stars, not delivered"), D.ReviewStars, 0);
	TestEqual(TEXT("Pays 0"), D.ReviewPayout, 0);
	TestFalse(TEXT("A comment"), D.ReviewComment.IsEmpty());
	TestTrue(TEXT("No Continue on a fail"), D.ReviewContinueText.IsEmpty());
	TestFalse(TEXT("The Retry text is still there"), D.FailRetryText.IsEmpty());
	R.T->RestartRun();
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("The card is gone after a restart"), Hud->GetHudData().bReviewShown);
	return true;
}

// ---------------------------------------------------------------- continue and retry

namespace
{
	const FKey& ContinueKey(int32 I) { return I == 0 ? EKeys::Enter : EKeys::Gamepad_FaceButton_Bottom; }
	const FKey& RetryKey2(int32 I) { return I == 0 ? EKeys::BackSpace : EKeys::Gamepad_Special_Left; }
	void Tap(FRunRig& R, const FKey& K)
	{
		R.W.Press(K);
		R.W.Tick(2.f / 60.f);
		R.W.Release(K);
		R.W.Tick(2.f / 60.f);
	}
}

RATING_TEST(FContinueDirect, "Test.Review.Continue.RestartsTheTunnelAfterADeliveryOnly")
bool FContinueDirect::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	R.W.Tick(2.f);
	R.P->ApplyHullDamage(30.f);
	R.T->ContinueRun();
	TestTrue(TEXT("Mid-run Continue does nothing: hull still 70"), FMath::IsNearlyEqual(R.P->GetHull(), 70.f));
	R.Deliver();
	TestTrue(TEXT("Delivered"), R.T->GetRunOutcome().bDelivered);
	const int32 Reviews = FDriverProfile::Get().GetReviewStars().Num();
	R.T->ContinueRun();
	TestFalse(TEXT("The outcome is cleared"), R.T->GetRunOutcome().bFinished);
	TestEqual(TEXT("Hull full"), R.P->GetHull(), 100.f);
	TestTrue(TEXT("A fresh order"), R.T->GetActiveOrder() && !R.T->GetActiveOrder()->IsComplete());
	TestEqual(TEXT("No extra review"), FDriverProfile::Get().GetReviewStars().Num(), Reviews);
	// After a fail Continue does nothing.
	R.W.Tick(1.f);
	R.T->FailRun(ERunFailReason::BlownUp);
	R.T->ContinueRun();
	TestTrue(TEXT("Still failed"), R.T->IsRunFailed());
	return true;
}

RATING_TEST(FContinueKeys, "Test.Review.Continue.EnterAndTheAButtonContinueAfterADelivery")
bool FContinueKeys::RunTest(const FString&)
{
	for (int32 K = 0; K < 2; ++K)
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const FString N = K == 0 ? TEXT("Enter") : TEXT("A button");
		R.Start();
		R.W.Tick(2.f);
		R.P->ApplyHullDamage(30.f);
		Tap(R, ContinueKey(K));
		if (K == 0) { TestTrue(*(N + TEXT(": mid-run it does nothing")), FMath::IsNearlyEqual(R.P->GetHull(), 70.f)); }
		R.Deliver();
		TestTrue(*(N + TEXT(": delivered")), R.T->GetRunOutcome().bDelivered);
		Tap(R, ContinueKey(K));
		TestFalse(*(N + TEXT(": the run restarted")), R.T->GetRunOutcome().bFinished);
		TestTrue(*(N + TEXT(": hull full")), FMath::IsNearlyEqual(R.P->GetHull(), 100.f));
		TestTrue(*(N + TEXT(": back near the start")), R.T->GetClosestDistanceAlongTunnel(R.P->GetActorLocation()) < 3000.f);
	}
	return true;
}

RATING_TEST(FRetryAfterDelivery, "Test.Review.Retry.BackspaceAndBackRestartAfterADelivery")
bool FRetryAfterDelivery::RunTest(const FString&)
{
	for (int32 K = 0; K < 2; ++K)
	{
		FRunRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const FString N = K == 0 ? TEXT("Backspace") : TEXT("Back");
		R.Start();
		R.W.Tick(2.f);
		R.Deliver();
		const int32 Cheddar = FDriverProfile::Get().GetCheddar();
		Tap(R, RetryKey2(K));
		TestFalse(*(N + TEXT(": the run restarted")), R.T->GetRunOutcome().bFinished);
		TestTrue(*(N + TEXT(": a fresh order")), R.T->GetActiveOrder() && !R.T->GetActiveOrder()->IsComplete());
		TestEqual(*(N + TEXT(": the retry pays nothing more")), FDriverProfile::Get().GetCheddar(), Cheddar);
		TestTrue(*(N + TEXT(": the ring can deliver again")), R.T->GetDropRing() && !R.T->GetDropRing()->IsDelivered());
	}
	return true;
}
