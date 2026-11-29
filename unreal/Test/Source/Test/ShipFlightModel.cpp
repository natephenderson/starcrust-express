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
	StepRollMomentum(Dt);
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
	// Exponential catch-up: the angle between velocity and nose shrinks by exp(-Dt / grip time) each frame. The grip is loose during a roll and just after it.
	const double Keep = FMath::Exp(-static_cast<double>(Dt) / GripSec());
	FQuat Rot = FQuat::FindBetweenNormals(VelocityDir, Fwd);
	Rot = FQuat::Slerp(FQuat::Identity, Rot, 1.0 - Keep);
	VelocityDir = Rot.RotateVector(VelocityDir).GetSafeNormal();
	if (VelocityDir.IsNearlyZero())
	{
		VelocityDir = Fwd;
	}
}

float FShipFlightModel::GripSec() const
{
	if (bRolling || RollLooseLeft > 0.f)
	{
		return FMath::Max(RollGripSec, UE_KINDA_SMALL_NUMBER);
	}
	return FMath::Max(VelocityLagSec, UE_KINDA_SMALL_NUMBER);
}

void FShipFlightModel::StepRollMomentum(float Dt)
{
	if (RollLooseLeft > 0.f && !bRolling)
	{
		RollLooseLeft = FMath::Max(0.f, RollLooseLeft - Dt);
	}
	if (!RollVel.IsNearlyZero(0.01))
	{
		const FVector Fwd = GetForward();
		double FwdPart = FVector::DotProduct(RollVel, Fwd);
		FVector Side = RollVel - Fwd * FwdPart;
		// The sideways part bleeds toward the nose.
		const bool bLoose = bRolling || RollLooseLeft > 0.f || VelocityLagSec <= UE_KINDA_SMALL_NUMBER;
		const double Tau = bLoose ? FMath::Max(RollGripSec, UE_KINDA_SMALL_NUMBER) : static_cast<double>(VelocityLagSec);
		Side *= FMath::Exp(-static_cast<double>(Dt) / Tau);
		// The forward part returns to the target speed at the normal accel / brake rate.
		const double Rate = static_cast<double>(FwdPart > 0.0 ? BrakeDecel : Accel) * Dt;
		FwdPart = FwdPart > 0.0 ? FMath::Max(0.0, FwdPart - Rate) : FMath::Min(0.0, FwdPart + Rate);
		RollVel = Side + Fwd * FwdPart;
		if (RollVel.SizeSquared() < 1.0) { RollVel = FVector::ZeroVector; }
	}
	RollVel += PendingImpulse;
	PendingImpulse = FVector::ZeroVector;
}

float FShipFlightModel::GateRampProgress(float T, float Duration)
{
	// Acceleration profile (tuned with the camera kick): a(t) = 0.2 + 0.8 * (t / Rise)^2.5 up to the peak at Rise (0.12 s: the ease-in, no single-frame spike), then
	// (1 - u / L)^1.6 down to zero at the end (the ease-out), so most of the gain lands early and the camera kick builds over a few frames instead of one.
	const double D = Duration;
	if (D <= UE_KINDA_SMALL_NUMBER)
	{
		return 1.f;
	}
	const double C = 0.2, P = 2.5, K = 1.6;
	const double Rise = FMath::Min(0.12, 0.4 * D);
	const double L = D - Rise;
	const double RiseArea = C * Rise + (1.0 - C) * Rise / (P + 1.0);
	const double Total = RiseArea + L / (K + 1.0);
	const double Tc = FMath::Clamp(static_cast<double>(T), 0.0, D);
	double G;
	if (Tc <= Rise)
	{
		G = C * Tc + (1.0 - C) * Rise / (P + 1.0) * FMath::Pow(Tc / Rise, P + 1.0);
	}
	else
	{
		const double U = (Tc - Rise) / L;
		G = RiseArea + L / (K + 1.0) * (1.0 - FMath::Pow(FMath::Max(0.0, 1.0 - U), K + 1.0));
	}
	return static_cast<float>(FMath::Clamp(G / Total, 0.0, 1.0));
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
			Speed = FMath::Lerp(GateRampFrom, BoostSpeed, GateRampProgress(GateRampTime, GateRampDuration));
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
		// The stick on the press frame picks the maneuver: within ThrustConeDeg of straight up / down = thrust, any other direction past the dead zone = barrel roll, a weak stick = nothing.
		const double SX = Steer.X;
		const double SY = Steer.Y;
		const bool bStrong = Steer.Size() >= static_cast<double>(ThrusterDirectionThreshold);
		const double OffVertical = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(SX), FMath::Abs(SY)));
		const bool bVertical = bStrong && OffVertical <= static_cast<double>(ThrustConeDeg);
		const bool bSideways = bStrong && !bVertical;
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
				// Stick X along the ship's right, stick Y along its up (physical up = ship up), up part scaled, normalised, then tilted toward the nose.
				FVector P = Orientation.GetRightVector() * SX + Orientation.GetUpVector() * (SY * static_cast<double>(RollVerticalScale));
				P = P.GetSafeNormal();
				const double Ang = FMath::DegreesToRadians(static_cast<double>(BarrelRollForwardAngleDeg));
				const FVector Dir = (P * FMath::Cos(Ang) + Orientation.GetForwardVector() * FMath::Sin(Ang)).GetSafeNormal();
				PendingImpulse = Dir * static_cast<double>(RollImpulse);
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

	// Barrel roll: only the spin is scripted; the movement is the impulse already in the momentum.
	if (bRolling)
	{
		const float Total = FMath::Max(BarrelRollSec, UE_KINDA_SMALL_NUMBER);
		RollTime = FMath::Min(Total, RollTime + Dt);
		if (RollTime >= Total)
		{
			bRolling = false;
			RollSpinDeg = 0.f;
			CooldownLeft = BarrelRollCooldownSec;
			RollLooseLeft = RollLooseSec;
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
	const double Next = Target + (Delta + Temp) * E;
	double NextRate = (FOVRate - W * Temp) * E;
	// Rate cap: a very short smoothing time still never moves the FOV faster than FOVMaxRateDegPerSec (no single-frame jump).
	const double MaxStep = static_cast<double>(FOVMaxRateDegPerSec) * Dt;
	const double Step = Next - FOVNow;
	if (FOVMaxRateDegPerSec > 0.f && FMath::Abs(Step) > MaxStep)
	{
		FOVNow = static_cast<float>(FOVNow + FMath::Sign(Step) * MaxStep);
		NextRate = FMath::Sign(Step) * static_cast<double>(FOVMaxRateDegPerSec);
	}
	else
	{
		FOVNow = static_cast<float>(Next);
	}
	FOVRate = static_cast<float>(NextRate);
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
