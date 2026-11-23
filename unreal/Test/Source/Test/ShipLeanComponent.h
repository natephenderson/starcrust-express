// Visual lean (Design Doc, Controls, Visual lean; T-037): the ship model banks into turns in proportion to yaw input. Purely cosmetic.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShipLeanComponent.generated.h"

class USceneComponent;

/**
 * Banks the ship's visual meshes about the ship's forward axis. It only ever changes the relative transform of the meshes it was given;
 * the actor, the flight model, the hitbox and the camera never see it.
 */
UCLASS()
class TEST_API UShipLeanComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Lean at full yaw (degrees). */
	UPROPERTY(EditAnywhere, Category = "Lean") float MaxLeanDeg = 35.f;
	/** Time constant (s) of the smoothing toward the target lean (about 0.15 s to settle most of the way). */
	UPROPERTY(EditAnywhere, Category = "Lean") float SmoothingSec = 0.06f;

	/** The meshes to bank. Their current relative transforms become the level pose. */
	void SetTargets(const TArray<USceneComponent*>& Meshes);
	/** Moves the lean toward YawInput (-1 left .. +1 right) times MaxLeanDeg and applies it. */
	void Advance(float Dt, float YawInput);
	/** Signed lean in degrees: positive = right side lowered. */
	float GetLeanDeg() const { return LeanDeg; }

private:
	struct FTarget
	{
		TWeakObjectPtr<USceneComponent> Mesh;
		FQuat BaseRotation = FQuat::Identity;
		FVector BaseLocation = FVector::ZeroVector;
	};
	TArray<FTarget> Targets;
	float LeanDeg = 0.f;
};
