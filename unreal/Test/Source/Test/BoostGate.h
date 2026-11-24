#pragma once

#include "CoreMinimal.h"
#include "PepperoniRing.h"
#include "TrafficTypes.h"
#include "BoostGate.generated.h"

class ATunnelTrack;

/** A boost gate: the Pepperoni Ring behaviour (+10 percent boost, instant Extra Crispy, dims then returns), placed by tunnel distance and lane. */
UCLASS()
class TEST_API ABoostGate : public APepperoniRing
{
	GENERATED_BODY()

public:
	ABoostGate() { RadiusCm = 900.f; }

	ETunnelLane GetLane() const { return Lane; }
	float GetDistanceAlongTunnel() const { return DistanceCm; }

	virtual void OnFlownThrough(ACrustBucketPawn* Pawn) override;

	/** Location = lane position + (Right, Up) offset, facing the tunnel forward. */
	void InitOnTrack(ATunnelTrack* Track, ETunnelLane InLane, float InDistanceCm, FVector2D InOffsetCm = FVector2D::ZeroVector);

private:
	ETunnelLane Lane = ETunnelLane::Centre;
	float DistanceCm = 0.f;
};
