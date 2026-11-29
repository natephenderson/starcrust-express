#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnforcerEncounter.generated.h"

class ATunnelTrack;
class ACrustBucketPawn;
class UStaticMeshComponent;

/** How a wave of Enforcers enters the tunnel (Design Doc: Enforcers and encounters). */
UENUM(BlueprintType)
enum class EEncounterEntry : uint8
{
	/** Saucers parked on the wall, lights on for a second, then they launch and slot in ahead. */
	Stakeout,
	/** The "police station": the whole squad (the Cruiser first) pulls out of the wall ahead on the side. */
	Station,
	/** Two Cruisers parked across the lanes with a gap, saucers in front; the Cruisers start their beam charge as the ship approaches. */
	Roadblock,
	/** A side tube merges: the patrol joins beside the ship, then moves ahead. */
	OnRamp,
};

/** Which side of the tunnel the entry is on (Right = the tunnel frame's Right). */
UENUM(BlueprintType)
enum class EEncounterSide : uint8
{
	Left,
	Right,
};

/** One wave: what comes, how it enters, on which side, and the delay between ships. */
USTRUCT(BlueprintType)
struct TEST_API FEnforcerWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Saucers = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Cruisers = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EEncounterEntry Entry = EEncounterEntry::Stakeout;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EEncounterSide Side = EEncounterSide::Right;
	/** Seconds between one ship's appearance and the next (the first appears on the trigger frame). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpawnDelaySec = 0.4f;
};

/**
 * A placeable trigger at a distance along the tunnel (T-093). When the ship passes it (its distance along the tunnel reaches DistanceCm, a teleport past it counts) the wave is requested from the
 * pawn's UEnforcerComponent. It triggers once per run; a retry arms it again. A small marker (hidden in game) shows where it sits in the editor.
 */
UCLASS()
class TEST_API AEnforcerEncounter : public AActor
{
	GENERATED_BODY()

public:
	AEnforcerEncounter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Where along the tunnel spline it triggers (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter") float DistanceCm = 100000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter") FEnforcerWave Wave;

	/** Test hook, and what BeginPlay of a placed one amounts to (it finds the tunnel in the world). */
	void InitOnTrack(ATunnelTrack* InTrack, float InDistanceCm, const FEnforcerWave& InWave);
	/** Editor: moves the actor (and its marker) to DistanceCm along the tunnel in this world. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Encounter") void SnapToTrack();
	/** The ship passed it in this run. */
	bool HasTriggered() const;
	float GetDistanceCm() const { return DistanceCm; }

private:
	ATunnelTrack* GetTrack();
	ACrustBucketPawn* GetPawn();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Marker;
	TWeakObjectPtr<ATunnelTrack> Track;
	TWeakObjectPtr<ACrustBucketPawn> Pawn;
	bool bTriggered = false;
	/** The run (UEnforcerComponent::GetRunEpoch) it triggered in. */
	int32 TriggeredEpoch = -1;
};
