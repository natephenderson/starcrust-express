#include "BoostGate.h"
#include "StarcrustAudio.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "StyleDriveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
	/** SM_BoostGate is 2460 cm across; the gate's opening (RadiusCm 900) is the pepperoni tube's centre line. 0.97 keeps the largest side under 2.7 x RadiusCm. */
	constexpr float RingFit = 0.97f;
}

ABoostGate::ABoostGate()
{
	RadiusCm = 900.f;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RingAsset(TEXT("/Game/Art/M3/SM_BoostGate.SM_BoostGate"));
	RingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RingMesh"));
	RingMesh->SetupAttachment(RootComponent);
	RingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RingMesh->SetCastShadow(false);
	RingMesh->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));   // the ring's axis is the mesh's Y; the gate faces along X
	if (RingAsset.Succeeded()) { RingMesh->SetStaticMesh(RingAsset.Object); }
	// The old cube segments stay as components (the ring base class builds them) but are not shown.
	for (UStaticMeshComponent* Seg : Segments)
	{
		if (Seg) { Seg->SetVisibility(false); }
	}
	FitRing();
}

void ABoostGate::FitRing()
{
	RingMesh->SetRelativeScale3D(FVector(RadiusCm / 900.f * RingFit));
}

void ABoostGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	FitRing();
}

void ABoostGate::UpdateVisuals()
{
	Super::UpdateVisuals();
	if (GateShownState == static_cast<int32>(IsCollected())) { return; }
	GateShownState = static_cast<int32>(IsCollected());
	// A collected gate greys out until it comes back: every slot takes the dim toon instance.
	static const TCHAR* const DimPath = TEXT("/Game/Art/M3/Materials/MI_Gate_Dim.MI_Gate_Dim");
	UMaterialInterface* Dim = IsCollected() ? LoadObject<UMaterialInterface>(nullptr, DimPath, nullptr, LOAD_Quiet | LOAD_NoWarn) : nullptr;
	for (int32 i = 0; i < RingMesh->GetNumMaterials(); ++i)
	{
		RingMesh->SetMaterial(i, Dim);   // null restores the mesh's own slot material
	}
}

void ABoostGate::OnFlownThrough(ACrustBucketPawn* Pawn)
{
	// Round 7: a gate gives a speed ramp (the base class) and no style.
	Super::OnFlownThrough(Pawn);
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_BOOST_GATE")));
}

void ABoostGate::InitOnTrack(ATunnelTrack* Track, ETunnelLane InLane, float InDistanceCm, FVector2D InOffsetCm)
{
	Lane = InLane;
	DistanceCm = InDistanceCm;
	FitRing();
	if (!Track)
	{
		return;
	}
	const FTunnelFrame F = Track->GetTunnelFrameAt(InDistanceCm);
	const FVector At = Track->GetLanePosition(InLane, InDistanceCm) + F.Right * InOffsetCm.X + F.Up * InOffsetCm.Y;
	SetActorLocationAndRotation(At, FRotationMatrix::MakeFromXZ(F.Forward, F.Up).Rotator());
}
