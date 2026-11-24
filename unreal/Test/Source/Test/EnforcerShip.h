#pragma once

#include "CoreMinimal.h"
#include "TrafficObject.h"
#include "EnforcerShip.generated.h"

class UHeatComponent;
class ATunnelTrack;
class ACrustBucketPawn;
class UStaticMeshComponent;

/** The two Enforcer ships (Look reference: art/reference/enforcer): the small red-and-white saucer and the big hazard-stripe cruiser. */
UENUM(BlueprintType)
enum class EEnforcerKind : uint8
{
	Patrol,
	Cruiser,
};

/** One Enforcer bolt (greybox): flies straight at where the ship will be, hits once and is gone. */
UCLASS()
class TEST_API AEnforcerBolt : public AActor
{
	GENERATED_BODY()

public:
	AEnforcerBolt();
	virtual void Tick(float DeltaSeconds) override;
	void Launch(ACrustBucketPawn* InTarget, const FVector& Velocity, float InDamage);

private:
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Mesh;
	TWeakObjectPtr<ACrustBucketPawn> Target;
	FVector Vel = FVector::ZeroVector;
	float Damage = 0.f;
	float Age = 0.f;
};

/**
 * A chasing Enforcer (T-056). A traffic object of type Enforcer (indestructible, the laser sparks off it), but it rides the tunnel behind the ship
 * instead of a lane. From 2 stars it shoots and rams; a Cruiser also beams at 3. A laser bolt staggers it. Greybox look in the red-and-white colours.
 */
UCLASS()
class TEST_API AEnforcerShip : public ATrafficObject
{
	GENERATED_BODY()

public:
	AEnforcerShip();
	virtual void Tick(float DeltaSeconds) override;

	/** Places the chaser at DistanceCm on the centre line. Slot picks its gap and sway. */
	void InitChaser(UHeatComponent* InHeat, ATunnelTrack* InTrack, ACrustBucketPawn* InPawn, EEnforcerKind InKind, float InDistCm, int32 InSlot);

	EEnforcerKind GetKind() const { return Kind; }
	bool IsStaggered() const { return StaggerLeft > 0.f; }
	float GetStaggerSecondsLeft() const { return StaggerLeft; }
	/** False while staggered and while leaving. */
	bool IsChasing() const { return !bLeaving && StaggerLeft <= 0.f; }
	bool IsTractorBeamOn() const { return bBeamOn; }
	/** Width of the tractor beam (cm): about the ship's width, so the camera is not inside it (T-061). */
	UPROPERTY(EditAnywhere, Category = "Beam") float BeamWidthCm = 320.f;
	bool IsLeaving() const { return bLeaving; }
	bool IsLeaveDone() const { return bLeaving && LeaveLeft <= 0.f; }
	/** A laser bolt landed: staggers for Seconds (restarts, never stacks) and breaks this ship's beam. */
	void Stagger(float Seconds);
	void SetTractorBeam(bool bOn);
	/** Heat fell below 1 star: drop back and go. */
	void BeginLeaving();
	float GetSlotGapCm() const { return SlotGapCm(Kind, Slot); }
	/** How far behind the ship this kind keeps in that slot (cm). */
	static float SlotGapCm(EEnforcerKind InKind, int32 InSlot) { return (InKind == EEnforcerKind::Cruiser ? 3600.f : 2400.f) + InSlot * 1300.f; }

	static constexpr float PatrolRadiusCm = 450.f;
	static constexpr float CruiserRadiusCm = 950.f;

private:
	enum class EMode : uint8 { Chase, Lunge, Recoil };

	void BuildEnforcerLook();
	void TickLook(float DeltaSeconds);
	void Place(float InDistCm, float X, float Y);
	void TickMotion(float DeltaSeconds);
	void Fire();
	UStaticMeshComponent* AddLookPart(const TCHAR* MeshPath, const FVector& Offset, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour, bool bStripes);
	void SetPartColour(UStaticMeshComponent* C, const FLinearColor& Colour);

	TWeakObjectPtr<UHeatComponent> Heat;
	TWeakObjectPtr<ATunnelTrack> TrackPtr;
	TWeakObjectPtr<ACrustBucketPawn> PawnPtr;
	EEnforcerKind Kind = EEnforcerKind::Patrol;
	int32 Slot = 0;
	float Dist = 0.f;
	float LatX = 0.f;
	float LatY = 0.f;
	float Age = 0.f;
	float StaggerLeft = 0.f;
	float SinceStagger = 1.0e6f;
	bool bBeamOn = false;
	bool bLeaving = false;
	float LeaveLeft = 3.f;
	float ShotLeft = 1.5f;
	float RamLeft = 5.f;
	EMode Mode = EMode::Chase;
	float ModeLeft = 0.f;

	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> LightA;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> LightB;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> BeamMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> SparkMesh;
};
