#include "PepperoniRing.h"
#include "CrustBucketPawn.h"
#include "PlorzodShop.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"

namespace
{
	constexpr int32 SegmentCount = 16;
	constexpr float DesignRadius = 2000.f;
}

APepperoniRing::APepperoniRing()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Blockout = CreateDefaultSubobject<USceneComponent>(TEXT("Blockout"));
	Blockout->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LitMat(TEXT("/Game/Art/M1/MI_RingLit.MI_RingLit"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DimMat(TEXT("/Game/Art/M1/MI_RingDim.MI_RingDim"));
	if (LitMat.Succeeded()) { LitMaterial = LitMat.Object; }
	if (DimMat.Succeeded()) { DimMaterial = DimMat.Object; }

	// A chunky hoop of boxes in the plane the ship flies through (YZ). No collision: a ring is passed through, never bumped.
	const float Tangent = 2.f * PI * DesignRadius / SegmentCount * 1.15f;
	for (int32 i = 0; i < SegmentCount; ++i)
	{
		const float AngleDeg = 360.f * i / SegmentCount;
		const float A = FMath::DegreesToRadians(AngleDeg);
		UStaticMeshComponent* Seg = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Seg%02d"), i));
		Seg->SetupAttachment(Blockout);
		if (Cube.Succeeded()) { Seg->SetStaticMesh(Cube.Object); }
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetCastShadow(false);
		Seg->SetRelativeLocation(FVector(0.f, DesignRadius * FMath::Cos(A), DesignRadius * FMath::Sin(A)));
		Seg->SetRelativeRotation(FRotator(0.f, 0.f, -AngleDeg - 90.f));
		Seg->SetRelativeScale3D(FVector(3.f, Tangent / 100.f, 3.f));
		if (LitMaterial) { Seg->SetMaterial(0, LitMaterial); }
		Segments.Add(Seg);
	}
}

void APepperoniRing::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Blockout->SetRelativeScale3D(FVector(RadiusCm / DesignRadius));
	LastShownState = -1;
	UpdateVisuals();
}

void APepperoniRing::UpdateVisuals()
{
	if (LastShownState == static_cast<int32>(bCollected))
	{
		return;
	}
	LastShownState = static_cast<int32>(bCollected);
	UMaterialInterface* Mat = bCollected ? DimMaterial.Get() : LitMaterial.Get();
	for (UStaticMeshComponent* Seg : Segments)
	{
		if (Mat) { Seg->SetMaterial(0, Mat); }
		// Collected rings shrink a little too, so the dim state reads even without the materials.
		Seg->SetRelativeScale3D(FVector(bCollected ? 1.5f : 3.f, Seg->GetRelativeScale3D().Y, bCollected ? 1.5f : 3.f));
	}
}

void APepperoniRing::OnFlownThrough(ACrustBucketPawn* Pawn)
{
	if (Pawn)
	{
		Pawn->NotifyPepperoniRingHit();
	}
}

void APepperoniRing::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (bCollected)
	{
		CollectedFor += DeltaSeconds;
		if (CollectedFor >= RespawnSec)
		{
			bCollected = false;
			CollectedFor = 0.f;
		}
	}
	UpdateVisuals();

	for (TActorIterator<ACrustBucketPawn> Pawn(World); Pawn; ++Pawn)
	{
		const FVector Now = Pawn->GetActorLocation();
		const FVector* Previous = LastPositions.Find(*Pawn);
		// A ship sliding along the disc plane is not flying through it (rounding in the ring's normal must not count as a crossing).
		const bool bCrossing = Previous && FMath::Abs(FVector::DotProduct((Now - *Previous).GetSafeNormal(), GetActorForwardVector())) > 0.05;
		if (!bCollected && bCrossing && FHatchRing::SegmentPassesThrough(GetActorLocation(), GetActorForwardVector(), RadiusCm, *Previous, Now))
		{
			bCollected = true;
			CollectedFor = 0.f;
			OnFlownThrough(*Pawn);
			UpdateVisuals();
		}
		LastPositions.Add(*Pawn, Now);
	}
}
