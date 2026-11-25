#include "ShipFlightModel.h"

void FShipFlightModel::Step(float Dt, const FShipInput& In)
{
	if (!(Dt > 0.f))
	{
		return;
	}

	// A barrel roll spins on top of the steered orientation: take the spin off first so steering and level out act on the unrolled ship.
	if (RollSpinDeg != 0.f)
	{
		Orientation = Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-static_cast<double>(RollSpinDeg)));
		Orientation.Normalize();
	}

	// Steering: the yaw and pitch rates ramp toward the stick target at TurnRate / TurnRampSec deg/s^2, then one combined rotation of angle <= TurnRate * Dt.
	FVector2D Steer = In.Steer;
	if (Steer.ContainsNaN())
	{
		Steer = FVector2D::ZeroVector;
	}
	const double Len = Steer.Size();
	if (Len > 1.0)
	{
		Steer /= Len;
	}
	DecideThruster(Dt, In, Steer);
	StepSpeed(Dt, In);

	// LB / RB sharpen the yaw on their own side only (pitch is never sharpened).
	const bool bSharp = (Steer.X < 0.0 && In.bSharpTurnLeft) || (Steer.X > 0.0 && In.bSharpTurnRight);
	const double TargetYaw = Steer.X * (bSharp ? static_cast<double>(SharpTurnMultiplier) : 1.0);
	const double TargetPitch = Steer.Y;
	if (TurnRampSec > UE_KINDA_SMALL_NUMBER)
	{
		const double MaxDelta = static_cast<double>(Dt) / TurnRampSec;
		YawRate += FMath::Clamp(TargetYaw - YawRate, -MaxDelta, MaxDelta);
		PitchRate += FMath::Clamp(TargetPitch - PitchRate, -MaxDelta, MaxDelta);
	}
	else
	{
		YawRate = TargetYaw;
		PitchRate = TargetPitch;
	}
	// Local axes: X forward, Y right, Z up. Yaw right = rotate about +Z; nose up = rotate about -Y. The vector's length is the turn fraction.
	const FVector Turn(0.0, -PitchRate, YawRate);
	const double Mag = Turn.Size();
	if (Mag > UE_KINDA_SMALL_NUMBER)
	{
		const double Angle = FMath::DegreesToRadians(static_cast<double>(TurnRate) * Dt) * Mag;
		Orientation = Orientation * FQuat(Turn / Mag, Angle);
	}

	const float Roll = FMath::Clamp(In.Roll, -1.f, 1.f);
	if (FMath::Abs(Roll) > UE_KINDA_SMALL_NUMBER)
	{
		Orientation = Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(static_cast<double>(RollRate) * Dt * Roll));
	}
	Orientation.Normalize();

	// No roll auto-level: with no roll input the ship keeps its roll. Level Out (below) is the only way back to flat.
	// Level Out: a tap latches it, any pitch steering cancels it. Roll input still wins over the roll part.
	if (In.bLevelOut)
	{
		bLevelingOut = true;
	}
	if (!FMath::IsNearlyZero(Steer.Y))
	{
		bLevelingOut = false;
	}

	const bool bRollInput = !FMath::IsNearlyZero(In.Roll);
	if (bLevelingOut)
	{
		LevelOut(Dt, !bRollInput);
	}

	StepThruster(Dt, In, Steer);
	StepVelocityDirection(Dt);
}

void FShipFlightModel::StepVelocityDirection(float Dt)
{
	const FVector Fwd = GetForward();
	if (VelocityLagSec <= UE_KINDA_SMALL_NUMBER)
	{
		VelocityDir = Fwd;
		return;
	}
	// Exponential catch-up: the angle between velocity and nose shrinks by exp(-Dt / VelocityLagSec) each frame.
	const double Keep = FMath::Exp(-static_cast<double>(Dt) / VelocityLagSec);
	FQuat Rot = FQuat::FindBetweenNormals(VelocityDir, Fwd);
	Rot = FQuat::Slerp(FQuat::Identity, Rot, 1.0 - Keep);
	VelocityDir = Rot.RotateVector(VelocityDir).GetSafeNormal();
	if (VelocityDir.IsNearlyZero())
	{
		VelocityDir = Fwd;
	}
}

void FShipFlightModel::StepSpeed(float Dt, const FShipInput& In)
{
	// Boost needs meter and no run-dry lockout; it works with or without Brake.
	const bool bBoosting = bForceBoostSpeed || (In.bBoost && !bBoostLocked && BoostMeter > 0.f);
	bBoostThrusting = bBoosting && !bForceBoostSpeed;
	const float Normal = In.bBrake ? BrakeDriftSpeed : TopSpeed;
	if (HoldRemaining > 0.f && In.bBrake)
	{
		// Brake ends Extra Crispy at once: no ease, the ship slows from BoostSpeed at BrakeDecel.
		EndExtraCrispy();
	}
	if (HoldRemaining > 0.f)
	{
		// Extra Crispy hold: boost speed whatever the input (only a collision ends it early); when it runs out the ease-down begins.
		if (bGateRamping)
		{
			GateRampTime += Dt;
			const float S = GateSpeedRampSec > UE_KINDA_SMALL_NUMBER ? FMath::Clamp(GateRampTime / GateSpeedRampSec, 0.f, 1.f) : 1.f;
			Speed = FMath::Lerp(GateRampFrom, BoostSpeed, 1.f - (1.f - S) * (1.f - S));
			if (S >= 1.f) { bGateRamping = false; Speed = BoostSpeed; }
		}
		else
		{
			Speed = BoostSpeed;
		}
		HoldRemaining -= Dt;
		if (HoldRemaining <= 0.f)
		{
			HoldRemaining = 0.f;
			bGateRamping = false;
			EaseRemaining = FMath::Max(ExtraCrispyEaseSec, UE_KINDA_SMALL_NUMBER);
		}
	}
	else if (EaseRemaining > 0.f && !bBoosting)
	{
		// Ease from boost speed toward the normal target: TopSpeed, or BrakeDriftSpeed while braking. Never speeds up.
		EaseRemaining = FMath::Max(0.f, EaseRemaining - Dt);
		Speed = FMath::Min(Speed, FMath::Lerp(Normal, BoostSpeed, EaseRemaining / FMath::Max(ExtraCrispyEaseSec, UE_KINDA_SMALL_NUMBER)));
	}
	else
	{
		// Boosting during the ease hands control back to normal acceleration (and may re-enter below).
		EaseRemaining = 0.f;
		const float Target = bBoosting ? BoostSpeed : Normal;
		Speed = FMath::FInterpConstantTo(Speed, Target, Dt, Speed > Target ? BrakeDecel : Accel);
		if (bBoosting && !bForceBoostSpeed && Speed >= ExtraCrispySpeedFraction * BoostSpeed)
		{
			HoldRemaining = ExtraCrispyHoldSec;
		}
	}
	Speed = FMath::Max(Speed, 0.f);

	if ((bBoosting && !bForceBoostSpeed) || bThrustDraining)
	{
		const float Drain = ((bBoosting && !bForceBoostSpeed) ? BoostDrainPerSec : 0.f) + (bThrustDraining ? ThrustDrainPerSec : 0.f);
		BoostMeter = FMath::Max(0.f, BoostMeter - Drain * Dt);
		if (BoostMeter <= 0.f)
		{
			bBoostLocked = true;
		}
	}
	else
	{
		// Refills whenever the ship is not actually boosting, including holding the button while locked out.
		BoostMeter = FMath::Min(1.f, BoostMeter + BoostRefillPerSec * Dt);
	}
	if (bBoostLocked && BoostMeter >= BoostReuseThreshold)
	{
		bBoostLocked = false;
	}
}

void FShipFlightModel::DecideThruster(float Dt, const FShipInput& In, const FVector2D& SteerIn)
{
	const FVector2D Steer = SteerIn.ContainsNaN() ? FVector2D::ZeroVector : SteerIn;
	const bool bPressed = In.bThruster && !bPrevThruster;
	bPrevThruster = In.bThruster;
	bThrusterDownHeld = In.bThrusterDown;
	CooldownLeft = FMath::Max(0.f, CooldownLeft - Dt);
	if (!In.bThruster)
	{
		bThrustUpLatched = false;
	}

	if (bPressed && !bRolling)
	{
		// The stick on the press frame picks the maneuver: left/right = barrel roll; everything else = thrust up while the button is held.
		const float AbsX = FMath::Abs(static_cast<float>(Steer.X));
		const float AbsY = FMath::Abs(static_cast<float>(Steer.Y));
		const bool bSideways = AbsX > ThrusterDirectionThreshold && AbsX > AbsY;
		if (!bSideways)
		{
			bThrustUpLatched = true;
		}
		else if (CooldownLeft <= 0.f)
		{
			if (BoostMeter + UE_KINDA_SMALL_NUMBER >= BarrelRollBoostCost)
			{
				bRolling = true;
				RollDirection = Steer.X < 0.0 ? -1 : 1;
				++RollCount;
				RollTime = 0.f;
				RollSpinDeg = 0.f;
				RollRight = Orientation.GetRightVector();
				BoostMeter = FMath::Max(0.f, BoostMeter - BarrelRollBoostCost);
				if (BoostMeter <= 0.f)
				{
					bBoostLocked = true;
				}
			}
			else
			{
				++RollRefusedCount;
			}
		}
	}

	const bool bAllowed = !bBoostLocked && BoostMeter > 0.f;
	const float Dir = (bThrustUpLatched ? 1.f : 0.f) - (In.bThrusterDown ? 1.f : 0.f);
	ThrustTarget = bAllowed ? Dir * ThrustSpeed : 0.f;
	bThrustDraining = bAllowed && Dir != 0.f;
}

void FShipFlightModel::StepThruster(float Dt, const FShipInput& In, const FVector2D& SteerIn)
{
	// Thrust speed ramps toward the target: in over ThrustRampInSec, out over ThrustEaseOutSec, through zero when the direction flips.
	{
		const float Desired = (ThrustNow * ThrustTarget < 0.f) ? 0.f : ThrustTarget;
		const bool bGrowing = FMath::Abs(Desired) > FMath::Abs(ThrustNow);
		const float Secs = bGrowing ? ThrustRampInSec : ThrustEaseOutSec;
		const float Rate = Secs > UE_KINDA_SMALL_NUMBER ? ThrustSpeed / Secs : 1.0e9f;
		ThrustNow = FMath::FInterpConstantTo(ThrustNow, Desired, Dt, Rate);
	}

	FVector Velocity = FVector::ZeroVector;

	// Barrel roll: a linear spin and an eased slide along the right vector the ship had when the roll began.
	if (bRolling)
	{
		const float Total = FMath::Max(BarrelRollSec, UE_KINDA_SMALL_NUMBER);
		const float T0 = RollTime;
		RollTime = FMath::Min(Total, RollTime + Dt);
		auto Ease = [](float S) { return S * S * (3.f - 2.f * S); };
		const float S0 = T0 / Total;
		const float S1 = RollTime / Total;
		Velocity += RollRight * static_cast<double>(RollDirection) * (BarrelRollDistance * (Ease(S1) - Ease(S0)) / Dt);
		if (RollTime >= Total)
		{
			bRolling = false;
			RollSpinDeg = 0.f;
			CooldownLeft = BarrelRollCooldownSec;
		}
		else
		{
			// Left roll = positive roll angle, like Q. Ease-out cubic: fast start, gentle finish.
			const float Rest = 1.f - S1;
			RollSpinDeg = -static_cast<float>(RollDirection) * 360.f * (1.f - Rest * Rest * Rest);
		}
	}
	Velocity += Orientation.GetUpVector() * static_cast<double>(ThrustNow);
	ManeuverVelocity = Velocity;

	if (RollSpinDeg != 0.f)
	{
		Orientation = Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(static_cast<double>(RollSpinDeg)));
		Orientation.Normalize();
	}
}

EBoostState FShipFlightModel::GetBoostState() const
{
	if (bBoostLocked)
	{
		return BoostMeter > 0.f ? EBoostState::Recharging : EBoostState::Empty;
	}
	return bBoostThrusting ? EBoostState::Draining : EBoostState::Ready;
}

FVector FShipFlightModel::HorizontalRight() const
{
	const FVector Cross = FVector::CrossProduct(FVector::UpVector, GetForward());
	if (Cross.Size() > 1.0e-3)
	{
		return Cross.GetSafeNormal();
	}
	// Nose (nearly) vertical: the horizon-relative right is undefined, so use the ship right flattened onto the horizon.
	const FVector Right = Orientation.GetRightVector();
	const FVector Flat = FVector(Right.X, Right.Y, 0.0).GetSafeNormal();
	return Flat.IsNearlyZero() ? FVector::RightVector : Flat;
}

void FShipFlightModel::StepRollToLevel(float MaxDeg)
{
	const float Roll = GetRollDeg();
	if (!FMath::IsNearlyZero(Roll, 0.0001f))
	{
		const float Delta = FMath::Min(FMath::Abs(Roll), MaxDeg);
		Orientation = Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(static_cast<double>(Delta)) * (Roll > 0.f ? -1.0 : 1.0));
		Orientation.Normalize();
	}
}

void FShipFlightModel::LevelOut(float Dt, bool bLevelRoll)
{
	const float Step = LevelOutRate * Dt;
	if (bLevelRoll)
	{
		StepRollToLevel(Step);
	}
	const float Pitch = GetPitchDeg();
	if (!FMath::IsNearlyZero(Pitch, 0.0001f))
	{
		const FVector Horizontal = HorizontalRight();
		{
			const float Delta = FMath::Min(FMath::Abs(Pitch), Step);
			// Rotating about the right axis by a positive angle lowers the nose; the heading is unchanged.
			Orientation = FQuat(Horizontal, FMath::DegreesToRadians(static_cast<double>(Delta)) * (Pitch > 0.f ? 1.0 : -1.0)) * Orientation;
			Orientation.Normalize();
		}
	}
	if (FMath::IsNearlyZero(GetPitchDeg(), 0.0001f) && FMath::IsNearlyZero(GetRollDeg(), 0.0001f))
	{
		bLevelingOut = false;
	}
}

float FShipFlightModel::GetPitchDeg() const
{
	return FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(GetForward().Z), -1.f, 1.f)));
}

float FShipFlightModel::GetRollDeg() const
{
	const FVector Fwd = GetForward();
	const FVector Horizontal = HorizontalRight();
	const FVector Up = FVector::CrossProduct(Fwd, Horizontal);
	const FVector Right = Orientation.GetRightVector();
	return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(FVector::DotProduct(Right, Up)), static_cast<float>(FVector::DotProduct(Right, Horizontal))));
}

void FShipFlightModel::OnPepperoniRingHit()
{
	BoostMeter = FMath::Min(1.f, BoostMeter + RingMeterBonus);
	if (bBoostLocked && BoostMeter >= BoostReuseThreshold)
	{
		bBoostLocked = false;
	}
	if (HoldRemaining > 0.f)
	{
		HoldRemaining = FMath::Min(ExtraCrispyMaxHoldSec, HoldRemaining + RingHoldExtendSec);
	}
	else
	{
		EaseRemaining = 0.f;
		HoldRemaining = RingHoldSec;
		if (GateSpeedRampSec > UE_KINDA_SMALL_NUMBER && Speed < BoostSpeed)
		{
			bGateRamping = true;
			GateRampTime = 0.f;
			GateRampFrom = Speed;
		}
		else
		{
			Speed = BoostSpeed;
		}
	}
}

void FShipFlightModel::OnHazardHit()
{
	EndExtraCrispy();
	Speed = FMath::Max(Speed * 0.5f, FMath::Min(Speed, MinSpeedAfterHazard));
}

void FShipFlightModel::OnCollisionSpeedLoss(float CruiseFraction)
{
	EndExtraCrispy();
	const float Target = FMath::Max(TopSpeed * FMath::Max(CruiseFraction, 0.f), MinSpeedAfterHazard);
	Speed = FMath::Min(Speed, Target);
}

void FShipFlightModel::AddBoostMeter(float Amount)
{
	if (!(Amount > 0.f)) { return; }
	BoostMeter = FMath::Min(1.f, BoostMeter + Amount);
	if (bBoostLocked && BoostMeter >= BoostReuseThreshold)
	{
		bBoostLocked = false;
	}
}

float FShipFlightModel::GetCameraFOV() const
{
	if (HoldRemaining > 0.f)
	{
		return CameraFOVBoost;
	}
	const float Range = BoostSpeed - TopSpeed;
	const float Alpha = Range > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((Speed - TopSpeed) / Range, 0.f, 1.f) : (Speed >= BoostSpeed ? 1.f : 0.f);
	return FMath::Lerp(CameraFOVCruise, CameraFOVBoost, Alpha);
}

FQuat FShipFlightModel::GetCameraOrientation() const
{
	if (RollSpinDeg == 0.f)
	{
		return Orientation;
	}
	return (Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-static_cast<double>(RollSpinDeg)))).GetNormalized();
}
