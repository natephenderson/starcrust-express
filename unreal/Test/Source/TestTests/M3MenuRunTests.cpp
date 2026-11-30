// T-105 (code task T-106): the run side of the menu flow: Countdown, Tunnel, Review card, Payout, Fail screen, Pause (Resume, Retry, Options, Quit), and the payout reveal data.
// API contract: M3MenuHelpers.h. Spec: design/design_doc.md "Screens and flow (M3)", "Payout and driver rating (M3)" (Payout screen, order of reveal), "Save game (M3)" (when it saves).

#include "M3MenuHelpers.h"
using namespace M3Menu;

namespace
{
	float Remaining(FFlowRig& R) { return R.M.R.T->GetActiveOrder() ? R.M.R.T->GetActiveOrder()->GetRemaining() : -9999.f; }
}

// ---------------------------------------------------------------- the flow diagram, run side

MENU_TEST(FMenuRunCountdown, "Test.M3Menu.Run.TheCountdownEndsOnTheTunnelAndBackIsIgnoredBeforeIt")
bool FMenuRunCountdown::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid())) { return false; }
	ToRoute(R.Flow);
	R.Flow.SelectTunnel(ETunnelId::CheddarReachRun, 0.f);
	R.Flow.Launch();
	TestTrue(TEXT("Countdown"), R.Flow.GetScreen() == EMenuScreen::Countdown);
	TestEqual(TEXT("Launch opened the tunnel map once"), R.MapOpens, 1);
	TestFalse(TEXT("Back is ignored in the countdown"), R.Flow.Back());
	TestTrue(TEXT("Still the countdown"), R.Flow.GetScreen() == EMenuScreen::Countdown);
	TestFalse(TEXT("Pause is not available in the countdown"), R.Flow.Pause());
	R.M.R.Start();
	TestTrue(TEXT("Countdown finished"), R.Flow.NotifyCountdownFinished());
	TestTrue(TEXT("Tunnel"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	return true;
}

MENU_TEST(FMenuRunDelivery, "Test.M3Menu.Run.ADeliveryGoesTunnelThenReviewCardThenPayoutThenRouteMap")
bool FMenuRunDelivery::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(3);
	TestTrue(TEXT("Review card"), R.Flow.GetScreen() == EMenuScreen::ReviewCard);
	TestFalse(TEXT("Back is ignored on the review card"), R.Flow.Back());
	TestTrue(TEXT("Continue to the payout"), R.Flow.Advance());
	TestTrue(TEXT("Payout"), R.Flow.GetScreen() == EMenuScreen::Payout);
	TestFalse(TEXT("Back is ignored on the payout"), R.Flow.Back());
	TestTrue(TEXT("Still the payout"), R.Flow.GetScreen() == EMenuScreen::Payout);
	const int32 Opens = R.MapOpens;
	TestTrue(TEXT("Continue to the Route map"), R.Flow.Advance());
	TestTrue(TEXT("Route map"), R.Flow.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("The menu map opened"), R.MapOpens, Opens + 1);
	TestEqual(TEXT("... it is the title map"), R.OpenedMap, FString(TitleMap()));
	return true;
}

MENU_TEST(FMenuRunNotifyIdempotent, "Test.M3Menu.Run.NotifyRunFinishedTwiceChangesNothing")
bool FMenuRunNotifyIdempotent::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(3);
	R.Flow.Advance();
	R.Flow.NotifyRunFinished();
	TestTrue(TEXT("Still the payout"), R.Flow.GetScreen() == EMenuScreen::Payout);
	return true;
}

MENU_TEST(FMenuRunFail, "Test.M3Menu.Run.AFailGoesToTheFailScreenNotThePayout")
bool FMenuRunFail::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(1.f);
	R.M.R.T->FailRun(ERunFailReason::BlownUp);
	R.Flow.NotifyRunFinished();
	TestTrue(TEXT("Fail screen"), R.Flow.GetScreen() == EMenuScreen::FailScreen);
	TestFalse(TEXT("Advance does nothing on a fail"), R.Flow.Advance());
	TestTrue(TEXT("Still the fail screen"), R.Flow.GetScreen() == EMenuScreen::FailScreen);
	TestEqual(TEXT("No payout lines"), R.Flow.GetPayoutView().Lines.Num(), 0);
	return true;
}

MENU_TEST(FMenuRunFailView, "Test.M3Menu.Run.TheFailScreenShowsTheReasonTheOneStarReviewAndTheScrapKept")
bool FMenuRunFailView::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(1.f);
	R.M.R.P->NotifyScrapCollected(17);
	R.M.R.T->FailRun(ERunFailReason::BlownUp);
	R.Flow.NotifyRunFinished();
	FFailView V = R.Flow.GetFailView();
	TestTrue(TEXT("Blown Up title"), V.TitleUiId == FName(TEXT("UI_FAIL_TITLE_BOOM")));
	TestTrue(TEXT("Blown Up sub line"), V.SubUiId == FName(TEXT("UI_FAIL_SUB_BOOM")));
	TestEqual(TEXT("1 star review"), V.Stars, 1);
	TestEqual(TEXT("Scrap kept"), V.ScrapKept, 17);
	TestEqual(TEXT("The hold has it"), R.P().ScrapInHold, 17);
	TestEqual(TEXT("No Cheddar for a fail"), R.P().Cheddar, 0);
	TestEqual(TEXT("One fail on the record"), R.P().Tunnels[0].Fails, 1);
	return true;
}

MENU_TEST(FMenuRunFailTime, "Test.M3Menu.Run.AnOutOfTimeFailUsesTheOutOfTimeTexts")
bool FMenuRunFailTime::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(1.f);
	R.M.R.T->FailRun(ERunFailReason::OutOfTime);
	R.Flow.NotifyRunFinished();
	const FFailView V = R.Flow.GetFailView();
	TestTrue(TEXT("Out of Time title"), V.TitleUiId == FName(TEXT("UI_FAIL_TITLE_TIME")));
	TestTrue(TEXT("Out of Time sub line"), V.SubUiId == FName(TEXT("UI_FAIL_SUB_TIME")));
	return true;
}

MENU_TEST(FMenuRunFailRouteMap, "Test.M3Menu.Run.FailRouteMapButtonGoesToTheRouteMapAndOpensTheMenuMap")
bool FMenuRunFailRouteMap::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(1.f);
	R.M.R.T->FailRun(ERunFailReason::BlownUp);
	R.Flow.NotifyRunFinished();
	const int32 Opens = R.MapOpens;
	TestTrue(TEXT("Route Map"), R.Flow.ToRouteMap());
	TestTrue(TEXT("Route map"), R.Flow.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("Menu map opened"), R.MapOpens, Opens + 1);
	TestEqual(TEXT("It is the title map"), R.OpenedMap, FString(TitleMap()));
	TestFalse(TEXT("ToRouteMap is only for the fail screen"), R.Flow.ToRouteMap());
	return true;
}

// ---------------------------------------------------------------- Pause

MENU_TEST(FMenuPauseFreezes, "Test.M3Menu.Pause.FreezesTheRunTimerAndResumeRestartsIt")
bool FMenuPauseFreezes::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(2.f);
	TestTrue(TEXT("Pause"), R.Flow.Pause());
	TestTrue(TEXT("Pause screen"), R.Flow.GetScreen() == EMenuScreen::Pause);
	TestTrue(TEXT("IsRunPaused"), R.Flow.IsRunPaused());
	const float Before = Remaining(R);
	R.M.R.W.Tick(5.f);
	TestNearlyEqual(TEXT("The timer did not move for 5 s of world time"), Remaining(R), Before, 0.001f);
	TestTrue(TEXT("The run is still on"), R.M.R.T->IsRunOn());
	TestTrue(TEXT("Resume"), R.Flow.Resume());
	TestTrue(TEXT("Back on the tunnel screen"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	TestFalse(TEXT("Not paused"), R.Flow.IsRunPaused());
	R.M.R.W.Tick(1.f);
	TestTrue(TEXT("The timer runs again (about 1 s less)"), Remaining(R) < Before - 0.5f && Remaining(R) > Before - 1.5f);
	return true;
}

MENU_TEST(FMenuPauseBackResumes, "Test.M3Menu.Pause.BackFromThePauseMenuResumes")
bool FMenuPauseBackResumes::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Flow.Pause();
	TestTrue(TEXT("Back"), R.Flow.Back());
	TestTrue(TEXT("Tunnel"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	TestFalse(TEXT("Not paused"), R.Flow.IsRunPaused());
	return true;
}

MENU_TEST(FMenuPauseOutside, "Test.M3Menu.Pause.IsOnlyAvailableDuringARunThatIsOn")
bool FMenuPauseOutside::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid())) { return false; }
	TestFalse(TEXT("Pause on the Title"), R.Flow.Pause());
	TestFalse(TEXT("Resume without a pause"), R.Flow.Resume());
	if (!TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(3);
	TestFalse(TEXT("Pause on the review card"), R.Flow.Pause());
	TestTrue(TEXT("Still the review card"), R.Flow.GetScreen() == EMenuScreen::ReviewCard);
	return true;
}

MENU_TEST(FMenuPauseButtons, "Test.M3Menu.Pause.TheButtonsAreResumeRetryOptionsQuitToRouteMapAndNoQuitGame")
bool FMenuPauseButtons::RunTest(const FString&)
{
	FFlowRig R;
	TestTrue(TEXT("Buttons in order"), R.Flow.GetPauseButtons() == TArray<EPauseButton>({ EPauseButton::Resume, EPauseButton::Retry, EPauseButton::Options, EPauseButton::QuitToRouteMap }));
	return true;
}

MENU_TEST(FMenuPauseOptions, "Test.M3Menu.Pause.OptionsOpensFromThePauseMenuAndBackReturnsToItStillPaused")
bool FMenuPauseOptions::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Flow.Pause();
	TestTrue(TEXT("Options"), R.Flow.OpenOptions());
	TestTrue(TEXT("Options screen"), R.Flow.GetScreen() == EMenuScreen::Options);
	const float Before = Remaining(R);
	R.M.R.W.Tick(3.f);
	TestNearlyEqual(TEXT("Still frozen in Options"), Remaining(R), Before, 0.001f);
	TestTrue(TEXT("Back"), R.Flow.Back());
	TestTrue(TEXT("The pause menu"), R.Flow.GetScreen() == EMenuScreen::Pause);
	TestTrue(TEXT("Still paused"), R.Flow.IsRunPaused());
	return true;
}

MENU_TEST(FMenuPauseNoGarage, "Test.M3Menu.Pause.GarageAndProfileAreNotReachableFromThePauseMenu")
bool FMenuPauseNoGarage::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Flow.Pause();
	TestFalse(TEXT("Garage"), R.Flow.OpenGarage());
	TestFalse(TEXT("Profile"), R.Flow.OpenProfile());
	TestTrue(TEXT("Still the pause menu"), R.Flow.GetScreen() == EMenuScreen::Pause);
	return true;
}

// ---------------------------------------------------------------- Retry

MENU_TEST(FMenuRetryPause, "Test.M3Menu.Retry.FromThePauseMenuRestartsTheRunAtOnceWithoutALoad")
bool FMenuRetryPause::RunTest(const FString&)
{
	FFlowRig R(ECustomerType::Critic);
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	const float Full = Remaining(R);
	R.M.R.W.Tick(6.f);
	TestTrue(TEXT("Time went by"), Remaining(R) < Full - 3.f);
	R.Flow.Pause();
	const int32 Opens = R.MapOpens;
	const double T0 = FPlatformTime::Seconds();
	TestTrue(TEXT("Retry"), R.Flow.Retry());
	const double Took = FPlatformTime::Seconds() - T0;
	TestTrue(TEXT("Retry is synchronous and well under the 3 s budget"), Took < 3.0);
	TestEqual(TEXT("No map was opened (no loading screen)"), R.MapOpens, Opens);
	TestTrue(TEXT("Tunnel screen"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	TestFalse(TEXT("Unpaused"), R.Flow.IsRunPaused());
	TestTrue(TEXT("The run is on"), R.M.R.T->IsRunOn());
	TestNearlyEqual(TEXT("The timer is full again"), Remaining(R), Full, 0.05f);
	TestTrue(TEXT("Same customer"), R.M.R.T->GetRunCustomer() == ECustomerType::Critic);
	R.M.R.W.Tick(1.f);
	TestTrue(TEXT("The timer runs"), Remaining(R) < Full - 0.5f);
	return true;
}

MENU_TEST(FMenuRetryBack, "Test.M3Menu.Retry.BackOrBackspaceDuringTheRunRestartsIt")
bool FMenuRetryBack::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	const float Full = Remaining(R);
	R.M.R.W.Tick(4.f);
	const int32 Opens = R.MapOpens;
	TestTrue(TEXT("Back"), R.Flow.Back());
	TestTrue(TEXT("Still the tunnel screen"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	TestNearlyEqual(TEXT("Restarted: full timer"), Remaining(R), Full, 0.05f);
	TestEqual(TEXT("No map opened"), R.MapOpens, Opens);
	return true;
}

MENU_TEST(FMenuRetryFail, "Test.M3Menu.Retry.FromTheFailScreenRestartsTheRunAtOnce")
bool FMenuRetryFail::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(1.f);
	R.M.R.T->FailRun(ERunFailReason::BlownUp);
	R.Flow.NotifyRunFinished();
	const int32 Opens = R.MapOpens;
	const double T0 = FPlatformTime::Seconds();
	TestTrue(TEXT("Retry"), R.Flow.Retry());
	TestTrue(TEXT("Under 3 s"), FPlatformTime::Seconds() - T0 < 3.0);
	TestTrue(TEXT("Tunnel screen"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	TestTrue(TEXT("The run is on again"), R.M.R.T->IsRunOn() && !R.M.R.T->IsRunFailed());
	TestEqual(TEXT("No map opened"), R.MapOpens, Opens);
	return true;
}

MENU_TEST(FMenuRetryBackOnFail, "Test.M3Menu.Retry.BackOnTheFailScreenRetries")
bool FMenuRetryBackOnFail::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(1.f);
	R.M.R.T->FailRun(ERunFailReason::OutOfTime);
	R.Flow.NotifyRunFinished();
	TestTrue(TEXT("Back"), R.Flow.Back());
	TestTrue(TEXT("Tunnel screen"), R.Flow.GetScreen() == EMenuScreen::Tunnel);
	TestTrue(TEXT("The run is on"), R.M.R.T->IsRunOn());
	return true;
}

MENU_TEST(FMenuRetryElsewhere, "Test.M3Menu.Retry.IsRefusedOnTheMenuScreens")
bool FMenuRetryElsewhere::RunTest(const FString&)
{
	FFlowRig R;
	TestFalse(TEXT("Retry on the Title"), R.Flow.Retry());
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(3);
	TestFalse(TEXT("Retry on the review card"), R.Flow.Retry());
	return true;
}

// ---------------------------------------------------------------- Quit to Route map (abandon)

MENU_TEST(FMenuQuitAsks, "Test.M3Menu.Quit.QuitToRouteMapAsksFirstAndTheRunIsUntouchedUntilYes")
bool FMenuQuitAsks::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Flow.Pause();
	TestTrue(TEXT("Asks"), R.Flow.QuitToRouteMap(false));
	TestTrue(TEXT("The QuitRun dialog is open"), R.Flow.GetConfirm() == EMenuConfirm::QuitRun);
	TestTrue(TEXT("The run is still on"), R.M.R.T->IsRunOn());
	TestFalse(TEXT("... not abandoned"), R.M.R.T->IsRunAbandoned());
	TestTrue(TEXT("Still the pause screen"), R.Flow.GetScreen() == EMenuScreen::Pause);
	TestTrue(TEXT("Answer No"), R.Flow.Confirm(false));
	TestTrue(TEXT("Still the pause screen, still paused"), R.Flow.GetScreen() == EMenuScreen::Pause && R.Flow.IsRunPaused());
	TestTrue(TEXT("The run is still on"), R.M.R.T->IsRunOn() && !R.M.R.T->IsRunAbandoned());
	return true;
}

MENU_TEST(FMenuQuitAbandons, "Test.M3Menu.Quit.ConfirmedQuitAbandonsTheRunWithNoReviewNoPayNoScrapAndNoSave")
bool FMenuQuitAbandons::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.W.Tick(2.f);
	R.M.R.P->NotifyScrapCollected(25);
	UStarcrustSaveGame& P = R.P();
	const int32 Reviews = P.Reviews.Num(), Cheddar = P.Cheddar, Scrap = P.ScrapInHold, Fails = P.Tunnels[0].Fails, Deliveries = P.Tunnels[0].Deliveries;
	const int32 Saves = FProfileStore::GetSaveCount();
	R.Flow.Pause();
	R.Flow.QuitToRouteMap(false);
	const int32 Opens = R.MapOpens;
	TestTrue(TEXT("Answer Yes"), R.Flow.Confirm(true));
	TestTrue(TEXT("Route map"), R.Flow.GetScreen() == EMenuScreen::RouteMap);
	TestFalse(TEXT("Not paused"), R.Flow.IsRunPaused());
	TestEqual(TEXT("The menu map opened"), R.MapOpens, Opens + 1);
	TestEqual(TEXT("... it is the title map"), R.OpenedMap, FString(TitleMap()));
	TestTrue(TEXT("The run was abandoned"), R.M.R.T->IsRunAbandoned());
	TestFalse(TEXT("The run is over"), R.M.R.T->IsRunOn());
	TestFalse(TEXT("No outcome"), R.M.R.T->GetRunOutcome().bFinished);
	FProfileStore::FlushSaves();
	TestEqual(TEXT("No review"), P.Reviews.Num(), Reviews);
	TestEqual(TEXT("No pay"), P.Cheddar, Cheddar);
	TestEqual(TEXT("No scrap in the hold"), P.ScrapInHold, Scrap);
	TestEqual(TEXT("Not a fail"), P.Tunnels[0].Fails, Fails);
	TestEqual(TEXT("Not a delivery"), P.Tunnels[0].Deliveries, Deliveries);
	TestEqual(TEXT("Nothing saved"), FProfileStore::GetSaveCount(), Saves);
	return true;
}

MENU_TEST(FMenuQuitDirect, "Test.M3Menu.Quit.QuitToRouteMapConfirmedInOneCallWorksOnlyFromThePauseMenu")
bool FMenuQuitDirect::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	TestFalse(TEXT("Not from the tunnel screen"), R.Flow.QuitToRouteMap(true));
	TestTrue(TEXT("The run goes on"), R.M.R.T->IsRunOn());
	R.Flow.Pause();
	TestTrue(TEXT("From the pause menu"), R.Flow.QuitToRouteMap(true));
	TestTrue(TEXT("Route map"), R.Flow.GetScreen() == EMenuScreen::RouteMap);
	return true;
}

// ---------------------------------------------------------------- Payout reveal order and data

MENU_TEST(FMenuPayoutOrder, "Test.M3Menu.Payout.LinesAreInRevealOrderFareTipMultiplierTotalScrapRatingNewBest")
bool FMenuPayoutOrder::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.P->NotifyScrapCollected(9);
	R.Deliver(5);
	R.Flow.Advance();
	const FPayoutView V = R.Flow.GetPayoutView();
	TestTrue(TEXT("Order"), Kinds(V) == TArray<EPayoutLine>({ EPayoutLine::Fare, EPayoutLine::Tip, EPayoutLine::Multiplier, EPayoutLine::Total, EPayoutLine::Scrap, EPayoutLine::RatingUp, EPayoutLine::NewBest }));
	return true;
}

MENU_TEST(FMenuPayoutValues, "Test.M3Menu.Payout.ValuesAreTheOutcomeAndTheLabelsAreUiIds")
bool FMenuPayoutValues::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.M.R.P->NotifyScrapCollected(9);
	R.Deliver(5);
	const FTunnelRunOutcome& O = R.M.R.T->GetRunOutcome();
	R.Flow.Advance();
	const FPayoutView V = R.Flow.GetPayoutView();
	struct FCase { EPayoutLine K; const TCHAR* Label; float Value; };
	const FCase Cases[] = { { EPayoutLine::Fare, TEXT("UI_PAYOUT_FARE"), 40.f }, { EPayoutLine::Tip, TEXT("UI_PAYOUT_TIP"), 40.f }, { EPayoutLine::Multiplier, TEXT("UI_PAYOUT_MULTIPLIER"), 1.f },
		{ EPayoutLine::Total, TEXT("UI_PAYOUT_TOTAL"), 80.f }, { EPayoutLine::Scrap, TEXT("UI_PAYOUT_SCRAP"), 9.f }, { EPayoutLine::RatingUp, TEXT("UI_REVIEW_RATING_UP"), O.RatingAfter },
		{ EPayoutLine::NewBest, TEXT("UI_PAYOUT_NEW_BEST"), 0.f } };
	for (const FCase& C : Cases)
	{
		const FPayoutLineView* L = FindLine(V, C.K);
		if (!TestNotNull(C.Label, L)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s label id"), C.Label), L->LabelUiId == FName(C.Label));
		if (C.K != EPayoutLine::NewBest) { TestNearlyEqual(*FString::Printf(TEXT("%s value"), C.Label), L->Value, C.Value, 0.001f); }
	}
	TestEqual(TEXT("The wallet shows the new balance"), V.WalletCheddar, 80);
	TestNearlyEqual(TEXT("The new rating"), V.RatingNow, R.P().GetDriverRating(), 0.0001f);
	return true;
}

MENU_TEST(FMenuPayoutRatingDown, "Test.M3Menu.Payout.AOneStarDeliveryShowsRatingDownAndNotUp")
bool FMenuPayoutRatingDown::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(1);
	R.Flow.Advance();
	const FPayoutView V = R.Flow.GetPayoutView();
	const FPayoutLineView* Down = FindLine(V, EPayoutLine::RatingDown);
	if (!TestNotNull(TEXT("Rating Down line"), Down)) { return false; }
	TestTrue(TEXT("Label"), Down->LabelUiId == FName(TEXT("UI_REVIEW_RATING_DOWN")));
	TestNearlyEqual(TEXT("It carries the new rating (15 + 1) / 6"), Down->Value, 16.f / 6.f, 0.001f);
	TestNull(TEXT("No Rating Up line"), FindLine(V, EPayoutLine::RatingUp));
	return true;
}

MENU_TEST(FMenuPayoutRatingSame, "Test.M3Menu.Payout.ARatingThatDoesNotMoveShowsNeitherUpNorDown")
bool FMenuPayoutRatingSame::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(3); // 3 stars on a 3.0 rating
	R.Flow.Advance();
	const FPayoutView V = R.Flow.GetPayoutView();
	TestNull(TEXT("No Rating Up"), FindLine(V, EPayoutLine::RatingUp));
	TestNull(TEXT("No Rating Down"), FindLine(V, EPayoutLine::RatingDown));
	TestNotNull(TEXT("The scrap line is always there"), FindLine(V, EPayoutLine::Scrap));
	return true;
}

MENU_TEST(FMenuPayoutNewBest, "Test.M3Menu.Payout.NewBestShowsOnTheFirstDeliveryAndNotOnASlowerRunOfTheSameStars")
bool FMenuPayoutNewBest::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(3, 1.f);
	R.Flow.Advance();
	TestNotNull(TEXT("First delivery: New Best!"), FindLine(R.Flow.GetPayoutView(), EPayoutLine::NewBest));
	R.Flow.Advance();
	if (!TestTrue(TEXT("Second run"), R.LaunchAgain())) { return false; }
	R.Deliver(3, 6.f); // same stars, slower
	R.Flow.Advance();
	TestNull(TEXT("Same stars and slower: no New Best!"), FindLine(R.Flow.GetPayoutView(), EPayoutLine::NewBest));
	R.Flow.Advance();
	if (!TestTrue(TEXT("Third run"), R.LaunchAgain())) { return false; }
	R.Deliver(4, 6.f); // more stars
	R.Flow.Advance();
	TestNotNull(TEXT("More stars: New Best!"), FindLine(R.Flow.GetPayoutView(), EPayoutLine::NewBest));
	return true;
}

MENU_TEST(FMenuPayoutUnlock, "Test.M3Menu.Payout.ATunnelThatUnlockedIsReportedAndTheRouteMapOpensOnItMarkedNew")
bool FMenuPayoutUnlock::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(2);
	R.Flow.Advance();
	const FPayoutView V = R.Flow.GetPayoutView();
	TestTrue(TEXT("Sauce Nebula Bypass unlocked"), V.NewlyUnlocked == TArray<ETunnelId>({ ETunnelId::SauceNebulaBypass }));
	R.Flow.Advance();
	TestTrue(TEXT("Route map"), R.Flow.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("The map opens on the Sauce Nebula card"), R.Flow.GetRouteFocus(), Idx(ETunnelId::SauceNebulaBypass));
	const TArray<FRouteCardView> C = R.Flow.GetRouteCards();
	TestTrue(TEXT("It is open and marked New!"), !C[1].bLocked && C[1].bNew);
	TestTrue(TEXT("The Cheddar card is no longer New"), !C[0].bNew);
	return true;
}

MENU_TEST(FMenuPayoutNoUnlock, "Test.M3Menu.Payout.NothingIsReportedUnlockedWhenNothingUnlocked")
bool FMenuPayoutNoUnlock::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Deliver(1); // 1 star: total 1, Sauce needs 2
	R.Flow.Advance();
	TestEqual(TEXT("No new unlocks"), R.Flow.GetPayoutView().NewlyUnlocked.Num(), 0);
	R.Flow.Advance();
	TestEqual(TEXT("The map opens on the tunnel just flown"), R.Flow.GetRouteFocus(), 0);
	return true;
}

// ---------------------------------------------------------------- saving around a run

MENU_TEST(FMenuSaveOnDelivery, "Test.M3Menu.Save.ADeliveryIsOnDiskBeforeTheContinueButtonAndToastsSaved")
bool FMenuSaveOnDelivery::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Flow.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	R.Deliver(5);
	TestTrue(TEXT("On the review card"), R.Flow.GetScreen() == EMenuScreen::ReviewCard);
	TestTrue(TEXT("A save happened"), FProfileStore::GetSaveCount() > Saves);
	FProfileStore::FlushSaves();
	UStarcrustSaveGame* OnDisk = Cast<UStarcrustSaveGame>(UGameplayStatics::LoadGameFromSlot(TestSlot(), 0));
	if (TestNotNull(TEXT("The file loads"), OnDisk)) { TestEqual(TEXT("The pay is in the file"), OnDisk->Cheddar, 80); }
	TestTrue(TEXT("Toast: Saved"), HasToast(R.Flow, TEXT("UI_SAVE_SAVED")));
	return true;
}

MENU_TEST(FMenuSaveOnFail, "Test.M3Menu.Save.AFailIsSavedToo")
bool FMenuSaveOnFail::RunTest(const FString&)
{
	FFlowRig R;
	if (!TestTrue(TEXT("World ready"), R.Valid()) || !TestTrue(TEXT("To the tunnel"), R.ToTunnel())) { return false; }
	R.Flow.ClearToasts();
	R.M.R.W.Tick(1.f);
	R.M.R.P->NotifyScrapCollected(11);
	const int32 Saves = FProfileStore::GetSaveCount();
	R.M.R.T->FailRun(ERunFailReason::BlownUp);
	R.Flow.NotifyRunFinished();
	FProfileStore::FlushSaves();
	TestTrue(TEXT("A save happened"), FProfileStore::GetSaveCount() > Saves);
	UStarcrustSaveGame* OnDisk = Cast<UStarcrustSaveGame>(UGameplayStatics::LoadGameFromSlot(TestSlot(), 0));
	if (TestNotNull(TEXT("The file loads"), OnDisk)) { TestEqual(TEXT("The scrap kept is in the file"), OnDisk->ScrapInHold, 11); }
	TestTrue(TEXT("Toast: Saved"), HasToast(R.Flow, TEXT("UI_SAVE_SAVED")));
	return true;
}
