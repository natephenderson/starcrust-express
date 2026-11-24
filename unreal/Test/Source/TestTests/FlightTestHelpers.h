#pragma once

#include "CoreMinimal.h"
#include "ShipFlightModel.h"   // module Test: FShipFlightModel, FShipInput (T-007)

namespace FlightTest
{
	// Fixed 60 Hz step so every test is deterministic.
	constexpr float Dt = 1.f / 60.f;

	// T-041 (code task T-042): the ship no longer always flies at cruise speed. It only holds TopSpeed (5500 cm/s) while Accelerate is held and
	// autobrakes to a stop otherwise. So the default input here is "flying": Accelerate HELD. Pass bAccelerate = false (or use Coast()) for hands-off.
	inline FShipInput MakeInput(bool bBoost = false, bool bAccelerate = true, FVector2D Steer = FVector2D::ZeroVector, float Roll = 0.f)
	{
		FShipInput In;
		In.Steer = Steer;
		In.Roll = Roll;
		In.bBoost = bBoost;
		In.bAccelerate = bAccelerate;
		return In;
	}

	// Puts a pawn (or anything with SetDebugInput) in "flying" mode: Accelerate held, nothing else. World tests that fly a bare pawn use this,
	// because a pawn with no input autobrakes to a standstill now (T-041). Template so this header does not need CrustBucketPawn.h.
	template <class TPawn>
	inline void Fly(TPawn* P)
	{
		if (P) { P->SetDebugInput(MakeInput()); }
	}

	// Hands off: no Accelerate, no boost, no steering. The ship autobrakes.
	inline FShipInput Coast() { return MakeInput(false, false); }

	// Runs Seconds of simulated time in Dt frames with a constant input.
	inline void Run(FShipFlightModel& M, float Seconds, const FShipInput& In)
	{
		const int32 Frames = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < Frames; ++i)
		{
			M.Step(Dt, In);
		}
	}

	// Lets the model settle at TopSpeed with Accelerate held (the meter starts full and stays full).
	inline void Settle(FShipFlightModel& M)
	{
		Run(M, 10.f, MakeInput());
	}

	// Brakes to a standstill (Accelerate released, no boost) and lets the ship sit there. Bounded: a stop from top speed takes 1.4 s, from boost 2.1 s.
	inline void Stop(FShipFlightModel& M)
	{
		Run(M, 8.f, Coast());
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
