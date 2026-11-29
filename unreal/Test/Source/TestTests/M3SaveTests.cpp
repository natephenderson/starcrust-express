// T-099 (code task T-100): the save game (Design Doc: Save game (M3)): the slot 0 path, the version, a round trip of every field, autosave, a corrupt save (backed up, never deleted),
// a save from a newer game (refused, untouched), the rating recomputed from the history on load. Every test works in its own QA slot ("QaM3Slot"), never the player's. API contract: M3Helpers.h.

#include "M3Helpers.h"
using namespace M3;

namespace
{
	FString SlotPath() { return FProfileStore::GetSavePath(TestSlot()); }

	/** Reads the slot file with the ENGINE api (so the file format is the engine's SaveGame, as the doc says). Null when there is none. */
	UStarcrustSaveGame* ReadFile()
	{
		FProfileStore::FlushSaves();
		if (!UGameplayStatics::DoesSaveGameExist(TestSlot(), 0)) { return nullptr; }
		return Cast<UStarcrustSaveGame>(UGameplayStatics::LoadGameFromSlot(TestSlot(), 0));
	}

	/** A profile with something in every field. */
	void Fill(UStarcrustSaveGame& P)
	{
		P.CourierName = TEXT("Nate Test");
		P.Cheddar = 1234;
		P.TotalCheddarEarned = 4321;
		P.ScrapInHold = 77;
		P.Tunnels[0] = { true, 4, 321.5f, 28.25f, 9, 2 };
		P.Tunnels[1] = { true, 3, 222.25f, 41.5f, 5, 1 };
		P.Tunnels[2] = { false, 0, 0.f, 0.f, 0, 3 };
		P.Reviews.Reset();
		for (int32 i = 0; i < 7; ++i)
		{
			FReviewRecord R = Review(1 + (i % 5), static_cast<ETunnelId>(i % 3));
			R.Customer = i % 2 ? ECustomerType::Critic : ECustomerType::None;
			R.TimeLeftSec = 3.5f + i;
			R.PizzaCondition = 0.1f * i;
			R.CommentIds = { FName(*FString::Printf(TEXT("REV_TIME_%03d"), i)), FName(*FString::Printf(TEXT("REV_PZ_%03d"), i)) };
			R.TagIds = { FName(TEXT("UI_REVIEW_TAG_FAST")), FName(*FString::Printf(TEXT("UI_REVIEW_TAG_%d"), i)) };
			R.bPlaceholder = i < 2;
			P.AddReview(R);
		}
		P.UpgradeLevels = { 1, 2, 3, 4, 5, 0, 2 };
		P.OwnedCosmetics.Add(FName(TEXT("Paint_GoldCrust")));
		P.OwnedCosmetics.Add(FName(TEXT("Trail_Confetti")));
		P.EquippedCosmetics[static_cast<int32>(ECosmeticGroup::Paint)] = FName(TEXT("Paint_GoldCrust"));
		P.EquippedCosmetics[static_cast<int32>(ECosmeticGroup::Trail)] = FName(TEXT("Trail_Confetti"));
		P.Settings.MusicVolume = 0.35f;
		P.Settings.EffectsVolume = 0.65f;
		P.Settings.bInvertY = true;
		P.Settings.bReticleNudge = true;
		P.Settings.bBulletTime = true;
		P.Settings.bReduceShake = true;
		P.Settings.bReduceBlur = true;
		P.HintsShown = { FName(TEXT("Hint_Boost")), FName(TEXT("Hint_Laser")) };
	}

	void SameReview(FAutomationTestBase& T, const FString& N, const FReviewRecord& A, const FReviewRecord& B)
	{
		T.TestTrue(*(N + TEXT(": tunnel")), A.Tunnel == B.Tunnel);
		T.TestTrue(*(N + TEXT(": customer")), A.Customer == B.Customer);
		T.TestEqual(*(N + TEXT(": stars")), A.Stars, B.Stars);
		T.TestNearlyEqual(*(N + TEXT(": time left")), A.TimeLeftSec, B.TimeLeftSec, 0.0001f);
		T.TestNearlyEqual(*(N + TEXT(": pizza")), A.PizzaCondition, B.PizzaCondition, 0.0001f);
		T.TestTrue(*(N + TEXT(": comment ids")), A.CommentIds == B.CommentIds);
		T.TestTrue(*(N + TEXT(": tag ids")), A.TagIds == B.TagIds);
		T.TestEqual(*(N + TEXT(": placeholder")), A.bPlaceholder, B.bPlaceholder);
	}

	void SameProfile(FAutomationTestBase& T, const UStarcrustSaveGame& A, const UStarcrustSaveGame& B)
	{
		T.TestEqual(TEXT("Courier name"), A.CourierName, B.CourierName);
		T.TestEqual(TEXT("Cheddar"), A.Cheddar, B.Cheddar);
		T.TestEqual(TEXT("Total Cheddar earned"), A.TotalCheddarEarned, B.TotalCheddarEarned);
		T.TestEqual(TEXT("Scrap in the hold"), A.ScrapInHold, B.ScrapInHold);
		T.TestEqual(TEXT("Save version"), A.SaveVersion, B.SaveVersion);
		if (!T.TestEqual(TEXT("Tunnel records"), A.Tunnels.Num(), B.Tunnels.Num())) { return; }
		for (int32 i = 0; i < A.Tunnels.Num(); ++i)
		{
			const FString N = FString::Printf(TEXT("Tunnel %d"), i);
			T.TestEqual(*(N + TEXT(": unlocked")), A.Tunnels[i].bUnlocked, B.Tunnels[i].bUnlocked);
			T.TestEqual(*(N + TEXT(": best stars")), A.Tunnels[i].BestStars, B.Tunnels[i].BestStars);
			T.TestNearlyEqual(*(N + TEXT(": best score")), A.Tunnels[i].BestScore, B.Tunnels[i].BestScore, 0.0001f);
			T.TestNearlyEqual(*(N + TEXT(": best time")), A.Tunnels[i].BestTimeSec, B.Tunnels[i].BestTimeSec, 0.0001f);
			T.TestEqual(*(N + TEXT(": deliveries")), A.Tunnels[i].Deliveries, B.Tunnels[i].Deliveries);
			T.TestEqual(*(N + TEXT(": fails")), A.Tunnels[i].Fails, B.Tunnels[i].Fails);
		}
		if (!T.TestEqual(TEXT("Review count"), A.Reviews.Num(), B.Reviews.Num())) { return; }
		for (int32 i = 0; i < A.Reviews.Num(); ++i) { SameReview(T, FString::Printf(TEXT("Review %d"), i), A.Reviews[i], B.Reviews[i]); }
		SameReview(T, TEXT("Best review"), A.BestReview, B.BestReview);
		SameReview(T, TEXT("Worst review"), A.WorstReview, B.WorstReview);
		T.TestTrue(TEXT("Upgrade levels"), A.UpgradeLevels == B.UpgradeLevels);
		T.TestTrue(TEXT("Owned cosmetics"), A.OwnedCosmetics == B.OwnedCosmetics);
		T.TestTrue(TEXT("Equipped cosmetics"), A.EquippedCosmetics == B.EquippedCosmetics);
		T.TestNearlyEqual(TEXT("Music volume"), A.Settings.MusicVolume, B.Settings.MusicVolume, 0.0001f);
		T.TestNearlyEqual(TEXT("Effects volume"), A.Settings.EffectsVolume, B.Settings.EffectsVolume, 0.0001f);
		T.TestEqual(TEXT("Invert Y"), A.Settings.bInvertY, B.Settings.bInvertY);
		T.TestEqual(TEXT("Reticle Nudge"), A.Settings.bReticleNudge, B.Settings.bReticleNudge);
		T.TestEqual(TEXT("Bullet Time"), A.Settings.bBulletTime, B.Settings.bBulletTime);
		T.TestEqual(TEXT("Reduce Shake"), A.Settings.bReduceShake, B.Settings.bReduceShake);
		T.TestEqual(TEXT("Reduce Blur"), A.Settings.bReduceBlur, B.Settings.bReduceBlur);
		T.TestTrue(TEXT("Hints shown"), A.HintsShown == B.HintsShown);
		T.TestNearlyEqual(TEXT("Driver rating"), A.GetDriverRating(), B.GetDriverRating(), 0.0001f);
	}
}

// ---------------------------------------------------------------- path and version

M3_TEST(FM3SavePath, "Test.Save.Path.SlotZeroLivesInSavedSaveGames")
bool FM3SavePath::RunTest(const FString&)
{
	const FString Expect = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SaveGames") / TEXT("Slot0.sav"));
	const FString Got = FPaths::ConvertRelativePathToFull(FProfileStore::GetSavePath(TEXT("Slot0")));
	TestEqual(TEXT("Saved/SaveGames/Slot0.sav"), Got, Expect);
	TestTrue(TEXT("The player's default slot is slot 0"), FProfileStore::GetSlotName().StartsWith(TEXT("Slot0")));
	return true;
}

M3_TEST(FM3SaveAutomationSlot, "Test.Save.Path.AutomationRunsNeverUseThePlayersSlot")
bool FM3SaveAutomationSlot::RunTest(const FString&)
{
	TestTrue(TEXT("Under automation the default slot is not plain Slot0"), FProfileStore::GetSlotName() != TEXT("Slot0"));
	return true;
}

M3_TEST(FM3SaveVersion, "Test.Save.Version.AFreshSaveCarriesTheCurrentVersion")
bool FM3SaveVersion::RunTest(const FString&)
{
	FSlotScope Slot;
	TestTrue(TEXT("The version is at least 1"), UStarcrustSaveGame::CurrentVersion >= 1);
	TestEqual(TEXT("A new game carries it"), FProfileStore::Get().SaveVersion, UStarcrustSaveGame::CurrentVersion);
	TestFalse(TEXT("No save yet"), FProfileStore::HasSave());
	TestTrue(TEXT("Saved"), FProfileStore::SaveActive());
	TestTrue(TEXT("A save exists"), FProfileStore::HasSave());
	TestTrue(TEXT("It is at the slot path"), IFileManager::Get().FileExists(*SlotPath()));
	UStarcrustSaveGame* F = ReadFile();
	if (!TestNotNull(TEXT("The engine can read it"), F)) { return false; }
	TestEqual(TEXT("The file carries the current version"), F->SaveVersion, UStarcrustSaveGame::CurrentVersion);
	return true;
}

M3_TEST(FM3SaveNewGame, "Test.Save.NewGame.ANewProfileHasTheDocDefaults")
bool FM3SaveNewGame::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewObject<UStarcrustSaveGame>(GetTransientPackage());
	TestEqual(TEXT("Courier name"), P->CourierName, FString(TEXT("Pip Calzoni")));
	TestEqual(TEXT("No Cheddar"), P->Cheddar, 0);
	TestEqual(TEXT("No total earned"), P->TotalCheddarEarned, 0);
	TestEqual(TEXT("No scrap"), P->ScrapInHold, 0);
	TestEqual(TEXT("3 tunnel records"), P->Tunnels.Num(), 3);
	TestEqual(TEXT("7 upgrades"), P->UpgradeLevels.Num(), 7);
	TestEqual(TEXT("5 equipped"), P->EquippedCosmetics.Num(), 5);
	TestEqual(TEXT("5 owned (the defaults)"), P->OwnedCosmetics.Num(), 5);
	TestEqual(TEXT("No hints shown"), P->HintsShown.Num(), 0);
	TestEqual(TEXT("Version"), P->SaveVersion, UStarcrustSaveGame::CurrentVersion);
	Fill(*P);
	P->ResetToNewGame();
	TestEqual(TEXT("ResetToNewGame clears the Cheddar"), P->Cheddar, 0);
	TestEqual(TEXT("and the scrap"), P->ScrapInHold, 0);
	TestEqual(TEXT("and the reviews back to 5 placeholders"), P->Reviews.Num(), 5);
	TestEqual(TEXT("and the upgrades"), P->GetUpgradeLevel(EUpgradeId::Engine), 0);
	TestEqual(TEXT("and the owned items"), P->OwnedCosmetics.Num(), 5);
	TestEqual(TEXT("and the courier name"), P->CourierName, FString(TEXT("Pip Calzoni")));
	TestFalse(TEXT("and the settings"), P->Settings.bInvertY);
	return true;
}

// ---------------------------------------------------------------- round trip

M3_TEST(FM3SaveRoundTrip, "Test.Save.RoundTrip.EveryFieldComesBackAfterASaveAndALoad")
bool FM3SaveRoundTrip::RunTest(const FString&)
{
	FSlotScope Slot;
	Fill(FProfileStore::Get());
	UStarcrustSaveGame* Expected = DuplicateObject<UStarcrustSaveGame>(&FProfileStore::Get(), GetTransientPackage());
	if (!TestNotNull(TEXT("Copy"), Expected)) { return false; }
	TestTrue(TEXT("Saved"), FProfileStore::SaveActive());
	Expected->SaveVersion = UStarcrustSaveGame::CurrentVersion;
	FProfileStore::ResetActive();
	TestEqual(TEXT("Set-up: the active profile was wiped"), FProfileStore::Get().Cheddar, 0);
	TestTrue(TEXT("Loaded"), FProfileStore::LoadActive() == ELoadResult::Ok);
	SameProfile(*this, *Expected, FProfileStore::Get());
	return true;
}

M3_TEST(FM3SaveRoundTripNewGame, "Test.Save.RoundTrip.ABrandNewProfileRoundTripsToo")
bool FM3SaveRoundTripNewGame::RunTest(const FString&)
{
	FSlotScope Slot;
	TestTrue(TEXT("Saved"), FProfileStore::SaveActive());
	FProfileStore::Get().Cheddar = 999;   // dirty the memory copy; the load must replace it
	TestTrue(TEXT("Loaded"), FProfileStore::LoadActive() == ELoadResult::Ok);
	TestEqual(TEXT("Cheddar from the file"), FProfileStore::Get().Cheddar, 0);
	TestEqual(TEXT("5 placeholder reviews"), FProfileStore::Get().Reviews.Num(), 5);
	TestNearlyEqual(TEXT("Rating 3.0"), FProfileStore::Get().GetDriverRating(), 3.f, 0.0001f);
	return true;
}

M3_TEST(FM3SaveNoSave, "Test.Save.Load.NoFileGivesNoSaveAndChangesNothing")
bool FM3SaveNoSave::RunTest(const FString&)
{
	FSlotScope Slot;
	FProfileStore::Get().Cheddar = 42;
	TestTrue(TEXT("NoSave"), FProfileStore::LoadActive() == ELoadResult::NoSave);
	TestEqual(TEXT("The active profile is unchanged"), FProfileStore::Get().Cheddar, 42);
	TestFalse(TEXT("Nothing was written"), FProfileStore::HasSave());
	return true;
}

M3_TEST(FM3SaveOverwrite, "Test.Save.Write.SavingTwiceLeavesOneFileAndNoTemporaryFile")
bool FM3SaveOverwrite::RunTest(const FString&)
{
	FSlotScope Slot;
	FProfileStore::Get().Cheddar = 10;
	TestTrue(TEXT("First save"), FProfileStore::SaveActive());
	FProfileStore::Get().Cheddar = 20;
	TestTrue(TEXT("Second save"), FProfileStore::SaveActive());
	FProfileStore::FlushSaves();
	const TArray<FString> Files = FSlotScope::Files();
	TestEqual(TEXT("One file in the slot"), Files.Num(), 1);
	for (const FString& F : Files) { TestTrue(*FString::Printf(TEXT("%s is the .sav"), *F), F.EndsWith(TEXT(".sav"))); }
	UStarcrustSaveGame* F = ReadFile();
	if (!TestNotNull(TEXT("Readable"), F)) { return false; }
	TestEqual(TEXT("The second write won"), F->Cheddar, 20);
	return true;
}

M3_TEST(FM3SaveRatingRecomputed, "Test.Save.Load.TheDriverRatingIsRecomputedFromTheHistoryNotTrusted")
bool FM3SaveRatingRecomputed::RunTest(const FString&)
{
	FSlotScope Slot;
	AddReviews(FProfileStore::Get(), 5, 5);   // 4.0
	TestTrue(TEXT("Saved"), FProfileStore::SaveActive());
	UStarcrustSaveGame* F = ReadFile();
	if (!TestNotNull(TEXT("Readable"), F)) { return false; }
	TestNearlyEqual(TEXT("The file stores the rating next to the history"), F->StoredDriverRating, 4.f, 0.0001f);
	F->StoredDriverRating = 1.25f;   // a drifted value
	TestTrue(TEXT("Wrote the drifted file"), UGameplayStatics::SaveGameToSlot(F, TestSlot(), 0));
	FProfileStore::ResetActive();
	TestTrue(TEXT("Loaded"), FProfileStore::LoadActive() == ELoadResult::Ok);
	TestNearlyEqual(TEXT("The rating is the history's average, 4.0"), FProfileStore::Get().GetDriverRating(), 4.f, 0.0001f);
	TestTrue(TEXT("Saved again"), FProfileStore::SaveActive());
	UStarcrustSaveGame* G = ReadFile();
	if (TestNotNull(TEXT("Readable again"), G)) { TestNearlyEqual(TEXT("and the next save writes the right rating back"), G->StoredDriverRating, 4.f, 0.0001f); }
	return true;
}

// ---------------------------------------------------------------- bad files

M3_TEST(FM3SaveCorrupt, "Test.Save.Load.ACorruptFileIsBackedUpAndNeverDeleted")
bool FM3SaveCorrupt::RunTest(const FString&)
{
	FSlotScope Slot;
	IFileManager::Get().MakeDirectory(*FSlotScope::Dir(), true);
	TArray<uint8> Junk;
	for (int32 i = 0; i < 200; ++i) { Junk.Add(static_cast<uint8>((i * 37 + 11) & 0xFF)); }
	if (!TestTrue(TEXT("Set-up: wrote junk at the slot path"), FFileHelper::SaveArrayToFile(Junk, *SlotPath()))) { return false; }
	FProfileStore::Get().Cheddar = 5;
	TestTrue(TEXT("Corrupt"), FProfileStore::LoadActive() == ELoadResult::Corrupt);
	TestFalse(TEXT("Nothing is left at the slot path"), IFileManager::Get().FileExists(*SlotPath()));
	TArray<FString> Backups;
	for (const FString& F : FSlotScope::Files()) { if (F.EndsWith(TEXT(".bak"))) { Backups.Add(F); } }
	if (!TestEqual(TEXT("Exactly one backup file"), Backups.Num(), 1)) { return false; }
	TArray<uint8> Kept;
	TestTrue(TEXT("The backup is readable"), FFileHelper::LoadFileToArray(Kept, *(FSlotScope::Dir() / Backups[0])));
	TestTrue(TEXT("The backup holds the original bytes"), Kept == Junk);
	TestEqual(TEXT("The only files are the backup"), FSlotScope::Files().Num(), 1);
	// Starting a new game afterwards works and does not disturb the backup.
	FProfileStore::ResetActive();
	TestTrue(TEXT("A new save can be written"), FProfileStore::SaveActive());
	FProfileStore::FlushSaves();
	TestTrue(TEXT("The backup is still there"), IFileManager::Get().FileExists(*(FSlotScope::Dir() / Backups[0])));
	TestTrue(TEXT("The new save loads"), FProfileStore::LoadActive() == ELoadResult::Ok);
	return true;
}

M3_TEST(FM3SaveNewer, "Test.Save.Load.ASaveFromANewerVersionIsRefusedAndLeftUntouched")
bool FM3SaveNewer::RunTest(const FString&)
{
	FSlotScope Slot;
	UStarcrustSaveGame* Future = NewObject<UStarcrustSaveGame>(GetTransientPackage());
	Fill(*Future);
	Future->SaveVersion = UStarcrustSaveGame::CurrentVersion + 1;
	if (!TestTrue(TEXT("Set-up: wrote a future save"), UGameplayStatics::SaveGameToSlot(Future, TestSlot(), 0))) { return false; }
	TArray<uint8> Before;
	TestTrue(TEXT("Read the bytes"), FFileHelper::LoadFileToArray(Before, *SlotPath()));
	FProfileStore::Get().Cheddar = 5;
	TestTrue(TEXT("NewerVersion"), FProfileStore::LoadActive() == ELoadResult::NewerVersion);
	TestEqual(TEXT("The active profile is unchanged"), FProfileStore::Get().Cheddar, 5);
	TestTrue(TEXT("The file is still at the slot path"), IFileManager::Get().FileExists(*SlotPath()));
	TArray<uint8> After;
	TestTrue(TEXT("Read the bytes again"), FFileHelper::LoadFileToArray(After, *SlotPath()));
	TestTrue(TEXT("Not one byte changed"), Before == After);
	TestEqual(TEXT("No backup was made"), FSlotScope::Files().Num(), 1);
	return true;
}

// ---------------------------------------------------------------- autosave

M3_TEST(FM3AutosaveStandalone, "Test.Save.Autosave.AStandaloneProfileNeverWritesTheDisk")
bool FM3AutosaveStandalone::RunTest(const FString&)
{
	FSlotScope Slot;
	UStarcrustSaveGame* P = NewObject<UStarcrustSaveGame>(GetTransientPackage());
	P->Cheddar = 1000;
	const int32 Count = FProfileStore::GetSaveCount();
	P->BuyUpgrade(EUpgradeId::Engine);
	P->BuyCosmetic(FName(TEXT("Paint_TomatoRed")));
	P->ScrapInHold = 5;
	P->SellAllScrap();
	FProfileStore::FlushSaves();
	TestEqual(TEXT("No write"), FProfileStore::GetSaveCount(), Count);
	TestFalse(TEXT("No file"), FProfileStore::HasSave());
	return true;
}

M3_TEST(FM3AutosaveGarage, "Test.Save.Autosave.EveryGarageActionAndOptionChangeSavesTheActiveProfile")
bool FM3AutosaveGarage::RunTest(const FString&)
{
	FSlotScope Slot;
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.Cheddar = 3000;
	P.ScrapInHold = 50;
	int32 Count = FProfileStore::GetSaveCount();
	auto Saved = [&]() { FProfileStore::FlushSaves(); const int32 Now = FProfileStore::GetSaveCount(); const bool bUp = Now > Count; Count = Now; return bUp; };

	TestTrue(TEXT("Buy an upgrade"), P.BuyUpgrade(EUpgradeId::HullPlating) == EGarageResult::Ok);
	TestTrue(TEXT("...saved"), Saved());
	if (UStarcrustSaveGame* F = ReadFile()) { TestEqual(TEXT("...the file has the level"), F->GetUpgradeLevel(EUpgradeId::HullPlating), 1); TestEqual(TEXT("...and the Cheddar"), F->Cheddar, 2850); }
	else { AddError(TEXT("No file after the upgrade")); }

	TestTrue(TEXT("Buy a cosmetic"), P.BuyCosmetic(FName(TEXT("Paint_TomatoRed"))) == EGarageResult::Ok);
	TestTrue(TEXT("...saved"), Saved());
	if (UStarcrustSaveGame* F = ReadFile()) { TestTrue(TEXT("...the file has it equipped"), F->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_TomatoRed"))); }

	TestTrue(TEXT("Equip the default paint"), P.EquipCosmetic(FName(TEXT("Paint_PlorzodOrange"))) == EGarageResult::Ok);
	TestTrue(TEXT("...saved"), Saved());
	if (UStarcrustSaveGame* F = ReadFile()) { TestTrue(TEXT("...the file has the default again"), F->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange"))); }

	TestEqual(TEXT("Sell the scrap"), P.SellAllScrap(), 50);
	TestTrue(TEXT("...saved"), Saved());
	if (UStarcrustSaveGame* F = ReadFile()) { TestEqual(TEXT("...the file has an empty hold"), F->ScrapInHold, 0); TestEqual(TEXT("...and the Cheddar"), F->Cheddar, 2800); }

	FStarcrustSettings S = P.Settings;
	S.bInvertY = true;
	S.MusicVolume = 0.2f;
	P.SetSettings(S);
	TestTrue(TEXT("Change an option"), Saved());
	if (UStarcrustSaveGame* F = ReadFile()) { TestTrue(TEXT("...the file has Invert Y"), F->Settings.bInvertY); TestNearlyEqual(TEXT("...and the volume"), F->Settings.MusicVolume, 0.2f, 0.0001f); }

	// A refused action writes nothing.
	P.Cheddar = 0;
	Saved();
	TestTrue(TEXT("A refused purchase"), P.BuyUpgrade(EUpgradeId::Engine) == EGarageResult::NotEnoughCheddar);
	TestFalse(TEXT("...is not saved"), Saved());
	return true;
}

M3_TEST(FM3AutosaveDelivery, "Test.Save.Autosave.ADeliverySavesAsSoonAsThePayoutIsAppliedBeforeContinue")
bool FM3AutosaveDelivery::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	const int32 Count = FProfileStore::GetSaveCount();
	M.R.Start();
	M.R.T->StarThresholds = ThresholdsFor(3);
	M.R.P->NotifyScrapCollected(12);
	M.R.W.Tick(1.f);
	TestEqual(TEXT("Nothing is saved while the run is on"), FProfileStore::GetSaveCount(), Count);
	TestFalse(TEXT("No file mid-run"), FProfileStore::HasSave());
	const FTunnelRunOutcome O = M.R.Deliver();
	FProfileStore::FlushSaves();
	TestTrue(TEXT("Saved by the delivery (Continue was not pressed)"), FProfileStore::GetSaveCount() > Count);
	UStarcrustSaveGame* F = ReadFile();
	if (!TestNotNull(TEXT("There is a save"), F)) { return false; }
	TestEqual(TEXT("The pay is in the file"), F->Cheddar, O.Payout);
	TestEqual(TEXT("The banked scrap is in the file"), F->ScrapInHold, 12);
	TestEqual(TEXT("The review is in the file (5 placeholders + 1)"), F->Reviews.Num(), 6);
	TestEqual(TEXT("The tunnel's best stars are in the file"), F->Tunnels[0].BestStars, O.Stars);
	TestEqual(TEXT("One delivery counted"), F->Tunnels[0].Deliveries, 1);
	return true;
}

M3_TEST(FM3AutosaveFail, "Test.Save.Autosave.AFailSavesTheOneStarReviewAndTheScrapItKept")
bool FM3AutosaveFail::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	const int32 Count = FProfileStore::GetSaveCount();
	M.R.Start();
	M.R.P->NotifyScrapCollected(9);
	M.R.W.Tick(0.5f);
	M.R.T->FailRun(ERunFailReason::BlownUp);
	FProfileStore::FlushSaves();
	TestTrue(TEXT("Saved by the fail"), FProfileStore::GetSaveCount() > Count);
	UStarcrustSaveGame* F = ReadFile();
	if (!TestNotNull(TEXT("There is a save"), F)) { return false; }
	TestEqual(TEXT("No Cheddar"), F->Cheddar, 0);
	TestEqual(TEXT("The scrap it kept"), F->ScrapInHold, 9);
	TestEqual(TEXT("A review was added"), F->Reviews.Num(), 6);
	TestEqual(TEXT("It is 1 star"), F->Reviews.Last().Stars, 1);
	TestEqual(TEXT("One fail counted"), F->Tunnels[0].Fails, 1);
	TestNearlyEqual(TEXT("The rating is (15 + 1) / 6"), F->GetDriverRating(), 16.f / 6.f, 0.001f);
	return true;
}

M3_TEST(FM3SaveUnlockPersists, "Test.Save.RoundTrip.AnUnlockedTunnelStaysUnlockedAfterLoadEvenWithFewerStars")
bool FM3SaveUnlockPersists::RunTest(const FString&)
{
	FSlotScope Slot;
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 0));
	P.ApplyRunOutcome(ETunnelId::SauceNebulaBypass, Delivered(3, 91, 0));
	P.Tunnels[0].BestStars = 0;
	P.Tunnels[1].BestStars = 0;
	TestTrue(TEXT("Saved"), FProfileStore::SaveActive());
	FProfileStore::ResetActive();
	TestTrue(TEXT("Loaded"), FProfileStore::LoadActive() == ELoadResult::Ok);
	TestTrue(TEXT("Sauce Nebula Bypass is open"), FProfileStore::Get().IsTunnelUnlocked(ETunnelId::SauceNebulaBypass));
	TestTrue(TEXT("Pepperoni Rings Loop is open"), FProfileStore::Get().IsTunnelUnlocked(ETunnelId::PepperoniRingsLoop));
	TestEqual(TEXT("with 0 total stars"), FProfileStore::Get().GetTotalBestStars(), 0);
	return true;
}
