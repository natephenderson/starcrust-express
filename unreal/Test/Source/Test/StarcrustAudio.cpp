#include "StarcrustAudio.h"
#include "Test.h"
#include "Components/AudioComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreMisc.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"

namespace
{
	const FName MenuLoop(TEXT("MX_MENU_STREETFUNK"));
	const FName SmallSting(TEXT("MX_WIN_FUNK_SMALL"));
	const FName MediumSting(TEXT("MX_WIN_FUNK_MEDIUM"));
	const FName BigSting(TEXT("MX_WIN_FUNK_BIG"));
	const FName LoopA(TEXT("MX_FLIGHT_STREETFUNK"));
	const FName LoopB(TEXT("MX_FLIGHT_STREETFUNK_B"));

	TArray<FAudioEvent> Events;
	FAudioTuning TuningData;
	/** The tunnel -> flight loop map (data: overridable with SetFlightLoop). Keys are ETunnelId values. */
	TMap<int32, FName> FlightMap;
	bool bFlightMapReady = false;

	FName MusicCue, StemCue, StingCue;
	TSet<FName> ActiveLoops;
	bool bEnforcerActive = false;
	float LayerGain = 0.f;
	bool bPaused = false;

	TWeakObjectPtr<UAudioComponent> LoopComp, StemComp, StingComp;
	TMap<FName, TWeakObjectPtr<UAudioComponent>> SfxLoopComps;
	TWeakObjectPtr<USoundClass> MusicClass, EffectsClass;
	FTSTicker::FDelegateHandle RefreshHandle;

	bool PlayReal()
	{
		return !GIsAutomationTesting && GEngine && !IsRunningCommandlet() && !IsRunningDedicatedServer();
	}

	void Rec(EAudioEventType Type, FName Cue)
	{
		if (!GIsAutomationTesting) { return; }
		if (Events.Num() > 20000) { Events.RemoveAt(0, 5000); }
		FAudioEvent E;
		E.Type = Type;
		E.Cue = Cue;
		E.TimeSec = FPlatformTime::Seconds();
		Events.Add(E);
	}

	void EnsureFlightMap()
	{
		if (bFlightMapReady) { return; }
		bFlightMapReady = true;
		FlightMap.Reset();
		FlightMap.Add(static_cast<int32>(ETunnelId::CheddarReachRun), LoopA);
		FlightMap.Add(static_cast<int32>(ETunnelId::SauceNebulaBypass), LoopB);
		FlightMap.Add(static_cast<int32>(ETunnelId::PepperoniRingsLoop), LoopA);
	}

	bool IsFlightLoop(FName Cue) { return !Cue.IsNone() && Cue.ToString().StartsWith(TEXT("MX_FLIGHT")); }

	FName StemOf(FName Loop) { return FName(*(Loop.ToString() + TEXT("_ENFORCER_stem"))); }

	USoundClass* LoadClass(TWeakObjectPtr<USoundClass>& Cache, const TCHAR* Name)
	{
		if (USoundClass* Cached = Cache.Get()) { return Cached; }
		const FString Path = FString::Printf(TEXT("/Game/Audio/SoundClasses/%s.%s"), Name, Name);
		USoundClass* C = LoadObject<USoundClass>(nullptr, *Path);
		if (!C) { UE_LOG(LogTest, Error, TEXT("Audio: sound class %s could not be loaded (not cooked?)"), *Path); }
		if (C)
		{
			C->AddToRoot();   // the volume lives on the loaded asset: it must not be collected and reloaded
			Cache = C;
		}
		return C;
	}

	USoundBase* LoadCue(FName Cue)
	{
		const FString N = Cue.ToString();
		const TCHAR* Folder = N.StartsWith(TEXT("MX_")) ? TEXT("Music") : TEXT("SFX");
		USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/%s/%s.%s"), Folder, *N, *N));
		if (!Sound) { UE_LOG(LogTest, Error, TEXT("Audio: cue %s could not be loaded from /Game/Audio/%s (not cooked?)"), *N, Folder); }
		return Sound;
	}

	void Kill(TWeakObjectPtr<UAudioComponent>& Comp)
	{
		if (UAudioComponent* C = Comp.Get())
		{
			C->Stop();
			C->RemoveFromRoot();
		}
		Comp.Reset();
	}

	UAudioComponent* Spawn(FName Cue, bool bUiSound, float Volume)
	{
		UWorld* World = GEngine ? GEngine->GetCurrentPlayWorld() : nullptr;
		USoundBase* Sound = World ? LoadCue(Cue) : nullptr;
		if (!Sound) { return nullptr; }
		UAudioComponent* C = UGameplayStatics::CreateSound2D(World, Sound, Volume, 1.f, 0.f, nullptr, true, false);
		if (!C) { return nullptr; }
		C->bIsUISound = bUiSound;   // music keeps playing (ducked) under the pause menu
		C->AddToRoot();
		C->Play();
		UE_LOG(LogTest, Log, TEXT("Audio: started %s (playing=%d, volume=%.2f)"), *Cue.ToString(), C->IsPlaying() ? 1 : 0, Volume);
		return C;
	}

	float LoopVolume() { return bPaused ? FMath::Clamp(TuningData.PauseDuckGain, 0.f, 1.f) : 1.f; }

	void ApplyVolumes()
	{
		if (UAudioComponent* C = LoopComp.Get()) { C->SetVolumeMultiplier(LoopVolume()); }
		if (UAudioComponent* C = StemComp.Get()) { C->SetVolumeMultiplier(LoopVolume() * LayerGain); }
	}

	/** Starts (or restarts, after a level change dropped them) the real components of the current music and loops. Records nothing. */
	void RefreshPlayback()
	{
		if (!PlayReal()) { return; }
		if (!MusicCue.IsNone())
		{
			const bool bLoopOk = LoopComp.IsValid() && LoopComp->IsPlaying();
			const bool bStemOk = StemCue.IsNone() || (StemComp.IsValid() && StemComp->IsPlaying());
			if (!bLoopOk || !bStemOk)
			{
				// Loop and stem always start together so they stay in sync.
				Kill(LoopComp);
				Kill(StemComp);
				LoopComp = Spawn(MusicCue, true, LoopVolume());
				if (!StemCue.IsNone()) { StemComp = Spawn(StemCue, true, 0.f); }
				ApplyVolumes();
			}
		}
		for (const FName& Hum : ActiveLoops)
		{
			TWeakObjectPtr<UAudioComponent>& Slot = SfxLoopComps.FindOrAdd(Hum);
			if (!Slot.IsValid() || !Slot->IsPlaying())
			{
				Kill(Slot);
				Slot = Spawn(Hum, false, 1.f);
			}
		}
	}

	void EnsureRefreshTicker()
	{
		if (RefreshHandle.IsValid() || !PlayReal()) { return; }
		RefreshHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float) { RefreshPlayback(); return true; }), 0.5f);
	}

	void StopRealMusic()
	{
		Kill(LoopComp);
		Kill(StemComp);
		Kill(StingComp);
	}
}

// ------------------------------------------------------------------------------------------------ record

void FStarcrustAudio::Reset()
{
	StopRealMusic();
	for (auto& P : SfxLoopComps) { Kill(P.Value); }
	SfxLoopComps.Reset();
	Events.Reset();
	MusicCue = StemCue = StingCue = NAME_None;
	ActiveLoops.Reset();
	bEnforcerActive = false;
	LayerGain = 0.f;
	bPaused = false;
	TuningData = FAudioTuning();
	bFlightMapReady = false;
	EnsureFlightMap();
	SetVolumes(1.f, 1.f);
}

void FStarcrustAudio::ClearEvents() { Events.Reset(); }
const TArray<FAudioEvent>& FStarcrustAudio::GetEvents() { return Events; }

int32 FStarcrustAudio::CountEvents(EAudioEventType Type, FName Cue)
{
	int32 N = 0;
	for (const FAudioEvent& E : Events) { if (E.Type == Type && E.Cue == Cue) { ++N; } }
	return N;
}

// ------------------------------------------------------------------------------------------------ SFX

void FStarcrustAudio::PlaySfx(FName Cue)
{
	Rec(EAudioEventType::Sfx, Cue);
	if (!PlayReal()) { return; }
	UWorld* World = GEngine->GetCurrentPlayWorld();
	if (USoundBase* Sound = World ? LoadCue(Cue) : nullptr)
	{
		UGameplayStatics::PlaySound2D(World, Sound);
		UE_LOG(LogTest, Log, TEXT("Audio: sfx %s played"), *Cue.ToString());
	}
}

void FStarcrustAudio::StartLoop(FName Cue)
{
	if (ActiveLoops.Contains(Cue)) { return; }
	ActiveLoops.Add(Cue);
	Rec(EAudioEventType::LoopStart, Cue);
	EnsureRefreshTicker();
	RefreshPlayback();
}

void FStarcrustAudio::StopLoop(FName Cue)
{
	if (ActiveLoops.Remove(Cue) == 0) { return; }
	Rec(EAudioEventType::LoopStop, Cue);
	if (TWeakObjectPtr<UAudioComponent>* Slot = SfxLoopComps.Find(Cue))
	{
		Kill(*Slot);
		SfxLoopComps.Remove(Cue);
	}
}

bool FStarcrustAudio::IsLoopActive(FName Cue) { return ActiveLoops.Contains(Cue); }

// ------------------------------------------------------------------------------------------------ music

FName FStarcrustAudio::GetMusicCue() { return MusicCue; }
FName FStarcrustAudio::GetStemCue() { return StemCue; }
FName FStarcrustAudio::GetStingCue() { return StingCue; }

void FStarcrustAudio::SetMusic(FName LoopCue)
{
	if (LoopCue == MusicCue)
	{
		if (!LoopCue.IsNone()) { RefreshPlayback(); }
		return;
	}
	if (!MusicCue.IsNone())
	{
		Rec(EAudioEventType::MusicStop, MusicCue);
		if (!StemCue.IsNone()) { Rec(EAudioEventType::MusicStop, StemCue); }
	}
	StopRealMusic();
	MusicCue = LoopCue;
	StemCue = IsFlightLoop(LoopCue) ? StemOf(LoopCue) : NAME_None;
	bEnforcerActive = false;
	LayerGain = 0.f;
	if (!LoopCue.IsNone())
	{
		StingCue = NAME_None;
		Rec(EAudioEventType::MusicStart, LoopCue);
		if (!StemCue.IsNone()) { Rec(EAudioEventType::MusicStart, StemCue); }
		EnsureRefreshTicker();
		RefreshPlayback();
	}
}

void FStarcrustAudio::PlaySting(FName Cue)
{
	if (!MusicCue.IsNone())
	{
		Rec(EAudioEventType::MusicStop, MusicCue);
		if (!StemCue.IsNone()) { Rec(EAudioEventType::MusicStop, StemCue); }
	}
	StopRealMusic();
	MusicCue = StemCue = NAME_None;
	bEnforcerActive = false;
	LayerGain = 0.f;
	StingCue = Cue;
	Rec(EAudioEventType::Sting, Cue);
	if (PlayReal())
	{
		StingComp = Spawn(Cue, true, 1.f);
		EnsureRefreshTicker();
	}
}

FName FStarcrustAudio::FlightLoopFor(ETunnelId Id)
{
	EnsureFlightMap();
	const FName* Found = FlightMap.Find(static_cast<int32>(Id));
	return Found ? *Found : LoopA;
}

void FStarcrustAudio::SetFlightLoop(ETunnelId Id, FName Cue)
{
	EnsureFlightMap();
	FlightMap.Add(static_cast<int32>(Id), Cue);
}

FName FStarcrustAudio::WinStingForStars(int32 Stars)
{
	if (Stars >= 4) { return BigSting; }
	if (Stars == 3) { return MediumSting; }
	return SmallSting;
}

void FStarcrustAudio::OnScreen(EMenuScreen Screen, ETunnelId Tunnel)
{
	switch (Screen)
	{
	case EMenuScreen::Title:
	case EMenuScreen::NamePrompt:
	case EMenuScreen::RouteMap:
	case EMenuScreen::OrderCard:
	case EMenuScreen::Garage:
	case EMenuScreen::Profile:
	case EMenuScreen::Options:
		SetMusic(MenuLoop);
		break;
	case EMenuScreen::Countdown:
		SetMusic(NAME_None);
		break;
	case EMenuScreen::Tunnel:
		SetMusic(FlightLoopFor(Tunnel));
		break;
	case EMenuScreen::ReviewCard:
	case EMenuScreen::FailScreen:
	case EMenuScreen::Payout:
	case EMenuScreen::Pause:
		break;   // the run end's sting is the music (the track played it); the pause is driven by the track
	}
}

// ------------------------------------------------------------------------------------------------ Enforcer layer

FAudioTuning& FStarcrustAudio::Tuning() { return TuningData; }

void FStarcrustAudio::SetEnforcerActive(bool bActive) { bEnforcerActive = bActive; }
bool FStarcrustAudio::IsEnforcerLayerActive() { return bEnforcerActive; }
float FStarcrustAudio::GetEnforcerLayerGain() { return LayerGain; }

void FStarcrustAudio::Advance(float DeltaSeconds)
{
	if (StemCue.IsNone())
	{
		LayerGain = 0.f;
		return;
	}
	const float Target = bEnforcerActive ? 1.f : 0.f;
	const float Seconds = FMath::Max(bEnforcerActive ? TuningData.EnforcerFadeInSec : TuningData.EnforcerFadeOutSec, 0.01f);
	const float Step = FMath::Max(DeltaSeconds, 0.f) / Seconds;
	LayerGain = Target > LayerGain ? FMath::Min(Target, LayerGain + Step) : FMath::Max(Target, LayerGain - Step);
	ApplyVolumes();
}

// ------------------------------------------------------------------------------------------------ pause

void FStarcrustAudio::SetMusicPaused(bool bInPaused)
{
	bPaused = bInPaused;
	ApplyVolumes();
}

bool FStarcrustAudio::IsMusicPaused() { return bPaused; }
float FStarcrustAudio::GetMusicPauseGain() { return bPaused ? FMath::Clamp(TuningData.PauseDuckGain, 0.f, 0.99f) : 1.f; }

// ------------------------------------------------------------------------------------------------ volumes

USoundClass* FStarcrustAudio::GetMusicClass() { return LoadClass(MusicClass, TEXT("SC_Music")); }
USoundClass* FStarcrustAudio::GetEffectsClass() { return LoadClass(EffectsClass, TEXT("SC_Effects")); }

void FStarcrustAudio::SetVolumes(float Music, float Effects)
{
	if (USoundClass* M = GetMusicClass()) { M->Properties.Volume = FMath::Clamp(Music, 0.f, 1.f); }
	if (USoundClass* E = GetEffectsClass()) { E->Properties.Volume = FMath::Clamp(Effects, 0.f, 1.f); }
}

void FStarcrustAudio::ApplySettings(const FStarcrustSettings& S) { SetVolumes(S.MusicVolume, S.EffectsVolume); }
