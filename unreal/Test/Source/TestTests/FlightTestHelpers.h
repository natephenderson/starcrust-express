#pragma once

#include "CoreMinimal.h"
#include "ShipFlightModel.h"   // module Test: FShipFlightModel, FShipInput (T-007)

namespace FlightTest
{
	// Fixed 60 Hz step so every test is deterministic.
	constexpr float Dt = 1.f / 60.f;

	// T-043 (code task T-044): the ship auto-accelerates to TopSpeed with no input. Holding Brake slows it to BrakeDriftSpeed and never lower.
	// T-071 (code task T-072, M2 round 2): every speed is doubled (cruise 11000, boost 16500, accel and brake decel 8000, drift 1600 cm/s). Tests read the
	// tunables (M.TopSpeed ...) instead of the numbers wherever they can; the new defaults are pinned once in HighOctaneTests.cpp.
	// T-071 handling: yaw and pitch now ramp (TurnRampSec) and the velocity direction lags the nose (VelocityLagSec); see WeightyHandlingTests.cpp.
	// Tests whose subject is NOT the handling call Snappy(M) (or spawn the pawn with SnappyPawn) to get the old instant response: TurnRampSec <= 0 and
	// VelocityLagSec <= 0 switch the ramp and the lag off. There is no Accelerate input (FShipInput::bAccelerate is gone), so the default input here is simply "hands off".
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

	// Brakes down to the slow drift (BrakeDriftSpeed) and lets the ship sit there. Bounded: cruise to drift at BrakeDecel takes 1.2 s, from boost 1.9 s
	// (T-071: speeds and decel both doubled, so the times are unchanged).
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

	// T-071: the cruise speed the older tests were written for (5500 cm/s). Tests whose timing depends on how far the ship flies (a ring or order 11000 cm away is
	// crossed at 2.0 s, a 55000 cm tunnel has a 10 s par) multiply their distances by CruiseScale() so the same times hold at the doubled speed.
	constexpr float OldCruise = 5500.f;
	inline float CruiseScale() { return FShipFlightModel().TopSpeed / OldCruise; }

	// Old instant handling: no turn ramp and no velocity lag (see the note at the top). For tests about something else that also steer.
	inline void Snappy(FShipFlightModel& M)
	{
		M.TurnRampSec = 0.f;
		M.VelocityLagSec = 0.f;
	}

	// Degrees the nose has turned after Seconds of a held full-stick turn from rest, for a linear rate ramp over RampSec up to RateDegPerSec
	// (constant angular acceleration RateDegPerSec / RampSec, as the T-069 spec describes). RampSec <= 0 is the old instant response.
	inline float RampedTurnDeg(float RateDegPerSec, float RampSec, float Seconds)
	{
		if (RampSec <= 0.f || Seconds >= RampSec) { return RateDegPerSec * (Seconds - FMath::Max(RampSec, 0.f) * 0.5f); }
		return RateDegPerSec * Seconds * Seconds / (2.f * RampSec);
	}

	// Rotation of the nose in degrees over the next MeasureSec, after LeadSec of the same input (so the ramp has finished). Uses the model as it is.
	inline float SteadyTurnRate(FShipFlightModel& M, const FShipInput& In, float LeadSec = 1.2f, float MeasureSec = 0.2f)
	{
		Run(M, LeadSec, In);
		const FVector Before = M.GetForward();
		Run(M, MeasureSec, In);
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(FVector::DotProduct(Before, M.GetForward())), -1.f, 1.f)));
		return Angle / MeasureSec;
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
