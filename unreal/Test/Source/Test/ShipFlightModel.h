// Pure-math arcade flight model for the Crust Bucket. No UObjects, no world: deterministic and unit-testable.

#pragma once

#include "CoreMinimal.h"

/** One frame of player intent. */
struct FShipInput
{
	/** X = yaw (right is positive), Y = pitch (nose up is positive). Magnitude is clamped to 1. */
	FVector2D Steer = FVector2D::ZeroVector;
	/** -1..1, rolls the ship around its forward axis. Cosmetic: does not change heading. */
	float Roll = 0.f;
	bool bBoost = false;
	bool bAirbrake = false;
};

struct TEST_API FShipFlightModel
{
	// Tunables (cm/s, cm/s^2, deg/s, meter units per second).
	float CruiseSpeed = 3000.f;
	float BoostSpeed = 5500.f;
	float AirbrakeSpeed = 1500.f;
	float Accel = 4000.f;
	float TurnRate = 90.f;
	float RollRate = 120.f;
	float BoostDrainPerSec = 0.5f;
	float BoostRefillPerSec = 0.25f;
	/** A hazard hit never drops the ship below this (cm/s), so it can never stop. */
	float MinSpeedAfterHazard = 100.f;
	float CameraFOVCruise = 75.f;
	float CameraFOVBoost = 100.f;

	/** Advances the model. Dt <= 0 changes nothing. */
	void Step(float Dt, const FShipInput& In);

	/** Halves the current speed (never to 0). Does not touch the boost meter. */
	void OnHazardHit();

	float GetSpeed() const { return Speed; }
	float GetBoostMeter() const { return BoostMeter; }
	FVector GetForward() const { return Orientation.GetForwardVector(); }
	FQuat GetOrientation() const { return Orientation; }
	void SetOrientation(const FQuat& NewOrientation) { Orientation = NewOrientation.GetNormalized(); }

	/** CameraFOVCruise at CruiseSpeed rising linearly to CameraFOVBoost at BoostSpeed, clamped. */
	float GetCameraFOV() const;

private:
	float Speed = 3000.f;
	float BoostMeter = 1.f;
	FQuat Orientation = FQuat::Identity;
};
