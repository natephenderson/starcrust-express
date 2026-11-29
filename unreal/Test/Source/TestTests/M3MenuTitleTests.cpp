// T-105 (code task T-106): Title, Name prompt, Route map, Order card and the Back rules of the menu flow layer (FMenuFlow). API contract: M3MenuHelpers.h.
// Spec: design/design_doc.md "Screens and flow (M3)", "Progression", "Save game (M3)" (Load and errors).

#include "M3MenuHelpers.h"
using namespace M3Menu;

namespace
{
	FString SlotPath() { return FProfileStore::GetSavePath(TestSlot()); }

	/** A saved game on the QA slot with a recognisable wallet. */
	void WriteSave(int32 Cheddar)
	{
		FProfileStore::Get().Cheddar = Cheddar;
		FProfileStore::Get().CourierName = TEXT("Saved Sam");
		FProfileStore::SaveActive();
		FProfileStore::FlushSaves();
		FProfileStore::ResetActive();
	}
}

// ---------------------------------------------------------------- Title

MENU_TEST(FMenuTitleNoSave, "Test.M3Menu.Title.WithoutASaveShowsStartGameOptionsQuitAndNoContinue")
bool FMenuTitleNoSave::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestTrue(TEXT("The flow starts on the Title"), F.GetScreen() == EMenuScreen::Title);
	const TArray<ETitleButton> B = F.GetTitleButtons();
	TestTrue(TEXT("Buttons: Start Game, Options, Quit in that order"), B == TArray<ETitleButton>({ ETitleButton::StartGame, ETitleButton::Options, ETitleButton::Quit }));
	return true;
}

MENU_TEST(FMenuTitleSave, "Test.M3Menu.Title.WithASaveShowsContinueNewGameOptionsQuitAndNoStartGame")
bool FMenuTitleSave::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(777);
	FMenuFlow F;
	const TArray<ETitleButton> B = F.GetTitleButtons();
	TestTrue(TEXT("Buttons: Continue, New Game, Options, Quit in that order"), B == TArray<ETitleButton>({ ETitleButton::Continue, ETitleButton::NewGame, ETitleButton::Options, ETitleButton::Quit }));
	TestFalse(TEXT("Start Game is replaced by New Game"), HasButton(B, ETitleButton::StartGame));
	return true;
}

MENU_TEST(FMenuTitleContinueNone, "Test.M3Menu.Title.ContinueWithoutASaveDoesNothingAndSaysSo")
bool FMenuTitleContinueNone::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestFalse(TEXT("Continue fails"), F.Continue());
	TestTrue(TEXT("Still on the Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("The message is UI_SAVE_NONE"), F.GetTitleMessageId() == FName(TEXT("UI_SAVE_NONE")));
	TestFalse(TEXT("No Game Loaded toast"), HasToast(F, TEXT("UI_SAVE_LOADED")));
	return true;
}

MENU_TEST(FMenuTitleContinue, "Test.M3Menu.Title.ContinueLoadsTheSaveOpensTheRouteMapAndToastsGameLoaded")
bool FMenuTitleContinue::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(777);
	FMenuFlow F;
	TestTrue(TEXT("Continue succeeds"), F.Continue());
	TestTrue(TEXT("The Route map is open"), F.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("The saved Cheddar is loaded"), FProfileStore::Get().Cheddar, 777);
	TestEqual(TEXT("The saved name is loaded"), FProfileStore::Get().CourierName, FString(TEXT("Saved Sam")));
	TestTrue(TEXT("The header shows it"), F.GetHeader().Cheddar == 777 && F.GetHeader().CourierName == TEXT("Saved Sam"));
	TestTrue(TEXT("Toast: Game Loaded"), HasToast(F, TEXT("UI_SAVE_LOADED")));
	TestTrue(TEXT("No message left on the Title"), F.GetTitleMessageId().IsNone());
	return true;
}

MENU_TEST(FMenuTitleStart, "Test.M3Menu.Title.StartGameAsksForANameDefaultsToPipCalzoniAndOpensTheRouteMap")
bool FMenuTitleStart::RunTest(const FString&)
{
	FSlotScope Slot;
	FProfileStore::Get().Cheddar = 999; // leftover in memory: a new game must not inherit it
	FMenuFlow F;
	TestTrue(TEXT("Start Game"), F.StartGame());
	TestTrue(TEXT("The name prompt opens"), F.GetScreen() == EMenuScreen::NamePrompt);
	TestTrue(TEXT("An empty name is accepted as the default"), F.SubmitName(TEXT("   ")));
	TestTrue(TEXT("The Route map opens"), F.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("The default name"), FProfileStore::Get().CourierName, FString(TEXT("Pip Calzoni")));
	TestEqual(TEXT("A fresh profile: no Cheddar"), FProfileStore::Get().Cheddar, 0);
	TestTrue(TEXT("The new game is written to disk at once"), FProfileStore::HasSave());
	return true;
}

MENU_TEST(FMenuTitleName, "Test.M3Menu.Title.ACustomNameIsKept")
bool FMenuTitleName::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	F.StartGame();
	TestTrue(TEXT("Submit"), F.SubmitName(TEXT("Dee Livery")));
	TestEqual(TEXT("Name"), FProfileStore::Get().CourierName, FString(TEXT("Dee Livery")));
	TestEqual(TEXT("Header name"), F.GetHeader().CourierName, FString(TEXT("Dee Livery")));
	FMenuFlow Other;
	TestFalse(TEXT("SubmitName outside the name prompt does nothing"), Other.SubmitName(TEXT("Nope")));
	TestEqual(TEXT("... the name is unchanged"), FProfileStore::Get().CourierName, FString(TEXT("Dee Livery")));
	return true;
}

MENU_TEST(FMenuTitleStartRefused, "Test.M3Menu.Title.StartGameIsRefusedWhenASaveExists")
bool FMenuTitleStartRefused::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(50);
	FMenuFlow F;
	TestFalse(TEXT("Start Game refused"), F.StartGame());
	TestTrue(TEXT("Still on the Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("The save is untouched"), FProfileStore::HasSave());
	return true;
}

MENU_TEST(FMenuTitleNewGameNoSave, "Test.M3Menu.Title.NewGameWithoutASaveSkipsTheConfirm")
bool FMenuTitleNewGameNoSave::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestTrue(TEXT("NewGame"), F.NewGame(false));
	TestTrue(TEXT("Straight to the name prompt"), F.GetScreen() == EMenuScreen::NamePrompt);
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	return true;
}

MENU_TEST(FMenuTitleNewGameAsks, "Test.M3Menu.Title.NewGameWithASaveAsksFirstAndNothingIsErasedYet")
bool FMenuTitleNewGameAsks::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(321);
	FMenuFlow F;
	F.NewGame(false);
	TestTrue(TEXT("The erase dialog is open"), F.GetConfirm() == EMenuConfirm::EraseSave);
	TestTrue(TEXT("Still on the Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("The save file is still there"), FProfileStore::HasSave());
	TestTrue(TEXT("Answer No"), F.Confirm(false));
	TestTrue(TEXT("The dialog closed"), F.GetConfirm() == EMenuConfirm::None);
	TestTrue(TEXT("Still on the Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("The save file is still there"), FProfileStore::HasSave());
	TestTrue(TEXT("Continue is still offered"), HasButton(F.GetTitleButtons(), ETitleButton::Continue));
	return true;
}

MENU_TEST(FMenuTitleNewGameBack, "Test.M3Menu.Title.BackClosesTheEraseDialogWithoutErasing")
bool FMenuTitleNewGameBack::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(321);
	FMenuFlow F;
	F.NewGame(false);
	TestTrue(TEXT("Back closes the dialog"), F.Back());
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	TestTrue(TEXT("The save is kept"), FProfileStore::HasSave());
	return true;
}

MENU_TEST(FMenuTitleNewGameErases, "Test.M3Menu.Title.ConfirmingNewGameErasesTheSaveAndOpensTheNamePrompt")
bool FMenuTitleNewGameErases::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(321);
	FMenuFlow F;
	F.NewGame(false);
	TestTrue(TEXT("Answer Yes"), F.Confirm(true));
	TestFalse(TEXT("The save file is gone"), FProfileStore::HasSave());
	TestFalse(TEXT("... from the disk"), IFileManager::Get().FileExists(*SlotPath()));
	TestEqual(TEXT("The active profile is a new game"), FProfileStore::Get().Cheddar, 0);
	TestTrue(TEXT("The name prompt opens"), F.GetScreen() == EMenuScreen::NamePrompt);
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	return true;
}

MENU_TEST(FMenuTitleNewGameDirect, "Test.M3Menu.Title.NewGameConfirmedInOneCallErasesToo")
bool FMenuTitleNewGameDirect::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(321);
	FMenuFlow F;
	TestTrue(TEXT("NewGame(true)"), F.NewGame(true));
	TestFalse(TEXT("The save is erased"), FProfileStore::HasSave());
	TestTrue(TEXT("The name prompt opens"), F.GetScreen() == EMenuScreen::NamePrompt);
	return true;
}

MENU_TEST(FMenuTitleErasedBack, "Test.M3Menu.Title.AfterEraseBackFromTheNamePromptShowsStartGameAndNoContinue")
bool FMenuTitleErasedBack::RunTest(const FString&)
{
	FSlotScope Slot;
	WriteSave(321);
	FMenuFlow F;
	F.NewGame(true);
	TestTrue(TEXT("Back leaves the name prompt"), F.Back());
	TestTrue(TEXT("Title"), F.GetScreen() == EMenuScreen::Title);
	const TArray<ETitleButton> B = F.GetTitleButtons();
	TestFalse(TEXT("No Continue (the save is gone)"), HasButton(B, ETitleButton::Continue));
	TestTrue(TEXT("Start Game is back"), HasButton(B, ETitleButton::StartGame));
	return true;
}

MENU_TEST(FMenuTitleQuit, "Test.M3Menu.Title.QuitAsksThenFiresTheQuitDelegate")
bool FMenuTitleQuit::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	int32 Quits = 0;
	F.OnQuitGame.AddLambda([&Quits]() { ++Quits; });
	F.QuitGame(false);
	TestTrue(TEXT("The quit dialog is open"), F.GetConfirm() == EMenuConfirm::QuitGame);
	TestEqual(TEXT("Not quit yet"), Quits, 0);
	F.Confirm(false);
	TestEqual(TEXT("Answering No does not quit"), Quits, 0);
	TestFalse(TEXT("WantsQuit false"), F.WantsQuit());
	F.QuitGame(false);
	F.Confirm(true);
	TestEqual(TEXT("Yes quits once"), Quits, 1);
	TestTrue(TEXT("WantsQuit"), F.WantsQuit());
	return true;
}

MENU_TEST(FMenuTitleOptions, "Test.M3Menu.Title.OptionsOpensAndBackReturnsToTheTitle")
bool FMenuTitleOptions::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestTrue(TEXT("Open"), F.OpenOptions());
	TestTrue(TEXT("Options"), F.GetScreen() == EMenuScreen::Options);
	TestTrue(TEXT("Back"), F.Back());
	TestTrue(TEXT("Title"), F.GetScreen() == EMenuScreen::Title);
	return true;
}

// ---------------------------------------------------------------- load errors

MENU_TEST(FMenuTitleCorrupt, "Test.M3Menu.Title.ACorruptSaveIsBackedUpTheTitleSaysSoAndOffersAStartGame")
bool FMenuTitleCorrupt::RunTest(const FString&)
{
	FSlotScope Slot;
	IFileManager::Get().MakeDirectory(*FSlotScope::Dir(), true);
	TArray<uint8> Junk;
	for (int32 i = 0; i < 200; ++i) { Junk.Add(static_cast<uint8>((i * 53 + 7) & 0xFF)); }
	if (!TestTrue(TEXT("Set-up: junk at the slot path"), FFileHelper::SaveArrayToFile(Junk, *SlotPath()))) { return false; }
	FMenuFlow F;
	TestTrue(TEXT("Continue is offered (a file exists)"), HasButton(F.GetTitleButtons(), ETitleButton::Continue));
	TestFalse(TEXT("Continue fails"), F.Continue());
	TestTrue(TEXT("Still on the Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("The message is UI_SAVE_CORRUPT"), F.GetTitleMessageId() == FName(TEXT("UI_SAVE_CORRUPT")));
	TArray<FString> Backups;
	for (const FString& N : FSlotScope::Files()) { if (N.EndsWith(TEXT(".bak"))) { Backups.Add(N); } }
	if (!TestEqual(TEXT("One backup file"), Backups.Num(), 1)) { return false; }
	TArray<uint8> Kept;
	FFileHelper::LoadFileToArray(Kept, *(FSlotScope::Dir() / Backups[0]));
	TestTrue(TEXT("The backup keeps the bytes"), Kept == Junk);
	const TArray<ETitleButton> B = F.GetTitleButtons();
	TestFalse(TEXT("No Continue any more"), HasButton(B, ETitleButton::Continue));
	TestTrue(TEXT("Start Game is offered"), HasButton(B, ETitleButton::StartGame));
	TestTrue(TEXT("Start Game works"), F.StartGame() && F.SubmitName(TEXT("")));
	TestTrue(TEXT("Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	TestTrue(TEXT("The backup survives the new game"), IFileManager::Get().FileExists(*(FSlotScope::Dir() / Backups[0])));
	return true;
}

MENU_TEST(FMenuTitleNewer, "Test.M3Menu.Title.ASaveFromANewerVersionIsNotLoadedAndNotTouched")
bool FMenuTitleNewer::RunTest(const FString&)
{
	FSlotScope Slot;
	UStarcrustSaveGame* Future = NewObject<UStarcrustSaveGame>(GetTransientPackage());
	Future->Cheddar = 4242;
	Future->SaveVersion = UStarcrustSaveGame::CurrentVersion + 1;
	if (!TestTrue(TEXT("Set-up"), UGameplayStatics::SaveGameToSlot(Future, TestSlot(), 0))) { return false; }
	TArray<uint8> Before;
	FFileHelper::LoadFileToArray(Before, *SlotPath());
	FMenuFlow F;
	TestFalse(TEXT("Continue fails"), F.Continue());
	TestTrue(TEXT("Still on the Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("The message is UI_SAVE_NEWER"), F.GetTitleMessageId() == FName(TEXT("UI_SAVE_NEWER")));
	TestNotEqual(TEXT("The newer save was not loaded"), FProfileStore::Get().Cheddar, 4242);
	TArray<uint8> After;
	FFileHelper::LoadFileToArray(After, *SlotPath());
	TestTrue(TEXT("The file is byte for byte the same"), Before == After);
	TestEqual(TEXT("No backup was made"), FSlotScope::Files().Num(), 1);
	return true;
}

// ---------------------------------------------------------------- Route map

MENU_TEST(FMenuRouteHeader, "Test.M3Menu.Route.TheHeaderShowsNameRankCheddarScrapAndRating")
bool FMenuRouteHeader::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.Cheddar = 120; P.ScrapInHold = 33; P.TotalCheddarEarned = 400;
	const FHeaderView H = F.GetHeader();
	TestEqual(TEXT("Name"), H.CourierName, FString(TEXT("Pip Calzoni")));
	TestTrue(TEXT("Rank: Courier at 400 earned"), H.RankUiId == FName(TEXT("UI_RANK_COURIER")));
	TestEqual(TEXT("Cheddar"), H.Cheddar, 120);
	TestEqual(TEXT("Scrap"), H.Scrap, 33);
	TestNearlyEqual(TEXT("Rating is the starting 3.0"), H.Rating, 3.f, 0.0001f);
	TestEqual(TEXT("Total stars"), H.TotalStars, 0);
	return true;
}

MENU_TEST(FMenuRouteRanks, "Test.M3Menu.Route.TheRankTitleFollowsTotalCheddarEarned")
bool FMenuRouteRanks::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	struct FCase { int32 Earned; const TCHAR* Id; };
	const FCase Cases[] = { { 0, TEXT("UI_RANK_TRAINEE") }, { 299, TEXT("UI_RANK_TRAINEE") }, { 300, TEXT("UI_RANK_COURIER") }, { 999, TEXT("UI_RANK_COURIER") }, { 1000, TEXT("UI_RANK_SENIOR") },
		{ 2499, TEXT("UI_RANK_SENIOR") }, { 2500, TEXT("UI_RANK_SHIFT_LEAD") }, { 5999, TEXT("UI_RANK_SHIFT_LEAD") }, { 6000, TEXT("UI_RANK_EMPLOYEE") } };
	for (const FCase& C : Cases)
	{
		FProfileStore::Get().TotalCheddarEarned = C.Earned;
		TestTrue(*FString::Printf(TEXT("%d earned is %s"), C.Earned, C.Id), F.GetHeader().RankUiId == FName(C.Id));
	}
	return true;
}

MENU_TEST(FMenuRouteCardsNew, "Test.M3Menu.Route.ANewGameShowsFourCardsOnlyTheCheddarRunOpenAndMarkedNew")
bool FMenuRouteCardsNew::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	const TArray<FRouteCardView> C = F.GetRouteCards();
	if (!TestEqual(TEXT("Four cards"), C.Num(), 4)) { return false; }
	for (int32 i = 0; i < 4; ++i) { TestEqual(*FString::Printf(TEXT("Card %d index"), i), C[i].Index, i); }
	TestTrue(TEXT("Card 1 is the Cheddar Reach Run"), C[0].Id == ETunnelId::CheddarReachRun && C[0].NameUiId == FName(TEXT("UI_TUNNEL_CHEDDAR_NAME")));
	TestTrue(TEXT("Cheddar: open"), !C[0].bLocked && C[0].bCanOpen && !C[0].bComingSoon);
	TestTrue(TEXT("Cheddar: marked New!"), C[0].bNew);
	TestEqual(TEXT("Cheddar: no best stars"), C[0].BestStars, 0);
	TestEqual(TEXT("Cheddar: fare 40"), C[0].Fare, 40);
	TestTrue(TEXT("Cheddar: Easy"), C[0].Difficulty == ETunnelDifficulty::Easy);
	TestTrue(TEXT("Cheddar: junction"), C[0].JunctionUiId == FName(TEXT("UI_JUNCTION_CRUST_NAME")));
	TestTrue(TEXT("Sauce: locked, needs 2, has 0"), C[1].bLocked && C[1].NeedStars == 2 && C[1].HaveStars == 0 && !C[1].bCanOpen);
	TestEqual(TEXT("Sauce: fare 70"), C[1].Fare, 70);
	TestTrue(TEXT("Sauce: Medium"), C[1].Difficulty == ETunnelDifficulty::Medium);
	TestFalse(TEXT("Sauce: a locked card is not marked New"), C[1].bNew);
	TestTrue(TEXT("Rings: locked, needs 6, has 0"), C[2].bLocked && C[2].NeedStars == 6 && C[2].HaveStars == 0 && !C[2].bCanOpen);
	TestEqual(TEXT("Rings: fare 110"), C[2].Fare, 110);
	TestTrue(TEXT("Rings: Hard"), C[2].Difficulty == ETunnelDifficulty::Hard);
	TestTrue(TEXT("Gorgonzola Gap: Coming Soon, cannot be opened"), C[3].bComingSoon && !C[3].bCanOpen);
	TestFalse(TEXT("Gorgonzola Gap: not New"), C[3].bNew);
	TestTrue(TEXT("Gorgonzola Gap: named"), C[3].NameUiId == FName(TEXT("UI_TUNNEL_GAP_NAME")));
	TestEqual(TEXT("The map opens on card 1"), F.GetRouteFocus(), 0);
	return true;
}

MENU_TEST(FMenuRouteCardsRecords, "Test.M3Menu.Route.CardsShowBestStarsBestTimeAndLoseNewOnceDelivered")
bool FMenuRouteCardsRecords::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.Tunnels[0] = { true, 4, 300.f, 28.5f, 2, 0 };
	P.Tunnels[1] = { true, 0, 0.f, 0.f, 0, 1 }; // unlocked, never delivered (one fail)
	const TArray<FRouteCardView> C = F.GetRouteCards();
	TestEqual(TEXT("Cheddar best stars"), C[0].BestStars, 4);
	TestNearlyEqual(TEXT("Cheddar best time"), C[0].BestTimeSec, 28.5f, 0.001f);
	TestFalse(TEXT("Cheddar: delivered, so not New"), C[0].bNew);
	TestTrue(TEXT("Sauce: unlocked and openable"), !C[1].bLocked && C[1].bCanOpen);
	TestTrue(TEXT("Sauce: never delivered, so New"), C[1].bNew);
	TestEqual(TEXT("Total stars in the header"), F.GetHeader().TotalStars, 4);
	TestEqual(TEXT("Rings: has 4 of 6"), C[2].HaveStars, 4);
	TestTrue(TEXT("Rings: still locked"), C[2].bLocked);
	return true;
}

MENU_TEST(FMenuRouteStaysUnlocked, "Test.M3Menu.Route.AnUnlockedTunnelStaysOpenEvenBelowTheStarTotal")
bool FMenuRouteStaysUnlocked::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	FProfileStore::Get().Tunnels[2].bUnlocked = true; // zero stars anywhere
	const TArray<FRouteCardView> C = F.GetRouteCards();
	TestTrue(TEXT("Rings is open on the saved flag"), !C[2].bLocked && C[2].bCanOpen);
	return true;
}

MENU_TEST(FMenuRouteScrapReminder, "Test.M3Menu.Route.TheScrapReminderShowsOnlyWhenTheHoldIsNotEmpty")
bool FMenuRouteScrapReminder::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestEqual(TEXT("Empty hold"), F.GetHeader().Scrap, 0);
	FProfileStore::Get().ScrapInHold = 12;
	TestEqual(TEXT("12 in the hold"), F.GetHeader().Scrap, 12);
	return true;
}

MENU_TEST(FMenuRouteSelectLocked, "Test.M3Menu.Route.ALockedTunnelCannotBeSelectedOrLaunched")
bool FMenuRouteSelectLocked::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestFalse(TEXT("SelectCard(1) Sauce locked"), F.SelectCard(1));
	TestFalse(TEXT("SelectTunnel Rings locked"), F.SelectTunnel(ETunnelId::PepperoniRingsLoop, 0.f));
	TestTrue(TEXT("Still on the Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	TestFalse(TEXT("Launch without an order card"), F.Launch());
	TestTrue(TEXT("Still on the Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	return true;
}

MENU_TEST(FMenuRouteComingSoon, "Test.M3Menu.Route.ComingSoonCannotBeOpenedAndOutOfRangeIsRefused")
bool FMenuRouteComingSoon::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	for (FTunnelRecord& R : P.Tunnels) { R.bUnlocked = true; R.BestStars = 5; }
	TestFalse(TEXT("SelectCard(3) Gorgonzola Gap"), F.SelectCard(3));
	TestFalse(TEXT("SelectCard(4)"), F.SelectCard(4));
	TestFalse(TEXT("SelectCard(-1)"), F.SelectCard(-1));
	TestTrue(TEXT("Still on the Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	return true;
}

MENU_TEST(FMenuRouteSelectOk, "Test.M3Menu.Route.AnUnlockedTunnelOpensItsOrderCard")
bool FMenuRouteSelectOk::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestTrue(TEXT("SelectCard(0)"), F.SelectCard(0));
	TestTrue(TEXT("Order card"), F.GetScreen() == EMenuScreen::OrderCard);
	return true;
}

// ---------------------------------------------------------------- Order card

MENU_TEST(FMenuOrderCheddar, "Test.M3Menu.Order.TheCheddarRunShowsAWalkInWithThePlainScoreQuipAndFare40")
bool FMenuOrderCheddar::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	F.SelectTunnel(ETunnelId::CheddarReachRun, 0.7f);
	const FOrderCardInfo O = F.GetOrderCard();
	TestTrue(TEXT("Tunnel"), O.Tunnel == ETunnelId::CheddarReachRun);
	TestTrue(TEXT("Customer None"), O.Customer == ECustomerType::None);
	TestTrue(TEXT("Quirk line"), O.QuirkUiId == FName(TEXT("UI_CUSTTYPE_NONE_QUIRK")));
	TestEqual(TEXT("Fare"), O.Fare, 40);
	return true;
}

MENU_TEST(FMenuOrderSauce, "Test.M3Menu.Order.SauceNebulaPicksACustomerFromItsRosterAndShowsTheQuirk")
bool FMenuOrderSauce::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	FProfileStore::Get().Tunnels[1].bUnlocked = true;
	F.SelectTunnel(ETunnelId::SauceNebulaBypass, 0.f);
	FOrderCardInfo O = F.GetOrderCard();
	TestTrue(TEXT("Roll 0: the Clock-Watcher"), O.Customer == ECustomerType::ClockWatcher);
	TestTrue(TEXT("Its name"), O.CustomerUiId == FName(TEXT("UI_CUSTTYPE_CLOCK")));
	TestTrue(TEXT("Its quirk"), O.QuirkUiId == FName(TEXT("UI_CUSTTYPE_CLOCK_QUIRK")));
	TestEqual(TEXT("Fare 70"), O.Fare, 70);
	TestTrue(TEXT("Back to the map"), F.Back());
	F.SelectTunnel(ETunnelId::SauceNebulaBypass, 1.f);
	O = F.GetOrderCard();
	TestTrue(TEXT("Roll 1: the Cheapskate"), O.Customer == ECustomerType::Cheapskate);
	TestTrue(TEXT("Its quirk"), O.QuirkUiId == FName(TEXT("UI_CUSTTYPE_CHEAP_QUIRK")));
	return true;
}

MENU_TEST(FMenuOrderRings, "Test.M3Menu.Order.PepperoniRingsPicksFromItsOwnRosterWithFare110")
bool FMenuOrderRings::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	FProfileStore::Get().Tunnels[2].bUnlocked = true;
	F.SelectTunnel(ETunnelId::PepperoniRingsLoop, 0.3f); // floor(0.3 x 4) = 1: the Critic
	const FOrderCardInfo O = F.GetOrderCard();
	TestTrue(TEXT("The Critic"), O.Customer == ECustomerType::Critic);
	TestTrue(TEXT("Quirk"), O.QuirkUiId == FName(TEXT("UI_CUSTTYPE_CRITIC_QUIRK")));
	TestEqual(TEXT("Fare 110"), O.Fare, 110);
	return true;
}

MENU_TEST(FMenuOrderBack, "Test.M3Menu.Order.BackReturnsToTheRouteMapWithoutLaunching")
bool FMenuOrderBack::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	int32 Opens = 0;
	F.OnOpenMap.AddLambda([&Opens](const FString&) { ++Opens; });
	F.SelectTunnel(ETunnelId::CheddarReachRun, 0.f);
	TestTrue(TEXT("Back"), F.Back());
	TestTrue(TEXT("Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("No map opened"), Opens, 0);
	return true;
}

MENU_TEST(FMenuOrderLaunch, "Test.M3Menu.Order.LaunchOpensTheTunnelMapAndGoesToTheCountdown")
bool FMenuOrderLaunch::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	FProfileStore::Get().Tunnels[1].bUnlocked = true;
	TArray<FString> Opened;
	F.OnOpenMap.AddLambda([&Opened](const FString& P) { Opened.Add(P); });
	F.SelectTunnel(ETunnelId::SauceNebulaBypass, 0.f);
	TestTrue(TEXT("Launch"), F.Launch());
	TestTrue(TEXT("Countdown"), F.GetScreen() == EMenuScreen::Countdown);
	if (TestEqual(TEXT("One map opened"), Opened.Num(), 1))
	{
		const FTunnelInfo* Info = FTunnelRegistry::Find(ETunnelId::SauceNebulaBypass);
		TestEqual(TEXT("It is the tunnel's map"), Opened[0], Info ? Info->MapPath : FString());
	}
	return true;
}

MENU_TEST(FMenuOrderLaunchElsewhere, "Test.M3Menu.Order.LaunchOutsideTheOrderCardIsRefused")
bool FMenuOrderLaunchElsewhere::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestFalse(TEXT("Launch on the Title"), F.Launch());
	ToRoute(F);
	TestFalse(TEXT("Launch on the Route map"), F.Launch());
	TestTrue(TEXT("Still on the Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	return true;
}

// ---------------------------------------------------------------- Back and the transitions of the flow diagram

MENU_TEST(FMenuBackOneStep, "Test.M3Menu.Back.AlwaysStepsBackExactlyOneScreen")
bool FMenuBackOneStep::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestTrue(TEXT("Garage"), F.OpenGarage());
	TestTrue(TEXT("Back"), F.Back());
	TestTrue(TEXT("Route map (not the Title)"), F.GetScreen() == EMenuScreen::RouteMap);
	TestTrue(TEXT("Profile"), F.OpenProfile());
	TestTrue(TEXT("Back"), F.Back());
	TestTrue(TEXT("Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	TestTrue(TEXT("Options from the Route map"), F.OpenOptions());
	TestTrue(TEXT("Back"), F.Back());
	TestTrue(TEXT("Route map"), F.GetScreen() == EMenuScreen::RouteMap);
	TestTrue(TEXT("Back from the Route map"), F.Back());
	TestTrue(TEXT("Title"), F.GetScreen() == EMenuScreen::Title);
	TestFalse(TEXT("Back on the Title does nothing"), F.Back());
	TestTrue(TEXT("Still the Title"), F.GetScreen() == EMenuScreen::Title);
	return true;
}

MENU_TEST(FMenuBackNamePrompt, "Test.M3Menu.Back.TheNamePromptBacksOutToTheTitle")
bool FMenuBackNamePrompt::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	F.StartGame();
	TestTrue(TEXT("Back"), F.Back());
	TestTrue(TEXT("Title"), F.GetScreen() == EMenuScreen::Title);
	TestFalse(TEXT("No save was written by backing out"), FProfileStore::HasSave());
	return true;
}

MENU_TEST(FMenuBackToTitleKeepsTheGame, "Test.M3Menu.Back.RouteMapBackToTitleThenContinueReturnsToTheSavedGame")
bool FMenuBackToTitleKeepsTheGame::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	FProfileStore::Get().Cheddar = 55;
	FProfileStore::SaveActive();
	F.Back();
	TestTrue(TEXT("Title"), F.GetScreen() == EMenuScreen::Title);
	TestTrue(TEXT("Continue is shown"), HasButton(F.GetTitleButtons(), ETitleButton::Continue));
	TestTrue(TEXT("Continue"), F.Continue());
	TestEqual(TEXT("The game is as it was"), FProfileStore::Get().Cheddar, 55);
	return true;
}

MENU_TEST(FMenuBackGarageProfileOnlyFromRoute, "Test.M3Menu.Back.GarageAndProfileOpenOnlyFromTheRouteMap")
bool FMenuBackGarageProfileOnlyFromRoute::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestFalse(TEXT("Garage from the Title"), F.OpenGarage());
	TestFalse(TEXT("Profile from the Title"), F.OpenProfile());
	ToRoute(F);
	F.OpenGarage();
	TestFalse(TEXT("Profile from the Garage"), F.OpenProfile());
	TestTrue(TEXT("Still in the Garage"), F.GetScreen() == EMenuScreen::Garage);
	F.Back();
	F.SelectTunnel(ETunnelId::CheddarReachRun, 0.f);
	TestFalse(TEXT("Garage from the Order card"), F.OpenGarage());
	TestFalse(TEXT("Options from the Order card"), F.OpenOptions());
	TestTrue(TEXT("Still on the Order card"), F.GetScreen() == EMenuScreen::OrderCard);
	return true;
}
