#pragma once

#include "CoreMinimal.h"
#include "MenuFlow.h"
#include "ProfileTypes.h"
#include "TunnelRegistry.h"

class USoundClass;

/** M3 audio hookup (T-116). The event record the automation tests read (contract: TestTests/M3AudioHelpers.h). */
enum class EAudioEventType : uint8 { Sfx, LoopStart, LoopStop, MusicStart, MusicStop, Sting };

struct TEST_API FAudioEvent
{
	EAudioEventType Type = EAudioEventType::Sfx;
	FName Cue;
	double TimeSec = 0.0;
};

/** Tunables of the audio layer (reset to these defaults by FStarcrustAudio::Reset). */
struct TEST_API FAudioTuning
{
	/** Seconds the Enforcer stem takes to fade from silent to full when a wave starts. Must be > 0. */
	float EnforcerFadeInSec = 1.f;
	/** Seconds the stem takes to fade from full to silent after the wave. Must be > 0. */
	float EnforcerFadeOutSec = 2.f;
	/** The music volume multiplier while the run is paused (a duck, not a stop). 0..1. */
	float PauseDuckGain = 0.25f;
};

/**
 * The static audio facade: every gameplay hook reports here. While GIsAutomationTesting it only records (and keeps all state); otherwise it also plays the real cue.
 * Music: the menu loop on menu screens, the flight loop per tunnel (a data map), the Enforcer stem started in sync with its flight loop (volume faded by the waves),
 * one sting per run end. Volumes drive the Music and Effects sound classes.
 */
struct TEST_API FStarcrustAudio
{
	// ---- record and state
	static void Reset();
	static void ClearEvents();
	static const TArray<FAudioEvent>& GetEvents();
	static int32 CountEvents(EAudioEventType Type, FName Cue);

	// ---- SFX
	static void PlaySfx(FName Cue);
	static void StartLoop(FName Cue);
	static void StopLoop(FName Cue);
	static bool IsLoopActive(FName Cue);

	// ---- music
	static FName GetMusicCue();
	static FName GetStemCue();
	static FName GetStingCue();
	static void SetMusic(FName LoopCue);
	static void PlaySting(FName Cue);
	static FName FlightLoopFor(ETunnelId Id);
	static void SetFlightLoop(ETunnelId Id, FName Cue);
	static FName WinStingForStars(int32 Stars);
	/** The one entry the menu flow calls on every screen change. Tunnel is the selected tunnel (for the flight loop). */
	static void OnScreen(EMenuScreen Screen, ETunnelId Tunnel = ETunnelId::CheddarReachRun);

	// ---- Enforcer layer
	static FAudioTuning& Tuning();
	static void SetEnforcerActive(bool bActive);
	static bool IsEnforcerLayerActive();
	static float GetEnforcerLayerGain();
	static void Advance(float DeltaSeconds);

	// ---- pause
	static void SetMusicPaused(bool bPaused);
	static bool IsMusicPaused();
	static float GetMusicPauseGain();

	// ---- volumes
	static void SetVolumes(float Music, float Effects);
	static void ApplySettings(const FStarcrustSettings& S);
	static USoundClass* GetMusicClass();
	static USoundClass* GetEffectsClass();
};
