#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TrafficTypes.h"
#include "HeatComponent.generated.h"

class ATunnelTrack;
class ACrustBucketPawn;
class AEnforcerShip;
enum class EEnforcerKind : uint8;
struct FLaserBoltEvent;
struct FLaserKillEvent;

/**
 * Heat, the wanted level (T-056, reworked in T-076; Design Doc: Heat and enforcers). 0 to MaxHeat stars, fractional inside. Offences raise it, it decays when the
 * player behaves. The component also owns the Enforcers (they come from AHEAD and hold station 60 to 90 m in front of the ship), the telegraphed tractor beam
 * (a Cruiser charges for BeamChargeSec, fires, and the player has BeamEscapeWindowSec to escape before the capture) and the peak.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEST_API UHeatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeatComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- Tunables (Design Doc defaults) ----
	UPROPERTY(EditAnywhere, Category = "Heat") float MaxHeat = 3.f;
	/** Heat per offence (civilian or cargo ship destroyed or rammed): half a star. */
	UPROPERTY(EditAnywhere, Category = "Heat") float OffenceHeat = 0.5f;
	/** Heat per laser bolt that hits an Enforcer. */
	UPROPERTY(EditAnywhere, Category = "Heat") float EnforcerHitHeat = 0.1f;
	/** Heat for destroying an Enforcer, on top of the killing bolt's EnforcerHitHeat. */
	UPROPERTY(EditAnywhere, Category = "Heat") float EnforcerKillHeat = 0.5f;
	/** No decay until this long after the last offence. */
	UPROPERTY(EditAnywhere, Category = "Heat") float DecayDelaySec = 8.f;
	/** Then heat falls continuously at one star per this many seconds. */
	UPROPERTY(EditAnywhere, Category = "Heat") float DecaySecPerStar = 4.f;
	/** Enforcers kept alive from 1 star. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") int32 ChaserCount = 2;
	/** After heat first reaches 1 star (or an Enforcer is shot down) the next Enforcers need this long to arrive. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float ArrivalDelaySec = 1.f;
	/** Hull per Enforcer bolt that hits (2 stars and up). */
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
	/** A Cruiser on station within this of the ship may charge its beam (3 stars). Must reach the farthest station (90 m). */
	UPROPERTY(EditAnywhere, Category = "Tractor") float TractorRangeCm = 12000.f;
	/** The beam charge: the on-screen countdown. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamChargeSec = 3.f;
	/** When the beam fires the player has this long to escape (barrel roll, Blink, Warp, Crust Shield) before the capture. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamEscapeWindowSec = 0.5f;
	/** After an escape the Cruiser waits this long before it charges again. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamRechargeSec = 6.f;

	// ---- Queries and hooks ----
	float GetHeat() const { return Heat; }
	/** Whole stars: floor(heat), 0..3. */
	int32 GetHeatStars() const;
	float GetHeatPeak() const { return Peak; }
	/** An offence: heat += Amount (clamped), the decay wait restarts. Amount <= 0 is ignored. */
	void AddHeat(float Amount);
	/** Sets the heat to Value as one offence (console and screenshots). */
	void SetHeat(float Value);
	const TArray<AEnforcerShip*>& GetEnforcers() const { return Enforcers; }
	/** Spawns a chaser at that distance on the centre line and registers it. Null without a tunnel. */
	AEnforcerShip* SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm);
	/** The beam has fired and the player has not escaped yet (== IsBeamEscapeWindowOpen). */
	bool IsBeamOnPip() const { return bWindowOpen; }
	bool IsBeamEscapeWindowOpen() const { return bWindowOpen; }
	float GetBeamEscapeRemainingSec() const { return bWindowOpen ? FMath::Max(0.f, WindowLeft) : 0.f; }
	/** Some Cruiser is counting down its charge. */
	bool IsBeamCharging() const { return GetChargingEnforcer() != nullptr; }
	/** Seconds until the soonest charging beam fires (0 when none charges). */
	float GetBeamChargeRemainingSec() const;
	/** 0..1, the countdown ring closing (0 when none charges). */
	float GetBeamChargeFraction() const;
	/** The Cruiser the ring is drawn over (the soonest to fire), null when none charges. */
	AEnforcerShip* GetChargingEnforcer() const;
	float GetSecondsSinceBeamDodged() const { return SinceDodged; }
	float GetSecondsSinceEnforcerDown() const { return SinceEnforcerDown; }
	/** THE ESCAPE HOOK (barrel roll start, Blink, Warp, Crust Shield). Inside the escape window it frees the ship; outside it does nothing. */
	void BreakTractorBeams();
	/** Heat, peak and the beam state back to start; every Enforcer destroyed. */
	void ResetForRetry();

	/** Seconds since heat last rose (HUD star flash). */
	float GetSecondsSinceOffence() const { return SinceOffence; }

private:
	void OnLaserBolt(const FLaserBoltEvent& Event);
	void OnLaserKill(const FLaserKillEvent& Event);
	ATunnelTrack* GetTrack();
	ACrustBucketPawn* GetPawn() const;
	void Purge();
	void DestroyAllEnforcers();
	void SendChasersAway();
	/** Chasers that are not dropping back. */
	int32 CountLive() const;
	bool HasLiveCruiser() const;
	void SpawnArrivals();
	AEnforcerShip* SpawnChaser(EEnforcerKind Kind, float DistanceCm, int32 Slot);
	int32 FreeSlot() const;
	void TickBeams(float DeltaTime);
	void FireBeam(AEnforcerShip* Cruiser);
	void EscapeBeam();
	void ClearBeamState();

	float Heat = 0.f;
	float Peak = 0.f;
	float SinceOffence = 1.0e6f;
	bool bWindowOpen = false;
	float WindowLeft = 0.f;
	float SinceDodged = 1.0e6f;
	float SinceEnforcerDown = 1.0e6f;
	bool bArriving = false;
	float ArrivalLeft = 0.f;
	bool bBound = false;
	TWeakObjectPtr<ATunnelTrack> Track;
	TArray<AEnforcerShip*> Enforcers;
};
