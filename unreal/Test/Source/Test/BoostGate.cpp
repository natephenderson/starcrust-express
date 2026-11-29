#include "BoostGate.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "StyleDriveComponent.h"

void ABoostGate::OnFlownThrough(ACrustBucketPawn* Pawn)
{
	// Round 7: a gate gives a speed ramp (the base class) and no style.
	Super::OnFlownThrough(Pawn);
}

void ABoostGate::InitOnTrack(ATunnelTrack* Track, ETunnelLane InLane, float InDistanceCm, FVector2D InOffsetCm)
{
	Lane = InLane;
	DistanceCm = InDistanceCm;
	if (!Track)
	{
		return;
	}
	const FTunnelFrame F = Track->GetTunnelFrameAt(InDistanceCm);
	const FVector At = Track->GetLanePosition(InLane, InDistanceCm) + F.Right * InOffsetCm.X + F.Up * InOffsetCm.Y;
	SetActorLocationAndRotation(At, FRotationMatrix::MakeFromXZ(F.Forward, F.Up).Rotator());
}
