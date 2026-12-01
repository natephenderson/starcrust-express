#include "TrafficObject.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "ScrapChunk.h"
#include "CargoCloud.h"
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
	// T-119: the imported meshes (Scripts/import_art.py).
	const TCHAR* const ArtDir = TEXT("/Game/Art/M3/");
	constexpr int32 OutlineStencil = 1;
	// T-112: the avoid-only hazard marking, in the house palette (yellow and black), and the beacon flash.
	const FLinearColor HazardYellow(1.f, 0.62f, 0.02f);
	const FLinearColor HazardBlack(0.012f, 0.01f, 0.015f);
	constexpr float BeaconPeriodSec = 0.8f;   // one flash per 0.8 s
	constexpr float BeaconPeakStrength = 6.f;   // custom depth stencil of every vehicle: the outline post-process draws round it
	// Made by Scripts/build_t2_tunnel_greybox.py. Without them the shapes show the default material.
	const TCHAR* const ColourMatPath = TEXT("/Game/Art/T2/M_TrafficColour.M_TrafficColour");
	const TCHAR* const CelMatPath = TEXT("/Game/Art/CrustBucket/Materials/M_Cel.M_Cel");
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
	// T-143: cull distances (cm; scaled by r.ViewDistanceScale): small clutter goes first, big rocks stay longest.
	const float CullCm = InType == ETrafficType::SmallDebris ? 60000.f : (InType == ETrafficType::LargeAsteroid || InType == ETrafficType::StarCruiser ? 200000.f : 120000.f);
	TArray<UStaticMeshComponent*> Meshes;
	GetComponents<UStaticMeshComponent>(Meshes);
	for (UStaticMeshComponent* M : Meshes) { M->SetCullDistance(CullCm); }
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

	if (bDestroyed)
	{
		TickPop(DeltaSeconds);
		return;
	}

	TickBeacon();
	TickPlayerCollision();
}

void ATrafficObject::TickBeacon()
{
	if (BeaconMats.Num() == 0) { return; }
	// A hard on / off flash with a short fade at each edge; the housing never goes fully dark.
	const float S = FMath::Sin(2.f * PI * Age / BeaconPeriodSec);
	const float Lit = FMath::Clamp(S * 4.f + 0.5f, 0.f, 1.f);
	for (UMaterialInstanceDynamic* M : BeaconMats)
	{
		if (!M) { continue; }
		M->SetScalarParameterValue(TEXT("EmissiveStrength"), BeaconPeakStrength * Lit);
		M->SetVectorParameterValue(TEXT("BaseColor"), HazardYellow * (0.25f + 0.75f * Lit));
	}
}

void ATrafficObject::SetupBeacon(UStaticMeshComponent* Comp, int32 Slot)
{
	if (!Comp) { return; }
	UMaterialInterface* Src = Comp->GetMaterial(Slot);
	if (!Src) { Src = LoadQuietly<UMaterialInterface>(CelMatPath); }
	if (!Src) { return; }
	if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Src, this))
	{
		MID->SetVectorParameterValue(TEXT("EmissiveColor"), HazardYellow);
		MID->SetVectorParameterValue(TEXT("BaseColor"), HazardYellow);
		MID->SetScalarParameterValue(TEXT("EmissiveStrength"), BeaconPeakStrength);
		Comp->SetMaterial(Slot, MID);
		BeaconMats.Add(MID);
	}
}

UStaticMeshComponent* ATrafficObject::AddColourPart(const TCHAR* Name, const TCHAR* MeshPath, const FVector& Offset, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, Name);
	C->SetStaticMesh(LoadQuietly<UStaticMesh>(MeshPath));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetupAttachment(Root);
	C->SetRelativeLocation(Offset);
	C->SetRelativeRotation(Rot);
	C->SetRelativeScale3D(Scale);
	if (UMaterialInterface* Base = LoadQuietly<UMaterialInterface>(ColourMatPath))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Colour);
			C->SetMaterial(0, MID);
		}
	}
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}

void ATrafficObject::TickPlayerCollision()
{
	UWorld* World = GetWorld();
	if (!World) { return; }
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
			Pawn->NotifyTrafficSpeedLoss(Spec.CollisionSpeedFraction);
			// A collision costs style (and breaks the chain), unless the ship phases through (a Warp jump).
			if (!Pawn->IsPhasing() && Pawn->StyleDrive) { Pawn->StyleDrive->NotifyCollision(); }
			if (Spec.bCivilian && !Pawn->IsPhasing()) { Pawn->NotifyCivilianHit(); }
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

UStaticMeshComponent* ATrafficObject::AddMeshPart(const TCHAR* MeshName, const FVector& Offset, float Scale, bool bOutline)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(LoadQuietly<UStaticMesh>(*FString::Printf(TEXT("%s%s.%s"), ArtDir, MeshName, MeshName)));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetupAttachment(Root);
	C->SetRelativeLocation(Offset);
	C->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	C->SetRelativeScale3D(FVector(Scale));
	if (bOutline)
	{
		C->SetRenderCustomDepth(true);
		C->SetCustomDepthStencilValue(OutlineStencil);
	}
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}

void ATrafficObject::BuildLook()
{
	for (UStaticMeshComponent* P : Parts)
	{
		if (P) { P->DestroyComponent(); }
	}
	Parts.Reset();
	BeaconMats.Reset();

	const float R = Spec.RadiusCm;
	const float U = R / 100.f;   // a basic shape is 100 cm; scale 1 * U is a sphere of diameter R
	switch (Type)
	{
	case ETrafficType::SmallDebris:   // a tumbling crate (the cargo ship's crate mesh, 1.58 m)
		AddMeshPart(TEXT("SM_Cargo_Crate"), FVector::ZeroVector, 1.2f * R / 158.f, false)->SetRelativeRotation(FRotator(25.f, 40.f, 15.f));
		break;
	case ETrafficType::Civilian:      // the teal egg pod (7 m)
		AddMeshPart(TEXT("SM_Civilian"));
		break;
	case ETrafficType::MediumAsteroid:
		AddPart(SpherePath, FVector::ZeroVector, FVector(1.7f * U, 1.5f * U, 1.3f * U), FRotator(10.f, 30.f, 0.f), FLinearColor(0.45f, 0.36f, 0.32f), false);
		AddPart(SpherePath, FVector(0.5f * R, 0.3f * R, 0.3f * R), FVector(0.8f * U), FRotator::ZeroRotator, FLinearColor(0.35f, 0.28f, 0.26f), false);
		break;
	case ETrafficType::Cargo:         // the hover hauler: cab and bed, the crate stack (pod) and the tarp lid share the hull's origin
		AddMeshPart(TEXT("SM_Cargo_Hull"));
		AddMeshPart(TEXT("SM_Cargo_Pod"));
		AddMeshPart(TEXT("SM_Cargo_PodLid"));
		break;
	case ETrafficType::LargeAsteroid: // T-112: hazard yellow with three black chevron bands round it and a flashing yellow beacon on top
	{
		AddColourPart(TEXT("Body"), SpherePath, FVector::ZeroVector, FVector(1.9f * U, 1.7f * U, 1.6f * U), FRotator(10.f, 30.f, 0.f), HazardYellow);
		for (int32 i = 0; i < 3; ++i)   // thin black discs, each tilted differently: bands that cut the yellow like hazard stripes
		{
			AddColourPart(*FString::Printf(TEXT("ChevronBand%d"), i), SpherePath, FVector((i - 1) * 0.5f * R, 0.f, 0.f),
				FVector(0.34f * U, 2.0f * U, 1.75f * U), FRotator(0.f, 0.f, (i - 1) * 28.f), HazardBlack);
		}
		UStaticMeshComponent* Lamp = AddColourPart(TEXT("Beacon"), SpherePath, FVector(0.f, 0.f, 0.95f * R), FVector(0.4f * U), FRotator::ZeroRotator, HazardYellow);
		if (UMaterialInterface* Cel = LoadQuietly<UMaterialInterface>(CelMatPath)) { Lamp->SetMaterial(0, Cel); }
		SetupBeacon(Lamp, 0);
		break;
	}
	case ETrafficType::StarCruiser:   // the star cruiser: tiers, hazard chevron rim, the amber beacon on the spire (slot M_Star_Beacon)
	{
		UStaticMeshComponent* Hull = AddMeshPart(TEXT("SM_StarCruiser"));
		const TArray<FName> Slots = Hull->GetMaterialSlotNames();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (Slots[i].ToString().Contains(TEXT("Beacon"))) { SetupBeacon(Hull, i); }   // the M_Star_Beacon slot flashes
		}
		break;
	}
	case ETrafficType::Enforcer:      // a parked / patrol Enforcer cruiser (the chasing ones are AEnforcerShip), drawn at the same 1.7 scale
		AddMeshPart(TEXT("SM_Enforcer_Cruiser"), FVector::ZeroVector, 1.7f);
		break;
	}
}

// ------------------------------------------------------------------------------------------------ laser

bool ATrafficObject::ApplyLaserHit()
{
	if (bDestroyed || IsIndestructible())
	{
		return false;
	}
	++LaserHitsTaken;
	if (LaserHitsTaken < Spec.Toughness)
	{
		return false;
	}
	bDestroyed = true;
	Overlapping.Reset();
	SetActorEnableCollision(false);
	StartPop();
	SetLifeSpan(PopLifeSec);
	// Round 7: every destruction drops scrap at the wreck; a cargo ship also spills its cloud (it no longer charges style).
	AScrapChunk::Spill(GetWorld(), GetActorLocation(), GetScrapValue());
	if (Type == ETrafficType::Cargo)
	{
		if (UWorld* W = GetWorld()) { W->SpawnActor<ACargoCloud>(ACargoCloud::StaticClass(), GetActorLocation(), FRotator::ZeroRotator); }
	}
	return true;
}

void ATrafficObject::StartPop()
{
	// The shapes vanish in a burst of coloured chunks. Ships also launch a small escape pod: everybody got out.
	for (UStaticMeshComponent* P : Parts)
	{
		if (P) { P->SetVisibility(false); }
	}
	UStaticMesh* Sphere = LoadQuietly<UStaticMesh>(SpherePath);
	UStaticMesh* Cube = LoadQuietly<UStaticMesh>(CubePath);
	UMaterialInterface* Base = LoadQuietly<UMaterialInterface>(ColourMatPath);
	const float U = Spec.RadiusCm / 100.f;
	FLinearColor Palette[4];
	switch (Type)
	{
	case ETrafficType::Civilian: Palette[0] = FLinearColor(0.1f, 0.85f, 0.7f); Palette[1] = FLinearColor(1.f, 0.55f, 0.1f); Palette[2] = FLinearColor(0.7f, 0.95f, 1.f); Palette[3] = FLinearColor(1.f, 0.9f, 0.2f); break;
	case ETrafficType::Cargo: Palette[0] = FLinearColor(1.f, 0.6f, 0.1f); Palette[1] = FLinearColor(0.5f, 0.8f, 0.3f); Palette[2] = FLinearColor(0.6f, 0.35f, 0.8f); Palette[3] = FLinearColor(0.85f, 0.6f, 0.2f); break;
	case ETrafficType::MediumAsteroid: Palette[0] = FLinearColor(0.45f, 0.36f, 0.32f); Palette[1] = FLinearColor(0.35f, 0.28f, 0.26f); Palette[2] = FLinearColor(0.6f, 0.5f, 0.45f); Palette[3] = FLinearColor(0.3f, 0.25f, 0.25f); break;
	case ETrafficType::Enforcer: Palette[0] = FLinearColor(0.9f, 0.04f, 0.06f); Palette[1] = FLinearColor(0.95f, 0.95f, 0.95f); Palette[2] = FLinearColor(1.f, 0.6f, 0.1f); Palette[3] = FLinearColor(0.1f, 0.3f, 1.f); break;
	default: Palette[0] = FLinearColor(0.75f, 0.5f, 0.2f); Palette[1] = FLinearColor(0.35f, 0.25f, 0.12f); Palette[2] = FLinearColor(0.9f, 0.7f, 0.4f); Palette[3] = FLinearColor(0.5f, 0.4f, 0.3f); break;
	}
	const bool bShip = Spec.bCivilian;
	FRandomStream Rng(static_cast<int32>(GetUniqueID()));
	// An Enforcer goes up in a much bigger burst: more and larger chunks, flying faster, in its red, white and light-bar colours.
	const bool bEnforcer = Type == ETrafficType::Enforcer;
	const int32 Count = bEnforcer ? 16 : (bShip ? 6 : 5);
	const float BurstScale = bEnforcer ? 1.8f : 1.f;
	// Index 0 is a bright flash; 1..Count chunks; for ships one more: the escape pod.
	for (int32 i = 0; i <= Count + (bShip ? 1 : 0); ++i)
	{
		const bool bFlash = i == 0;
		const bool bPod = bShip && i == Count + 1;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh((bFlash || bPod || (i % 2 == 0)) ? Sphere : Cube);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(Root);
		const float Size = (bFlash ? 0.8f * U : (bPod ? 0.45f * U : Rng.FRandRange(0.25f, 0.55f) * U)) * BurstScale;
		C->SetRelativeScale3D(FVector(Size));
		if (Base)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
			{
				MID->SetVectorParameterValue(TEXT("Color"), bFlash ? FLinearColor(1.f, 0.95f, 0.6f) : (bPod ? FLinearColor(0.9f, 0.95f, 1.f) : Palette[i % 4]));
				C->SetMaterial(0, MID);
			}
		}
		C->RegisterComponent();
		PopParts.Add(C);
		FVector Vel = bFlash ? FVector::ZeroVector : Rng.VRand() * Rng.FRandRange(500.f, 1400.f) * BurstScale;
		if (bPod) { Vel = FVector(0.f, 0.f, 1.f) * 1700.f + FVector(0.f, Rng.FRandRange(-1.f, 1.f), 0.f) * 700.f; }
		PopVelocity.Add(Vel);
	}
	// T-119: a cargo ship throws what it carried: the crate, the duck, the gnome and the rug fly out of the bed (the pod and the lid are hidden with the hull).
	if (Type == ETrafficType::Cargo)
	{
		static const TCHAR* const Pieces[] = { TEXT("SM_Cargo_Crate"), TEXT("SM_Cargo_Duck"), TEXT("SM_Cargo_Gnome"), TEXT("SM_Cargo_Rug") };
		for (int32 k = 0; k < UE_ARRAY_COUNT(Pieces); ++k)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(LoadQuietly<UStaticMesh>(*FString::Printf(TEXT("%s%s.%s"), ArtDir, Pieces[k], Pieces[k])));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetupAttachment(Root);
			C->SetRelativeLocation(FVector(-340.f + 120.f * (k - 1.5f), Rng.FRandRange(-100.f, 100.f), 90.f));   // out of the bed (the pod sits behind the cab)
			C->SetRenderCustomDepth(true);
			C->SetCustomDepthStencilValue(OutlineStencil);
			C->RegisterComponent();
			PopParts.Add(C);
			PopVelocity.Add(FVector(Rng.FRandRange(-600.f, 300.f), Rng.FRandRange(-900.f, 900.f), Rng.FRandRange(500.f, 1500.f)));
		}
	}
	PopAge = 0.f;
}

void ATrafficObject::TickPop(float DeltaSeconds)
{
	PopAge += DeltaSeconds;
	for (int32 i = 0; i < PopParts.Num(); ++i)
	{
		UStaticMeshComponent* C = PopParts[i];
		if (!C) { continue; }
		if (i == 0)
		{
			const float T = FMath::Clamp(PopAge / 0.3f, 0.f, 1.f);
			C->SetRelativeScale3D(FVector((0.8f + 1.8f * T) * Spec.RadiusCm / 100.f * (Type == ETrafficType::Enforcer ? 2.2f : 1.f)));
			C->SetVisibility(T < 1.f);
			continue;
		}
		C->AddRelativeLocation(PopVelocity[i] * DeltaSeconds);
		C->AddRelativeRotation(FRotator(300.f, 200.f, 100.f) * DeltaSeconds);
	}
}
