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
	/** Brake is held (L2 / LT past 30 percent, Left Ctrl): the ship slows to BrakeDriftSpeed (never stops). Released, it returns to TopSpeed. */
	bool bBrake = false;
	/** LB / Q held: yaw to the left is multiplied by SharpTurnMultiplier. */
	bool bSharpTurnLeft = false;
	/** RB / E held: yaw to the right is multiplied by SharpTurnMultiplier. */
	bool bSharpTurnRight = false;
	/** A tap (true for even one frame) latches a smooth return of pitch and roll to level, keeping the heading. Pitch steering (Steer.Y != 0) cancels it. */
	bool bLevelOut = false;
	/** The thruster button is held this frame. A press (false to true between two Steps) picks the maneuver from Steer on that frame: dominant X = barrel roll, dominant Y (past the threshold) = thrust up or down, else nothing. */
	bool bThruster = false;
	/** The laser fire button is held (RT past 30 percent, left mouse). Read by the pawn, not the flight model. */
	bool bLaser = false;
	/** The reticle stick (X right, Y up, magnitude clamped to 1). Read by the pawn, not the flight model. */
	FVector2D Reticle = FVector2D::ZeroVector;
};

struct TEST_API FShipFlightModel
{
	// Tunables (cm/s, cm/s^2, deg/s, meter units per second).
	/** Cruise speed: the ship accelerates to this on its own. Also the timer formula's base speed. */
	float TopSpeed = 11000.f;
	float BoostSpeed = 16500.f;
	float Accel = 8000.f;
	/** Deceleration while braking (and when above the target speed). TUNE. */
	float BrakeDecel = 8000.f;
	/** Speed the brake slows the ship to; it never goes lower. TUNE. */
	float BrakeDriftSpeed = 1600.f;
	/** Yaw rate multiplier while LB / RB is held and the steer yaws to that side. TUNE. */
	float SharpTurnMultiplier = 1.75f;
	/** Top yaw and pitch rate (deg/s). T-072: 70 percent of the old 90. */
	float TurnRate = 63.f;
	/** Seconds for the yaw / pitch rate to go from 0 to TurnRate (constant angular acceleration TurnRate / TurnRampSec, up and down). <= 0 is the old instant response. TUNE. */
	float TurnRampSec = 0.35f;
	/** Time constant (s) of the velocity direction following the nose; the ship carries momentum and drifts wide in turns. <= 0 makes velocity follow the nose. TUNE. */
	float VelocityLagSec = 0.3f;
	float RollRate = 120.f;
	float BoostDrainPerSec = 0.125f;
	float BoostRefillPerSec = 0.05f;
	/** After the meter runs dry, boost is usable again once it refills to this (Design Doc: HUD, boost meter). TUNE. */
	float BoostReuseThreshold = 0.25f;
	/** A hazard hit never drops the ship below this (cm/s), so it can never stop. */
	float MinSpeedAfterHazard = 100.f;
	float CameraFOVCruise = 75.f;
	float CameraFOVBoost = 100.f;
	/** Degrees per second that pitch and roll each return to level during a latched Level Out. */
	float LevelOutRate = 120.f;

	// Extra Crispy (Design Doc: Boost, Extra Crispy and Pepperoni Rings). All TUNE.
	/** Boosting up to this fraction of BoostSpeed (15675 cm/s) enters Extra Crispy. */
	float ExtraCrispySpeedFraction = 0.95f;
	/** Seconds the ship holds BoostSpeed, with or without boost input. */
	float ExtraCrispyHoldSec = 2.5f;
	/** Seconds to ease from BoostSpeed down after the hold (toward TopSpeed, or BrakeDriftSpeed if Brake is held). */
	float ExtraCrispyEaseSec = 1.5f;
	/** Cap on the remaining hold when rings extend it. */
	float ExtraCrispyMaxHoldSec = 6.f;
	/** Boost meter a Pepperoni Ring adds (clamped at full). */
	float RingMeterBonus = 0.10f;
	/** Seconds a ring adds to a hold already running. */
	float RingHoldExtendSec = 1.5f;
	/** Seconds of Extra Crispy a ring or boost gate gives when none is running (T-072: 2.5 -> 1.5). */
	float RingHoldSec = 1.5f;

	// Thruster maneuvers (Design Doc: Controls, Thruster maneuvers; T-034). All TUNE.
	/** Barrel roll: spin time (s), pause after it ends (s), and the hitbox scale while it spins. */
	float BarrelRollSec = 0.6f;
	float BarrelRollCooldownSec = 0.6f;
	float BarrelRollHitboxScale = 0.7f;
	/** The roll impulse is tilted this many degrees toward the nose (T-082). */
	float BarrelRollForwardAngleDeg = 20.f;
	/** Instant velocity change (cm/s) the roll adds to the ship's momentum on its start frame, along the roll direction (T-086). TUNE: about 2500 cm sideways once settled. */
	float RollImpulse = 7350.f;
	/** Time constant (s) of the sideways velocity bleeding toward the nose while the roll spins and for RollLooseSec after it. */
	float RollGripSec = 0.55f;
	float RollLooseSec = 0.35f;
	/** A + stick thrusts only within this many degrees of straight up or down; any other direction rolls. */
	float ThrustConeDeg = 20.f;
	/** Scales the vertical (ship up) part of the roll direction. */
	float RollVerticalScale = 1.f;
	/** The press reads the stick as left or right past this fraction (and larger than the vertical push). */
	float ThrusterDirectionThreshold = 0.5f;

	// Held thrusters (T-079). A (no sideways stick) = up, X = down: along the ship's own up axis, ramped, draining the boost meter.
	float ThrustSpeed = 4000.f;
	float ThrustRampInSec = 0.15f;
	float ThrustEaseOutSec = 0.2f;
	float ThrustDrainPerSec = 0.2f;
	/** A barrel roll takes this fraction of the whole meter when it starts; refused below it. */
	float BarrelRollBoostCost = 0.10f;
	/** A boost gate or ring eases the speed to BoostSpeed with an ease-in then ease-out curve over lerp(Min, Max, alpha) seconds: Min from cruise speed (or faster), Max from the brake drift speed (or slower). Both <= 0 is the old snap. */
	float GateRampSecMin = 0.3f;
	float GateRampSecMax = 0.45f;
	/** Smoothing time (s) of the camera FOV (critically damped toward the speed target). <= 0 follows the target at once. */
	float FOVSmoothSec = 0.12f;
	/** The smoothed FOV never moves faster than this (degrees per second): no single-frame jump whatever the smoothing time. <= 0 is no cap. */
	float FOVMaxRateDegPerSec = 80.f;

	/** Crust Shield: fly at BoostSpeed whatever the input, without using or draining the boost meter and without entering Extra Crispy. */
	bool bForceBoostSpeed = false;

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
	/** A traffic collision: speed drops to TopSpeed * CruiseFraction (never below MinSpeedAfterHazard, never raised). Ends Extra Crispy; leaves the meter alone. */
	void OnCollisionSpeedLoss(float CruiseFraction);
	/** Adds to the boost meter (clamped to 1); crossing BoostReuseThreshold unlocks a locked boost. */
	void AddBoostMeter(float Amount);
	/** Sets the boost meter (clamped 0..1). At 0 the boost is locked out as when it runs dry; a locked boost unlocks at BoostReuseThreshold. (Parry cost, tests.) */
	void SetBoostMeter(float Value)
	{
		BoostMeter = FMath::Clamp(Value, 0.f, 1.f);
		if (BoostMeter <= 0.f) { bBoostLocked = true; }
		else if (bBoostLocked && BoostMeter >= BoostReuseThreshold) { bBoostLocked = false; }
	}
	/** Sets the forward speed and ends Extra Crispy (the tractor lockdown eases the ship to cruise whatever it was doing). */
	void ForceSpeed(float S) { EndExtraCrispy(); Speed = FMath::Max(S, 0.f); }

	float GetSpeed() const { return Speed; }
	float GetBoostMeter() const { return BoostMeter; }
	EBoostState GetBoostState() const;
	FVector GetForward() const { return Orientation.GetForwardVector(); }
	/** True while a Level Out is latched and has not yet finished or been cancelled. */
	bool IsLevelingOut() const { return bLevelingOut; }
	FQuat GetOrientation() const { return Orientation; }
	/** Sets the nose and snaps the velocity direction to it (a teleport or setup call has no momentum). */
	void SetOrientation(const FQuat& NewOrientation) { Orientation = NewOrientation.GetNormalized(); VelocityDir = GetForward(); }
	/** A wall or airspace response (T-163): turns the velocity direction to NewDir and the nose with it by the same rotation, so a ship that steers into a wall keeps its nose offset (and keeps pressing). */
	void TurnVelocity(const FVector& NewDir)
	{
		const FVector N = NewDir.GetSafeNormal();
		if (N.IsNearlyZero() || VelocityDir.IsNearlyZero()) { return; }
		const FQuat Turn = FQuat::FindBetweenNormals(VelocityDir, N);
		Orientation = (Turn * Orientation).GetNormalized();
		VelocityDir = N;
	}
	/** Unit vector the ship is moving along; lags the nose by VelocityLagSec. */
	FVector GetVelocityDirection() const { return VelocityDir; }
	/** The ship's world velocity: GetVelocityDirection() * GetSpeed() + the roll's momentum + GetManeuverVelocity() (thrust). */
	FVector GetVelocity() const { return VelocityDir * static_cast<double>(Speed) + RollVel + ManeuverVelocity; }

	/** Elevation of the nose above the horizon in degrees (nose up positive): asin(Forward.Z). */
	float GetPitchDeg() const;
	/** Signed bank angle of the right wing relative to the horizon in degrees (right wing up positive). 0 when pointing straight up or down. */
	float GetRollDeg() const;

	/** Extra world velocity (cm/s) from the held thrust only. Exactly zero when no thrust runs. */
	FVector GetManeuverVelocity() const { return ManeuverVelocity; }
	/** True during the spin only, not the cooldown. */
	bool IsBarrelRolling() const { return bRolling; }
	/** -1 left, +1 right while rolling, otherwise 0. */
	int32 GetBarrelRollDirection() const { return bRolling ? RollDirection : 0; }
	/** Signed cm/s along the ship's up axis (up positive) from held thrusters; 0 when not thrusting and eased out. */
	float GetThrustSpeed() const { return ThrustNow; }
	/** A / Space was chosen as thrust on its press and is still held (even while the meter is empty). */
	bool IsThrusterHeld() const { return bThrustUpLatched; }
	/** Raises the speed to at least S (a perfect dodge burst). Never lowers it. */
	void SetSpeedAtLeast(float S) { Speed = FMath::Max(Speed, S); }
	/** Roll presses refused because the meter was under BarrelRollBoostCost. */
	int32 GetRollRefusedCount() const { return RollRefusedCount; }
	/** Direction of the most recent roll (0 before the first), still set after it ends. */
	int32 GetLastBarrelRollDirection() const { return RollDirection; }
	int32 GetBarrelRollCount() const { return RollCount; }
	float GetHitboxScale() const { return bRolling ? BarrelRollHitboxScale : 1.f; }
	/** The orientation without the barrel roll's spin: what the chase camera follows (loops, pitch and manual roll still count). */
	FQuat GetCameraOrientation() const;

	/** The smoothed FOV: follows CameraFOVCruise at TopSpeed rising linearly to CameraFOVBoost at BoostSpeed (by the actual speed), critically damped over FOVSmoothSec. */
	float GetCameraFOV() const;

private:
	/** The horizontal right for the current heading (Cross(Up, Forward)); falls back to the ship right flattened onto the horizon when the nose is vertical. */
	FVector HorizontalRight() const;
	void LevelOut(float Dt, bool bLevelRoll);
	void StepVelocityDirection(float Dt);
	void StepRollMomentum(float Dt);
	float GripSec() const;
	/** 0..1 progress of a gate speed ramp at time T of Duration: ease-in then ease-out. */
	static float GateRampProgress(float T, float Duration);
	void StepRollToLevel(float MaxDeg);
	void DecideThruster(float Dt, const FShipInput& In, const FVector2D& SteerIn);
	void StepThruster(float Dt, const FShipInput& In, const FVector2D& SteerIn);
	/** One frame of speed: Extra Crispy hold and ease, boost, cruise and brake. */
	void StepSpeed(float Dt, const FShipInput& In);
	float FOVTarget() const;
	void StepFOV(float Dt);

	void EndExtraCrispy() { HoldRemaining = 0.f; EaseRemaining = 0.f; bGateRamping = false; }

	float Speed = 11000.f;
	/** Current yaw and pitch rates as fractions of TurnRate (yaw includes the sharp multiplier), ramped toward the stick. */
	double YawRate = 0.0;
	double PitchRate = 0.0;
	FVector VelocityDir = FVector::ForwardVector;
	float HoldRemaining = 0.f;
	float EaseRemaining = 0.f;
	float BoostMeter = 1.f;
	/** Set when the meter runs dry; cleared when it refills to BoostReuseThreshold. */
	bool bBoostLocked = false;
	bool bBoostThrusting = false;
	bool bLevelingOut = false;
	FQuat Orientation = FQuat::Identity;

	// Thruster state.
	bool bPrevThruster = false;
	bool bRolling = false;
	int32 RollDirection = 0;
	int32 RollCount = 0;
	float RollTime = 0.f;
	float CooldownLeft = 0.f;
	/** Spin angle in degrees currently applied on top of the steered orientation (0 when not rolling). */
	float RollSpinDeg = 0.f;
	FVector RollRight = FVector::RightVector;
	FVector ManeuverVelocity = FVector::ZeroVector;
	/** The roll's momentum on top of VelocityDir * Speed: the sideways part bleeds toward the nose, the forward part returns at Accel / BrakeDecel. */
	FVector RollVel = FVector::ZeroVector;
	/** Impulse decided this frame, added after the grip step so the press frame carries it whole. */
	FVector PendingImpulse = FVector::ZeroVector;
	float RollLooseLeft = 0.f;

	// Held thrust state.
	/** The press that started the current hold chose thrust up (cleared when the button is released). */
	bool bThrustUpLatched = false;
	/** Thrust is wanted and allowed this frame: drains the meter. */
	bool bThrustDraining = false;
	/** Current thrust direction: the sign of the stick Y while the thrust is latched and |Y| is past the threshold. */
	float ThrustDirNow = 0.f;
	float ThrustNow = 0.f;
	float ThrustTarget = 0.f;
	int32 RollRefusedCount = 0;

	// Gate speed ramp.
	bool bGateRamping = false;
	float GateRampTime = 0.f;
	float GateRampFrom = 0.f;
	float GateRampDuration = 0.5f;

	// Smoothed camera FOV.
	bool bFOVInit = false;
	float FOVNow = 75.f;
	float FOVRate = 0.f;
};
