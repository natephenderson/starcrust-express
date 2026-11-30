#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrafficTypes.h"
#include "TrafficObject.generated.h"

class ATunnelTrack;
class ACrustBucketPawn;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTrafficCollision, const FTrafficCollisionEvent&);

/**
 * A traffic ship, asteroid or piece of debris in a warp tunnel (greybox shapes). It rides a lane of its ATunnelTrack at a signed speed
 * (negative = oncoming), optionally drifts across the lane, and broadcasts OnPlayerCollision once per overlap episode with each
 * Crust Bucket (sphere distance, no physics; the object is not destroyed). Avoid-only objects get the red-and-white warning material.
 */
UCLASS()
class TEST_API ATrafficObject : public AActor
{
	GENERATED_BODY()

public:
	ATrafficObject();

	virtual void Tick(float DeltaSeconds) override;

	/** Snaps to the lane at that distance (forward = tunnel forward, flipped when oncoming) and copies the type's data. */
	void InitOnTrack(ATunnelTrack* InTrack, ETrafficType InType, ETunnelLane InLane, float InDistanceCm, float InSpeedCmPerSec,
		float InDriftAmplitudeCm = 0.f, float InDriftPeriodSec = 4.f, FVector2D InDriftDir = FVector2D(1.0, 0.0));

	ETrafficType GetTrafficType() const { return Type; }
	ETunnelLane GetLane() const { return Lane; }
	float GetDistanceAlongTunnel() const { return DistanceCm; }
	float GetLaneSpeed() const { return SpeedCmPerSec; }
	int32 GetToughness() const { return Spec.Toughness; }
	float GetHullDamage() const { return Spec.HullDamage; }
	ETrafficLaserRule GetLaserRule() const { return Spec.LaserRule; }
	bool IsIndestructible() const { return Spec.IsIndestructible(); }
	bool IsCivilian() const { return Spec.bCivilian; }
	float GetCollisionRadius() const { return Spec.RadiusCm; }
	/** Drift swing across the lane (cm, 0 = none). */
	float GetDriftAmplitudeCm() const { return DriftAmplitudeCm; }
	/** Current (Right, Up) drift offset from the lane. */
	FVector2D GetDriftOffsetCm() const;

	/** The red-and-white marking is driven by this. */
	UPROPERTY(VisibleAnywhere, Category = "Traffic") bool bAvoidOnly = false;

	FOnTrafficCollision OnPlayerCollision;

	// ---- Laser (T-054) ----
	/** Laser hits that counted (always 0 for indestructible objects). */
	int32 GetLaserHitsTaken() const { return LaserHitsTaken; }
	/** Destroyed by the laser: collision off, the shapes hidden, invisible to bolts, no OnPlayerCollision. The actor is removed after a short pop. */
	bool IsDestroyed() const { return bDestroyed; }
	/** One bolt lands. Returns true if it destroyed the object. Indestructible and already destroyed objects take nothing. A destruction spills scrap (AScrapChunk) at the wreck, and a cargo ship also its cloud. */
	bool ApplyLaserHit();
	/** What a destruction of this object drops in scrap (0 for the indestructible types). */
	virtual int32 GetScrapValue() const { return Spec.ScrapValue; }
	/** Seconds the pop stays before the actor is removed (Design Doc: debris cleans up after 3 seconds). */
	static constexpr float PopLifeSec = 2.5f;

protected:
	void BuildLook();
	void AddPart(const TCHAR* MeshPath, const FVector& Offset, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour, bool bStripes);
	/** T-119: a part showing an imported mesh (/Game/Art/M3/<MeshName>) with its own toon materials. The meshes are authored with the nose on -Y, so the part is turned 90 degrees to face +X.
	 *  It renders custom depth (the vehicle outline) when bOutline. Added to Parts, so a destruction hides it. */
	UStaticMeshComponent* AddMeshPart(const TCHAR* MeshName, const FVector& Offset = FVector::ZeroVector, float Scale = 1.f, bool bOutline = true);
	void PlaceOnTrack();
	/** T-112: a coloured greybox part (the M_TrafficColour family) with a name. */
	UStaticMeshComponent* AddColourPart(const TCHAR* Name, const TCHAR* MeshPath, const FVector& Offset, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour);
	/** T-112: the flashing yellow beacon of the avoid-only objects: the MID(s) in the beacon slot(s), driven from Age. */
	void SetupBeacon(UStaticMeshComponent* Comp, int32 Slot);
	void TickBeacon();
	/** Sphere-distance contact with every Crust Bucket: one OnPlayerCollision, hull damage and speed loss per overlap episode. */
	void TickPlayerCollision();
	void StartPop();
	void TickPop(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY(Transient) TObjectPtr<ATunnelTrack> Track;
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> BeaconMats;

	ETrafficType Type = ETrafficType::SmallDebris;
	ETunnelLane Lane = ETunnelLane::Centre;
	FTrafficSpec Spec;
	float DistanceCm = 0.f;
	float SpeedCmPerSec = 0.f;
	float DriftAmplitudeCm = 0.f;
	float DriftPeriodSec = 4.f;
	FVector2D DriftDir = FVector2D(1.0, 0.0);
	float Age = 0.f;
	/** Frame of the last InitOnTrack: that frame's first tick does not move the object (a retry respawn lands exactly on its placement). */
	uint64 InitFrame = 0;

	TSet<TWeakObjectPtr<ACrustBucketPawn>> Overlapping;

	int32 LaserHitsTaken = 0;
	bool bDestroyed = false;
	/** Greybox pop: chunks (and for ships an escape pod) flying away from the wreck. Nobody visibly dies. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PopParts;
	TArray<FVector> PopVelocity;
	float PopAge = 0.f;
};
