#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlorzodShop.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;

/** Pure geometry for the pickup hatch. */
struct TEST_API FHatchRing
{
	/** True if the segment From..To crosses the disc (plane through Center with normal Normal, radius RadiusCm), in either direction.
	 *  Zero-length, parallel, or not reaching the plane is false. */
	static bool SegmentPassesThrough(const FVector& Center, const FVector& Normal, float RadiusCm, const FVector& From, const FVector& To);
};

/**
 * A Peppy Plorzod's branch (placeholder blockout): a drive-thru hatch ring about 40 m wide set in a solid wall frame, and a beacon
 * that is lit only while this shop is the one the order names. The hatch is the disc at the actor's location facing its forward
 * vector (an underside hatch is a shop rotated to face down). The shop watches every Crust Bucket in its world and tells the
 * order director when one passes through the hatch.
 */
UCLASS()
class TEST_API APlorzodShop : public AActor
{
	GENERATED_BODY()

public:
	APlorzodShop();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, Category = "Shop") FName ShopId;
	/** Radius of the hatch ring in cm (about 40 m wide). The blockout scales with it. */
	UPROPERTY(EditAnywhere, Category = "Shop") float HatchRadiusCm = 2000.f;

	/** True only while the director's order is Called and names this shop. */
	bool IsBeaconLit() const;

private:
	void UpdateVisuals(bool bLit);

	/** Everything visual hangs off this, scaled by HatchRadiusCm / 2000. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Blockout;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> RingSegments;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Beacon;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> BeaconLight;

	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> LitMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> DimMaterial;

	TMap<TWeakObjectPtr<AActor>, FVector> LastPositions;
	int32 LastLitState = -1;
};
