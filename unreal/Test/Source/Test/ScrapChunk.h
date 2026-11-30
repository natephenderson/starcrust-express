// Scrap (M2 round 7, spec section 1): a glowing chunk that pops out of a wreck, flies to the ship once it is within the magnet radius, and is lost if it falls too far behind.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScrapChunk.generated.h"

class ACrustBucketPawn;
class ATunnelTrack;
class UStaticMeshComponent;

UCLASS()
class TEST_API AScrapChunk : public AActor
{
	GENERATED_BODY()

public:
	AScrapChunk();
	virtual void Tick(float DeltaSeconds) override;

	/** Sets the chunk's value and pops it out from the wreck: it ends PopRadiusCm or less from Origin, in Direction (a unit vector). */
	void InitChunk(int32 InValue, const FVector& Origin, const FVector& Direction, float PopRadiusCm);

	/** T-119: which scrap mesh it shows: 0 plate, 1 nut, 2 gear (wraps). Spill cycles through them. */
	void SetShape(int32 Kind);

	/** Scrap this chunk is worth (at least 1). */
	int32 GetValue() const { return Value; }
	/** The ship took it. */
	bool IsCollected() const { return bCollected; }
	/** It fell more than ScrapMissBehindCm behind the ship. */
	bool IsLost() const { return bLost; }
	bool IsHoming() const { return bHoming; }

	/** Spills Total scrap as chunks at Where: the values of the chunks sum to Total exactly. */
	static void Spill(UWorld* World, const FVector& Where, int32 Total);

	/** How fast a chunk closes on the ship once the magnet has it (cm/s on top of the ship's own movement). TUNE. */
	UPROPERTY(EditAnywhere, Category = "ScrapDrops") float HomingSpeedCmPerSec = 9000.f;
	/** Seconds the pop takes to settle. */
	UPROPERTY(EditAnywhere, Category = "ScrapDrops") float PopSec = 0.35f;

private:
	ACrustBucketPawn* FindPawn();
	void Collect(ACrustBucketPawn* Pawn);

	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Mesh;
	TWeakObjectPtr<ACrustBucketPawn> PawnPtr;
	TWeakObjectPtr<ATunnelTrack> TrackPtr;
	int32 Value = 1;
	bool bCollected = false;
	bool bLost = false;
	bool bHoming = false;
	float Age = 0.f;
	FVector PopStart = FVector::ZeroVector;
	FVector PopOffset = FVector::ZeroVector;
	FVector LastPawnLoc = FVector::ZeroVector;
	bool bHaveLastPawnLoc = false;
	float Spin = 0.f;
};
