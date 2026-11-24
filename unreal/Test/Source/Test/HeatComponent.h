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
 * Heat, the wanted level (T-056, Design Doc: Heat and enforcers). 0 to MaxHeat stars, fractional inside. Offences raise it, it decays when the
 * player behaves. The component also owns the chasing Enforcers (spawned behind the ship from 1 star), the tractor beam capture and the peak.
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
	/** Heat per offence: half a star. */
	UPROPERTY(EditAnywhere, Category = "Heat") float OffenceHeat = 0.5f;
	/** No decay until this long after the last offence. */
	UPROPERTY(EditAnywhere, Category = "Heat") float DecayDelaySec = 8.f;
	/** Then heat falls continuously at one star per this many seconds. */
	UPROPERTY(EditAnywhere, Category = "Heat") float DecaySecPerStar = 4.f;
	/** Chasing Enforcers kept alive from 1 star. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") int32 ChaserCount = 2;
	/** After heat first reaches 1 star the Enforcers need this long to arrive (once called they come, even if heat dips below 1 meanwhile). */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float ArrivalDelaySec = 1.f;
	/** Hull per Enforcer shot (2 stars and up). */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float ShootDamage = 5.f;
	/** Hull per Enforcer ram (2 stars and up). */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float RamDamage = 15.f;
	/** Seconds between one chaser's shots. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float ShotIntervalSec = 2.5f;
	/** Seconds between one chaser's ram attempts. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float RamIntervalSec = 7.f;
	/** A Cruiser within this of the ship beams it (3 stars). 80 m. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float TractorRangeCm = 8000.f;
	/** A beam held this long is a capture. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float CaptureSec = 3.f;
	/** The capture ring empties in this long once no beam is on Pip. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float CaptureDrainSec = 1.5f;
	/** After BreakTractorBeams no beam can start for this long. */
	UPROPERTY(EditAnywhere, Category = "Tractor") float BeamReacquireDelaySec = 2.f;
	/** A laser bolt on an Enforcer staggers it this long. */
	UPROPERTY(EditAnywhere, Category = "Enforcers") float StaggerSec = 0.5f;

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
	bool IsBeamOnPip() const;
	/** 0..1 */
	float GetCaptureProgress() const { return Progress; }
	/** All beams off now; no new beam for BeamReacquireDelaySec. The progress drains. */
	void BreakTractorBeams();
	/** Heat, peak and progress 0; every chaser destroyed. */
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
	void TickBeams(float DeltaTime);

	float Heat = 0.f;
	float Peak = 0.f;
	float SinceOffence = 1.0e6f;
	float Progress = 0.f;
	float ReacquireLeft = 0.f;
	bool bArriving = false;
	float ArrivalLeft = 0.f;
	bool bBound = false;
	TWeakObjectPtr<ATunnelTrack> Track;
	TArray<AEnforcerShip*> Enforcers;
};
