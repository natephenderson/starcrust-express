// T-108 (code task T-108): menu polish. Option defaults match the pawn and are applied to it, sliders save once on release.
// API contract: M3PolishHelpers.h. Written before the code exists: this file does not compile until the Programmer adds that API.

#include "M3PolishHelpers.h"
#include "StarcrustSaveGame.h"
#include "CrustBucketPawn.h"
using namespace M3Menu;
using namespace M3Polish;

namespace
{
	/** Forget the in-memory profile and load the file, the way a restart does. Returns a flow already on the Options screen. */
	bool Reload(FMenuFlow& Fresh)
	{
		FProfileStore::FlushSaves();
		FProfileStore::ResetActive();
		return Fresh.Continue() && Fresh.OpenOptions();
	}
}

// ---------------------------------------------------------------- defaults

M3POL_TEST(FPolDefaultsStruct, "Test.M3Polish.Defaults.ANewProfileHasBulletTimeAndReticleNudgeOnAndTheRestOff")
bool FPolDefaultsStruct::RunTest(const FString&)
{
	const FStarcrustSettings S;
	TestTrue(TEXT("Bullet Time on"), S.bBulletTime);
	TestTrue(TEXT("Reticle Nudge on"), S.bReticleNudge);
	TestFalse(TEXT("Invert Y off"), S.bInvertY);
	TestFalse(TEXT("Reduce Shake off"), S.bReduceShake);
	TestFalse(TEXT("Reduce Blur off"), S.bReduceBlur);
	TestNearlyEqual(TEXT("Music 1"), S.MusicVolume, 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Effects 1"), S.EffectsVolume, 1.f, 0.0001f);
	UStarcrustSaveGame* P = NewObject<UStarcrustSaveGame>(GetTransientPackage());
	TestTrue(TEXT("A fresh profile: Bullet Time on"), P->Settings.bBulletTime);
	TestTrue(TEXT("A fresh profile: Reticle Nudge on"), P->Settings.bReticleNudge);
	P->Settings.bBulletTime = false;
	P->Settings.bReticleNudge = false;
	P->ResetToNewGame();
	TestTrue(TEXT("ResetToNewGame puts Bullet Time back on"), P->Settings.bBulletTime);
	TestTrue(TEXT("ResetToNewGame puts Reticle Nudge back on"), P->Settings.bReticleNudge);
	return true;
}

M3POL_TEST(FPolDefaultsMatchPawn, "Test.M3Polish.Defaults.TheProfileDefaultsMatchThePawnDefaults")
bool FPolDefaultsMatchPawn::RunTest(const FString&)
{
	const FStarcrustSettings S;
	const ACrustBucketPawn* Cdo = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Bullet Time"), S.bBulletTime, Cdo->bSlowMoEnabled);
	TestEqual(TEXT("Reticle Nudge"), S.bReticleNudge, Cdo->bReticleNudgeEnabled);
	TestEqual(TEXT("Invert Y"), S.bInvertY, Cdo->bReticleInvertY);
	return true;
}

M3POL_TEST(FPolDefaultsFlow, "Test.M3Polish.Defaults.ANewGameStartedFromTheMenuShowsThemOnInTheOptions")
bool FPolDefaultsFlow::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Route map"), ToRoute(F))) { return false; }
	TestTrue(TEXT("Options open"), F.OpenOptions());
	TestNearlyEqual(TEXT("Bullet Time reads on"), F.GetOption(EMenuOption::BulletTime), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Reticle Nudge reads on"), F.GetOption(EMenuOption::ReticleNudge), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Invert Y reads off"), F.GetOption(EMenuOption::InvertY), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("Reduce Shake reads off"), F.GetOption(EMenuOption::ReduceShake), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("Reduce Blur reads off"), F.GetOption(EMenuOption::ReduceBlur), 0.f, 0.0001f);
	// The defaults reach the file too: a restart still has them on.
	FMenuFlow Fresh;
	if (!TestTrue(TEXT("Reload"), Reload(Fresh))) { return false; }
	TestNearlyEqual(TEXT("Bullet Time still on after a reload"), Fresh.GetOption(EMenuOption::BulletTime), 1.f, 0.0001f);
	TestNearlyEqual(TEXT("Reticle Nudge still on after a reload"), Fresh.GetOption(EMenuOption::ReticleNudge), 1.f, 0.0001f);
	return true;
}

M3POL_TEST(FPolDefaultsKeepChoice, "Test.M3Polish.Defaults.AChoiceToTurnThemOffIsKeptAfterAReload")
bool FPolDefaultsKeepChoice::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Route map"), ToRoute(F) && F.OpenOptions())) { return false; }
	TestTrue(TEXT("Bullet Time off"), F.SetOption(EMenuOption::BulletTime, 0.f));
	TestTrue(TEXT("Reticle Nudge off"), F.SetOption(EMenuOption::ReticleNudge, 0.f));
	FMenuFlow Fresh;
	if (!TestTrue(TEXT("Reload"), Reload(Fresh))) { return false; }
	TestNearlyEqual(TEXT("Bullet Time stays off"), Fresh.GetOption(EMenuOption::BulletTime), 0.f, 0.0001f);
	TestNearlyEqual(TEXT("Reticle Nudge stays off"), Fresh.GetOption(EMenuOption::ReticleNudge), 0.f, 0.0001f);
	return true;
}

// ---------------------------------------------------------------- applied to the pawn

M3POL_TEST(FPolApplyPawn, "Test.M3Polish.Apply.SavedSettingsAreAppliedToThePawnOnAndOff")
bool FPolApplyPawn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FStarcrustSettings Off;
	Off.bBulletTime = false;
	Off.bReticleNudge = false;
	Off.bInvertY = true;
	FMenuFlow::ApplySettingsToPawn(*P, Off);
	TestFalse(TEXT("Bullet Time off reaches the pawn"), P->bSlowMoEnabled);
	TestFalse(TEXT("Reticle Nudge off reaches the pawn"), P->bReticleNudgeEnabled);
	TestTrue(TEXT("Invert Y on reaches the pawn"), P->bReticleInvertY);
	FStarcrustSettings On;
	On.bBulletTime = true;
	On.bReticleNudge = true;
	On.bInvertY = false;
	FMenuFlow::ApplySettingsToPawn(*P, On);
	TestTrue(TEXT("Bullet Time back on"), P->bSlowMoEnabled);
	TestTrue(TEXT("Reticle Nudge back on"), P->bReticleNudgeEnabled);
	TestFalse(TEXT("Invert Y back off"), P->bReticleInvertY);
	return true;
}

M3POL_TEST(FPolApplyProfile, "Test.M3Polish.Apply.ANewProfileLeavesThePawnWithBulletTimeAndNudgeOn")
bool FPolApplyProfile::RunTest(const FString&)
{
	FSlotScope Slot;
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->bSlowMoEnabled = false;
	P->bReticleNudgeEnabled = false;
	FMenuFlow::ApplySettingsToPawn(*P, FProfileStore::Get().Settings);
	TestTrue(TEXT("Bullet Time on"), P->bSlowMoEnabled);
	TestTrue(TEXT("Reticle Nudge on"), P->bReticleNudgeEnabled);
	return true;
}

M3POL_TEST(FPolApplySaved, "Test.M3Polish.Apply.ASavedOffChoiceIsWhatTheNextRunsPawnGets")
bool FPolApplySaved::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Options"), ToRoute(F) && F.OpenOptions())) { return false; }
	F.SetOption(EMenuOption::BulletTime, 0.f);
	F.SetOption(EMenuOption::ReticleNudge, 0.f);
	FMenuFlow Fresh;
	if (!TestTrue(TEXT("Reload"), Reload(Fresh))) { return false; }
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FMenuFlow::ApplySettingsToPawn(*P, FProfileStore::Get().Settings);
	TestFalse(TEXT("Bullet Time off"), P->bSlowMoEnabled);
	TestFalse(TEXT("Reticle Nudge off"), P->bReticleNudgeEnabled);
	return true;
}

// ---------------------------------------------------------------- sliders save once, on release

M3POL_TEST(FPolSliderNoSave, "Test.M3Polish.Slider.DraggingWithoutCommitChangesTheValueButNeverSaves")
bool FPolSliderNoSave::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Options"), ToRoute(F) && F.OpenOptions())) { return false; }
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	for (int32 i = 1; i <= 20; ++i) { TestTrue(TEXT("Tick"), F.SetOption(EMenuOption::MusicVolume, 1.f - 0.04f * i, false)); }
	TestNearlyEqual(TEXT("The value follows the drag"), F.GetOption(EMenuOption::MusicVolume), 0.2f, 0.0001f);
	TestNearlyEqual(TEXT("... in the profile settings"), FProfileStore::Get().Settings.MusicVolume, 0.2f, 0.0001f);
	TestEqual(TEXT("No save during the drag"), FProfileStore::GetSaveCount(), Saves);
	TestEqual(TEXT("No Saved toast during the drag"), F.GetToasts().Num(), 0);
	F.SetOption(EMenuOption::EffectsVolume, 9.f, false);
	TestNearlyEqual(TEXT("A staged volume still clamps to 1"), F.GetOption(EMenuOption::EffectsVolume), 1.f, 0.0001f);
	F.SetOption(EMenuOption::EffectsVolume, -3.f, false);
	TestNearlyEqual(TEXT("... and to 0"), F.GetOption(EMenuOption::EffectsVolume), 0.f, 0.0001f);
	TestEqual(TEXT("Still no save"), FProfileStore::GetSaveCount(), Saves);
	return true;
}

M3POL_TEST(FPolSliderDisk, "Test.M3Polish.Slider.TheFileOnDiskKeepsTheOldValueUntilTheRelease")
bool FPolSliderDisk::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Options"), ToRoute(F) && F.OpenOptions())) { return false; }
	F.SetOption(EMenuOption::MusicVolume, 0.3f, false);
	FMenuFlow Fresh;
	if (!TestTrue(TEXT("Reload (as after a crash mid-drag)"), Reload(Fresh))) { return false; }
	TestNearlyEqual(TEXT("The file still has the old volume"), Fresh.GetOption(EMenuOption::MusicVolume), 1.f, 0.0001f);
	return true;
}

M3POL_TEST(FPolSliderCommit, "Test.M3Polish.Slider.TheReleaseSavesOnceWithOneSavedToastAndTheFinalValueSurvives")
bool FPolSliderCommit::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Options"), ToRoute(F) && F.OpenOptions())) { return false; }
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	for (int32 i = 1; i <= 15; ++i) { F.SetOption(EMenuOption::MusicVolume, 1.f - 0.05f * i, false); }
	TestTrue(TEXT("Release"), F.CommitOption(EMenuOption::MusicVolume));
	TestEqual(TEXT("One save for the whole drag"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("Toast: saved"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	TestEqual(TEXT("One toast"), F.GetToasts().Num(), 1);
	FMenuFlow Fresh;
	if (!TestTrue(TEXT("Reload"), Reload(Fresh))) { return false; }
	TestNearlyEqual(TEXT("The final value is in the file"), Fresh.GetOption(EMenuOption::MusicVolume), 0.25f, 0.0001f);
	return true;
}

M3POL_TEST(FPolSliderTwo, "Test.M3Polish.Slider.EachReleaseSavesItsOwnDragAndAnotherReleaseWithNothingNewDoesNot")
bool FPolSliderTwo::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Options"), ToRoute(F) && F.OpenOptions())) { return false; }
	const int32 Saves = FProfileStore::GetSaveCount();
	F.SetOption(EMenuOption::MusicVolume, 0.5f, false);
	F.SetOption(EMenuOption::MusicVolume, 0.4f, false);
	F.CommitOption(EMenuOption::MusicVolume);
	F.SetOption(EMenuOption::EffectsVolume, 0.6f, false);
	F.SetOption(EMenuOption::EffectsVolume, 0.7f, false);
	F.CommitOption(EMenuOption::EffectsVolume);
	TestEqual(TEXT("Two drags, two saves"), FProfileStore::GetSaveCount(), Saves + 2);
	F.ClearToasts();
	TestTrue(TEXT("A release with nothing new is fine"), F.CommitOption(EMenuOption::EffectsVolume));
	TestEqual(TEXT("... and saves nothing"), FProfileStore::GetSaveCount(), Saves + 2);
	TestEqual(TEXT("... and toasts nothing"), F.GetToasts().Num(), 0);
	FMenuFlow Fresh;
	if (!TestTrue(TEXT("Reload"), Reload(Fresh))) { return false; }
	TestNearlyEqual(TEXT("Music"), Fresh.GetOption(EMenuOption::MusicVolume), 0.4f, 0.0001f);
	TestNearlyEqual(TEXT("Effects"), Fresh.GetOption(EMenuOption::EffectsVolume), 0.7f, 0.0001f);
	return true;
}

M3POL_TEST(FPolSliderBack, "Test.M3Polish.Slider.CommitOutsideTheOptionsScreenIsRefusedAndSavesNothing")
bool FPolSliderBack::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Route map"), ToRoute(F))) { return false; }
	const int32 Saves = FProfileStore::GetSaveCount();
	TestFalse(TEXT("CommitOption off the Options screen"), F.CommitOption(EMenuOption::MusicVolume));
	TestFalse(TEXT("SetOption without commit off the Options screen"), F.SetOption(EMenuOption::MusicVolume, 0.1f, false));
	TestNearlyEqual(TEXT("Nothing changed"), FProfileStore::Get().Settings.MusicVolume, 1.f, 0.0001f);
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	return true;
}

M3POL_TEST(FPolSliderToggles, "Test.M3Polish.Slider.TheSwitchesAndTheDefaultCallStillSaveOncePerChange")
bool FPolSliderToggles::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("To the Options"), ToRoute(F) && F.OpenOptions())) { return false; }
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	TestTrue(TEXT("Toggle"), F.SetOption(EMenuOption::InvertY, 1.f));
	TestEqual(TEXT("One save"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("Toast: saved"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	TestTrue(TEXT("A volume through the default (commit) call"), F.SetOption(EMenuOption::MusicVolume, 0.5f));
	TestEqual(TEXT("One more save"), FProfileStore::GetSaveCount(), Saves + 2);
	TestTrue(TEXT("The same value again"), F.SetOption(EMenuOption::InvertY, 1.f));
	TestEqual(TEXT("... saves nothing"), FProfileStore::GetSaveCount(), Saves + 2);
	return true;
}

M3POL_TEST(FPolSliderWidget, "Test.M3Polish.Slider.TheSliderWidgetCallsOnChangedEveryTickAndOnCommitOnlyOnRelease")
bool FPolSliderWidget::RunTest(const FString&)
{
	UMenuSlider* S = NewObject<UMenuSlider>(GetTransientPackage());
	if (!TestNotNull(TEXT("A slider"), S)) { return false; }
	int32 Changes = 0, Commits = 0;
	float Last = -1.f;
	S->OnChanged = [&](float V) { ++Changes; Last = V; };
	S->OnCommit = [&] { ++Commits; };
	for (int32 i = 1; i <= 10; ++i) { S->Changed(0.1f * i); }
	TestEqual(TEXT("Ten ticks"), Changes, 10);
	TestNearlyEqual(TEXT("The last value"), Last, 1.f, 0.0001f);
	TestEqual(TEXT("No commit while dragging"), Commits, 0);
	S->Released();
	TestEqual(TEXT("One commit on release"), Commits, 1);
	TestEqual(TEXT("A release adds no change tick"), Changes, 10);
	S->OnCommit = nullptr;
	S->Released();   // unbound: must not crash
	return true;
}
