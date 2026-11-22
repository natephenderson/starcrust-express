#include "PlorzodShop.h"
#include "OrderDirector.h"
#include "CrustBucketPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"

namespace
{
	constexpr int32 RingSegmentCount = 16;
	constexpr float DesignRadius = 2000.f; // the blockout is built for this radius and scaled
}

bool FHatchRing::SegmentPassesThrough(const FVector& Center, const FVector& Normal, float RadiusCm, const FVector& From, const FVector& To)
{
	const FVector N = Normal.GetSafeNormal();
	if (N.IsNearlyZero())
	{
		return false;
	}
	const double D0 = (From - Center) | N;
	const double D1 = (To - Center) | N;
	if (D0 == D1)
	{
		return false; // zero-length or parallel to the plane
	}
	if ((D0 > 0.0 && D1 > 0.0) || (D0 < 0.0 && D1 < 0.0))
	{
		return false; // never reaches the plane
	}
	const double T = D0 / (D0 - D1);
	const FVector Hit = From + (To - From) * T;
	return FVector::Dist(Hit, Center) <= RadiusCm;
}

APlorzodShop::APlorzodShop()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Blockout = CreateDefaultSubobject<USceneComponent>(TEXT("Blockout"));
	Blockout->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FrameMat(TEXT("/Game/Art/M1/MI_ShopFrame.MI_ShopFrame"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LitMat(TEXT("/Game/Art/M1/MI_ShopLit.MI_ShopLit"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DimMat(TEXT("/Game/Art/M1/MI_ShopDim.MI_ShopDim"));
	if (LitMat.Succeeded()) { LitMaterial = LitMat.Object; }
	if (DimMat.Succeeded()) { DimMaterial = DimMat.Object; }

	auto MakeBox = [&](const TCHAR* Name, const FVector& Loc, const FVector& SizeCm, bool bSolid)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Blockout);
		if (Cube.Succeeded()) { C->SetStaticMesh(Cube.Object); }
		C->SetRelativeLocation(Loc);
		C->SetRelativeScale3D(SizeCm / 100.f);
		if (bSolid)
		{
			C->SetCollisionProfileName(TEXT("BlockAll"));
			if (FrameMat.Succeeded()) { C->SetMaterial(0, FrameMat.Object); }
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		return C;
	};

	// Wall frame: a square opening 1.65x the ring radius each way (a ship 30 m off the centre still clears it), then wall around it.
	// Missing the ring wide and bumping the wall is an ordinary hazard.
	const float Hole = DesignRadius * 1.65f;
	const float Outer = DesignRadius * 3.f;
	const float Thick = 1500.f;
	const float Band = Outer - Hole;
	MakeBox(TEXT("WallTop"), FVector(0.f, 0.f, (Outer + Hole) * 0.5f), FVector(Thick, Outer * 2.f, Band), true);
	MakeBox(TEXT("WallBottom"), FVector(0.f, 0.f, -(Outer + Hole) * 0.5f), FVector(Thick, Outer * 2.f, Band), true);
	MakeBox(TEXT("WallLeft"), FVector(0.f, -(Outer + Hole) * 0.5f, 0.f), FVector(Thick, Band, Hole * 2.f), true);
	MakeBox(TEXT("WallRight"), FVector(0.f, (Outer + Hole) * 0.5f, 0.f), FVector(Thick, Band, Hole * 2.f), true);

	// Hatch ring: segments around the circle in the plane the ship flies through (YZ).
	const float Tangent = 2.f * PI * DesignRadius / RingSegmentCount * 1.15f;
	for (int32 i = 0; i < RingSegmentCount; ++i)
	{
		const float AngleDeg = 360.f * i / RingSegmentCount;
		const float A = FMath::DegreesToRadians(AngleDeg);
		UStaticMeshComponent* Seg = MakeBox(*FString::Printf(TEXT("Ring%02d"), i), FVector(Thick * 0.5f, DesignRadius * FMath::Cos(A), DesignRadius * FMath::Sin(A)), FVector(400.f, Tangent, 300.f), false);
		Seg->SetRelativeRotation(FRotator(0.f, 0.f, -AngleDeg - 90.f));
		RingSegments.Add(Seg);
	}

	// Beacon: a tall pillar of light above the frame, visible across the zone. Lit only for the assigned shop.
	Beacon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beacon"));
	Beacon->SetupAttachment(Blockout);
	if (Cylinder.Succeeded()) { Beacon->SetStaticMesh(Cylinder.Object); }
	Beacon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beacon->SetCastShadow(false);
	Beacon->SetRelativeLocation(FVector(0.f, 0.f, Outer + 15000.f));
	Beacon->SetRelativeScale3D(FVector(10.f, 10.f, 300.f)); // 10 m wide, 300 m tall
	if (LitMat.Succeeded()) { Beacon->SetMaterial(0, LitMat.Object); }

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(Blockout);
	BeaconLight->SetRelativeLocation(FVector(-3000.f, 0.f, 0.f));
	BeaconLight->SetIntensity(0.f);
	BeaconLight->SetAttenuationRadius(20000.f);
	BeaconLight->SetLightColor(FLinearColor(1.f, 0.8f, 0.25f));
	BeaconLight->SetCastShadows(false);
}

void APlorzodShop::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Blockout->SetRelativeScale3D(FVector(HatchRadiusCm / DesignRadius));
	UpdateVisuals(false);
	LastLitState = -1;
}

void APlorzodShop::UpdateVisuals(bool bLit)
{
	Beacon->SetVisibility(bLit);
	BeaconLight->SetIntensity(bLit ? 300000.f : 0.f);
	UMaterialInterface* RingMat = bLit ? LitMaterial.Get() : DimMaterial.Get();
	if (RingMat)
	{
		for (UStaticMeshComponent* Seg : RingSegments)
		{
			Seg->SetMaterial(0, RingMat);
		}
	}
}

bool APlorzodShop::IsBeaconLit() const
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AOrderDirector> It(World); It; ++It)
		{
			const FOrderFlow& Flow = It->GetFlow();
			return Flow.GetState() == EOrderState::Called && !ShopId.IsNone() && Flow.GetTargetId() == ShopId;
		}
	}
	return false;
}

void APlorzodShop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const bool bLit = IsBeaconLit();
	if (LastLitState != static_cast<int32>(bLit))
	{
		LastLitState = static_cast<int32>(bLit);
		UpdateVisuals(bLit);
	}

	// Watch every ship (not a PlayerController: test worlds have none) and report each pass through the hatch.
	for (TActorIterator<ACrustBucketPawn> Pawn(World); Pawn; ++Pawn)
	{
		const FVector Now = Pawn->GetActorLocation();
		const FVector* Previous = LastPositions.Find(*Pawn);
		if (Previous && FHatchRing::SegmentPassesThrough(GetActorLocation(), GetActorForwardVector(), HatchRadiusCm, *Previous, Now))
		{
			for (TActorIterator<AOrderDirector> Dir(World); Dir; ++Dir)
			{
				Dir->NotifyHatchPassed(ShopId);
			}
		}
		LastPositions.Add(*Pawn, Now);
	}
}
