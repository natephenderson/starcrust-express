// T-115 (code task T-116): music in the game: the menu loop on menu screens, the flight loop per tunnel (data driven), the win and fail stings, the pause, the volume options, and the UI sounds.
// Rigs: FSlotScope + FMenuFlow (menu screens), FFlowRig (a flow bound to a run), FMetaRig (a run). Contract: M3AudioHelpers.h. Test names: Test.M3Audio.<Area>.<Behaviour>.

#include "M3AudioHelpers.h"
#include "M3MenuHelpers.h"
#include "Sound/SoundClass.h"

using namespace M3Audio;
using namespace M3Menu;

namespace
{
	/** The sound class volumes through the loaded assets (what the engine reads). Null classes read as -1. */
	float MusicVol() { const USoundClass* C = FStarcrustAudio::GetMusicClass(); return C ? C->Properties.Volume : -1.f; }
	float EffectsVol() { const USoundClass* C = FStarcrustAudio::GetEffectsClass(); return C ? C->Properties.Volume : -1.f; }
}

// ---------------------------------------------------------------- menu screens

M3A_TEST(FAudMenuLoop, "Test.M3Audio.Menu.EveryMenuScreenPlaysTheMenuLoopAndItKeepsPlayingAcrossThem")
bool FAudMenuLoop::RunTest(const FString&)
{
	FAudioScope A;
	FSlotScope Slot;
	FMenuFlow F;
	TestEqual(TEXT("Title: the menu loop"), FStarcrustAudio::GetMusicCue(), Menu());
	TestEqual(TEXT("No Enforcer stem on the menu"), FStarcrustAudio::GetStemCue(), NAME_None);
	F.StartGame();
	TestEqual(TEXT("Name prompt"), FStarcrustAudio::GetMusicCue(), Menu());
	F.SubmitName(TEXT(""));
	TestTrue(TEXT("Route map (set up)"), F.GetScreen() == EMenuScreen::RouteMap);
	TestEqual(TEXT("Route map"), FStarcrustAudio::GetMusicCue(), Menu());
	F.SelectCard(0);
	TestTrue(TEXT("Order card (set up)"), F.GetScreen() == EMenuScreen::OrderCard);
	TestEqual(TEXT("Order card"), FStarcrustAudio::GetMusicCue(), Menu());
	F.Back();
	F.OpenGarage();
	TestTrue(TEXT("Garage (set up)"), F.GetScreen() == EMenuScreen::Garage);
	TestEqual(TEXT("Garage"), FStarcrustAudio::GetMusicCue(), Menu());
	F.Back();
	F.OpenProfile();
	TestTrue(TEXT("Profile (set up)"), F.GetScreen() == EMenuScreen::Profile);
	TestEqual(TEXT("Profile"), FStarcrustAudio::GetMusicCue(), Menu());
	F.Back();
	F.OpenOptions();
	TestTrue(TEXT("Options (set up)"), F.GetScreen() == EMenuScreen::Options);
	TestEqual(TEXT("Options"), FStarcrustAudio::GetMusicCue(), Menu());
	TestEqual(TEXT("One MusicStart for the whole visit: the loop is never restarted"), MusicStarts(Menu()), 1);
	return true;
}

// ---------------------------------------------------------------- flight loop per tunnel

namespace
{
	/** A run on tunnel difficulty Diff, started: what does the music do? */
	FName FlightLoopOfRun(FAutomationTestBase& T, ETunnelDifficulty Diff, FName& OutStem)
	{
		FMetaRig M(Diff);
		if (!T.TestTrue(TEXT("Rig"), M.Valid())) { return NAME_None; }
		FStarcrustAudio::ClearEvents();
		M.R.Start();
		OutStem = FStarcrustAudio::GetStemCue();
		return FStarcrustAudio::GetMusicCue();
	}
}

M3A_TEST(FAudFlightCheddar, "Test.M3Audio.Music.CheddarReachPlaysFlightLoopA")
bool FAudFlightCheddar::RunTest(const FString&)
{
	FAudioScope A;
	FName Stem;
	TestEqual(TEXT("Loop A"), FlightLoopOfRun(*this, ETunnelDifficulty::Easy, Stem), FlightA());
	TestEqual(TEXT("with its matching stem"), Stem, StemOf(FlightA()));
	return true;
}

M3A_TEST(FAudFlightSauce, "Test.M3Audio.Music.SauceNebulaPlaysFlightLoopBWithItsOwnStem")
bool FAudFlightSauce::RunTest(const FString&)
{
	FAudioScope A;
	FName Stem;
	TestEqual(TEXT("Loop B"), FlightLoopOfRun(*this, ETunnelDifficulty::Medium, Stem), FlightB());
	TestEqual(TEXT("with the B stem"), Stem, StemOf(FlightB()));
	return true;
}

M3A_TEST(FAudFlightRings, "Test.M3Audio.Music.PepperoniRingsPlaysFlightLoopAOrBAsMapped")
bool FAudFlightRings::RunTest(const FString&)
{
	FAudioScope A;
	FName Stem;
	const FName Cue = FlightLoopOfRun(*this, ETunnelDifficulty::Hard, Stem);
	TestTrue(*FString::Printf(TEXT("A or B (%s)"), *Cue.ToString()), Cue == FlightA() || Cue == FlightB());
	TestEqual(TEXT("It is the mapped loop"), Cue, FStarcrustAudio::FlightLoopFor(ETunnelId::PepperoniRingsLoop));
	TestEqual(TEXT("with its stem"), Stem, StemOf(Cue));
	return true;
}

M3A_TEST(FAudFlightMapIsDriving, "Test.M3Audio.Music.TheRunPlaysWhateverTheDataMapSaysForItsTunnel")
bool FAudFlightMapIsDriving::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::SetFlightLoop(ETunnelId::CheddarReachRun, FlightB());
	FName Stem;
	TestEqual(TEXT("Cheddar plays B after the override"), FlightLoopOfRun(*this, ETunnelDifficulty::Easy, Stem), FlightB());
	TestEqual(TEXT("with the B stem"), Stem, StemOf(FlightB()));
	return true;
}

M3A_TEST(FAudRetryKeepsTheLoop, "Test.M3Audio.Music.ARetryKeepsTheFlightLoopGoingWithoutRestartingIt")
bool FAudRetryKeepsTheLoop::RunTest(const FString&)
{
	FAudioScope A;
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.W.Tick(1.f);
	FStarcrustAudio::ClearEvents();
	M.R.T->RestartRun();
	TestEqual(TEXT("Still loop A"), FStarcrustAudio::GetMusicCue(), FlightA());
	TestEqual(TEXT("No second MusicStart"), MusicStarts(FlightA()), 0);
	TestEqual(TEXT("No sting"), Stings(), 0);
	return true;
}

// ---------------------------------------------------------------- the flow drives the music

M3A_TEST(FAudFlowTunnelScreen, "Test.M3Audio.Flow.LaunchLeavesTheMenuLoopAndTheTunnelScreenPlaysTheFlightLoop")
bool FAudFlowTunnelScreen::RunTest(const FString&)
{
	FAudioScope A;
	FFlowRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Route map (set up)"), ToRoute(R.Flow));
	TestEqual(TEXT("Menu loop on the route map"), FStarcrustAudio::GetMusicCue(), Menu());
	TestTrue(TEXT("Order card and launch"), R.Flow.SelectTunnel(ETunnelId::CheddarReachRun, 0.f) && R.Flow.Launch());
	TestTrue(TEXT("The Countdown screen is not the menu loop"), FStarcrustAudio::GetMusicCue() != Menu());
	R.M.R.Start();
	TestTrue(TEXT("Tunnel screen"), R.Flow.NotifyCountdownFinished());
	TestEqual(TEXT("The flight loop of Cheddar Reach"), FStarcrustAudio::GetMusicCue(), FlightA());
	TestEqual(TEXT("with its stem"), FStarcrustAudio::GetStemCue(), StemOf(FlightA()));
	return true;
}

M3A_TEST(FAudFlowQuitRun, "Test.M3Audio.Flow.QuitToTheRouteMapGoesBackToTheMenuLoopWithNoSting")
bool FAudFlowQuitRun::RunTest(const FString&)
{
	FAudioScope A;
	FFlowRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestTrue(TEXT("In the tunnel (set up)"), R.ToTunnel())) { return false; }
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("Pause"), R.Flow.Pause());
	TestTrue(TEXT("Quit run"), R.Flow.QuitToRouteMap(true));
	TestEqual(TEXT("Menu loop"), FStarcrustAudio::GetMusicCue(), Menu());
	TestEqual(TEXT("No sting for an abandoned run"), Stings(), 0);
	TestFalse(TEXT("Not paused any more"), FStarcrustAudio::IsMusicPaused());
	return true;
}

M3A_TEST(FAudFlowPause, "Test.M3Audio.Pause.ThePauseMenuDucksOrPausesTheMusicAndResumeBringsItBack")
bool FAudFlowPause::RunTest(const FString&)
{
	FAudioScope A;
	FFlowRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestTrue(TEXT("In the tunnel (set up)"), R.ToTunnel())) { return false; }
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("Pause"), R.Flow.Pause());
	TestTrue(TEXT("Music paused"), FStarcrustAudio::IsMusicPaused());
	TestTrue(FString::Printf(TEXT("Ducked or paused (%.2f)"), FStarcrustAudio::GetMusicPauseGain()), FStarcrustAudio::GetMusicPauseGain() < 1.f);
	TestEqual(TEXT("The flight loop is still the music"), FStarcrustAudio::GetMusicCue(), FlightA());
	TestTrue(TEXT("Resume"), R.Flow.Resume());
	TestFalse(TEXT("Not paused"), FStarcrustAudio::IsMusicPaused());
	TestEqual(TEXT("Full gain"), FStarcrustAudio::GetMusicPauseGain(), 1.f);
	TestEqual(TEXT("The loop was never restarted"), MusicStarts(FlightA()), 0);
	return true;
}

M3A_TEST(FAudTrackPause, "Test.M3Audio.Pause.PausingTheRunDucksTheMusicAndARetryClearsIt")
bool FAudTrackPause::RunTest(const FString&)
{
	FAudioScope A;
	FMetaRig M(ETunnelDifficulty::Easy);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.Start();
	M.R.T->SetRunPaused(true);
	TestTrue(TEXT("Paused"), FStarcrustAudio::IsMusicPaused());
	TestTrue(TEXT("Gain below 1"), FStarcrustAudio::GetMusicPauseGain() < 1.f);
	M.R.T->SetRunPaused(false);
	TestFalse(TEXT("Resumed"), FStarcrustAudio::IsMusicPaused());
	M.R.T->SetRunPaused(true);
	M.R.T->RestartRun();
	TestFalse(TEXT("A retry from the pause menu un-pauses the music"), FStarcrustAudio::IsMusicPaused());
	TestEqual(TEXT("Full gain"), FStarcrustAudio::GetMusicPauseGain(), 1.f);
	return true;
}

// ---------------------------------------------------------------- stings

namespace
{
	/** Delivers a run at exactly Stars and reports the sting. */
	void CheckWin(FAutomationTestBase& T, int32 Stars, FName Want)
	{
		FAudioScope A;
		FMetaRig M(ETunnelDifficulty::Easy);
		if (!T.TestTrue(TEXT("Rig"), M.Valid())) { return; }
		M.R.T->StarThresholds = ThresholdsFor(Stars);
		M.R.Start();
		M.R.W.Tick(1.f);
		FStarcrustAudio::ClearEvents();
		const FTunnelRunOutcome& O = M.R.Deliver();
		T.TestEqual(*FString::Printf(TEXT("%d stars (set up)"), Stars), O.Stars, Stars);
		T.TestEqual(*FString::Printf(TEXT("%d stars: one sting"), Stars), Stings(), 1);
		T.TestEqual(*FString::Printf(TEXT("%d stars: the sting"), Stars), FStarcrustAudio::GetStingCue(), Want);
		T.TestEqual(*FString::Printf(TEXT("%d stars: recorded"), Stars), FStarcrustAudio::CountEvents(EAudioEventType::Sting, Want), 1);
		T.TestEqual(*FString::Printf(TEXT("%d stars: the flight loop is replaced by the sting"), Stars), FStarcrustAudio::GetMusicCue(), NAME_None);
		T.TestFalse(*FString::Printf(TEXT("%d stars: no Enforcer layer"), Stars), FStarcrustAudio::IsEnforcerLayerActive());
		T.TestEqual(*FString::Printf(TEXT("%d stars: the drop cue plays once"), Stars), Sfx(TEXT("SFX_DELIVERY_DROP_SUCCESS")), 1);
	}
}

M3A_TEST(FAudStingSmall, "Test.M3Audio.Sting.OneAndTwoStarsPlayTheSmallWinSting")
bool FAudStingSmall::RunTest(const FString&)
{
	CheckWin(*this, 1, WinSmall());
	CheckWin(*this, 2, WinSmall());
	return true;
}

M3A_TEST(FAudStingMedium, "Test.M3Audio.Sting.ThreeStarsPlayTheMediumWinSting")
bool FAudStingMedium::RunTest(const FString&)
{
	CheckWin(*this, 3, WinMedium());
	return true;
}

M3A_TEST(FAudStingBig, "Test.M3Audio.Sting.FourAndFiveStarsPlayTheBigWinSting")
bool FAudStingBig::RunTest(const FString&)
{
	CheckWin(*this, 4, WinBig());
	CheckWin(*this, 5, WinBig());
	return true;
}

M3A_TEST(FAudStingFail, "Test.M3Audio.Sting.ABlownUpAndAnOutOfTimeFailBothPlayTheFailStingAndNoDropCue")
bool FAudStingFail::RunTest(const FString&)
{
	for (const ERunFailReason Why : { ERunFailReason::BlownUp, ERunFailReason::OutOfTime })
	{
		FAudioScope A;
		FMetaRig M(ETunnelDifficulty::Easy);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.R.Start();
		M.R.W.Tick(1.f);
		FStarcrustAudio::ClearEvents();
		M.R.T->FailRun(Why);
		TestTrue(TEXT("The run failed (set up)"), M.R.T->IsRunFailed());
		TestEqual(TEXT("One sting"), Stings(), 1);
		TestEqual(TEXT("The fail sting"), FStarcrustAudio::GetStingCue(), Fail());
		TestEqual(TEXT("The flight loop stopped"), FStarcrustAudio::GetMusicCue(), NAME_None);
		TestEqual(TEXT("No drop cue on a fail"), Sfx(TEXT("SFX_DELIVERY_DROP_SUCCESS")), 0);
		TestFalse(TEXT("No Enforcer layer"), FStarcrustAudio::IsEnforcerLayerActive());
		M.R.T->FailRun(ERunFailReason::BlownUp);
		TestEqual(TEXT("A second FailRun adds no second sting"), Stings(), 1);
	}
	return true;
}

M3A_TEST(FAudStingOnceWithTheFlow, "Test.M3Audio.Sting.TheReviewCardAndTheFailScreenDoNotPlayAnotherStingOnTopOfTheTrackOne")
bool FAudStingOnceWithTheFlow::RunTest(const FString&)
{
	{
		FAudioScope A;
		FFlowRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestTrue(TEXT("In the tunnel (set up)"), R.ToTunnel())) { return false; }
		FStarcrustAudio::ClearEvents();
		R.Deliver(3);
		TestTrue(TEXT("Review card (set up)"), R.Flow.GetScreen() == EMenuScreen::ReviewCard);
		TestEqual(TEXT("One sting on the review card"), Stings(), 1);
		TestEqual(TEXT("The medium sting"), FStarcrustAudio::GetStingCue(), WinMedium());
		TestTrue(TEXT("Advance to the payout and back to the route map"), R.Flow.Advance() && R.Flow.Advance());
		TestEqual(TEXT("The route map plays the menu loop"), FStarcrustAudio::GetMusicCue(), Menu());
		TestEqual(TEXT("Still one sting"), Stings(), 1);
	}
	{
		FAudioScope A;
		FFlowRig R;
		if (!TestTrue(TEXT("Rig 2"), R.Valid()) || !TestTrue(TEXT("In the tunnel (set up)"), R.ToTunnel())) { return false; }
		FStarcrustAudio::ClearEvents();
		R.M.R.T->FailRun(ERunFailReason::BlownUp);
		R.Flow.NotifyRunFinished();
		TestTrue(TEXT("Fail screen (set up)"), R.Flow.GetScreen() == EMenuScreen::FailScreen);
		TestEqual(TEXT("One sting on the fail screen"), Stings(), 1);
		TestEqual(TEXT("The fail sting"), FStarcrustAudio::GetStingCue(), Fail());
		TestTrue(TEXT("Retry"), R.Flow.Retry());
		TestEqual(TEXT("The flight loop is back"), FStarcrustAudio::GetMusicCue(), FlightA());
		TestEqual(TEXT("The sting is cleared"), FStarcrustAudio::GetStingCue(), NAME_None);
		TestEqual(TEXT("Still one sting"), Stings(), 1);
	}
	{
		FAudioScope A;
		FFlowRig R;
		if (!TestTrue(TEXT("Rig 3"), R.Valid()) || !TestTrue(TEXT("In the tunnel (set up)"), R.ToTunnel())) { return false; }
		R.M.R.T->FailRun(ERunFailReason::BlownUp);
		R.Flow.NotifyRunFinished();
		TestTrue(TEXT("To the route map"), R.Flow.ToRouteMap());
		TestEqual(TEXT("The menu loop"), FStarcrustAudio::GetMusicCue(), Menu());
	}
	return true;
}

// ---------------------------------------------------------------- volumes

M3A_TEST(FAudVolumeMusic, "Test.M3Audio.Volume.TheMusicOptionDrivesTheMusicClassAndNotTheEffectsClass")
bool FAudVolumeMusic::RunTest(const FString&)
{
	FAudioScope A;
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Options (set up)"), F.OpenOptions())) { return false; }
	if (!TestTrue(TEXT("Both classes load"), MusicVol() >= 0.f && EffectsVol() >= 0.f)) { return false; }
	TestTrue(TEXT("The Music option is set"), F.SetOption(EMenuOption::MusicVolume, 0.3f));
	TestTrue(FString::Printf(TEXT("SC_Music is 0.3 (%.3f)"), MusicVol()), FMath::IsNearlyEqual(MusicVol(), 0.3f, 0.001f));
	TestEqual(TEXT("SC_Effects is untouched"), EffectsVol(), 1.f);
	F.SetOption(EMenuOption::MusicVolume, 0.f);
	TestEqual(TEXT("Music 0 is silent"), MusicVol(), 0.f);
	TestEqual(TEXT("Effects still untouched"), EffectsVol(), 1.f);
	return true;
}

M3A_TEST(FAudVolumeEffects, "Test.M3Audio.Volume.TheEffectsOptionDrivesTheEffectsClassWhichAlsoCarriesTheUiCuesAndNotTheMusicClass")
bool FAudVolumeEffects::RunTest(const FString&)
{
	FAudioScope A;
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Options (set up)"), F.OpenOptions())) { return false; }
	if (!TestTrue(TEXT("Both classes load"), MusicVol() >= 0.f && EffectsVol() >= 0.f)) { return false; }
	TestTrue(TEXT("The Effects option is set"), F.SetOption(EMenuOption::EffectsVolume, 0.6f));
	TestTrue(FString::Printf(TEXT("SC_Effects is 0.6 (%.3f)"), EffectsVol()), FMath::IsNearlyEqual(EffectsVol(), 0.6f, 0.001f));
	TestEqual(TEXT("SC_Music is untouched"), MusicVol(), 1.f);
	F.SetOption(EMenuOption::MusicVolume, 0.2f);
	TestTrue(TEXT("Both are independent"), FMath::IsNearlyEqual(MusicVol(), 0.2f, 0.001f) && FMath::IsNearlyEqual(EffectsVol(), 0.6f, 0.001f));
	return true;
}

M3A_TEST(FAudVolumeClampAndSettings, "Test.M3Audio.Volume.VolumesClampToZeroAndOneAndTheSavedSettingsApplyAtStartUp")
bool FAudVolumeClampAndSettings::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::SetVolumes(2.f, -1.f);
	TestEqual(TEXT("Music clamps to 1"), MusicVol(), 1.f);
	TestEqual(TEXT("Effects clamps to 0"), EffectsVol(), 0.f);
	FStarcrustSettings S;
	S.MusicVolume = 0.4f;
	S.EffectsVolume = 0.7f;
	FStarcrustAudio::ApplySettings(S);
	TestTrue(FString::Printf(TEXT("Music 0.4 (%.3f)"), MusicVol()), FMath::IsNearlyEqual(MusicVol(), 0.4f, 0.001f));
	TestTrue(FString::Printf(TEXT("Effects 0.7 (%.3f)"), EffectsVol()), FMath::IsNearlyEqual(EffectsVol(), 0.7f, 0.001f));
	FStarcrustAudio::Reset();
	TestEqual(TEXT("Reset puts both back to 1"), MusicVol() + EffectsVol(), 2.f);
	return true;
}

// ---------------------------------------------------------------- UI cues

M3A_TEST(FAudUiSelectConfirmBack, "Test.M3Audio.Ui.SelectingACardLaunchingAndGoingBackEachPlayTheirOwnCueOnce")
bool FAudUiSelectConfirmBack::RunTest(const FString&)
{
	FAudioScope A;
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Route map (set up)"), ToRoute(F))) { return false; }
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("Select the card"), F.SelectCard(0));
	TestEqual(TEXT("SFX_UI_SELECT once"), Sfx(TEXT("SFX_UI_SELECT")), 1);
	TestEqual(TEXT("and nothing else"), TotalSfx(), 1);
	TestTrue(TEXT("Back"), F.Back());
	TestEqual(TEXT("SFX_UI_BACK once"), Sfx(TEXT("SFX_UI_BACK")), 1);
	TestEqual(TEXT("two cues in all"), TotalSfx(), 2);
	TestTrue(TEXT("Select again, then launch"), F.SelectCard(0) && F.Launch());
	TestEqual(TEXT("SFX_UI_CONFIRM once"), Sfx(TEXT("SFX_UI_CONFIRM")), 1);
	return true;
}

M3A_TEST(FAudUiRefusedIsSilent, "Test.M3Audio.Ui.ARefusedActionPlaysNothing")
bool FAudUiRefusedIsSilent::RunTest(const FString&)
{
	FAudioScope A;
	FSlotScope Slot;
	FMenuFlow F;
	TestFalse(TEXT("Back on the Title is ignored (set up)"), F.Back());
	TestEqual(TEXT("Back on the Title: silent"), TotalSfx(), 0);
	if (!TestTrue(TEXT("Route map (set up)"), ToRoute(F))) { return false; }
	FStarcrustAudio::ClearEvents();
	TestFalse(TEXT("The locked second card (set up)"), F.SelectCard(1));
	TestFalse(TEXT("Launch from the route map is refused"), F.Launch());
	TestTrue(TEXT("Garage"), F.OpenGarage());
	FStarcrustAudio::ClearEvents();
	TestEqual(TEXT("An empty hold sells nothing (set up)"), F.SellScrap(), 0);
	TestFalse(TEXT("An upgrade nobody can afford is refused (set up)"), F.BuyUpgrade(EUpgradeId::Engine));
	TestEqual(TEXT("All of them: silent"), TotalSfx(), 0);
	return true;
}

M3A_TEST(FAudUiBuyAndSell, "Test.M3Audio.Ui.ABoughtUpgradePlaysTheBuyCueAndASoldHoldPlaysTheScrapSellCue")
bool FAudUiBuyAndSell::RunTest(const FString&)
{
	FAudioScope A;
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Route map (set up)"), ToRoute(F)) || !TestTrue(TEXT("Garage (set up)"), F.OpenGarage())) { return false; }
	FProfileStore::Get().Cheddar = 5000;
	FProfileStore::Get().ScrapInHold = 12;
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("The buy dialog opens"), F.BuyUpgrade(EUpgradeId::Engine));
	TestEqual(TEXT("Nothing is bought, no Buy cue yet"), Sfx(TEXT("SFX_UI_BUY")), 0);
	TestTrue(TEXT("Yes"), F.Confirm(true));
	TestEqual(TEXT("SFX_UI_BUY once"), Sfx(TEXT("SFX_UI_BUY")), 1);
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("The sale gains Cheddar (set up)"), F.SellScrap() > 0);
	TestEqual(TEXT("SFX_UI_SCRAP_SELL once"), Sfx(TEXT("SFX_UI_SCRAP_SELL")), 1);
	TestEqual(TEXT("SFX_UI_BUY is not played for a sale"), Sfx(TEXT("SFX_UI_BUY")), 0);
	FStarcrustAudio::ClearEvents();
	TestEqual(TEXT("Selling again (empty hold)"), F.SellScrap(), 0);
	TestEqual(TEXT("plays nothing"), Sfx(TEXT("SFX_UI_SCRAP_SELL")), 0);
	return true;
}

M3A_TEST(FAudCountdown, "Test.M3Audio.Countdown.ThreeBeepsAndAGoOnTheCountdownScreenOnly")
bool FAudCountdown::RunTest(const FString&)
{
	FAudioScope A;
	FFlowRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Route map (set up)"), ToRoute(R.Flow));
	TestFalse(TEXT("A step off the Countdown screen is refused"), R.Flow.NotifyCountdownStep(3));
	TestEqual(TEXT("and silent"), Sfx(TEXT("SFX_COUNTDOWN_BEEP")) + Sfx(TEXT("SFX_COUNTDOWN_GO")), 0);
	TestTrue(TEXT("Launch (set up)"), R.Flow.SelectTunnel(ETunnelId::CheddarReachRun, 0.f) && R.Flow.Launch());
	TestTrue(TEXT("The Countdown screen (set up)"), R.Flow.GetScreen() == EMenuScreen::Countdown);
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("3"), R.Flow.NotifyCountdownStep(3));
	TestTrue(TEXT("2"), R.Flow.NotifyCountdownStep(2));
	TestTrue(TEXT("1"), R.Flow.NotifyCountdownStep(1));
	TestEqual(TEXT("Three beeps"), Sfx(TEXT("SFX_COUNTDOWN_BEEP")), 3);
	TestEqual(TEXT("No Go yet"), Sfx(TEXT("SFX_COUNTDOWN_GO")), 0);
	TestTrue(TEXT("Go"), R.Flow.NotifyCountdownStep(0));
	TestEqual(TEXT("One Go"), Sfx(TEXT("SFX_COUNTDOWN_GO")), 1);
	TestEqual(TEXT("Still three beeps"), Sfx(TEXT("SFX_COUNTDOWN_BEEP")), 3);
	R.M.R.Start();
	R.Flow.NotifyCountdownFinished();
	TestEqual(TEXT("Finishing the countdown plays no second Go"), Sfx(TEXT("SFX_COUNTDOWN_GO")), 1);
	return true;
}
