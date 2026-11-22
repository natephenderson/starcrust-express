// Pure-math arcade flight model for the Crust Bucket. No UObjects, no world: deterministic and unit-testable.

#pragma once

#include "CoreMinimal.h"

/** What the boost meter is doing, for the HUD. */
enum class EBoostState : uint8
{
	/** Boost can be used. */
	Ready,
	/** Boost is held and the ship is thrusting. */
	Draining,
	/** The meter ran dry. Stays Empty while the button is held. */
	Empty,
	/** Locked out and refilling to BoostReuseThreshold. */
	Recharging
};

/** One frame of player intent. */
struct FShipInput
{
	/** X = yaw (right is positive), Y = pitch (nose up is positive). Magnitude is clamped to 1. */
	FVector2D Steer = FVector2D::ZeroVector;
	/** -1..1, rolls the ship around its forward axis. Cosmetic: does not change heading. */
	float Roll = 0.f;
	bool bBoost = false;
	bool bAirbrake = false;
	/** A tap (true for even one frame) latches a smooth return of pitch and roll to level, keeping the heading. Pitch steering (Steer.Y != 0) cancels it. */
	bool bLevelOut = false;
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
	float BoostDrainPerSec = 0.25f;
	float BoostRefillPerSec = 0.10f;
	/** After the meter runs dry, boost is usable again once it refills to this (Design Doc: HUD, boost meter). TUNE. */
	float BoostReuseThreshold = 0.25f;
	/** A hazard hit never drops the ship below this (cm/s), so it can never stop. */
	float MinSpeedAfterHazard = 100.f;
	float CameraFOVCruise = 75.f;
	float CameraFOVBoost = 100.f;
	/** The nose never points more than this many degrees above or below the horizon. */
	float MaxPitchDeg = 70.f;
	/** Degrees per second that roll returns to level when there is no steering and no roll input. Pitch never auto-levels. */
	float AutoLevelRate = 65.f;
	/** Degrees per second that pitch and roll each return to level during a latched Level Out. */
	float LevelOutRate = 120.f;

	// Extra Crispy (Design Doc: Boost, Extra Crispy and Pepperoni Rings). All TUNE.
	/** Boosting up to this fraction of BoostSpeed (5225 cm/s) enters Extra Crispy. */
	float ExtraCrispySpeedFraction = 0.95f;
	/** Seconds the ship holds BoostSpeed, with or without boost input. */
	float ExtraCrispyHoldSec = 2.5f;
	/** Seconds to ease from BoostSpeed down to CruiseSpeed after the hold. */
	float ExtraCrispyEaseSec = 1.5f;
	/** Cap on the remaining hold when rings extend it. */
	float ExtraCrispyMaxHoldSec = 6.f;
	/** Boost meter a Pepperoni Ring adds (clamped at full). */
	float RingMeterBonus = 0.10f;
	/** Seconds a ring adds to a hold already running. */
	float RingHoldExtendSec = 2.5f;

	/** Advances the model. Dt <= 0 changes nothing. */
	void Step(float Dt, const FShipInput& In);

	/** A ring was flown through: meter + RingMeterBonus; adds RingHoldExtendSec to a running hold (capped), otherwise jumps to BoostSpeed and holds. */
	void OnPepperoniRingHit();
	/** True during the hold only. */
	bool IsExtraCrispy() const { return HoldRemaining > 0.f; }
	/** True during the ease-down only. */
	bool IsCoolingDown() const { return EaseRemaining > 0.f; }
	float GetExtraCrispyTimeRemaining() const { return HoldRemaining; }

	/** Halves the current speed (never to 0). Does not touch the boost meter. */
	void OnHazardHit();

	float GetSpeed() const { return Speed; }
	float GetBoostMeter() const { return BoostMeter; }
	EBoostState GetBoostState() const;
	FVector GetForward() const { return Orientation.GetForwardVector(); }
	/** True while a Level Out is latched and has not yet finished or been cancelled. */
	bool IsLevelingOut() const { return bLevelingOut; }
	FQuat GetOrientation() const { return Orientation; }
	void SetOrientation(const FQuat& NewOrientation) { Orientation = NewOrientation.GetNormalized(); }

	/** Elevation of the nose above the horizon in degrees (nose up positive): asin(Forward.Z). */
	float GetPitchDeg() const;
	/** Signed bank angle of the right wing relative to the horizon in degrees (right wing up positive). 0 when pointing straight up or down. */
	float GetRollDeg() const;

	/** CameraFOVCruise at CruiseSpeed rising linearly to CameraFOVBoost at BoostSpeed, clamped. */
	float GetCameraFOV() const;

private:
	void ClampPitch();
	void AutoLevel(float Dt);
	void LevelOut(float Dt, bool bLevelRoll);
	void StepRollToLevel(float MaxDeg);

	void EndExtraCrispy() { HoldRemaining = 0.f; EaseRemaining = 0.f; }

	float Speed = 3000.f;
	float HoldRemaining = 0.f;
	float EaseRemaining = 0.f;
	float BoostMeter = 1.f;
	/** Set when the meter runs dry; cleared when it refills to BoostReuseThreshold. */
	bool bBoostLocked = false;
	bool bBoostThrusting = false;
	bool bLevelingOut = false;
	FQuat Orientation = FQuat::Identity;
};
