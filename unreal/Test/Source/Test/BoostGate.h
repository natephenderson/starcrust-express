#pragma once

#include "CoreMinimal.h"
#include "PepperoniRing.h"
#include "TrafficTypes.h"
#include "BoostGate.generated.h"

class ATunnelTrack;
class UStaticMeshComponent;

/**
 * A boost gate: the Pepperoni Ring behaviour (+10 percent boost, instant Extra Crispy, dims then returns), placed by tunnel distance and lane.
 * T-119: it shows the pizza-pepperoni ring mesh SM_BoostGate (cheese tube, pepperoni, cyan chevrons) instead of the ring's cube segments; a collected gate greys out.
 */
UCLASS()
class TEST_API ABoostGate : public APepperoniRing
{
	GENERATED_BODY()

public:
	ABoostGate();

	virtual void OnConstruction(const FTransform& Transform) override;

	ETunnelLane GetLane() const { return Lane; }
	float GetDistanceAlongTunnel() const { return DistanceCm; }

	virtual void OnFlownThrough(ACrustBucketPawn* Pawn) override;

	/** Location = lane position + (Right, Up) offset, facing the tunnel forward. */
	void InitOnTrack(ATunnelTrack* Track, ETunnelLane InLane, float InDistanceCm, FVector2D InOffsetCm = FVector2D::ZeroVector);

protected:
	virtual void UpdateVisuals() override;

private:
	void FitRing();

	/** The ring mesh: authored 24.6 m across at the pepperoni tube's outer edge; scaled by RadiusCm / 900 (and a little under, so the whole ring stays within 2.7 x RadiusCm). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RingMesh;
	int32 GateShownState = -1;
	ETunnelLane Lane = ETunnelLane::Centre;
	float DistanceCm = 0.f;
};
