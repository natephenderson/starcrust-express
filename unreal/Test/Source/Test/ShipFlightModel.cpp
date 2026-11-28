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
	// While a thrust is latched, stick Y drives the thrust, not the pitch.
	const double TargetPitch = bThrustUpLatched ? 0.0 : Steer.Y;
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
	if (!bThrustUpLatched && !FMath::IsNearlyZero(Steer.Y))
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
	StepFOV(Dt);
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
			const float S = GateRampDuration > UE_KINDA_SMALL_NUMBER ? FMath::Clamp(GateRampTime / GateRampDuration, 0.f, 1.f) : 1.f;
			Speed = FMath::Lerp(GateRampFrom, BoostSpeed, S * S * (3.f - 2.f * S));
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
	CooldownLeft = FMath::Max(0.f, CooldownLeft - Dt);
	if (!In.bThruster)
	{
		bThrustUpLatched = false;
	}

	if (bPressed && !bRolling)
	{
		// The dominant stick axis on the press frame picks the maneuver: X = barrel roll, Y = thrust (up or down), a neutral or weak stick = nothing.
		const float AbsX = FMath::Abs(static_cast<float>(Steer.X));
		const float AbsY = FMath::Abs(static_cast<float>(Steer.Y));
		const bool bSideways = AbsX > ThrusterDirectionThreshold && AbsX > AbsY;
		const bool bVertical = !bSideways && AbsY > AbsX && AbsY >= ThrusterDirectionThreshold;
		if (bVertical)
		{
			bThrustUpLatched = true;
		}
		else if (bSideways && CooldownLeft <= 0.f)
		{
			if (BoostMeter + UE_KINDA_SMALL_NUMBER >= BarrelRollBoostCost)
			{
				bRolling = true;
				RollDirection = Steer.X < 0.0 ? -1 : 1;
				++RollCount;
				RollTime = 0.f;
				RollSpinDeg = 0.f;
				RollRight = Orientation.GetRightVector();
				const double Ang = FMath::DegreesToRadians(static_cast<double>(BarrelRollForwardAngleDeg));
				RollSlideDir = (RollRight * static_cast<double>(RollDirection) * FMath::Cos(Ang) + Orientation.GetForwardVector() * FMath::Sin(Ang)).GetSafeNormal();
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

	// The thrust direction follows the sign of the stick Y every frame; a stick below the threshold ends it (the latch stays until A is released).
	const float Y = static_cast<float>(Steer.Y);
	ThrustDirNow = (bThrustUpLatched && FMath::Abs(Y) >= ThrusterDirectionThreshold) ? (Y > 0.f ? 1.f : -1.f) : 0.f;
	const bool bAllowed = !bBoostLocked && BoostMeter > 0.f;
	ThrustTarget = bAllowed ? ThrustDirNow * ThrustSpeed : 0.f;
	bThrustDraining = bAllowed && ThrustDirNow != 0.f;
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

	// The carry decays toward the nose like the velocity direction does (VelocityLagSec).
	if (!RollCarry.IsZero())
	{
		RollCarry = VelocityLagSec > UE_KINDA_SMALL_NUMBER ? RollCarry * FMath::Exp(-static_cast<double>(Dt) / VelocityLagSec) : FVector::ZeroVector;
		if (RollCarry.SizeSquared() < 1.0) { RollCarry = FVector::ZeroVector; }
	}

	// Barrel roll: a linear spin and a slide along RollSlideDir: the speed eases in (smoothstep) over RollSlideEaseInSec and then holds its peak.
	if (bRolling)
	{
		const float Total = FMath::Max(BarrelRollSec, UE_KINDA_SMALL_NUMBER);
		const float E = FMath::Clamp(RollSlideEaseInSec, UE_KINDA_SMALL_NUMBER, Total);
		const float Peak = BarrelRollDistance / (Total - 0.5f * E);
		RollSlidePeak = Peak;
		// Distance covered by time T: the integral of the smoothstep ramp, then the hold.
		auto Pos = [&](float T)
		{
			if (T <= E)
			{
				const float S = T / E;
				return Peak * E * (S * S * S - 0.5f * S * S * S * S);
			}
			return Peak * (T - 0.5f * E);
		};
		const float T0 = RollTime;
		RollTime = FMath::Min(Total, RollTime + Dt);
		Velocity += RollSlideDir * static_cast<double>((Pos(RollTime) - Pos(T0)) / Dt);
		if (RollTime >= Total)
		{
			bRolling = false;
			RollSpinDeg = 0.f;
			CooldownLeft = BarrelRollCooldownSec;
			RollCarry = RollSlideDir * static_cast<double>(RollCarryFraction * Peak);
		}
		else
		{
			// Left roll = positive roll angle, like Q. Ease-out cubic: fast start, gentle finish.
			const float Rest = 1.f - RollTime / Total;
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
		const float GapCruise = BoostSpeed - TopSpeed;
		const float GapDrift = BoostSpeed - BrakeDriftSpeed;
		const float Alpha = FMath::Clamp((BoostSpeed - Speed - GapCruise) / FMath::Max(GapDrift - GapCruise, 1.f), 0.f, 1.f);
		const float Duration = FMath::Lerp(GateRampSecMin, GateRampSecMax, Alpha);
		if (Duration > UE_KINDA_SMALL_NUMBER && Speed < BoostSpeed)
		{
			bGateRamping = true;
			GateRampTime = 0.f;
			GateRampFrom = Speed;
			GateRampDuration = Duration;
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

float FShipFlightModel::FOVTarget() const
{
	const float Range = BoostSpeed - TopSpeed;
	const float Alpha = Range > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((Speed - TopSpeed) / Range, 0.f, 1.f) : (Speed >= BoostSpeed ? 1.f : 0.f);
	return FMath::Lerp(CameraFOVCruise, CameraFOVBoost, Alpha);
}

void FShipFlightModel::StepFOV(float Dt)
{
	const float Target = FOVTarget();
	if (!bFOVInit || FOVSmoothSec <= UE_KINDA_SMALL_NUMBER)
	{
		bFOVInit = true;
		FOVNow = Target;
		FOVRate = 0.f;
		return;
	}
	// Exact critically damped step toward a target that is constant over the frame.
	const double W = 2.0 / FOVSmoothSec;
	const double E = FMath::Exp(-W * Dt);
	const double Delta = static_cast<double>(FOVNow) - Target;
	const double Temp = (static_cast<double>(FOVRate) + W * Delta) * Dt;
	FOVNow = static_cast<float>(Target + (Delta + Temp) * E);
	FOVRate = static_cast<float>((FOVRate - W * Temp) * E);
}

float FShipFlightModel::GetCameraFOV() const
{
	return bFOVInit ? FOVNow : FOVTarget();
}

FQuat FShipFlightModel::GetCameraOrientation() const
{
	if (RollSpinDeg == 0.f)
	{
		return Orientation;
	}
	return (Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-static_cast<double>(RollSpinDeg)))).GetNormalized();
}
