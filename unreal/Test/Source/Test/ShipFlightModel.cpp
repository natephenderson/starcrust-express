#include "ShipFlightModel.h"

void FShipFlightModel::Step(float Dt, const FShipInput& In)
{
	if (!(Dt > 0.f))
	{
		return;
	}

	// A barrel roll spins on top of the steered orientation: take the spin off first so steering and auto-level act on the unrolled ship.
	if (RollSpinDeg != 0.f)
	{
		Orientation = Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-static_cast<double>(RollSpinDeg)));
		Orientation.Normalize();
	}

	// Speed and boost meter. Airbrake wins over boost; boost needs meter; ignored boost costs nothing.
	const bool bBoostWanted = In.bBoost && !In.bAirbrake;
	const bool bBoosting = bBoostWanted && !bBoostLocked && BoostMeter > 0.f;
	bBoostThrusting = bBoosting;
	if (In.bAirbrake)
	{
		EndExtraCrispy();
	}
	if (HoldRemaining > 0.f)
	{
		// Extra Crispy hold: boost speed whatever the input; when it runs out the ease-down begins.
		Speed = BoostSpeed;
		HoldRemaining -= Dt;
		if (HoldRemaining <= 0.f)
		{
			HoldRemaining = 0.f;
			EaseRemaining = FMath::Max(ExtraCrispyEaseSec, UE_KINDA_SMALL_NUMBER);
		}
	}
	else if (EaseRemaining > 0.f && !bBoosting)
	{
		EaseRemaining = FMath::Max(0.f, EaseRemaining - Dt);
		Speed = FMath::Lerp(CruiseSpeed, BoostSpeed, EaseRemaining / FMath::Max(ExtraCrispyEaseSec, UE_KINDA_SMALL_NUMBER));
	}
	else
	{
		// Boosting during the ease hands control back to normal acceleration (and may re-enter below).
		EaseRemaining = 0.f;
		const float Target = In.bAirbrake ? AirbrakeSpeed : (bBoosting ? BoostSpeed : CruiseSpeed);
		Speed = FMath::FInterpConstantTo(Speed, Target, Dt, Accel);
		if (bBoosting && Speed >= ExtraCrispySpeedFraction * BoostSpeed)
		{
			HoldRemaining = ExtraCrispyHoldSec;
		}
	}

	if (bBoosting)
	{
		BoostMeter = FMath::Max(0.f, BoostMeter - BoostDrainPerSec * Dt);
		if (BoostMeter <= 0.f)
		{
			bBoostLocked = true;
		}
	}
	else if (!bBoostWanted)
	{
		// Refills only when boost is not being asked for (holding boost on an empty meter stays empty).
		BoostMeter = FMath::Min(1.f, BoostMeter + BoostRefillPerSec * Dt);
	}
	if (bBoostLocked && BoostMeter >= BoostReuseThreshold)
	{
		bBoostLocked = false;
	}

	// Steering: one combined rotation whose angle is <= TurnRate * Dt.
	FVector2D Steer = In.Steer;
	if (!Steer.ContainsNaN())
	{
		const double Len = Steer.Size();
		if (Len > 1.0)
		{
			Steer /= Len;
		}
		const double Mag = FMath::Min(Len, 1.0);
		if (Mag > UE_KINDA_SMALL_NUMBER)
		{
			// Local axes: X forward, Y right, Z up. Yaw right = rotate about +Z; nose up = rotate about -Y.
			const FVector LocalAxis = FVector(0.0, -Steer.Y, Steer.X).GetSafeNormal();
			const double Angle = FMath::DegreesToRadians(static_cast<double>(TurnRate) * Dt) * Mag;
			Orientation = Orientation * FQuat(LocalAxis, Angle);
		}
	}

	const float Roll = FMath::Clamp(In.Roll, -1.f, 1.f);
	if (FMath::Abs(Roll) > UE_KINDA_SMALL_NUMBER)
	{
		Orientation = Orientation * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(static_cast<double>(RollRate) * Dt * Roll));
	}
	Orientation.Normalize();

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
	else if (FMath::IsNearlyZero(Steer.X) && FMath::IsNearlyZero(Steer.Y) && !bRollInput)
	{
		AutoLevel(Dt);
	}

	StepThruster(Dt, In, Steer);
}

void FShipFlightModel::StepThruster(float Dt, const FShipInput& In, const FVector2D& SteerIn)
{
	const FVector2D Steer = SteerIn.ContainsNaN() ? FVector2D::ZeroVector : SteerIn;
	const bool bPressed = In.bThruster && !bPrevThruster;
	bPrevThruster = In.bThruster;
	CooldownLeft = FMath::Max(0.f, CooldownLeft - Dt);
	ThrustCooldownLeft = FMath::Max(0.f, ThrustCooldownLeft - Dt);

	if (bPressed && !bRolling)
	{
		// The stick on the press frame picks the maneuver: left/right = barrel roll, down = nothing, otherwise thrust up.
		const float AbsX = FMath::Abs(static_cast<float>(Steer.X));
		const float AbsY = FMath::Abs(static_cast<float>(Steer.Y));
		const bool bSideways = AbsX > ThrusterDirectionThreshold && AbsX > AbsY;
		const bool bDown = !bSideways && Steer.Y < 0.0 && AbsY > ThrusterDirectionThreshold && AbsY > AbsX;
		if (bSideways)
		{
			if (CooldownLeft <= 0.f)
			{
				bRolling = true;
				RollDirection = Steer.X < 0.0 ? -1 : 1;
				++RollCount;
				RollTime = 0.f;
				RollSpinDeg = 0.f;
				RollRight = Orientation.GetRightVector();
			}
		}
		else if (!bDown && ThrustCooldownLeft <= 0.f)
		{
			bThrusting = true;
			ThrustTime = 0.f;
			ThrustCooldownLeft = ThrustCooldownSec;
		}
	}

	// Thrust up: a burst that starts at the peak and eases out to zero. Holding the button gives nothing more.
	FVector Velocity = FVector::ZeroVector;
	ThrustLevel = 0.f;
	if (bThrusting)
	{
		const float Burst = FMath::Max(ThrustBurstSec, UE_KINDA_SMALL_NUMBER);
		// Speed at the start of this frame, so the first frame is exactly the peak.
		const float Rest = 1.f - ThrustTime / Burst;
		ThrustLevel = Rest * Rest;
		Velocity += Orientation.GetUpVector() * (ThrustBurstPeakSpeed * ThrustLevel);
		ThrustTime += Dt;
		if (ThrustTime >= Burst)
		{
			bThrusting = false;
		}
	}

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

void FShipFlightModel::AutoLevel(float Dt)
{
	// Roll only: pitch holds until the player steers or taps Level Out.
	StepRollToLevel(AutoLevelRate * Dt);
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
		HoldRemaining = ExtraCrispyHoldSec;
		Speed = BoostSpeed;
	}
}

void FShipFlightModel::OnHazardHit()
{
	EndExtraCrispy();
	Speed = FMath::Max(Speed * 0.5f, FMath::Min(Speed, MinSpeedAfterHazard));
}

float FShipFlightModel::GetCameraFOV() const
{
	if (HoldRemaining > 0.f)
	{
		return CameraFOVBoost;
	}
	const float Range = BoostSpeed - CruiseSpeed;
	const float Alpha = Range > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((Speed - CruiseSpeed) / Range, 0.f, 1.f) : (Speed >= BoostSpeed ? 1.f : 0.f);
	return FMath::Lerp(CameraFOVCruise, CameraFOVBoost, Alpha);
}
