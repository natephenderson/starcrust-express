#include "BoostGate.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "StyleDriveComponent.h"

void ABoostGate::OnFlownThrough(ACrustBucketPawn* Pawn)
{
	Super::OnFlownThrough(Pawn);
	if (Pawn && Pawn->StyleDrive)
	{
		Pawn->StyleDrive->NotifyGateFlown();
	}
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
