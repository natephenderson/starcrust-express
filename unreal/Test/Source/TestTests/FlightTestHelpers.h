#pragma once

#include "CoreMinimal.h"
#include "ShipFlightModel.h"   // module Test: FShipFlightModel, FShipInput (T-007)

namespace FlightTest
{
	// Fixed 60 Hz step so every test is deterministic.
	constexpr float Dt = 1.f / 60.f;

	inline FShipInput MakeInput(bool bBoost = false, bool bAirbrake = false, FVector2D Steer = FVector2D::ZeroVector, float Roll = 0.f)
	{
		FShipInput In;
		In.Steer = Steer;
		In.Roll = Roll;
		In.bBoost = bBoost;
		In.bAirbrake = bAirbrake;
		return In;
	}

	// Runs Seconds of simulated time in Dt frames with a constant input.
	inline void Run(FShipFlightModel& M, float Seconds, const FShipInput& In)
	{
		const int32 Frames = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < Frames; ++i)
		{
			M.Step(Dt, In);
		}
	}

	// Lets the model settle at cruise with no input (also fills the boost meter: 1 / 0.25 = 4 s).
	inline void Settle(FShipFlightModel& M)
	{
		Run(M, 10.f, MakeInput());
	}

	// Holds boost until speed reaches BoostSpeed (bounded), leaving a part-drained meter.
	inline void BoostToMax(FShipFlightModel& M)
	{
		const FShipInput Boost = MakeInput(true);
		for (int32 i = 0; i < 120 && M.GetSpeed() < M.BoostSpeed - 1.f; ++i)
		{
			M.Step(Dt, Boost);
		}
	}

	inline bool IsFiniteVec(const FVector& V)
	{
		return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y) && FMath::IsFinite(V.Z);
	}

	inline float AngleDeg(const FVector& A, const FVector& B)
	{
		const float Cos = FMath::Clamp(static_cast<float>(FVector::DotProduct(A.GetSafeNormal(), B.GetSafeNormal())), -1.f, 1.f);
		return FMath::RadiansToDegrees(FMath::Acos(Cos));
	}
}
