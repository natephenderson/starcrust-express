// T-115 (code task T-116): static checks of the audio assets and the import script, and the pure rules of the audio layer (no world). Contract: M3AudioHelpers.h.
// The asset checks fail until T-116 runs the import. Test names: Test.M3Audio.<Area>.<Behaviour>.

#include "M3AudioHelpers.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"

using namespace M3Audio;

namespace
{
	/** The .wav base names in a folder of audio/renders (the stems of the *_loop_seam_check / *_with_ENFORCER helper renders are not cues and are skipped). */
	TArray<FString> RenderNames(const TCHAR* Sub)
	{
		const FString Dir = FPaths::Combine(RepoRoot(), TEXT("audio/renders"), Sub);
		TArray<FString> Files, Out;
		IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.wav")), true, false);
		for (const FString& F : Files)
		{
			const FString Base = FPaths::GetBaseFilename(F);
			if (Base.Contains(TEXT("_seam_check")) || Base.Contains(TEXT("_with_ENFORCER"))) { continue; }
			Out.Add(Base);
		}
		return Out;
	}

	USoundBase* LoadSound(const FString& Pkg)
	{
		const FString Obj = Pkg + TEXT(".") + FPackageName::GetShortName(Pkg);
		return LoadObject<USoundBase>(nullptr, *Obj);
	}

	USoundClass* LoadClass(const TCHAR* Name)
	{
		const FString Pkg = FString(TEXT("/Game/Audio/SoundClasses/")) + Name;
		return LoadObject<USoundClass>(nullptr, *(Pkg + TEXT(".") + Name));
	}
}

// ---------------------------------------------------------------- assets

M3A_TEST(FAudStaticMusicExists, "Test.M3Audio.Static.EveryMusicCueExistsUnderGameAudioMusic")
bool FAudStaticMusicExists::RunTest(const FString&)
{
	TestEqual(TEXT("Nine music cues in the contract"), AllMusic().Num(), 9);
	for (const FName& N : AllMusic()) { TestTrue(*FString::Printf(TEXT("%s exists"), *MusicPkg(N)), FPackageName::DoesPackageExist(MusicPkg(N))); }
	return true;
}

M3A_TEST(FAudStaticSfxExists, "Test.M3Audio.Static.EverySfxCueExistsUnderGameAudioSfx")
bool FAudStaticSfxExists::RunTest(const FString&)
{
	TestEqual(TEXT("22 SFX in the contract"), AllSfx().Num(), 22);
	for (const FName& N : AllSfx()) { TestTrue(*FString::Printf(TEXT("%s exists"), *SfxPkg(N)), FPackageName::DoesPackageExist(SfxPkg(N))); }
	return true;
}

M3A_TEST(FAudStaticEveryRenderImported, "Test.M3Audio.Static.EveryApprovedRenderHasAnAsset")
bool FAudStaticEveryRenderImported::RunTest(const FString&)
{
	const TArray<FString> Music = RenderNames(TEXT("music"));
	const TArray<FString> Sfx = RenderNames(TEXT("sfx"));
	TestEqual(TEXT("9 music renders"), Music.Num(), 9);
	TestEqual(TEXT("22 SFX renders"), Sfx.Num(), 22);
	for (const FString& N : Music) { TestTrue(*FString::Printf(TEXT("music render %s is in the contract list"), *N), AllMusic().Contains(FName(*N))); }
	for (const FString& N : Sfx) { TestTrue(*FString::Printf(TEXT("SFX render %s is in the contract list"), *N), AllSfx().Contains(FName(*N))); }
	return true;
}

M3A_TEST(FAudStaticSoundClasses, "Test.M3Audio.Static.MusicAndEffectsAreTwoSeparateSoundClasses")
bool FAudStaticSoundClasses::RunTest(const FString&)
{
	USoundClass* Music = LoadClass(TEXT("SC_Music"));
	USoundClass* Effects = LoadClass(TEXT("SC_Effects"));
	if (!TestNotNull(TEXT("SC_Music loads"), Music) || !TestNotNull(TEXT("SC_Effects loads"), Effects)) { return false; }
	TestTrue(TEXT("Two different classes"), Music != Effects);
	TestTrue(TEXT("Effects is not under Music"), Effects->ParentClass != Music);
	TestTrue(TEXT("Music is not under Effects"), Music->ParentClass != Effects);
	return true;
}

M3A_TEST(FAudStaticSoundClassAssignment, "Test.M3Audio.Static.MusicCuesUseTheMusicClassAndEverySfxIncludingUiUsesTheEffectsClass")
bool FAudStaticSoundClassAssignment::RunTest(const FString&)
{
	USoundClass* Music = LoadClass(TEXT("SC_Music"));
	USoundClass* Effects = LoadClass(TEXT("SC_Effects"));
	if (!TestNotNull(TEXT("SC_Music loads"), Music) || !TestNotNull(TEXT("SC_Effects loads"), Effects)) { return false; }
	for (const FName& N : AllMusic())
	{
		USoundBase* S = LoadSound(MusicPkg(N));
		if (TestNotNull(*FString::Printf(TEXT("%s loads"), *N.ToString()), S)) { TestTrue(*FString::Printf(TEXT("%s is in SC_Music"), *N.ToString()), S->SoundClassObject == Music); }
	}
	for (const FName& N : AllSfx())
	{
		USoundBase* S = LoadSound(SfxPkg(N));
		if (TestNotNull(*FString::Printf(TEXT("%s loads"), *N.ToString()), S)) { TestTrue(*FString::Printf(TEXT("%s is in SC_Effects"), *N.ToString()), S->SoundClassObject == Effects); }
	}
	return true;
}

M3A_TEST(FAudStaticLooping, "Test.M3Audio.Static.OnlyTheLoopsLoop")
bool FAudStaticLooping::RunTest(const FString&)
{
	const TArray<FName> Loops = { FlightA(), FlightB(), StemOf(FlightA()), StemOf(FlightB()), Menu() };
	for (const FName& N : AllMusic())
	{
		USoundBase* S = LoadSound(MusicPkg(N));
		if (TestNotNull(*FString::Printf(TEXT("%s loads"), *N.ToString()), S)) { TestEqual(*FString::Printf(TEXT("%s loops"), *N.ToString()), S->IsLooping(), Loops.Contains(N)); }
	}
	for (const FName& N : AllSfx())
	{
		USoundBase* S = LoadSound(SfxPkg(N));
		if (TestNotNull(*FString::Printf(TEXT("%s loads"), *N.ToString()), S)) { TestEqual(*FString::Printf(TEXT("%s loops"), *N.ToString()), S->IsLooping(), N == FName(TEXT("SFX_TRACTOR_HUM_LOOP"))); }
	}
	return true;
}

M3A_TEST(FAudStaticStemSync, "Test.M3Audio.Static.EachEnforcerStemIsExactlyAsLongAsItsLoop")
bool FAudStaticStemSync::RunTest(const FString&)
{
	for (const FName& Loop : { FlightA(), FlightB() })
	{
		USoundBase* L = LoadSound(MusicPkg(Loop));
		USoundBase* S = LoadSound(MusicPkg(StemOf(Loop)));
		if (!TestNotNull(*FString::Printf(TEXT("%s loads"), *Loop.ToString()), L) || !TestNotNull(TEXT("its stem loads"), S)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s has a length"), *Loop.ToString()), L->GetDuration() > 1.f);
		TestTrue(*FString::Printf(TEXT("%s: loop %.4f s, stem %.4f s"), *Loop.ToString(), L->GetDuration(), S->GetDuration()), FMath::Abs(L->GetDuration() - S->GetDuration()) < 0.001f);
	}
	return true;
}

M3A_TEST(FAudStaticImportScript, "Test.M3Audio.Static.TheImportScriptExistsAndCanBeRunAgain")
bool FAudStaticImportScript::RunTest(const FString&)
{
	const FString Path = FPaths::Combine(RepoRoot(), TEXT("tools/unreal/import_audio.py"));
	FString Src;
	if (!TestTrue(TEXT("tools/unreal/import_audio.py exists"), FFileHelper::LoadFileToString(Src, *Path))) { return false; }
	TestTrue(TEXT("It reads audio/renders/music"), Src.Contains(TEXT("audio/renders/music")) || Src.Contains(TEXT("renders") ));
	TestTrue(TEXT("It targets /Game/Audio/Music"), Src.Contains(TEXT("/Game/Audio/Music")));
	TestTrue(TEXT("It targets /Game/Audio/SFX"), Src.Contains(TEXT("/Game/Audio/SFX")));
	TestTrue(TEXT("It sets up SC_Music and SC_Effects"), Src.Contains(TEXT("SC_Music")) && Src.Contains(TEXT("SC_Effects")));
	TestTrue(TEXT("It replaces existing assets, so a second run is safe"), Src.Contains(TEXT("replace_existing")));
	return true;
}

// ---------------------------------------------------------------- pure rules

M3A_TEST(FAudWinStingByStars, "Test.M3Audio.Sting.TheWinStingMatchesTheStars")
bool FAudWinStingByStars::RunTest(const FString&)
{
	FAudioScope A;
	TestEqual(TEXT("1 star: small"), FStarcrustAudio::WinStingForStars(1), WinSmall());
	TestEqual(TEXT("2 stars: small"), FStarcrustAudio::WinStingForStars(2), WinSmall());
	TestEqual(TEXT("3 stars: medium"), FStarcrustAudio::WinStingForStars(3), WinMedium());
	TestEqual(TEXT("4 stars: big"), FStarcrustAudio::WinStingForStars(4), WinBig());
	TestEqual(TEXT("5 stars: big"), FStarcrustAudio::WinStingForStars(5), WinBig());
	TestEqual(TEXT("Below 1 clamps to small"), FStarcrustAudio::WinStingForStars(0), WinSmall());
	TestEqual(TEXT("Above 5 clamps to big"), FStarcrustAudio::WinStingForStars(9), WinBig());
	return true;
}

M3A_TEST(FAudFlightMapDefaults, "Test.M3Audio.Music.TheDefaultFlightLoopMapIsAForCheddarBForSauceAndAOrBForRings")
bool FAudFlightMapDefaults::RunTest(const FString&)
{
	FAudioScope A;
	TestEqual(TEXT("Cheddar Reach Run: loop A"), FStarcrustAudio::FlightLoopFor(ETunnelId::CheddarReachRun), FlightA());
	TestEqual(TEXT("Sauce Nebula Bypass: loop B"), FStarcrustAudio::FlightLoopFor(ETunnelId::SauceNebulaBypass), FlightB());
	const FName Rings = FStarcrustAudio::FlightLoopFor(ETunnelId::PepperoniRingsLoop);
	TestTrue(*FString::Printf(TEXT("Pepperoni Rings Loop: A or B (%s)"), *Rings.ToString()), Rings == FlightA() || Rings == FlightB());
	return true;
}

M3A_TEST(FAudFlightMapOverride, "Test.M3Audio.Music.TheFlightLoopMapIsDataNotASwitchAndResetRestoresIt")
bool FAudFlightMapOverride::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::SetFlightLoop(ETunnelId::CheddarReachRun, FlightB());
	FStarcrustAudio::SetFlightLoop(ETunnelId::SauceNebulaBypass, FlightA());
	TestEqual(TEXT("Cheddar now B"), FStarcrustAudio::FlightLoopFor(ETunnelId::CheddarReachRun), FlightB());
	TestEqual(TEXT("Sauce now A"), FStarcrustAudio::FlightLoopFor(ETunnelId::SauceNebulaBypass), FlightA());
	FStarcrustAudio::Reset();
	TestEqual(TEXT("Reset: Cheddar back to A"), FStarcrustAudio::FlightLoopFor(ETunnelId::CheddarReachRun), FlightA());
	TestEqual(TEXT("Reset: Sauce back to B"), FStarcrustAudio::FlightLoopFor(ETunnelId::SauceNebulaBypass), FlightB());
	return true;
}

M3A_TEST(FAudSetMusic, "Test.M3Audio.Music.ALoopStartsWithItsStemInSyncAndTheSameLoopAgainDoesNothing")
bool FAudSetMusic::RunTest(const FString&)
{
	FAudioScope A;
	TestEqual(TEXT("Silence at the start"), FStarcrustAudio::GetMusicCue(), NAME_None);
	FStarcrustAudio::SetMusic(FlightB());
	TestEqual(TEXT("Loop B plays"), FStarcrustAudio::GetMusicCue(), FlightB());
	TestEqual(TEXT("Its stem plays with it, even at gain 0 (that is what keeps it in sync)"), FStarcrustAudio::GetStemCue(), StemOf(FlightB()));
	TestEqual(TEXT("The stem starts from the same moment (one MusicStart)"), FStarcrustAudio::CountEvents(EAudioEventType::MusicStart, StemOf(FlightB())), 1);
	TestEqual(TEXT("The loop has one MusicStart"), MusicStarts(FlightB()), 1);
	TestEqual(TEXT("The stem is silent until a wave"), FStarcrustAudio::GetEnforcerLayerGain(), 0.f);
	FStarcrustAudio::SetMusic(FlightB());
	TestEqual(TEXT("The same cue again: no second start"), MusicStarts(FlightB()), 1);
	FStarcrustAudio::SetMusic(Menu());
	TestEqual(TEXT("The menu loop replaces it"), FStarcrustAudio::GetMusicCue(), Menu());
	TestEqual(TEXT("The menu loop has no stem"), FStarcrustAudio::GetStemCue(), NAME_None);
	TestEqual(TEXT("The flight loop was stopped"), FStarcrustAudio::CountEvents(EAudioEventType::MusicStop, FlightB()), 1);
	TestEqual(TEXT("and its stem with it"), FStarcrustAudio::CountEvents(EAudioEventType::MusicStop, StemOf(FlightB())), 1);
	FStarcrustAudio::SetMusic(NAME_None);
	TestEqual(TEXT("NAME_None stops the music"), FStarcrustAudio::GetMusicCue(), NAME_None);
	return true;
}

M3A_TEST(FAudStingReplacesLoop, "Test.M3Audio.Sting.AStingStopsTheLoopAndTheNextLoopClearsIt")
bool FAudStingReplacesLoop::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::SetMusic(FlightA());
	FStarcrustAudio::PlaySting(WinBig());
	TestEqual(TEXT("The sting is recorded once"), FStarcrustAudio::CountEvents(EAudioEventType::Sting, WinBig()), 1);
	TestEqual(TEXT("It is the current sting"), FStarcrustAudio::GetStingCue(), WinBig());
	TestEqual(TEXT("The loop stopped"), FStarcrustAudio::GetMusicCue(), NAME_None);
	TestEqual(TEXT("and its stem"), FStarcrustAudio::GetStemCue(), NAME_None);
	FStarcrustAudio::SetMusic(Menu());
	TestEqual(TEXT("A new loop clears the sting"), FStarcrustAudio::GetStingCue(), NAME_None);
	return true;
}

M3A_TEST(FAudLayerFade, "Test.M3Audio.Layer.TheStemFadesLinearlyInOverTheFadeInTimeAndOutOverTheFadeOutTime")
bool FAudLayerFade::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::Tuning().EnforcerFadeInSec = 1.f;
	FStarcrustAudio::Tuning().EnforcerFadeOutSec = 2.f;
	FStarcrustAudio::SetMusic(FlightA());
	TestFalse(TEXT("Inactive at the start"), FStarcrustAudio::IsEnforcerLayerActive());
	FStarcrustAudio::SetEnforcerActive(true);
	TestTrue(TEXT("Active"), FStarcrustAudio::IsEnforcerLayerActive());
	FStarcrustAudio::Advance(0.5f);
	TestTrue(FString::Printf(TEXT("Half way in after half the fade-in (%.3f)"), FStarcrustAudio::GetEnforcerLayerGain()), FMath::IsNearlyEqual(FStarcrustAudio::GetEnforcerLayerGain(), 0.5f, 0.02f));
	FStarcrustAudio::Advance(0.5f);
	TestTrue(FString::Printf(TEXT("Full after the fade-in (%.3f)"), FStarcrustAudio::GetEnforcerLayerGain()), FMath::IsNearlyEqual(FStarcrustAudio::GetEnforcerLayerGain(), 1.f, 0.001f));
	FStarcrustAudio::Advance(5.f);
	TestTrue(TEXT("It never goes above 1"), FStarcrustAudio::GetEnforcerLayerGain() <= 1.f);
	FStarcrustAudio::SetEnforcerActive(false);
	FStarcrustAudio::Advance(1.f);
	TestTrue(FString::Printf(TEXT("Half way out after half the fade-out (%.3f)"), FStarcrustAudio::GetEnforcerLayerGain()), FMath::IsNearlyEqual(FStarcrustAudio::GetEnforcerLayerGain(), 0.5f, 0.02f));
	FStarcrustAudio::Advance(1.f);
	TestTrue(FString::Printf(TEXT("Silent after the fade-out (%.3f)"), FStarcrustAudio::GetEnforcerLayerGain()), FStarcrustAudio::GetEnforcerLayerGain() < 0.001f);
	FStarcrustAudio::Advance(5.f);
	TestTrue(TEXT("It never goes below 0"), FStarcrustAudio::GetEnforcerLayerGain() >= 0.f);
	return true;
}

M3A_TEST(FAudLayerTunables, "Test.M3Audio.Layer.TheFadeTimesAreTunables")
bool FAudLayerTunables::RunTest(const FString&)
{
	FAudioScope A;
	TestTrue(TEXT("Default fade-in is positive"), FStarcrustAudio::Tuning().EnforcerFadeInSec > 0.f);
	TestTrue(TEXT("Default fade-out is positive"), FStarcrustAudio::Tuning().EnforcerFadeOutSec > 0.f);
	FStarcrustAudio::Tuning().EnforcerFadeInSec = 4.f;
	FStarcrustAudio::SetMusic(FlightA());
	FStarcrustAudio::SetEnforcerActive(true);
	FStarcrustAudio::Advance(2.f);
	TestTrue(FString::Printf(TEXT("A 4 s fade-in is half way at 2 s (%.3f)"), FStarcrustAudio::GetEnforcerLayerGain()), FMath::IsNearlyEqual(FStarcrustAudio::GetEnforcerLayerGain(), 0.5f, 0.02f));
	FStarcrustAudio::Reset();
	TestTrue(TEXT("Reset restores the default fade-in"), FStarcrustAudio::Tuning().EnforcerFadeInSec != 4.f);
	return true;
}

M3A_TEST(FAudLayerReversal, "Test.M3Audio.Layer.AReversalFadesFromWhereItIsWithoutAJump")
bool FAudLayerReversal::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::Tuning().EnforcerFadeInSec = 1.f;
	FStarcrustAudio::Tuning().EnforcerFadeOutSec = 1.f;
	FStarcrustAudio::SetMusic(FlightA());
	FStarcrustAudio::SetEnforcerActive(true);
	FStarcrustAudio::Advance(0.5f);
	const float Mid = FStarcrustAudio::GetEnforcerLayerGain();
	FStarcrustAudio::SetEnforcerActive(false);
	TestTrue(TEXT("No jump when the target flips"), FMath::IsNearlyEqual(FStarcrustAudio::GetEnforcerLayerGain(), Mid, 0.001f));
	FStarcrustAudio::Advance(0.1f);
	TestTrue(FString::Printf(TEXT("It falls from %.3f to %.3f"), Mid, FStarcrustAudio::GetEnforcerLayerGain()), FStarcrustAudio::GetEnforcerLayerGain() < Mid && FStarcrustAudio::GetEnforcerLayerGain() > Mid - 0.2f);
	return true;
}

M3A_TEST(FAudLayerNeedsAFlightLoop, "Test.M3Audio.Layer.TheMenuLoopAndSilenceHaveNoEnforcerLayer")
bool FAudLayerNeedsAFlightLoop::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::SetMusic(Menu());
	FStarcrustAudio::SetEnforcerActive(true);
	FStarcrustAudio::Advance(10.f);
	TestEqual(TEXT("No layer over the menu loop"), FStarcrustAudio::GetEnforcerLayerGain(), 0.f);
	FStarcrustAudio::SetMusic(NAME_None);
	FStarcrustAudio::Advance(10.f);
	TestEqual(TEXT("No layer over silence"), FStarcrustAudio::GetEnforcerLayerGain(), 0.f);
	return true;
}

M3A_TEST(FAudLoops, "Test.M3Audio.Sfx.ALoopingSfxStartsAndStopsOnceAndIsIdempotent")
bool FAudLoops::RunTest(const FString&)
{
	FAudioScope A;
	const FName Hum = C(TEXT("SFX_TRACTOR_HUM_LOOP"));
	TestFalse(TEXT("Not active at the start"), FStarcrustAudio::IsLoopActive(Hum));
	FStarcrustAudio::StartLoop(Hum);
	FStarcrustAudio::StartLoop(Hum);
	TestTrue(TEXT("Active"), FStarcrustAudio::IsLoopActive(Hum));
	TestEqual(TEXT("One LoopStart"), FStarcrustAudio::CountEvents(EAudioEventType::LoopStart, Hum), 1);
	FStarcrustAudio::StopLoop(Hum);
	FStarcrustAudio::StopLoop(Hum);
	TestFalse(TEXT("Stopped"), FStarcrustAudio::IsLoopActive(Hum));
	TestEqual(TEXT("One LoopStop"), FStarcrustAudio::CountEvents(EAudioEventType::LoopStop, Hum), 1);
	FStarcrustAudio::PlaySfx(C(TEXT("SFX_UI_SELECT")));
	TestEqual(TEXT("PlaySfx records one event per call"), Sfx(TEXT("SFX_UI_SELECT")), 1);
	return true;
}

M3A_TEST(FAudPauseState, "Test.M3Audio.Pause.PausingDucksOrPausesTheMusicWithoutRestartingIt")
bool FAudPauseState::RunTest(const FString&)
{
	FAudioScope A;
	FStarcrustAudio::SetMusic(FlightA());
	TestFalse(TEXT("Not paused"), FStarcrustAudio::IsMusicPaused());
	TestEqual(TEXT("Full gain"), FStarcrustAudio::GetMusicPauseGain(), 1.f);
	FStarcrustAudio::SetMusicPaused(true);
	TestTrue(TEXT("Paused"), FStarcrustAudio::IsMusicPaused());
	TestTrue(FString::Printf(TEXT("Ducked or paused (%.2f)"), FStarcrustAudio::GetMusicPauseGain()), FStarcrustAudio::GetMusicPauseGain() < 1.f && FStarcrustAudio::GetMusicPauseGain() >= 0.f);
	TestEqual(TEXT("The loop is still the current one"), FStarcrustAudio::GetMusicCue(), FlightA());
	FStarcrustAudio::SetMusicPaused(false);
	TestEqual(TEXT("Full gain again"), FStarcrustAudio::GetMusicPauseGain(), 1.f);
	TestEqual(TEXT("The loop was never restarted"), MusicStarts(FlightA()), 1);
	return true;
}
