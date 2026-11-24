#pragma once

#include "CoreMinimal.h"
#include "ShipFlightModel.h"   // module Test: FShipFlightModel, FShipInput (T-007)

namespace FlightTest
{
	// Fixed 60 Hz step so every test is deterministic.
	constexpr float Dt = 1.f / 60.f;

	// T-043 (code task T-044): the ship auto-accelerates to TopSpeed (5500 cm/s) with no input. Holding Brake slows it to BrakeDriftSpeed (800 cm/s)
	// and never lower. There is no Accelerate input (FShipInput::bAccelerate is gone), so the default input here is simply "hands off".
	// NEW API (T-044): FShipInput::bBrake, bSharpTurnLeft (LB / Q held), bSharpTurnRight (RB / E held).
	inline FShipInput MakeInput(bool bBoost = false, FVector2D Steer = FVector2D::ZeroVector, float Roll = 0.f)
	{
		FShipInput In;
		In.Steer = Steer;
		In.Roll = Roll;
		In.bBoost = bBoost;
		return In;
	}

	// Brake held (L2 / Left Ctrl), nothing else unless given.
	inline FShipInput MakeBrake(bool bBoost = false, FVector2D Steer = FVector2D::ZeroVector, float Roll = 0.f)
	{
		FShipInput In = MakeInput(bBoost, Steer, Roll);
		In.bBrake = true;
		return In;
	}

	// Puts a pawn (or anything with SetDebugInput) in "hands off" mode. Kept so world tests read the same; a pawn with no input cruises at top speed
	// anyway (T-043). Template so this header does not need CrustBucketPawn.h.
	template <class TPawn>
	inline void Fly(TPawn* P)
	{
		if (P) { P->SetDebugInput(MakeInput()); }
	}

	// Hands off: no brake, no boost, no steering. The ship cruises at TopSpeed.
	inline FShipInput Coast() { return MakeInput(); }

	// Runs Seconds of simulated time in Dt frames with a constant input.
	inline void Run(FShipFlightModel& M, float Seconds, const FShipInput& In)
	{
		const int32 Frames = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < Frames; ++i)
		{
			M.Step(Dt, In);
		}
	}

	// Lets the model settle at TopSpeed (no input needed; the meter starts full and stays full).
	inline void Settle(FShipFlightModel& M)
	{
		Run(M, 10.f, MakeInput());
	}

	// Brakes down to the slow drift (BrakeDriftSpeed, 800 cm/s) and lets the ship sit there. Bounded: 5500 to 800 at 4000 cm/s^2 takes 1.2 s, from boost 1.9 s.
	inline void SlowToDrift(FShipFlightModel& M)
	{
		Run(M, 8.f, MakeBrake());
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
