#include "ShipFlightModel.h"

void FShipFlightModel::Step(float Dt, const FShipInput& In)
{
	if (!(Dt > 0.f))
	{
		return;
	}

	// Speed and boost meter. Airbrake wins over boost; boost needs meter; ignored boost costs nothing.
	const bool bBoosting = In.bBoost && !In.bAirbrake && BoostMeter > 0.f;
	const float Target = In.bAirbrake ? AirbrakeSpeed : (bBoosting ? BoostSpeed : CruiseSpeed);
	Speed = FMath::FInterpConstantTo(Speed, Target, Dt, Accel);

	if (bBoosting)
	{
		BoostMeter = FMath::Max(0.f, BoostMeter - BoostDrainPerSec * Dt);
	}
	else if (!(In.bBoost && !In.bAirbrake))
	{
		// Refills only when boost is not being asked for (holding boost on an empty meter stays empty).
		BoostMeter = FMath::Min(1.f, BoostMeter + BoostRefillPerSec * Dt);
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
}

void FShipFlightModel::OnHazardHit()
{
	Speed = FMath::Max(Speed * 0.5f, FMath::Min(Speed, MinSpeedAfterHazard));
}

float FShipFlightModel::GetCameraFOV() const
{
	const float Range = BoostSpeed - CruiseSpeed;
	const float Alpha = Range > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((Speed - CruiseSpeed) / Range, 0.f, 1.f) : (Speed >= BoostSpeed ? 1.f : 0.f);
	return FMath::Lerp(CameraFOVCruise, CameraFOVBoost, Alpha);
}
