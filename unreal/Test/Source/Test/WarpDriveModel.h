#pragma once

#include "CoreMinimal.h"

/** Pure warp burst math: a linear jump of WarpDistanceCm along Forward over WarpDurationSec. */
struct TEST_API FWarpDriveModel
{
	float WarpDistanceCm = 80000.f;
	float WarpDurationSec = 1.2f;

	/** Begins a warp. Forward should be a unit vector. Returns false if already warping. */
	bool Start(const FVector& Pos, const FVector& Forward);

	/** Advances the warp and returns the new position. Finishes exactly at Start + Forward * WarpDistanceCm (Dt may overshoot). */
	FVector Step(float Dt);

	bool IsWarping() const { return bWarping; }
	/** 0..1 progress of the current (or last) warp. */
	float GetProgress() const;

private:
	FVector StartPos = FVector::ZeroVector;
	FVector Dir = FVector::ForwardVector;
	FVector CurrentPos = FVector::ZeroVector;
	float Elapsed = 0.f;
	bool bWarping = false;
};
