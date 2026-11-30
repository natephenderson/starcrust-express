#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PepperoniRing.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class ACrustBucketPawn;

/**
 * A Pepperoni Ring (placeholder blockout): a large hoop, about 40 m across. Flying through the disc at the actor's location (facing its
 * forward vector, either direction) gives the Crust Bucket +10 percent boost and an instant Extra Crispy, or +2.5 s of hold if it already
 * is. A collected ring dims and comes back after RespawnSec. Like the shop hatch it watches every ship by position, so it works in any world.
 */
UCLASS()
class TEST_API APepperoniRing : public AActor
{
	GENERATED_BODY()

public:
	APepperoniRing();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Radius of the opening in cm (about 40 m across). The blockout scales with it. */
	UPROPERTY(EditAnywhere, Category = "Ring") float RadiusCm = 2000.f;
	/** Seconds a collected ring stays dim before it can be collected again. */
	UPROPERTY(EditAnywhere, Category = "Ring") float RespawnSec = 10.f;

	/** A ship flew through the disc. The ring boosts it; a Boost Gate also charges the style meter. */
	virtual void OnFlownThrough(ACrustBucketPawn* Pawn);

	/** True from the moment a ship flies through until the ring respawns. */
	bool IsCollected() const { return bCollected; }

protected:
	virtual void UpdateVisuals();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Blockout;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Segments;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> LitMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> DimMaterial;

private:
	TMap<TWeakObjectPtr<AActor>, FVector> LastPositions;
	bool bCollected = false;
	float CollectedFor = 0.f;
	int32 LastShownState = -1;
};
