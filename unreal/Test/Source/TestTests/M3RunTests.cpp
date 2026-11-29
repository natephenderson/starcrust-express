// T-099 (code task T-100): a run reaching the profile: pay and tip, scrap banked into the hold on a delivery AND a fail, the 1-star review of a fail, the abandoned run (pause menu Quit) that saves
// and pays nothing, the tunnel records and unlocks fed by real runs. Design Doc: Payout and driver rating (M3), Banked scrap, Save game (M3), Progression. API contract: M3Helpers.h.

#include "M3Helpers.h"
using namespace M3;

// ---------------------------------------------------------------- delivery

M3_TEST(FM3RunBanksScrap, "Test.Run.Delivery.PaysTheCheddarAndBanksTheScrapInTheHoldSeparately")
bool FM3RunBanksScrap::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.T->StarThresholds = ThresholdsFor(3);
	M.R.P->NotifyScrapCollected(40);
	M.R.W.Tick(1.f);
	const FTunnelRunOutcome O = M.R.Deliver();
	TestEqual(TEXT("3 stars"), O.Stars, 3);
	TestEqual(TEXT("Pay = 52 (fare 40 + tip 12, x1.0)"), O.Payout, 52);
	TestEqual(TEXT("The outcome reports the 40 scrap"), O.ScrapCollected, 40);
	TestEqual(TEXT("Cheddar is the pay only"), M.Profile().Cheddar, 52);
	TestEqual(TEXT("Total earned is the pay"), M.Profile().TotalCheddarEarned, 52);
	TestEqual(TEXT("40 scrap in the hold"), M.Profile().ScrapInHold, 40);
	TestEqual(TEXT("One real review added"), M.Profile().Reviews.Num(), 6);
	TestEqual(TEXT("Its stars"), M.Profile().Reviews.Last().Stars, 3);
	TestEqual(TEXT("One delivery on the tunnel"), M.Profile().Tunnels[0].Deliveries, 1);
	TestNearlyEqual(TEXT("ElapsedSec is the timer minus the time left"), O.ElapsedSec, M.R.T->GetActiveOrder()->GetTimerSec() - O.SecondsRemaining, 0.01f);
	return true;
}

M3_TEST(FM3RunHoldCarriesOver, "Test.Run.Delivery.TheHoldSurvivesARetryAndAddsUpAcrossRuns")
bool FM3RunHoldCarriesOver::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.P->NotifyScrapCollected(30);
	M.R.W.Tick(1.f);
	M.R.Deliver();
	TestEqual(TEXT("30 banked"), M.Profile().ScrapInHold, 30);
	M.R.T->RestartRun();
	TestEqual(TEXT("The pawn's per-run counter is zeroed"), M.R.P->GetScrap(), 0);
	TestEqual(TEXT("The hold is not"), M.Profile().ScrapInHold, 30);
	M.R.P->NotifyScrapCollected(12);
	M.R.W.Tick(1.f);
	M.R.Deliver();
	TestEqual(TEXT("30 + 12 in the hold"), M.Profile().ScrapInHold, 42);
	TestEqual(TEXT("Selling pays 42"), M.Profile().SellAllScrap(), 42);
	return true;
}

M3_TEST(FM3RunDeliveredTwice, "Test.Run.Delivery.CrossingTheRingTwiceBanksAndPaysOnce")
bool FM3RunDeliveredTwice::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.P->NotifyScrapCollected(20);
	M.R.W.Tick(1.f);
	M.R.Deliver();
	const int32 Cheddar = M.Profile().Cheddar;
	M.R.T->NotifyRingCrossed();
	TestEqual(TEXT("Cheddar unchanged"), M.Profile().Cheddar, Cheddar);
	TestEqual(TEXT("Scrap banked once"), M.Profile().ScrapInHold, 20);
	TestEqual(TEXT("One review"), M.Profile().Reviews.Num(), 6);
	return true;
}

M3_TEST(FM3RunFares, "Test.Run.Delivery.EachTunnelPaysItsOwnFareAndFeedsItsOwnRecord")
bool FM3RunFares::RunTest(const FString&)
{
	const struct { ETunnelDifficulty D; int32 Fare; int32 Ix; } Rows[] = {
		{ ETunnelDifficulty::Easy, 40, 0 }, { ETunnelDifficulty::Medium, 70, 1 }, { ETunnelDifficulty::Hard, 110, 2 } };
	for (const auto& Row : Rows)
	{
		FMetaRig M(Row.D);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		const FTunnelRunOutcome O = M.DeliverAt(1);
		TestEqual(*FString::Printf(TEXT("Fare %d"), Row.Fare), O.Fare, Row.Fare);
		TestEqual(*FString::Printf(TEXT("1 star at rating 3.0 pays the fare (%d)"), Row.Fare), O.Payout, Row.Fare);
		TestEqual(*FString::Printf(TEXT("Record %d has the delivery"), Row.Ix), M.Profile().Tunnels[Row.Ix].Deliveries, 1);
		TestEqual(*FString::Printf(TEXT("Record %d best stars"), Row.Ix), M.Profile().Tunnels[Row.Ix].BestStars, 1);
		for (int32 Other = 0; Other < 3; ++Other)
		{
			if (Other != Row.Ix) { TestEqual(*FString::Printf(TEXT("Record %d untouched"), Other), M.Profile().Tunnels[Other].Deliveries, 0); }
		}
	}
	return true;
}

M3_TEST(FM3RunUnlocks, "Test.Unlock.Run.ATwoStarDeliveryOnTheCheddarReachRunOpensTheSauceNebulaBypass")
bool FM3RunUnlocks::RunTest(const FString&)
{
	{
		FMetaRig M(ETunnelDifficulty::Easy);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.DeliverAt(1);
		TestFalse(TEXT("1 star: still locked"), M.Profile().IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
	}
	{
		FMetaRig M(ETunnelDifficulty::Easy);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.DeliverAt(2);
		TestTrue(TEXT("2 stars: unlocked"), M.Profile().IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
		TestFalse(TEXT("Rings Loop still locked"), M.Profile().IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
		FProfileStore::FlushSaves();
		UStarcrustSaveGame* F = Cast<UStarcrustSaveGame>(UGameplayStatics::LoadGameFromSlot(TestSlot(), 0));
		if (TestNotNull(TEXT("The unlock was saved with the delivery"), F)) { TestTrue(TEXT("Flag in the file"), F->IsTunnelUnlocked(ETunnelId::SauceNebulaBypass)); }
	}
	return true;
}

// ---------------------------------------------------------------- fail

M3_TEST(FM3RunFailBanksScrapPaysNothing, "Test.Run.Fail.NoFareOrTipButTheScrapIsKeptAndBanked")
bool FM3RunFailBanksScrapPaysNothing::RunTest(const FString&)
{
	for (ERunFailReason Why : { ERunFailReason::BlownUp, ERunFailReason::OutOfTime })
	{
		FMetaRig M(ETunnelDifficulty::Medium);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.Profile().Cheddar = 25;
		M.R.Start();
		M.R.P->NotifyScrapCollected(33);
		M.R.W.Tick(0.5f);
		M.R.T->FailRun(Why);
		const FTunnelRunOutcome& O = M.R.T->GetRunOutcome();
		const FString N = Why == ERunFailReason::BlownUp ? TEXT("Wrecked") : TEXT("Out of time");
		TestTrue(*(N + TEXT(": failed")), O.bFailed);
		TestEqual(*(N + TEXT(": no fare")), O.Fare, 0);
		TestEqual(*(N + TEXT(": no tip")), O.Tip, 0);
		TestEqual(*(N + TEXT(": no payout")), O.Payout, 0);
		TestEqual(*(N + TEXT(": the outcome shows the kept scrap")), O.ScrapCollected, 33);
		TestEqual(*(N + TEXT(": Cheddar unchanged")), M.Profile().Cheddar, 25);
		TestEqual(*(N + TEXT(": total earned unchanged")), M.Profile().TotalCheddarEarned, 0);
		TestEqual(*(N + TEXT(": the 33 scrap is in the hold")), M.Profile().ScrapInHold, 33);
		TestEqual(*(N + TEXT(": one fail on the Sauce Nebula Bypass")), M.Profile().Tunnels[1].Fails, 1);
		TestEqual(*(N + TEXT(": no delivery")), M.Profile().Tunnels[1].Deliveries, 0);
	}
	return true;
}

M3_TEST(FM3RunFailReview, "Test.Run.Fail.TheOneStarReviewIsCountedInTheRating")
bool FM3RunFailReview::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.W.Tick(0.5f);
	M.R.T->FailRun(ERunFailReason::BlownUp);
	TestEqual(TEXT("A review was added"), M.Profile().Reviews.Num(), 6);
	TestEqual(TEXT("It is 1 star"), M.Profile().Reviews.Last().Stars, 1);
	TestNearlyEqual(TEXT("(15 + 1) / 6 = 2.67"), M.Profile().GetDriverRating(), 16.f / 6.f, 0.001f);
	TestNearlyEqual(TEXT("The outcome's rating before"), M.R.T->GetRunOutcome().RatingBefore, 3.f, 0.0001f);
	TestNearlyEqual(TEXT("and after"), M.R.T->GetRunOutcome().RatingAfter, 16.f / 6.f, 0.001f);
	TestEqual(TEXT("The card shows 0 stars (not delivered)"), M.R.T->GetRunOutcome().Stars, 0);
	// A second fail on the same run is ignored.
	M.R.T->FailRun(ERunFailReason::OutOfTime);
	TestEqual(TEXT("Still one review"), M.Profile().Reviews.Num(), 6);
	return true;
}

M3_TEST(FM3RunFailThenPay, "Test.Run.Fail.TheNextDeliveryPaysWithTheRatingTheFailLeft")
bool FM3RunFailThenPay::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Medium);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.W.Tick(0.5f);
	M.R.T->FailRun(ERunFailReason::BlownUp);   // rating 16 / 6
	M.R.T->RestartRun();
	M.R.T->StarThresholds = ThresholdsFor(1);
	M.R.W.Tick(1.f);
	const FTunnelRunOutcome O = M.R.Deliver();
	TestNearlyEqual(TEXT("Rating before the retry's delivery is 2.67"), O.RatingBefore, 16.f / 6.f, 0.001f);
	const float Mult = 0.6f + 0.2f * (16.f / 6.f - 1.f);
	TestEqual(TEXT("1 star: just the fare 70 x 0.9333 = 65.3, rounds to 65"), O.Payout, FMath::RoundToInt(70.f * Mult));
	TestEqual(TEXT("which is 65"), O.Payout, 65);
	return true;
}

// ---------------------------------------------------------------- abandon (pause menu Quit)

M3_TEST(FM3RunAbandon, "Test.Run.Abandon.QuittingFromThePauseMenuSavesAndPaysNothingAndLosesTheScrap")
bool FM3RunAbandon::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	// A profile with something in it, saved, so "unchanged" means something.
	M.Profile().Cheddar = 200;
	M.Profile().ScrapInHold = 10;
	TestTrue(TEXT("Set-up: saved"), FProfileStore::SaveActive());
	FProfileStore::FlushSaves();
	TArray<uint8> FileBefore;
	TestTrue(TEXT("Set-up: read the file"), FFileHelper::LoadFileToArray(FileBefore, *FProfileStore::GetSavePath(TestSlot())));
	const int32 Count = FProfileStore::GetSaveCount();
	const int32 Reviews = M.Profile().Reviews.Num();

	M.R.Start();
	M.R.P->NotifyScrapCollected(55);
	M.R.W.Tick(1.f);
	TestTrue(TEXT("The run is on"), M.R.T->IsRunOn());
	M.R.T->AbandonRun();
	FProfileStore::FlushSaves();
	TestFalse(TEXT("The run is over"), M.R.T->IsRunOn());
	TestTrue(TEXT("It is marked abandoned"), M.R.T->IsRunAbandoned());
	TestFalse(TEXT("No outcome: it is not a delivery or a fail"), M.R.T->GetRunOutcome().bFinished);
	TestEqual(TEXT("Cheddar unchanged"), M.Profile().Cheddar, 200);
	TestEqual(TEXT("The 55 scrap is lost: the hold is as it was"), M.Profile().ScrapInHold, 10);
	TestEqual(TEXT("No review"), M.Profile().Reviews.Num(), Reviews);
	TestNearlyEqual(TEXT("Rating unchanged"), M.Profile().GetDriverRating(), 3.f, 0.0001f);
	TestEqual(TEXT("No fail counted"), M.Profile().Tunnels[0].Fails, 0);
	TestEqual(TEXT("No delivery counted"), M.Profile().Tunnels[0].Deliveries, 0);
	TestEqual(TEXT("Nothing was written"), FProfileStore::GetSaveCount(), Count);
	TArray<uint8> FileAfter;
	TestTrue(TEXT("The file is still there"), FFileHelper::LoadFileToArray(FileAfter, *FProfileStore::GetSavePath(TestSlot())));
	TestTrue(TEXT("and byte for byte as it was"), FileBefore == FileAfter);

	M.R.T->RestartRun();
	TestFalse(TEXT("A new run clears the abandoned flag"), M.R.T->IsRunAbandoned());
	TestEqual(TEXT("and the run's scrap counter starts at 0"), M.R.P->GetScrap(), 0);
	return true;
}

M3_TEST(FM3RunAbandonNoRun, "Test.Run.Abandon.AbandonWithNoRunOnDoesNothing")
bool FM3RunAbandonNoRun::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.T->AbandonRun();
	TestFalse(TEXT("Not abandoned: there was no run"), M.R.T->IsRunAbandoned());
	M.R.Start();
	M.R.W.Tick(1.f);
	M.R.Deliver();
	const int32 Reviews = M.Profile().Reviews.Num();
	M.R.T->AbandonRun();
	TestFalse(TEXT("Not abandoned: the run had already ended"), M.R.T->IsRunAbandoned());
	TestEqual(TEXT("The delivered review stays"), M.Profile().Reviews.Num(), Reviews);
	return true;
}
