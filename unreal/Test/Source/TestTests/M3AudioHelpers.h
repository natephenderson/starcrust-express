// T-115 (code task T-116): shared helpers and the API CONTRACT for the M3 AUDIO HOOKUP (music with the Enforcer layer, stings, SFX, volume options).
// Spec: design/design_doc.md "Audio Direction"; work/T-098/handoff.md (the cue list and what each is for); audio/renders/music and audio/renders/sfx (the approved placeholders).
// Written before the code exists: M3Audio*Tests.cpp do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every test is headless. NOTHING here listens to real playback: the game code reports every audio event to ONE recording layer, and the tests read that record.
//
// ===================================================== FILES (module Test, all TEST_API)
//   Source/Test/StarcrustAudio.h / .cpp     struct FStarcrustAudio: a STATIC facade (like FProfileStore), NOT a UObject / subsystem, so it works in the bare test worlds (no game instance there).
//                                           Every gameplay hook below calls it. In a real game it also plays the cue (UGameplayStatics / audio components); while GIsAutomationTesting it must NOT
//                                           play real sound (it only records), but all state (current music, layer gain, loops, pause) behaves the same.
//   tools/unreal/import_audio.py            the import script (see STATIC CHECKS).
//
// ===================================================== ASSETS (static checks)
//   /Game/Audio/Music/<name>  for the 9 music cues (names = the wav file names in audio/renders/music without .wav):
//        MX_FLIGHT_STREETFUNK, MX_FLIGHT_STREETFUNK_ENFORCER_stem, MX_FLIGHT_STREETFUNK_B, MX_FLIGHT_STREETFUNK_B_ENFORCER_stem, MX_MENU_STREETFUNK,
//        MX_WIN_FUNK_SMALL, MX_WIN_FUNK_MEDIUM, MX_WIN_FUNK_BIG, MX_FAIL_FUNK
//   /Game/Audio/SFX/<name>    for the 22 SFX_* files in audio/renders/sfx (names = the file names without .wav).
//   /Game/Audio/SoundClasses/SC_Music and /Game/Audio/SoundClasses/SC_Effects     (USoundClass; siblings: neither is the parent of the other).
//        Every music asset has SoundClassObject == SC_Music. Every SFX asset (the UI_* ones too) has SoundClassObject == SC_Effects.
//   Looping: the two flight loops, the two Enforcer stems, the menu loop and SFX_TRACTOR_HUM_LOOP loop; the stings, the fail cue and every other SFX do not.
//   Sync: each Enforcer stem has the SAME duration (within 1 ms) as the loop it belongs to.
//   Import script: tools/unreal/import_audio.py (repo root) imports audio/renders/music -> /Game/Audio/Music and audio/renders/sfx -> /Game/Audio/SFX, creates the sound classes and sets each asset's
//        class and looping flag. It must be RE-RUNNABLE: it replaces existing assets (the check looks for "replace_existing" in the source) and never needs a clean project.
//
// ===================================================== EVENT RECORD
//   enum class EAudioEventType : uint8 { Sfx, LoopStart, LoopStop, MusicStart, MusicStop, Sting };
//   struct FAudioEvent { EAudioEventType Type; FName Cue; double TimeSec; };    // Cue = the asset name, e.g. "SFX_LASER_FIRE"
//   FStarcrustAudio (all static):
//     void  Reset();                                  // clears the record AND all state: no music, no stem, no sting, no loops, layer gain 0 and inactive, not paused, default tuning, default tunnel -> loop map, volumes 1 (and the sound classes set to 1). Does not touch the saved profile.
//     void  ClearEvents();                            // clears the record only; the state stays (tests call it after the rig started the run)
//     const TArray<FAudioEvent>& GetEvents();         // in order
//     int32 CountEvents(EAudioEventType Type, FName Cue);
//
// ===================================================== SFX
//   void PlaySfx(FName Cue);                          // records {Sfx, Cue} (one event per call)
//   void StartLoop(FName Cue);  void StopLoop(FName Cue);   // looping SFX (SFX_TRACTOR_HUM_LOOP): record {LoopStart} / {LoopStop} only on a change; idempotent
//   bool IsLoopActive(FName Cue);
//   WHO PLAYS WHAT (each event fires its cue ONCE per occurrence, through FStarcrustAudio::PlaySfx; a refused / ignored action plays nothing):
//     UI (FMenuFlow, no world needed):  SFX_UI_SELECT  a successful SelectCard / SelectTunnel;     SFX_UI_CONFIRM  a successful Launch;     SFX_UI_BACK  a Back() that returned true;
//                                       SFX_UI_BUY  a Confirm(true) that bought an upgrade or cosmetic;     SFX_UI_SCRAP_SELL  a SellScrap() that sold something (an empty hold: nothing).
//                                       A refused action (locked card, Back on the Title, an empty sale) plays NO sound at all. Other screens' sounds are the Programmer's choice and not tested.
//     SFX_COUNTDOWN_BEEP / SFX_COUNTDOWN_GO:  NEW  bool FMenuFlow::NotifyCountdownStep(int32 N): the countdown host calls it for N = 3, 2, 1 (beep) and 0 (GO). True and plays only on the Countdown screen; false and silent elsewhere.
//                                       NotifyCountdownFinished itself plays nothing (the host calls Step(0) first).
//     Pawn / run:  SFX_LASER_FIRE one per bolt (every FOnLaserBolt);  SFX_LASER_KILL_POP one per FOnLaserKill;  SFX_HULL_HIT one per ApplyHullDamage that returned true (a refused call, e.g. during the
//                                       invulnerability, plays nothing);  SFX_SCRAP_PICKUP one per NotifyScrapCollected(Value > 0);  SFX_BOOST_GATE one per collected ABoostGate;
//                                       SFX_PERFECT_DODGE one per perfect dodge (a plain near miss: nothing);  SFX_PERFECT_PARRY one per perfect parry;
//                                       SFX_PARRY_WHIFF one per parry whose window ran out without catching a beam (once, by the time the window and cooldown are over);
//                                       SFX_WARP_FIRE one per Warp fired (UStyleDriveComponent::FireWarp that returned true);
//                                       SFX_DELIVERY_DROP_SUCCESS once per delivery (the drop ring crossed), none on a fail.
//     Enforcers:   SFX_ENFORCER_SIREN once per wave when it starts (UEnforcerComponent wave start; a direct SpawnEnforcer is not a wave: no siren);
//                  SFX_TRACTOR_TICK one per whole second of a beam charge (a 3 s charge: 2 to 4 ticks), none outside a charge;
//                  SFX_TRACTOR_HUM_LOOP is ACTIVE (StartLoop / StopLoop) from the moment a Cruiser starts charging its beam until the charge ends (fired, parried, destroyed) AND for the whole lockdown that follows;
//                  SFX_LOCKDOWN_STRAIN once when a lockdown begins.
//     Timer:       SFX_TIMER_TICK_LAST10 one per second while the order timer is at or under 10 s (about 10 for the last 10 s: 9 to 11 allowed), none above 10 s and none while the run is paused.
//
// ===================================================== MUSIC
//   Cue names: FlightA "MX_FLIGHT_STREETFUNK", FlightB "MX_FLIGHT_STREETFUNK_B", Menu "MX_MENU_STREETFUNK", stems "<loop>_ENFORCER_stem", stings "MX_WIN_FUNK_SMALL|MEDIUM|BIG", "MX_FAIL_FUNK".
//   FName GetMusicCue();                              // the loop that plays now, NAME_None for none (silence, or a sting is playing)
//   FName GetStemCue();                               // the Enforcer stem playing with it (always "<GetMusicCue()>_ENFORCER_stem" for a flight loop, even at layer gain 0), NAME_None for the menu loop / none
//   FName GetStingCue();                              // the last sting since the music last changed, NAME_None if none
//   void  SetMusic(FName LoopCue);                    // NAME_None stops. A CHANGE records {MusicStop old} then {MusicStart new} (and the stem's MusicStart / MusicStop right with it, so the stem is in sync from the same moment). The same cue again: nothing.
//   void  PlaySting(FName Cue);                       // stops the loop and stem (MusicStop), records {Sting, Cue}; GetStingCue() == Cue. A later SetMusic(non-None) clears GetStingCue().
//   FName FlightLoopFor(ETunnelId Id);                // DATA DRIVEN: Cheddar Reach Run -> FlightA, Sauce Nebula Bypass -> FlightB, Pepperoni Rings Loop -> FlightA or FlightB (the Programmer's pick)
//   void  SetFlightLoop(ETunnelId Id, FName Cue);     // overrides the map entry (so the mapping is data, not a switch). Reset() restores the defaults.
//   FName WinStingForStars(int32 Stars);              // 1 and 2 -> SMALL, 3 -> MEDIUM, 4 and 5 -> BIG (below 1 -> SMALL, above 5 -> BIG)
//   WHEN (the game code reports; the tests read the state above):
//     ATunnelTrack::StartRun and RestartRun        -> SetMusic(FlightLoopFor(FMetaRules::TunnelFor(track Difficulty))) (a retry keeps the loop going: no second MusicStart);
//     ATunnelTrack::FinishRun, delivered           -> PlaySting(WinStingForStars(outcome.Stars)) and SFX_DELIVERY_DROP_SUCCESS; failed (BlownUp, OutOfTime) -> PlaySting("MX_FAIL_FUNK"). EXACTLY ONE sting per run end
//                                                     (the flow does not play a second one on the review / fail screen). A fail counts as a fail sting, never SMALL, whatever stars it counts as.
//                                                     The layer goes inactive. AbandonRun: no sting; the flow's next screen sets the music.
//     FMenuFlow screens (FMenuFlow reports each screen change, and its construction, to FStarcrustAudio::OnScreen(EMenuScreen)):
//                                                     Title, NamePrompt, RouteMap, OrderCard, Garage, Profile and Options (opened from a menu screen) -> menu loop "MX_MENU_STREETFUNK" (the same loop keeps playing across them: one MusicStart);
//                                                     Countdown -> anything but the menu loop; Tunnel -> the flight loop of the selected tunnel; Pause -> unchanged (see PAUSE); ReviewCard / FailScreen -> the run's sting is the music;
//                                                     Payout -> not tested; Quit Run / Route Map / Payout Continue -> the menu loop. Retry (Pause or FailScreen) -> the flight loop plays and GetStingCue() is NAME_None.
//   void OnScreen(EMenuScreen Screen);                // the one entry the flow calls
//   ENFORCER LAYER (the stem fades; it never starts / stops separately from the loop):
//     struct FAudioTuning { float EnforcerFadeInSec = 1.f; float EnforcerFadeOutSec = 2.f; };   FAudioTuning& Tuning();   (defaults are the Programmer's; both must be > 0)
//     void  SetEnforcerActive(bool bActive);          bool IsEnforcerLayerActive();   // the target: true while a wave is active (UEnforcerComponent::IsWaveActive), false otherwise, on ResetForRetry / RestartRun, and after the run ended
//     float GetEnforcerLayerGain();                   // 0..1, LINEAR: moves 1 / FadeInSec per second up, 1 / FadeOutSec per second down, from wherever it is (no jump on a reversal)
//     void  Advance(float DeltaSeconds);              // advances the fade. The world tick calls it (the Programmer's choice: a tickable world subsystem, the pawn, the track); tests with a world just tick the world.
//     The layer only exists with a flight loop: with the menu loop or no music, GetEnforcerLayerGain() stays 0 whatever SetEnforcerActive says. Direct SpawnEnforcer ships are not a wave: they do not raise the layer.
//   PAUSE:  void SetMusicPaused(bool);  bool IsMusicPaused();  float GetMusicPauseGain();    // 1 normal, < 1 while paused (ducked, or 0 = fully paused; the Programmer's choice), instant, no event, the loop is NOT restarted.
//     ATunnelTrack::SetRunPaused(true/false) and FMenuFlow Pause / Resume drive it; StartRun / RestartRun / AbandonRun clear it (RunPaused is cleared there too).
//
// ===================================================== VOLUMES
//   void  SetVolumes(float Music, float Effects);     // clamp 0..1; sets USoundClass::Properties.Volume of SC_Music and SC_Effects (separately)
//   void  ApplySettings(const FStarcrustSettings& S); // = SetVolumes(S.MusicVolume, S.EffectsVolume); the game calls it at start-up with the saved profile
//   USoundClass* GetMusicClass();  USoundClass* GetEffectsClass();    // the two loaded assets
//   FMenuFlow::SetOption(MusicVolume / EffectsVolume, v) applies the new value at once (and still goes through profile.SetSettings). Effects covers the UI cues (they are in SC_Effects).
//
// NOT AUTOMATED (Director to playtest): that the real cues are audible and balanced (the timer tick and hull warning stay audible over the music), the loop seams, that the stem is sync'd by ear, the sting-to-menu
//   transition, how loud the SFX are against each other (every SFX is peak-normalised), the exact fade feel, and whether pausing ducks or pauses.

#pragma once

#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "StarcrustAudio.h"

#define M3A_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M3A_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M3A_FLAGS)

namespace M3Audio
{
	constexpr float Frame60 = 1.f / 60.f;

	inline FName C(const TCHAR* Name) { return FName(Name); }

	inline FName FlightA() { return C(TEXT("MX_FLIGHT_STREETFUNK")); }
	inline FName FlightB() { return C(TEXT("MX_FLIGHT_STREETFUNK_B")); }
	inline FName StemOf(FName Loop) { return FName(*(Loop.ToString() + TEXT("_ENFORCER_stem"))); }
	inline FName Menu() { return C(TEXT("MX_MENU_STREETFUNK")); }
	inline FName WinSmall() { return C(TEXT("MX_WIN_FUNK_SMALL")); }
	inline FName WinMedium() { return C(TEXT("MX_WIN_FUNK_MEDIUM")); }
	inline FName WinBig() { return C(TEXT("MX_WIN_FUNK_BIG")); }
	inline FName Fail() { return C(TEXT("MX_FAIL_FUNK")); }

	inline const TArray<FName>& AllMusic()
	{
		static const TArray<FName> N = { C(TEXT("MX_FLIGHT_STREETFUNK")), C(TEXT("MX_FLIGHT_STREETFUNK_ENFORCER_stem")), C(TEXT("MX_FLIGHT_STREETFUNK_B")),
			C(TEXT("MX_FLIGHT_STREETFUNK_B_ENFORCER_stem")), C(TEXT("MX_MENU_STREETFUNK")), C(TEXT("MX_WIN_FUNK_SMALL")), C(TEXT("MX_WIN_FUNK_MEDIUM")), C(TEXT("MX_WIN_FUNK_BIG")), C(TEXT("MX_FAIL_FUNK")) };
		return N;
	}

	inline const TArray<FName>& AllSfx()
	{
		static const TArray<FName> N = {
			C(TEXT("SFX_UI_SELECT")), C(TEXT("SFX_UI_CONFIRM")), C(TEXT("SFX_UI_BACK")), C(TEXT("SFX_UI_BUY")), C(TEXT("SFX_UI_SCRAP_SELL")),
			C(TEXT("SFX_SCRAP_PICKUP")), C(TEXT("SFX_BOOST_GATE")), C(TEXT("SFX_LASER_FIRE")), C(TEXT("SFX_LASER_KILL_POP")), C(TEXT("SFX_HULL_HIT")),
			C(TEXT("SFX_PERFECT_DODGE")), C(TEXT("SFX_PERFECT_PARRY")), C(TEXT("SFX_PARRY_WHIFF")), C(TEXT("SFX_TRACTOR_TICK")), C(TEXT("SFX_TRACTOR_HUM_LOOP")),
			C(TEXT("SFX_LOCKDOWN_STRAIN")), C(TEXT("SFX_WARP_FIRE")), C(TEXT("SFX_ENFORCER_SIREN")), C(TEXT("SFX_COUNTDOWN_BEEP")), C(TEXT("SFX_COUNTDOWN_GO")),
			C(TEXT("SFX_TIMER_TICK_LAST10")), C(TEXT("SFX_DELIVERY_DROP_SUCCESS")) };
		return N;
	}

	/** Resets the audio layer on entry and exit, so a test never sees (or leaves) another test's music, loops or volumes. Declare it FIRST in a test. */
	struct FAudioScope
	{
		FAudioScope() { FStarcrustAudio::Reset(); }
		~FAudioScope() { FStarcrustAudio::Reset(); }
		FAudioScope(const FAudioScope&) = delete;
		FAudioScope& operator=(const FAudioScope&) = delete;
	};

	inline int32 Sfx(const TCHAR* Cue) { return FStarcrustAudio::CountEvents(EAudioEventType::Sfx, FName(Cue)); }
	inline int32 Stings() { int32 N = 0; for (const FAudioEvent& E : FStarcrustAudio::GetEvents()) { if (E.Type == EAudioEventType::Sting) { ++N; } } return N; }
	inline int32 TotalSfx() { int32 N = 0; for (const FAudioEvent& E : FStarcrustAudio::GetEvents()) { if (E.Type == EAudioEventType::Sfx) { ++N; } } return N; }
	inline int32 MusicStarts(FName Cue) { return FStarcrustAudio::CountEvents(EAudioEventType::MusicStart, Cue); }

	/** The folder of the repo root (the project is <root>/unreal/<Game>). */
	inline FString RepoRoot() { return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../.."))); }

	inline FString MusicPkg(FName N) { return FString(TEXT("/Game/Audio/Music/")) + N.ToString(); }
	inline FString SfxPkg(FName N) { return FString(TEXT("/Game/Audio/SFX/")) + N.ToString(); }
}
