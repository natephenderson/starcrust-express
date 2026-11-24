#include "TrafficObject.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

namespace
{
	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const CylinderPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const ConePath = TEXT("/Engine/BasicShapes/Cone.Cone");
	// Made by Scripts/build_t2_tunnel_greybox.py. Without them the shapes show the default material.
	const TCHAR* const ColourMatPath = TEXT("/Game/Art/T2/M_TrafficColour.M_TrafficColour");
	const TCHAR* const StripeMatPath = TEXT("/Game/Art/T2/M_TrafficStripe.M_TrafficStripe");

	template <class T>
	T* LoadQuietly(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path, nullptr, LOAD_Quiet | LOAD_NoWarn);
	}
}

ATrafficObject::ATrafficObject()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

FVector2D ATrafficObject::GetDriftOffsetCm() const
{
	if (DriftAmplitudeCm <= 0.f || DriftPeriodSec <= KINDA_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}
	const FVector2D Dir = DriftDir.GetSafeNormal();
	return Dir * (FMath::Sin(2.f * PI * Age / DriftPeriodSec) * DriftAmplitudeCm);
}

void ATrafficObject::InitOnTrack(ATunnelTrack* InTrack, ETrafficType InType, ETunnelLane InLane, float InDistanceCm, float InSpeedCmPerSec,
	float InDriftAmplitudeCm, float InDriftPeriodSec, FVector2D InDriftDir)
{
	Track = InTrack;
	Type = InType;
	Lane = InLane;
	Spec = FTrafficSpec::For(InType);
	bAvoidOnly = Spec.bAvoidOnly;
	DistanceCm = InDistanceCm;
	SpeedCmPerSec = InSpeedCmPerSec;
	DriftAmplitudeCm = InDriftAmplitudeCm;
	DriftPeriodSec = InDriftPeriodSec;
	DriftDir = InDriftDir;
	Age = 0.f;
	InitFrame = GFrameCounter;
	Overlapping.Reset();
	BuildLook();
	PlaceOnTrack();
}

void ATrafficObject::PlaceOnTrack()
{
	if (!Track)
	{
		return;
	}
	const FTunnelFrame F = Track->GetTunnelFrameAt(DistanceCm);
	const FVector2D Offset = Track->GetLaneOffsetCm(Lane, DistanceCm) + GetDriftOffsetCm();
	const FVector At = F.Center + F.Right * Offset.X + F.Up * Offset.Y;
	const FVector Facing = SpeedCmPerSec < 0.f ? -F.Forward : F.Forward;
	SetActorLocationAndRotation(At, FRotationMatrix::MakeFromXZ(Facing, F.Up).Rotator());
}

void ATrafficObject::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World || !Track)
	{
		return;
	}
	if (InitFrame != GFrameCounter)
	{
		Age += DeltaSeconds;
		DistanceCm += SpeedCmPerSec * DeltaSeconds;
		PlaceOnTrack();
	}

	// Sphere distance, no physics. One event per overlap episode per ship.
	for (TActorIterator<ACrustBucketPawn> It(World); It; ++It)
	{
		ACrustBucketPawn* Pawn = *It;
		const TWeakObjectPtr<ACrustBucketPawn> Key(Pawn);
		const bool bTouching = FVector::Dist(GetActorLocation(), Pawn->GetActorLocation()) < Spec.RadiusCm + Pawn->GetShipRadius();
		if (!bTouching)
		{
			Overlapping.Remove(Key);
			continue;
		}
		if (!Overlapping.Contains(Key))
		{
			Overlapping.Add(Key);
			FTrafficCollisionEvent E;
			E.Type = Type;
			E.HullDamage = Spec.HullDamage;
			E.bCivilianHit = Spec.bCivilian;
			E.Object = this;
			E.Pawn = Pawn;
			OnPlayerCollision.Broadcast(E);
			Pawn->ApplyHullDamage(Spec.HullDamage);
		}
	}
}

// ------------------------------------------------------------------------------------------------ greybox look

void ATrafficObject::AddPart(const TCHAR* MeshPath, const FVector& Offset, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour, bool bStripes)
{
	UStaticMesh* Mesh = LoadQuietly<UStaticMesh>(MeshPath);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetupAttachment(Root);
	C->SetRelativeLocation(Offset);
	C->SetRelativeRotation(Rot);
	C->SetRelativeScale3D(Scale);
	if (UMaterialInterface* Base = LoadQuietly<UMaterialInterface>(bStripes ? StripeMatPath : ColourMatPath))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			if (!bStripes) { MID->SetVectorParameterValue(TEXT("Color"), Colour); }
			C->SetMaterial(0, MID);
		}
	}
	C->RegisterComponent();
	Parts.Add(C);
}

void ATrafficObject::BuildLook()
{
	for (UStaticMeshComponent* P : Parts)
	{
		if (P) { P->DestroyComponent(); }
	}
	Parts.Reset();

	const float R = Spec.RadiusCm;
	const float U = R / 100.f;   // a basic shape is 100 cm; scale 1 * U is a sphere of diameter R
	switch (Type)
	{
	case ETrafficType::SmallDebris:   // a tumbling crate
		AddPart(CubePath, FVector::ZeroVector, FVector(1.2f * U), FRotator(25.f, 40.f, 15.f), FLinearColor(0.75f, 0.5f, 0.2f), false);
		AddPart(CubePath, FVector(0, 0, 0), FVector(0.5f * U, 1.4f * U, 0.5f * U), FRotator(25.f, 40.f, 15.f), FLinearColor(0.35f, 0.25f, 0.12f), false);
		break;
	case ETrafficType::Civilian:      // teal commuter pod: bubble body, tail fin, nose lamp
		AddPart(SpherePath, FVector::ZeroVector, FVector(1.9f * U, 1.1f * U, 0.9f * U), FRotator::ZeroRotator, FLinearColor(0.1f, 0.85f, 0.7f), false);
		AddPart(CubePath, FVector(-0.8f * R, 0, 0.45f * R), FVector(0.4f * U, 0.1f * U, 0.7f * U), FRotator::ZeroRotator, FLinearColor(1.f, 0.55f, 0.1f), false);
		AddPart(SpherePath, FVector(0.35f * R, 0, 0.3f * R), FVector(0.8f * U, 0.6f * U, 0.5f * U), FRotator::ZeroRotator, FLinearColor(0.7f, 0.95f, 1.f), false);
		break;
	case ETrafficType::MediumAsteroid:
		AddPart(SpherePath, FVector::ZeroVector, FVector(1.7f * U, 1.5f * U, 1.3f * U), FRotator(10.f, 30.f, 0.f), FLinearColor(0.45f, 0.36f, 0.32f), false);
		AddPart(SpherePath, FVector(0.5f * R, 0.3f * R, 0.3f * R), FVector(0.8f * U), FRotator::ZeroRotator, FLinearColor(0.35f, 0.28f, 0.26f), false);
		break;
	case ETrafficType::Cargo:         // orange hauler: long barrel with green and purple crates strapped on
		AddPart(CylinderPath, FVector::ZeroVector, FVector(1.1f * U, 1.1f * U, 0.9f * U), FRotator(90.f, 0.f, 0.f), FLinearColor(1.f, 0.6f, 0.1f), false);
		AddPart(CubePath, FVector(-0.1f * R, 0, 0.7f * R), FVector(0.9f * U, 0.8f * U, 0.4f * U), FRotator::ZeroRotator, FLinearColor(0.5f, 0.8f, 0.3f), false);
		AddPart(CubePath, FVector(0.3f * R, 0, -0.7f * R), FVector(0.6f * U, 0.7f * U, 0.4f * U), FRotator::ZeroRotator, FLinearColor(0.6f, 0.35f, 0.8f), false);
		AddPart(CubePath, FVector(-0.85f * R, 0, 0.2f * R), FVector(0.3f * U, 1.8f * U, 0.1f * U), FRotator::ZeroRotator, FLinearColor(0.85f, 0.6f, 0.2f), false);
		break;
	case ETrafficType::LargeAsteroid: // striped: red and white
		AddPart(SpherePath, FVector::ZeroVector, FVector(1.9f * U, 1.7f * U, 1.6f * U), FRotator(10.f, 30.f, 0.f), FLinearColor::White, true);
		break;
	case ETrafficType::StarCruiser:   // a huge saucer with a striped belt and a dome
		AddPart(SpherePath, FVector::ZeroVector, FVector(1.9f * U, 1.9f * U, 0.5f * U), FRotator::ZeroRotator, FLinearColor(0.7f, 0.6f, 0.95f), false);
		AddPart(CylinderPath, FVector::ZeroVector, FVector(1.95f * U, 1.95f * U, 0.18f * U), FRotator::ZeroRotator, FLinearColor::White, true);
		AddPart(SpherePath, FVector(0, 0, 0.3f * R), FVector(0.8f * U, 0.8f * U, 0.5f * U), FRotator::ZeroRotator, FLinearColor(0.85f, 0.95f, 1.f), false);
		break;
	case ETrafficType::Enforcer:      // a dark wedge with stripes
		AddPart(ConePath, FVector::ZeroVector, FVector(1.0f * U, 1.0f * U, 1.9f * U), FRotator(-90.f, 0.f, 0.f), FLinearColor(0.15f, 0.2f, 0.45f), false);
		AddPart(CubePath, FVector(-0.4f * R, 0, 0), FVector(0.4f * U, 1.8f * U, 0.2f * U), FRotator::ZeroRotator, FLinearColor::White, true);
		break;
	}
}
