#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnforcerComponent.generated.h"

class ATunnelTrack;
class ACrustBucketPawn;
class AEnforcerShip;
enum class EEnforcerKind : uint8;
struct FEnforcerWave;
struct FLaserKillEvent;

/**
 * The Enforcers of one pawn (round 7, T-093; Design Doc: Enforcers and encounters). Heat is gone: Enforcers come only from an AEnforcerEncounter (a wave: saucers and Cruisers with an entry
 * style, one wave at a time) or from the direct SpawnEnforcer call (tests, console). The component keeps the stations, bolts and the telegraphed tractor beam from the old heat component and adds
 * the waves, the lockdown (an unparried beam locks the ship down: no control, 5 percent hull per second, mash boost or spend a Warp to break free) and the beam immunity after a break free.
 * A beam that fires while the pawn's parry shield is up is a perfect parry: the Cruiser is destroyed.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEST_API UEnforcerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnforcerComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- Tunables (Design Doc defaults) ----
	/** Hull per Enforcer bolt that hits. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float ShootDamage = 5.f;
	/** Seconds between one Enforcer's shots. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float ShotIntervalSec = 2.5f;
	/** An Enforcer holds station at least this far ahead of the ship (cm). 60 m. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float StationAheadMinCm = 6000.f;
	/** ... and at most this far (cm). 90 m. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float StationAheadMaxCm = 9000.f;
	/** "On station" means within this of its target distance (cm). */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float StationToleranceCm = 1000.f;
	/** After a Warp broke station-keeping the Enforcers are back on station about this long after the jump ends. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float RetakeStationSec = 4.f;
	/** A Cruiser on station within this of the ship may charge its beam. Must reach the farthest station (90 m). */
	UPROPERTY(EditAnywhere, Category = "Tractor") float TractorRangeCm = 12000.f;
	/** The beam charge: the on-screen countdown. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamChargeSec = 3.f;
	/** After a break free (or a beam that found the ship immune) the Cruiser waits this long before it charges again. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamCooldownSec = 6.f;
	/** After any beam fires, no other station Cruiser starts a charge for this long (the beams take turns, one countdown at a time). */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamGapSec = 0.01f;

	// ---- Encounters (waves) ----
	/** A wave ends this long after it started (the survivors then peel away), or at once when everything in it is destroyed. */
	UPROPERTY(EditAnywhere, Category = "Encounters") float EncounterMaxSec = 25.f;
	/** A trigger that finds a wave running waits this long for it to end, then spawns anyway. */
	UPROPERTY(EditAnywhere, Category = "Encounters") float EncounterWaitMaxSec = 5.f;
	/** Extra saucers when the ship triggers a wave at EncounterSpeedBonusFactor x cruise or faster. */
	UPROPERTY(EditAnywhere, Category = "Encounters") int32 EncounterSpeedBonusSaucers = 1;
	UPROPERTY(EditAnywhere, Category = "Encounters") float EncounterSpeedBonusFactor = 1.2f;
	/** Stakeout saucers sit parked with their lights on this long before they launch. */
	UPROPERTY(EditAnywhere, Category = "Encounters") float StakeoutTellSec = 1.f;
	/** Roadblock ships are created this far ahead of the ship (cm). */
	UPROPERTY(EditAnywhere, Category = "Encounters") float RoadblockAheadCm = 45000.f;
	/** Roadblock Cruisers start their beam charge when the ship is this close (cm). */
	UPROPERTY(EditAnywhere, Category = "Encounters") float RoadblockChargeRangeCm = 35000.f;

	// ---- Lockdown ----
	/** Fraction of max hull lost per second of lockdown (ignores the post-hit invulnerability). */
	UPROPERTY(EditAnywhere, Category = "Lockdown") float LockdownDamagePerSec = 0.05f;
	/** The ship's speed eases to cruise over this long. */
	UPROPERTY(EditAnywhere, Category = "Lockdown") float LockdownEaseSec = 0.5f;
	/** The locking Cruiser holds this far ahead of the ship (cm). */
	UPROPERTY(EditAnywhere, Category = "Lockdown") float LockdownHoldAheadCm = 6000.f;
	/** Break free bar: added by each boost press, taken away per second; the beam snaps at 1.0. */
	UPROPERTY(EditAnywhere, Category = "Lockdown") float BreakPerTap = 0.15f;
	UPROPERTY(EditAnywhere, Category = "Lockdown") float BreakDecayPerSec = 0.35f;
	/** After a break free no beam affects the ship for this long. */
	UPROPERTY(EditAnywhere, Category = "Lockdown") float BeamImmunitySec = 1.5f;

	// ---- Enforcers ----
	/** Live, not destroyed ships of every wave (creation order, a wave's Cruisers first), no nulls. */
	const TArray<AEnforcerShip*>& GetEnforcers() const { return Enforcers; }
	/** THE DIRECT SPAWN (tests and console): one ship at that distance on the centre line, registered. Not part of any wave. Null without a tunnel. */
	AEnforcerShip* SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm);
	/** Some Cruiser is counting down its charge. */
	bool IsBeamCharging() const { return GetChargingEnforcer() != nullptr; }
	/** Seconds until the soonest charging beam fires (0 when none charges). */
	float GetBeamChargeRemainingSec() const;
	/** 0..1, the countdown ring closing (0 when none charges). */
	float GetBeamChargeFraction() const;
	/** The Cruiser the ring is drawn over (the soonest to fire), null when none charges. */
	AEnforcerShip* GetChargingEnforcer() const;
	float GetSecondsSinceEnforcerDown() const { return SinceEnforcerDown; }
	/** Every Enforcer, wave, lockdown and timer back to the start of a run. */
	void ResetForRetry();
	/** Counts up on every ResetForRetry: an encounter that triggered in an older run is armed again. */
	int32 GetRunEpoch() const { return RunEpoch; }

	// ---- Waves ----
	/** Asks for a wave (an encounter was passed). Starts it at once when none runs, otherwise it waits (EncounterWaitMaxSec). Spawns nothing while the run is not on. */
	void RequestWave(const FEnforcerWave& Wave);
	bool IsWaveActive() const { return Waves.Num() > 0; }
	/** Game seconds since the newest active wave started; 0 when none. */
	float GetWaveElapsedSec() const;
	/** Waves that have spawned this run. */
	int32 GetWavesStarted() const { return WavesStarted; }
	/** Waves triggered and still waiting for the running one. */
	int32 GetWavesPending() const { return PendingWaves.Num(); }
	/** Live ships of the active waves. */
	int32 GetWaveShipsLive() const;

	// ---- Lockdown ----
	bool IsLockedDown() const { return bLocked; }
	/** 0..1, the break free bar. */
	float GetBreakProgress() const { return bLocked ? BreakProgress : 0.f; }
	AEnforcerShip* GetLockdownShip() const;
	/** Seconds since the lockdown began; 0 when not locked. */
	float GetLockdownSeconds() const { return bLocked ? LockSeconds : 0.f; }
	/** The ship's speed when the lockdown began (the ease starts here). */
	float GetLockdownStartSpeed() const { return LockStartSpeed; }
	/** Lockdowns this run. */
	int32 GetLockdownCount() const { return LockdownCount; }
	bool IsBeamImmune() const { return ImmunityLeft > 0.f; }
	float GetBeamImmunityLeftSec() const { return FMath::Max(0.f, ImmunityLeft); }
	/** Seconds since the ship broke free (1e6 before the first this run; 0 on the frame of the break). */
	float GetSecondsSinceBeamBroken() const { return SinceBroken; }
	/** One boost press: while locked the bar goes up by BreakPerTap, otherwise nothing. */
	void MashBoostTap();
	/** The break free (the bar full, a Warp, a test). A no-op when not locked. */
	void BreakLockdown();

private:
	void OnLaserKill(const FLaserKillEvent& Event);
	ATunnelTrack* GetTrack();
	ACrustBucketPawn* GetPawn() const;
	bool IsRunOn();
	void Purge();
	void DestroyAllEnforcers();
	void ClearBeamState();
	void ClearWaves();
	int32 FreeSlot() const;
	AEnforcerShip* SpawnShip(EEnforcerKind Kind, float DistanceCm, int32 Slot);
	void TickBeams(float DeltaTime);
	void TickWaves(float DeltaTime);
	void TickLockdown(float DeltaTime);
	void FireBeam(AEnforcerShip* Cruiser);
	void PerfectParry(AEnforcerShip* Cruiser);
	void StartLockdown(AEnforcerShip* Cruiser);
	void EndLockdownState();
	/** Reports the wave, beam and lockdown state to the audio layer and advances its fade (every tick). */
	void SyncAudio(float DeltaTime);

	struct FWaveRun
	{
		int32 Cruisers = 0;
		int32 Saucers = 0;
		int32 Spawned = 0;
		float NextSpawnIn = 0.f;
		float Elapsed = 0.f;
		float DelaySec = 0.f;
		/** The ship's distance along the tunnel when the wave started (roadblocks are placed from it). */
		float Anchor = 0.f;
		uint8 Entry = 0;
		uint8 Side = 0;
		TArray<TWeakObjectPtr<AEnforcerShip>> Ships;
		int32 Total() const { return Cruisers + Saucers; }
	};
	struct FPendingWave
	{
		int32 Cruisers = 0;
		int32 Saucers = 0;
		float DelaySec = 0.f;
		uint8 Entry = 0;
		uint8 Side = 0;
		float WaitLeft = 0.f;
	};
	void StartWave(const FPendingWave& W);
	void SpawnWaveShip(FWaveRun& Run, int32 Index);
	static int32 CountLive(const FWaveRun& Run);

	float SinceEnforcerDown = 1.0e6f;
	float SinceBroken = 1.0e6f;
	float SinceBeamFired = 1.0e6f;
	bool bBound = false;
	int32 RunEpoch = 0;
	int32 WavesStarted = 0;
	TArray<FWaveRun> Waves;
	TArray<FPendingWave> PendingWaves;
	bool bLocked = false;
	float BreakProgress = 0.f;
	float LockSeconds = 0.f;
	float LockStartSpeed = 0.f;
	float ImmunityLeft = 0.f;
	int32 LockdownCount = 0;
	int32 LastChargeTickSec = -1;
	TWeakObjectPtr<AEnforcerShip> LockShip;
	TWeakObjectPtr<ATunnelTrack> Track;
	TArray<AEnforcerShip*> Enforcers;
};
