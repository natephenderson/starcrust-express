#include "WarpDriveModel.h"

bool FWarpDriveModel::Start(const FVector& Pos, const FVector& Forward)
{
	if (bWarping)
	{
		return false;
	}
	StartPos = Pos;
	CurrentPos = Pos;
	Dir = Forward;
	Elapsed = 0.f;
	bWarping = true;
	return true;
}

FVector FWarpDriveModel::Step(float Dt)
{
	if (!bWarping)
	{
		return CurrentPos;
	}
	Elapsed += FMath::Max(0.f, Dt);
	if (Elapsed >= WarpDurationSec)
	{
		Elapsed = WarpDurationSec;
		bWarping = false;
		CurrentPos = StartPos + Dir * WarpDistanceCm;
	}
	else
	{
		CurrentPos = StartPos + Dir * (WarpDistanceCm * (Elapsed / WarpDurationSec));
	}
	return CurrentPos;
}

float FWarpDriveModel::GetProgress() const
{
	return WarpDurationSec > 0.f ? FMath::Clamp(Elapsed / WarpDurationSec, 0.f, 1.f) : 1.f;
}
