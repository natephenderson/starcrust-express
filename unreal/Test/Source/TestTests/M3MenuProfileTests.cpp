// T-105 (code task T-106): the Profile and Options screens of the menu flow, and the toasts. API contract: M3MenuHelpers.h.
// Spec: design/design_doc.md "Screens and flow (M3)" (Profile, Options, Messages), "Progression" (ranks), "Save game (M3)" (when it saves).

#include "M3MenuHelpers.h"
using namespace M3Menu;

// ---------------------------------------------------------------- Profile

MENU_TEST(FMenuProfileNew, "Test.M3Menu.Profile.ANewGameShowsTheStarterReviewsRatingThreeAndNoBestOrWorst")
bool FMenuProfileNew::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestTrue(TEXT("Open"), F.OpenProfile());
	TestTrue(TEXT("Profile screen"), F.GetScreen() == EMenuScreen::Profile);
	const FProfileView V = F.GetProfileView();
	TestEqual(TEXT("Name"), V.Name, FString(TEXT("Pip Calzoni")));
	TestTrue(TEXT("Trainee"), V.RankUiId == FName(TEXT("UI_RANK_TRAINEE")));
	TestNearlyEqual(TEXT("Rating 3.0"), V.Rating, 3.f, 0.0001f);
	TestEqual(TEXT("Trend flat"), V.Trend, 0);
	TestEqual(TEXT("Five starter reviews"), V.Recent.Num(), 5);
	for (const FReviewRecord& R : V.Recent) { TestTrue(TEXT("Each is a 3 star placeholder"), R.bPlaceholder && R.Stars == 3); }
	TestFalse(TEXT("No best or worst yet"), V.bHasBestWorst);
	TestEqual(TEXT("Three tunnel records"), V.Tunnels.Num(), 3);
	TestEqual(TEXT("Earned 0"), V.TotalEarned, 0);
	TestEqual(TEXT("300 to the next rank"), V.NextRankNeed, 300);
	TestFalse(TEXT("No Top Rated badge"), V.bTopRated);
	TestFalse(TEXT("No paper hat"), V.bHrHat);
	TestTrue(TEXT("Back to the Route map"), F.Back() && F.GetScreen() == EMenuScreen::RouteMap);
	return true;
}

MENU_TEST(FMenuProfileReviews, "Test.M3Menu.Profile.RecentReviewsAreNewestFirstCappedAtTwentyAndBestAndWorstShow")
bool FMenuProfileReviews::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	for (int32 i = 0; i < 25; ++i) { P.AddReview(Review(1 + (i % 5), static_cast<ETunnelId>(i % 3))); }
	F.OpenProfile();
	const FProfileView V = F.GetProfileView();
	if (!TestEqual(TEXT("At most 20 shown"), V.Recent.Num(), 20)) { return false; }
	TestEqual(TEXT("The newest is first (i = 24: 5 stars)"), V.Recent[0].Stars, 5);
	TestEqual(TEXT("... then i = 23: 4 stars"), V.Recent[1].Stars, 4);
	TestTrue(TEXT("Best and worst are known"), V.bHasBestWorst);
	TestEqual(TEXT("Best is 5 stars"), V.Best.Stars, 5);
	TestEqual(TEXT("Worst is 1 star"), V.Worst.Stars, 1);
	TestNearlyEqual(TEXT("Rating matches the profile"), V.Rating, P.GetDriverRating(), 0.0001f);
	return true;
}

MENU_TEST(FMenuProfileBadges, "Test.M3Menu.Profile.TopRatedShowsFromFourPointFiveAndThePaperHatBelowTwoPointZero")
bool FMenuProfileBadges::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	F.OpenProfile();
	AddReviews(P, 14, 5); // (15 + 70) / 19 = 4.47
	FProfileView V = F.GetProfileView();
	TestTrue(TEXT("Under 4.5 is not Top Rated"), V.Rating < 4.5f && !V.bTopRated);
	AddReviews(P, 1, 5); // (15 + 75) / 20 = 4.5 exactly
	V = F.GetProfileView();
	TestNearlyEqual(TEXT("Rating is 4.5"), V.Rating, 4.5f, 0.0001f);
	TestTrue(TEXT("4.5 is Top Rated"), V.bTopRated);
	TestFalse(TEXT("... and no paper hat"), V.bHrHat);
	TestEqual(TEXT("Trend is up"), V.Trend, 1);
	AddReviews(P, 20, 2); // the window is now twenty 2-star reviews: 2.0
	V = F.GetProfileView();
	TestNearlyEqual(TEXT("Rating is 2.0"), V.Rating, 2.f, 0.0001f);
	TestFalse(TEXT("2.0 is not below 2.0: no hat"), V.bHrHat);
	AddReviews(P, 1, 1);
	V = F.GetProfileView();
	TestTrue(TEXT("Under 2.0: the paper hat"), V.Rating < 2.f && V.bHrHat);
	TestFalse(TEXT("... and not Top Rated"), V.bTopRated);
	TestEqual(TEXT("Trend is down"), V.Trend, -1);
	return true;
}

MENU_TEST(FMenuProfileRecords, "Test.M3Menu.Profile.TunnelRecordsTotalEarnedAndTheNextRankShow")
bool FMenuProfileRecords::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.Tunnels[0] = { true, 4, 321.5f, 28.25f, 9, 2 };
	P.TotalCheddarEarned = 1234;
	F.OpenProfile();
	const FProfileView V = F.GetProfileView();
	TestEqual(TEXT("Best stars"), V.Tunnels[0].BestStars, 4);
	TestNearlyEqual(TEXT("Best time"), V.Tunnels[0].BestTimeSec, 28.25f, 0.001f);
	TestEqual(TEXT("Deliveries"), V.Tunnels[0].Deliveries, 9);
	TestEqual(TEXT("Fails"), V.Tunnels[0].Fails, 2);
	TestEqual(TEXT("Total earned"), V.TotalEarned, 1234);
	TestTrue(TEXT("Senior Courier"), V.RankUiId == FName(TEXT("UI_RANK_SENIOR")));
	TestEqual(TEXT("2500 - 1234 to the next rank"), V.NextRankNeed, 1266);
	P.TotalCheddarEarned = 6000;
	TestEqual(TEXT("At the top rank nothing is needed"), F.GetProfileView().NextRankNeed, 0);
	return true;
}

MENU_TEST(FMenuProfileRename, "Test.M3Menu.Profile.RenamingTheCourierSavesAndABlankNameIsRefused")
bool FMenuProfileRename::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestFalse(TEXT("Rename outside the Profile"), F.RenameCourier(TEXT("Nope")));
	F.OpenProfile();
	const int32 Saves = FProfileStore::GetSaveCount();
	TestFalse(TEXT("Blank refused"), F.RenameCourier(TEXT("  ")));
	TestEqual(TEXT("Name unchanged"), FProfileStore::Get().CourierName, FString(TEXT("Pip Calzoni")));
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	TestTrue(TEXT("Rename"), F.RenameCourier(TEXT("Sal Mander")));
	TestEqual(TEXT("Name"), FProfileStore::Get().CourierName, FString(TEXT("Sal Mander")));
	TestEqual(TEXT("One save"), FProfileStore::GetSaveCount(), Saves + 1);
	TestEqual(TEXT("The view shows it"), F.GetProfileView().Name, FString(TEXT("Sal Mander")));
	return true;
}

// ---------------------------------------------------------------- Options

MENU_TEST(FMenuOptionsStored, "Test.M3Menu.Options.EveryOptionIsStoredInTheProfileSettings")
bool FMenuOptionsStored::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	TestTrue(TEXT("Open"), F.OpenOptions());
	TestNearlyEqual(TEXT("Music default 1"), F.GetOption(EMenuOption::MusicVolume), 1.f, 0.0001f);
	TestTrue(TEXT("Music"), F.SetOption(EMenuOption::MusicVolume, 0.35f));
	TestTrue(TEXT("Effects"), F.SetOption(EMenuOption::EffectsVolume, 0.65f));
	TestTrue(TEXT("Invert Y"), F.SetOption(EMenuOption::InvertY, 1.f));
	TestTrue(TEXT("Reticle Nudge"), F.SetOption(EMenuOption::ReticleNudge, 1.f));
	TestTrue(TEXT("Bullet Time"), F.SetOption(EMenuOption::BulletTime, 1.f));
	TestTrue(TEXT("Reduce Shake"), F.SetOption(EMenuOption::ReduceShake, 1.f));
	TestTrue(TEXT("Reduce Blur"), F.SetOption(EMenuOption::ReduceBlur, 1.f));
	const FStarcrustSettings& S = FProfileStore::Get().Settings;
	TestNearlyEqual(TEXT("Music"), S.MusicVolume, 0.35f, 0.0001f);
	TestNearlyEqual(TEXT("Effects"), S.EffectsVolume, 0.65f, 0.0001f);
	TestTrue(TEXT("The five switches"), S.bInvertY && S.bReticleNudge && S.bBulletTime && S.bReduceShake && S.bReduceBlur);
	TestNearlyEqual(TEXT("GetOption music"), F.GetOption(EMenuOption::MusicVolume), 0.35f, 0.0001f);
	TestNearlyEqual(TEXT("GetOption bool reads 1"), F.GetOption(EMenuOption::ReduceBlur), 1.f, 0.0001f);
	TestTrue(TEXT("A switch turns off again"), F.SetOption(EMenuOption::BulletTime, 0.f));
	TestFalse(TEXT("... in the profile"), FProfileStore::Get().Settings.bBulletTime);
	return true;
}

MENU_TEST(FMenuOptionsClamp, "Test.M3Menu.Options.VolumesClampToZeroAndOne")
bool FMenuOptionsClamp::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	F.SetOption(EMenuOption::MusicVolume, 4.f);
	F.SetOption(EMenuOption::EffectsVolume, -2.f);
	TestNearlyEqual(TEXT("Music clamps to 1"), F.GetOption(EMenuOption::MusicVolume), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Effects clamps to 0"), F.GetOption(EMenuOption::EffectsVolume), 0.f, 0.0001f);
	return true;
}

MENU_TEST(FMenuOptionsSaved, "Test.M3Menu.Options.AChangeIsAutosavedAndSurvivesAReload")
bool FMenuOptionsSaved::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	F.SetOption(EMenuOption::MusicVolume, 0.2f);
	TestEqual(TEXT("One save for the change"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("Toast: saved"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	F.SetOption(EMenuOption::ReduceShake, 1.f);
	TestEqual(TEXT("Two saves for two changes"), FProfileStore::GetSaveCount(), Saves + 2);
	FProfileStore::FlushSaves();
	FProfileStore::ResetActive();
	TestNearlyEqual(TEXT("Set-up: a new game has music 1"), FProfileStore::Get().Settings.MusicVolume, 1.f, 0.0001f);
	FMenuFlow Fresh;
	TestTrue(TEXT("Continue loads the file"), Fresh.Continue());
	Fresh.OpenOptions();
	TestNearlyEqual(TEXT("Music is back"), Fresh.GetOption(EMenuOption::MusicVolume), 0.2f, 0.0001f);
	TestNearlyEqual(TEXT("Reduce Shake is back"), Fresh.GetOption(EMenuOption::ReduceShake), 1.f, 0.0001f);
	return true;
}

MENU_TEST(FMenuOptionsScreens, "Test.M3Menu.Options.TheSameScreenOpensFromTitleAndRouteMapAndNotFromTheGarage")
bool FMenuOptionsScreens::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	TestFalse(TEXT("SetOption off the Options screen"), F.SetOption(EMenuOption::InvertY, 1.f));
	TestFalse(TEXT("... nothing changed"), FProfileStore::Get().Settings.bInvertY);
	TestTrue(TEXT("From the Title"), F.OpenOptions());
	TestTrue(TEXT("SetOption works there"), F.SetOption(EMenuOption::InvertY, 1.f));
	F.Back();
	ToRoute(F);
	TestTrue(TEXT("From the Route map"), F.OpenOptions());
	F.Back();
	F.OpenGarage();
	TestFalse(TEXT("Not from the Garage"), F.OpenOptions());
	return true;
}

// ---------------------------------------------------------------- Toasts

MENU_TEST(FMenuToastsClear, "Test.M3Menu.Toasts.ClearToastsEmptiesTheListAndOpeningAScreenToastsNothing")
bool FMenuToastsClear::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	F.OpenOptions();
	F.SetOption(EMenuOption::InvertY, 1.f);
	TestTrue(TEXT("A toast is up"), F.GetToasts().Num() > 0);
	F.ClearToasts();
	TestEqual(TEXT("Cleared"), F.GetToasts().Num(), 0);
	F.Back();
	F.OpenOptions();
	TestEqual(TEXT("Opening a screen saves nothing and toasts nothing"), F.GetToasts().Num(), 0);
	return true;
}
