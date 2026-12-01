#include "ShipMeasure.h"

#include "ShipFlightModel.h"

TArray<float> UShipMeasure::Simulate(const TArray<FShipMeasureStep>& Steps, float Dt)
{
	TArray<float> Out;
	if (!(Dt > 0.f)) { return Out; }
	FShipFlightModel M;
	FVector Pos = FVector::ZeroVector;
	double T = 0.0;
	for (const FShipMeasureStep& S : Steps)
	{
		FShipInput In;
		In.Steer = FVector2D(S.SteerX, S.SteerY);
		In.Roll = S.Roll;
		In.bBoost = S.bBoost;
		In.bBrake = S.bBrake;
		In.bSharpTurnLeft = S.bSharpLeft;
		In.bSharpTurnRight = S.bSharpRight;
		In.bThruster = S.bThruster;
		const int32 Frames = FMath::Max(1, FMath::RoundToInt(S.Duration / Dt));
		for (int32 i = 0; i < Frames; ++i)
		{
			M.Step(Dt, In);
			Pos += M.GetVelocity() * static_cast<double>(Dt);
			T += Dt;
			const FVector F = M.GetForward();
			const FVector V = M.GetVelocity();
			Out.Append({ static_cast<float>(T), static_cast<float>(Pos.X), static_cast<float>(Pos.Y), static_cast<float>(Pos.Z),
				static_cast<float>(F.X), static_cast<float>(F.Y), static_cast<float>(F.Z),
				static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z),
				M.GetSpeed(), M.GetBoostMeter(), M.IsBarrelRolling() ? 1.f : 0.f, M.GetPitchDeg() });
		}
	}
	return Out;
}

