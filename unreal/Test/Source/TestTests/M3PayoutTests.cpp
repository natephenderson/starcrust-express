// T-099 (code task T-100): payout (Design Doc: Payout and driver rating (M3)). Pure formula tests, then the same rules through a run. API contract: M3Helpers.h.

#include "M3Helpers.h"
using namespace M3;

// ---------------------------------------------------------------- pure formula

M3_TEST(FM3Fares, "Test.Pay.Formula.FaresAre40And70And110PerTunnel")
bool FM3Fares::RunTest(const FString&)
{
	TestEqual(TEXT("Cheddar Reach Run (Easy)"), FRunScoring::FareFor(ETunnelDifficulty::Easy), 40);
	TestEqual(TEXT("Sauce Nebula Bypass (Medium)"), FRunScoring::FareFor(ETunnelDifficulty::Medium), 70);
	TestEqual(TEXT("Pepperoni Rings Loop (Hard)"), FRunScoring::FareFor(ETunnelDifficulty::Hard), 110);
	TestTrue(TEXT("Easy is the Cheddar Reach Run"), FMetaRules::TunnelFor(ETunnelDifficulty::Easy) == ETunnelId::CheddarReachRun);
	TestTrue(TEXT("Medium is the Sauce Nebula Bypass"), FMetaRules::TunnelFor(ETunnelDifficulty::Medium) == ETunnelId::SauceNebulaBypass);
	TestTrue(TEXT("Hard is the Pepperoni Rings Loop"), FMetaRules::TunnelFor(ETunnelDifficulty::Hard) == ETunnelId::PepperoniRingsLoop);
	return true;
}

M3_TEST(FM3TipShares, "Test.Pay.Formula.TipShareByStarsIs100And60And30And10And0Percent")
bool FM3TipShares::RunTest(const FString&)
{
	const struct { int32 Stars; float Share; } Rows[] = { { 5, 1.0f }, { 4, 0.6f }, { 3, 0.3f }, { 2, 0.1f }, { 1, 0.f } };
	for (const auto& Row : Rows)
	{
		TestNearlyEqual(*FString::Printf(TEXT("%d stars"), Row.Stars), FRunScoring::TipShare(Row.Stars), Row.Share, 0.0001f);
	}
	return true;
}

M3_TEST(FM3Multiplier, "Test.Pay.Formula.RatingMultiplierRunsFrom0Point6To1Point4AndIsClamped")
bool FM3Multiplier::RunTest(const FString&)
{
	const struct { float Rating; float Mult; } Rows[] = {
		{ 1.f, 0.6f }, { 2.f, 0.8f }, { 3.f, 1.0f }, { 3.4f, 1.08f }, { 4.f, 1.2f }, { 3.75f, 1.15f }, { 5.f, 1.4f },
		{ 0.f, 0.6f }, { -2.f, 0.6f }, { 6.f, 1.4f }, { 9.f, 1.4f } };
	for (const auto& Row : Rows)
	{
		TestNearlyEqual(*FString::Printf(TEXT("rating %.2f"), Row.Rating), FRunScoring::RatingMultiplier(Row.Rating), Row.Mult, 0.0001f);
	}
	return true;
}

M3_TEST(FM3WorkedExample, "Test.Pay.Formula.WorkedExampleFare40FourStarsRating3Point4Pays69")
bool FM3WorkedExample::RunTest(const FString&)
{
	const FRunPay P = FRunScoring::ComputePay(40, 4, 3.4f);
	TestEqual(TEXT("Fare"), P.Fare, 40);
	TestEqual(TEXT("Tip 40 x 60% = 24"), P.Tip, 24);
	TestNearlyEqual(TEXT("Multiplier 1.08"), P.Multiplier, 1.08f, 0.0001f);
	TestEqual(TEXT("round(64 x 1.08) = 69"), P.Total, 69);
	const FRunPay Q = FRunScoring::ComputePay(40, 4, 3.4f, ECustomerType::None);
	TestEqual(TEXT("The customer overload with None agrees"), Q.Total, 69);
	return true;
}

M3_TEST(FM3PayTable, "Test.Pay.Formula.PayForEveryTunnelStarsAndRatingMatchesTheDocTable")
bool FM3PayTable::RunTest(const FString&)
{
	// Literal expectations, worked by hand from round((Fare + round(Fare x share)) x (0.6 + 0.2 x (rating - 1))).
	const struct { int32 Fare, Stars; float Rating; int32 Tip, Total; } Rows[] = {
		{ 40, 3, 3.f, 12, 52 },      // doc table: Cheddar Reach Run, 3 stars
		{ 70, 3, 3.f, 21, 91 },      // Sauce Nebula Bypass, 3 stars
		{ 110, 2, 3.f, 11, 121 },    // Pepperoni Rings Loop, 2 stars
		{ 40, 1, 1.f, 0, 24 },       // 40 x 0.6
		{ 110, 5, 5.f, 110, 308 },   // 220 x 1.4
		{ 70, 5, 4.f, 70, 168 },     // 140 x 1.2
		{ 70, 4, 2.f, 42, 90 },      // 112 x 0.8 = 89.6
		{ 110, 4, 3.f, 66, 176 },
		{ 40, 2, 3.75f, 4, 51 },     // 44 x 1.15 = 50.6
	};
	for (const auto& Row : Rows)
	{
		const FRunPay P = FRunScoring::ComputePay(Row.Fare, Row.Stars, Row.Rating);
		const FString N = FString::Printf(TEXT("fare %d, %d stars, rating %.2f"), Row.Fare, Row.Stars, Row.Rating);
		TestEqual(*(N + TEXT(": tip")), P.Tip, Row.Tip);
		TestEqual(*(N + TEXT(": pay")), P.Total, Row.Total);
	}
	return true;
}

M3_TEST(FM3MultiplierUnrounded, "Test.Pay.Formula.TheMultiplierUsesTheUnroundedRating")
bool FM3MultiplierUnrounded::RunTest(const FString&)
{
	// 10 / 3 = 3.3333: multiplier 1.06667 (the displayed 3.3 would give 1.06). Fare 100, 1 star (no tip): 106.67 rounds to 107, not 106.
	const FRunPay P = FRunScoring::ComputePay(100, 1, 10.f / 3.f);
	TestEqual(TEXT("round(100 x 1.06667) = 107"), P.Total, 107);
	return true;
}

M3_TEST(FM3BigSpender, "Test.Pay.Formula.BigSpenderDoublesTheTipAtFiveStarsAndPaysNoTipBelowFour")
bool FM3BigSpender::RunTest(const FString&)
{
	const ECustomerType B = ECustomerType::BigSpender;
	{
		const FRunPay P = FRunScoring::ComputePay(40, 5, 3.f, B);
		TestEqual(TEXT("5 stars: tip 40 x 100% x 2 = 80"), P.Tip, 80);
		TestEqual(TEXT("5 stars at 3.0: 120"), P.Total, 120);
	}
	{
		const FRunPay P = FRunScoring::ComputePay(40, 5, 4.f, B);
		TestEqual(TEXT("The doubled tip is multiplied too: (40 + 80) x 1.2 = 144"), P.Total, 144);
	}
	{
		const FRunPay P = FRunScoring::ComputePay(40, 4, 3.f, B);
		TestEqual(TEXT("4 stars: the normal tip, 24"), P.Tip, 24);
		TestEqual(TEXT("4 stars: 64"), P.Total, 64);
	}
	for (int32 Stars = 1; Stars <= 3; ++Stars)
	{
		const FRunPay P = FRunScoring::ComputePay(70, Stars, 3.f, B);
		TestEqual(*FString::Printf(TEXT("%d stars: no tip"), Stars), P.Tip, 0);
		TestEqual(*FString::Printf(TEXT("%d stars: just the fare"), Stars), P.Total, 70);
	}
	return true;
}

M3_TEST(FM3OtherCustomersPayAsNone, "Test.Pay.Formula.OtherCustomersDoNotChangeThePay")
bool FM3OtherCustomersPayAsNone::RunTest(const FString&)
{
	for (ECustomerType C : AllCustomers())
	{
		if (C == ECustomerType::BigSpender) { continue; }
		for (int32 Stars = 1; Stars <= 5; ++Stars)
		{
			const FRunPay Base = FRunScoring::ComputePay(70, Stars, 3.6f);
			const FRunPay Got = FRunScoring::ComputePay(70, Stars, 3.6f, C);
			TestEqual(*FString::Printf(TEXT("%s, %d stars"), CustomerName(C), Stars), Got.Total, Base.Total);
		}
	}
	return true;
}

// ---------------------------------------------------------------- through a run

M3_TEST(FM3RunWorkedExample, "Test.Pay.Run.WorkedExampleThroughARunPays69AndTheScrapIsNotMultiplied")
bool FM3RunWorkedExample::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	// Driver rating 3.4 before the run: 5 placeholders (15) + 4, 4, 4, 4, 3 = 34 / 10.
	for (int32 S : { 4, 4, 4, 4, 3 }) { M.Profile().AddReview(Review(S)); }
	if (!TestNearlyEqual(TEXT("Set-up: rating 3.4"), M.Profile().GetDriverRating(), 3.4f, 0.0001f)) { return false; }
	M.R.Start();
	M.R.T->StarThresholds = ThresholdsFor(4);
	M.R.P->NotifyScrapCollected(85);
	M.R.W.Tick(1.f);
	const FTunnelRunOutcome O = M.R.Deliver();
	TestEqual(TEXT("4 stars"), O.Stars, 4);
	TestEqual(TEXT("Fare 40"), O.Fare, 40);
	TestEqual(TEXT("Tip 24"), O.Tip, 24);
	TestNearlyEqual(TEXT("Multiplier 1.08"), O.PayMultiplier, 1.08f, 0.0001f);
	TestEqual(TEXT("Pay 69"), O.Payout, 69);
	TestNearlyEqual(TEXT("Rating before"), O.RatingBefore, 3.4f, 0.0001f);
	TestEqual(TEXT("Cheddar is the pay alone: 69"), M.Profile().Cheddar, 69);
	TestEqual(TEXT("85 scrap went into the hold"), M.Profile().ScrapInHold, 85);
	TestEqual(TEXT("Worth 85 when sold, not multiplied"), M.Profile().SellAllScrap(), 85);
	TestEqual(TEXT("Cheddar 69 + 85 = 154"), M.Profile().Cheddar, 154);
	return true;
}

M3_TEST(FM3RunPayUsesRatingBefore, "Test.Pay.Run.ThePayUsesTheRatingFromBeforeTheRunAndTheReviewMovesItAfter")
bool FM3RunPayUsesRatingBefore::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Medium);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	AddReviews(M.Profile(), 5, 5);   // (15 + 25) / 10 = 4.0
	const FTunnelRunOutcome O = M.DeliverAt(5);
	TestEqual(TEXT("5 stars"), O.Stars, 5);
	TestNearlyEqual(TEXT("Rating before 4.0"), O.RatingBefore, 4.f, 0.0001f);
	TestEqual(TEXT("Fare 70"), O.Fare, 70);
	TestEqual(TEXT("Tip 70"), O.Tip, 70);
	TestEqual(TEXT("(70 + 70) x 1.2 = 168"), O.Payout, 168);
	TestNearlyEqual(TEXT("Rating after (40 + 5) / 11"), O.RatingAfter, 45.f / 11.f, 0.001f);
	TestNearlyEqual(TEXT("The profile holds the new rating"), M.Profile().GetDriverRating(), O.RatingAfter, 0.0001f);
	TestEqual(TEXT("Cheddar 168"), M.Profile().Cheddar, 168);
	return true;
}

M3_TEST(FM3RunBigSpender, "Test.Pay.Run.BigSpenderDoublesTheTipOnAFiveStarRunAndPaysNoTipOnThreeStars")
bool FM3RunBigSpender::RunTest(const FString&)
{
	{
		FMetaRig M(ETunnelDifficulty::Medium, ECustomerType::BigSpender);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		const FTunnelRunOutcome O = M.DeliverAt(5);
		TestEqual(TEXT("5 stars: tip 140"), O.Tip, 140);
		TestEqual(TEXT("5 stars at rating 3.0: 70 + 140"), O.Payout, 210);
	}
	{
		FMetaRig M(ETunnelDifficulty::Medium, ECustomerType::BigSpender);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		const FTunnelRunOutcome O = M.DeliverAt(3);
		TestEqual(TEXT("3 stars: no tip"), O.Tip, 0);
		TestEqual(TEXT("3 stars: the fare"), O.Payout, 70);
	}
	return true;
}
