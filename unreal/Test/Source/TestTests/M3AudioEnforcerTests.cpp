// T-115 (code task T-116): the Enforcer side of the audio: the stem layer that fades in with a wave and out after it, the siren, the tractor tick / hum / lockdown strain, the perfect parry, the parry whiff.
// Rig: EnfTest::FEnfRig (a tunnel, the ship, a run started: the flight loop is playing before the test begins). Contract: M3AudioHelpers.h. Test names: Test.M3Audio.<Area>.<Behaviour>.

#include "M3AudioHelpers.h"
#include "Round7BHelpers.h"
#include "EnforcerEncounter.h"

using namespace M3Audio;

namespace
{
	constexpr float Fr = 1.f / 60.f;

	/** A harmless wave of two saucers that ends by itself EndAfterSec after it starts. */
	FEnforcerWave SmallWave() { FEnforcerWave W; W.Saucers = 2; W.Cruisers = 0; W.Entry = EEncounterEntry::Stakeout; W.Side = EEncounterSide::Right; return W; }

	bool WaitNoWave(EnfTest::FEnfRig& R, float Max)
	{
		for (int32 i = 0; i < FMath::RoundToInt(Max / Fr) && R.H->IsWaveActive(); ++i) { R.Run(Fr); }
		return !R.H->IsWaveActive();
	}
}

// ---------------------------------------------------------------- the layer follows the wave

M3A_TEST(FAudWaveLayer, "Test.M3Audio.Layer.TheStemFadesInWhileAWaveIsActiveAndOutAfterIt")
bool FAudWaveLayer::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();   // the rig's run start already recorded the loop and its stem starting
	FStarcrustAudio::Tuning().EnforcerFadeInSec = 0.5f;
	FStarcrustAudio::Tuning().EnforcerFadeOutSec = 0.5f;
	R.H->EncounterMaxSec = 2.f;
	TestEqual(TEXT("The flight loop plays (set up)"), FStarcrustAudio::GetMusicCue(), FlightA());
	TestFalse(TEXT("No wave: layer inactive"), FStarcrustAudio::IsEnforcerLayerActive());
	TestEqual(TEXT("No wave: layer silent"), FStarcrustAudio::GetEnforcerLayerGain(), 0.f);
	R.H->RequestWave(SmallWave());
	R.Run(0.2f);
	if (!TestTrue(TEXT("The wave runs (set up)"), R.H->IsWaveActive())) { return false; }
	TestTrue(TEXT("The layer is active"), FStarcrustAudio::IsEnforcerLayerActive());
	TestTrue(FString::Printf(TEXT("It is fading in (%.2f)"), FStarcrustAudio::GetEnforcerLayerGain()), FStarcrustAudio::GetEnforcerLayerGain() > 0.05f && FStarcrustAudio::GetEnforcerLayerGain() < 0.95f);
	R.Run(0.6f);
	TestTrue(TEXT("The wave is still on"), R.H->IsWaveActive());
	TestTrue(FString::Printf(TEXT("Fully faded in (%.2f)"), FStarcrustAudio::GetEnforcerLayerGain()), FStarcrustAudio::GetEnforcerLayerGain() > 0.98f);
	TestEqual(TEXT("The stem and loop never restarted"), MusicStarts(StemOf(FlightA())), 0);
	if (!TestTrue(TEXT("The wave ends by itself (set up)"), WaitNoWave(R, 6.f))) { return false; }
	R.Run(Fr);
	TestFalse(TEXT("After the wave: layer inactive"), FStarcrustAudio::IsEnforcerLayerActive());
	R.Run(0.2f);
	TestTrue(FString::Printf(TEXT("Fading out (%.2f)"), FStarcrustAudio::GetEnforcerLayerGain()), FStarcrustAudio::GetEnforcerLayerGain() < 0.95f && FStarcrustAudio::GetEnforcerLayerGain() > 0.05f);
	R.Run(0.8f);
	TestTrue(FString::Printf(TEXT("Silent again (%.2f)"), FStarcrustAudio::GetEnforcerLayerGain()), FStarcrustAudio::GetEnforcerLayerGain() < 0.01f);
	TestEqual(TEXT("The loop kept playing the whole time"), FStarcrustAudio::GetMusicCue(), FlightA());
	return true;
}

M3A_TEST(FAudWaveLayerRetry, "Test.M3Audio.Layer.ARetryDuringAWaveSwitchesTheLayerOff")
bool FAudWaveLayerRetry::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->RequestWave(SmallWave());
	R.Run(0.5f);
	if (!TestTrue(TEXT("The layer is on (set up)"), R.H->IsWaveActive() && FStarcrustAudio::IsEnforcerLayerActive())) { return false; }
	R.T->RestartRun();
	R.Run(Fr);
	TestFalse(TEXT("The wave is gone"), R.H->IsWaveActive());
	TestFalse(TEXT("The layer is off"), FStarcrustAudio::IsEnforcerLayerActive());
	TestEqual(TEXT("The flight loop plays on"), FStarcrustAudio::GetMusicCue(), FlightA());
	return true;
}

M3A_TEST(FAudWaveLayerFail, "Test.M3Audio.Layer.AFailDuringAWaveSwitchesTheLayerOffAndPlaysTheFailSting")
bool FAudWaveLayerFail::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->RequestWave(SmallWave());
	R.Run(0.5f);
	if (!TestTrue(TEXT("The layer is on (set up)"), FStarcrustAudio::IsEnforcerLayerActive())) { return false; }
	FStarcrustAudio::ClearEvents();
	R.T->FailRun(ERunFailReason::BlownUp);
	R.Run(Fr);
	TestFalse(TEXT("The layer is off"), FStarcrustAudio::IsEnforcerLayerActive());
	TestEqual(TEXT("The fail sting"), FStarcrustAudio::GetStingCue(), Fail());
	TestEqual(TEXT("One sting"), Stings(), 1);
	return true;
}

M3A_TEST(FAudDirectSpawnNoLayer, "Test.M3Audio.Layer.ADirectlySpawnedEnforcerIsNotAWaveSoThereIsNoLayerAndNoSiren")
bool FAudDirectSpawnNoLayer::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();
	TestNotNull(TEXT("A saucer on station (set up)"), R.Station(EEnforcerKind::Patrol));
	R.Run(1.f);
	TestFalse(TEXT("No wave is active (set up)"), R.H->IsWaveActive());
	TestFalse(TEXT("No layer"), FStarcrustAudio::IsEnforcerLayerActive());
	TestEqual(TEXT("No siren"), Sfx(TEXT("SFX_ENFORCER_SIREN")), 0);
	return true;
}

M3A_TEST(FAudSiren, "Test.M3Audio.Siren.TheSirenSoundsOncePerWaveWhenItStarts")
bool FAudSiren::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->EncounterMaxSec = 1.5f;
	FStarcrustAudio::ClearEvents();
	R.H->RequestWave(SmallWave());
	TestEqual(TEXT("The siren sounds when the wave starts"), Sfx(TEXT("SFX_ENFORCER_SIREN")), 1);
	R.Run(1.f);
	TestEqual(TEXT("Not again while the wave runs"), Sfx(TEXT("SFX_ENFORCER_SIREN")), 1);
	if (!TestTrue(TEXT("The first wave ends (set up)"), WaitNoWave(R, 6.f))) { return false; }
	R.H->RequestWave(SmallWave());
	R.Run(0.2f);
	TestEqual(TEXT("A second wave sounds it again"), Sfx(TEXT("SFX_ENFORCER_SIREN")), 2);
	return true;
}

// ---------------------------------------------------------------- the tractor beam

M3A_TEST(FAudTractorChargeAndLockdown, "Test.M3Audio.Tractor.TheChargeTicksAndHumsThenTheLockdownStrainsAndTheHumStopsAtTheBreakFree")
bool FAudTractorChargeAndLockdown::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const FName Hum = C(TEXT("SFX_TRACTOR_HUM_LOOP"));
	R.H->BeamChargeSec = 3.f;
	FStarcrustAudio::ClearEvents();
	TestFalse(TEXT("No hum before a charge"), FStarcrustAudio::IsLoopActive(Hum));
	if (!TestNotNull(TEXT("A Cruiser on station (set up)"), R.Station(EEnforcerKind::Cruiser, 7000.f)) || !TestTrue(TEXT("It charges (set up)"), R.WaitForCharge(5.f))) { return false; }
	TestTrue(TEXT("The hum is on while it charges"), FStarcrustAudio::IsLoopActive(Hum));
	TestEqual(TEXT("one LoopStart"), FStarcrustAudio::CountEvents(EAudioEventType::LoopStart, Hum), 1);
	TestEqual(TEXT("No strain yet"), Sfx(TEXT("SFX_LOCKDOWN_STRAIN")), 0);
	if (!TestTrue(TEXT("The beam fires and locks the ship (set up)"), R7B::WaitForLockdown(R, 8.f))) { return false; }
	const int32 Ticks = Sfx(TEXT("SFX_TRACTOR_TICK"));
	TestTrue(FString::Printf(TEXT("About one tick per second of a 3 s charge (%d)"), Ticks), Ticks >= 2 && Ticks <= 4);
	TestEqual(TEXT("The strain sounds once as the lockdown begins"), Sfx(TEXT("SFX_LOCKDOWN_STRAIN")), 1);
	TestTrue(TEXT("The hum stays on through the lockdown"), FStarcrustAudio::IsLoopActive(Hum));
	R.Run(1.f);
	TestEqual(TEXT("No more ticks during the lockdown"), Sfx(TEXT("SFX_TRACTOR_TICK")), Ticks);
	TestEqual(TEXT("The strain does not repeat"), Sfx(TEXT("SFX_LOCKDOWN_STRAIN")), 1);
	TestTrue(TEXT("Still humming"), FStarcrustAudio::IsLoopActive(Hum));
	R.H->BreakLockdown();
	R.Run(0.2f);
	TestFalse(TEXT("The break free ends the lockdown (set up)"), R.H->IsLockedDown());
	TestFalse(TEXT("The hum is off"), FStarcrustAudio::IsLoopActive(Hum));
	TestEqual(TEXT("one LoopStop"), FStarcrustAudio::CountEvents(EAudioEventType::LoopStop, Hum), 1);
	return true;
}

M3A_TEST(FAudTractorQuietOutsideACharge, "Test.M3Audio.Tractor.NoCruiserNoTicksNoHum")
bool FAudTractorQuietOutsideACharge::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();
	R.Run(3.f);
	TestEqual(TEXT("No ticks"), Sfx(TEXT("SFX_TRACTOR_TICK")), 0);
	TestEqual(TEXT("No strain"), Sfx(TEXT("SFX_LOCKDOWN_STRAIN")), 0);
	TestFalse(TEXT("No hum"), FStarcrustAudio::IsLoopActive(C(TEXT("SFX_TRACTOR_HUM_LOOP"))));
	return true;
}

// ---------------------------------------------------------------- parry

M3A_TEST(FAudPerfectParry, "Test.M3Audio.Parry.APerfectParryPlaysTheParryCrackOnceAndEndsTheHumWithNoWhiff")
bool FAudPerfectParry::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();
	AEnforcerShip* E = R7B::GoToRemaining(R, 0.12f, 3.f);
	if (!TestNotNull(TEXT("A Cruiser with 0.12 s of charge left (set up)"), E)) { return false; }
	R.P->SetBoostFraction(0.8f);
	TestTrue(TEXT("The press (set up)"), R.P->TryParry());
	R.WaitForFire(6.f);
	R.Run(0.6f);
	TestEqual(TEXT("A perfect parry (set up)"), R.P->GetPerfectParryCount(), 1);
	TestEqual(TEXT("SFX_PERFECT_PARRY once"), Sfx(TEXT("SFX_PERFECT_PARRY")), 1);
	TestEqual(TEXT("No whiff"), Sfx(TEXT("SFX_PARRY_WHIFF")), 0);
	TestEqual(TEXT("No lockdown strain"), Sfx(TEXT("SFX_LOCKDOWN_STRAIN")), 0);
	TestFalse(TEXT("The hum ended with the charge"), FStarcrustAudio::IsLoopActive(C(TEXT("SFX_TRACTOR_HUM_LOOP"))));
	return true;
}

M3A_TEST(FAudParryWhiff, "Test.M3Audio.Parry.AParryThatCatchesNothingPlaysTheWhiffOnceAndNotThePerfectCue")
bool FAudParryWhiff::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FStarcrustAudio::ClearEvents();
	TestTrue(TEXT("The press"), R.P->TryParry());
	R.Run(1.f);
	TestFalse(TEXT("The window is over (set up)"), R.P->IsParryUp());
	TestEqual(TEXT("SFX_PARRY_WHIFF once"), Sfx(TEXT("SFX_PARRY_WHIFF")), 1);
	TestEqual(TEXT("No perfect parry cue"), Sfx(TEXT("SFX_PERFECT_PARRY")), 0);
	R.Run(2.f);
	TestEqual(TEXT("Not again with no new press"), Sfx(TEXT("SFX_PARRY_WHIFF")), 1);
	TestTrue(TEXT("A second press"), R.P->TryParry());
	R.Run(1.f);
	TestEqual(TEXT("A second whiff"), Sfx(TEXT("SFX_PARRY_WHIFF")), 2);
	return true;
}

M3A_TEST(FAudParryRefusedPressSilent, "Test.M3Audio.Parry.APressRefusedByTheWindowOrTheCooldownPlaysNothingExtra")
bool FAudParryRefusedPressSilent::RunTest(const FString&)
{
	FAudioScope A;
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("The press"), R.P->TryParry());
	FStarcrustAudio::ClearEvents();
	TestFalse(TEXT("A second press while the window is up is refused (set up)"), R.P->TryParry());
	TestEqual(TEXT("Silent"), TotalSfx(), 0);
	return true;
}
