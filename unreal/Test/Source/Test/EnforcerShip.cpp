#include "EnforcerShip.h"
#include "HeatComponent.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const CylinderPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const ConePath = TEXT("/Engine/BasicShapes/Cone.Cone");
	const TCHAR* const ColourMatPath = TEXT("/Game/Art/T2/M_TrafficColour.M_TrafficColour");
	// Made by Scripts/build_enforcer_materials.py; without it the beam falls back to the opaque colour material.
	const TCHAR* const BeamMatPath = TEXT("/Game/Art/T2/M_EnforcerBeam.M_EnforcerBeam");

	const FLinearColor EnfRed(0.9f, 0.04f, 0.06f);
	const FLinearColor EnfWhite(0.95f, 0.95f, 0.95f);
	const FLinearColor LightRed(1.f, 0.05f, 0.05f);
	const FLinearColor LightBlue(0.1f, 0.3f, 1.f);
	const FLinearColor LightOff(0.12f, 0.04f, 0.04f);

	/** Enforcer bolt speed (cm/s). */
	constexpr float BoltSpeed = 13000.f;

	template <class T>
	T* LoadQuietly(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path, nullptr, LOAD_Quiet | LOAD_NoWarn);
	}
}

// ------------------------------------------------------------------------------------------------ bolt

AEnforcerBolt::AEnforcerBolt()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void AEnforcerBolt::Launch(ACrustBucketPawn* InTarget, const FVector& Velocity, float InDamage)
{
	Target = InTarget;
	Vel = Velocity;
	Damage = InDamage;
	SetActorRotation(Vel.Rotation());
	Mesh = NewObject<UStaticMeshComponent>(this);
	Mesh->SetStaticMesh(LoadQuietly<UStaticMesh>(SpherePath));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetRelativeScale3D(FVector(5.f, 1.1f, 1.1f));
	if (UMaterialInterface* Base = LoadQuietly<UMaterialInterface>(ColourMatPath))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.12f, 0.08f));
			Mesh->SetMaterial(0, MID);
		}
	}
	Mesh->RegisterComponent();
}

void AEnforcerBolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const FVector From = GetActorLocation();
	const FVector To = From + Vel * DeltaSeconds;
	SetActorLocation(To);
	if (ACrustBucketPawn* P = Target.Get())
	{
		const double R = P->GetShipRadius() + 110.0;
		if (FMath::PointDistToSegment(P->GetActorLocation(), From, To) <= R)
		{
			P->ApplyHullDamage(Damage);
			Destroy();
			return;
		}
	}
	if (Age > 3.f || !Target.IsValid())
	{
		Destroy();
	}
}

// ------------------------------------------------------------------------------------------------ enforcer

AEnforcerShip::AEnforcerShip()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEnforcerShip::InitChaser(UHeatComponent* InHeat, ATunnelTrack* InTrack, ACrustBucketPawn* InPawn, EEnforcerKind InKind, float InDistCm, int32 InSlot)
{
	Heat = InHeat;
	TrackPtr = InTrack;
	PawnPtr = InPawn;
	Kind = InKind;
	Slot = InSlot;
	Type = ETrafficType::Enforcer;
	Spec = FTrafficSpec::For(ETrafficType::Enforcer);
	Spec.RadiusCm = Kind == EEnforcerKind::Cruiser ? CruiserRadiusCm : PatrolRadiusCm;
	bAvoidOnly = true;
	Dist = InDistCm;
	LatX = 0.f;   // on the centre line; the sway takes over from here
	LatY = 0.f;
	ShotLeft = 1.2f + 0.8f * Slot;
	RamLeft = (InHeat ? InHeat->RamIntervalSec : 7.f) * 0.7f + 1.5f * Slot;
	BuildEnforcerLook();
	Place(Dist, LatX, LatY);
}

UStaticMeshComponent* AEnforcerShip::AddLookPart(const TCHAR* MeshPath, const FVector& Offset, const FVector& Scale, const FRotator& Rot, const FLinearColor& Colour, bool bStripes)
{
	AddPart(MeshPath, Offset, Scale, Rot, Colour, bStripes);
	return Parts.Num() > 0 ? Parts.Last().Get() : nullptr;
}

void AEnforcerShip::SetPartColour(UStaticMeshComponent* C, const FLinearColor& Colour)
{
	if (C)
	{
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Colour);
		}
	}
}

void AEnforcerShip::BuildEnforcerLook()
{
	for (UStaticMeshComponent* P : Parts)
	{
		if (P) { P->DestroyComponent(); }
	}
	Parts.Reset();
	const float R = Spec.RadiusCm;
	const float U = R / 100.f;
	if (Kind == EEnforcerKind::Patrol)
	{
		// The small saucer: red hull, a red-and-white stripe belt, a white dome, a flashing light bar.
		AddLookPart(SpherePath, FVector::ZeroVector, FVector(1.9f * U, 1.9f * U, 0.55f * U), FRotator::ZeroRotator, EnfRed, false);
		AddLookPart(CylinderPath, FVector::ZeroVector, FVector(1.95f * U, 1.95f * U, 0.14f * U), FRotator::ZeroRotator, EnfWhite, true);
		AddLookPart(SpherePath, FVector(0, 0, 0.25f * R), FVector(0.8f * U, 0.8f * U, 0.55f * U), FRotator::ZeroRotator, FLinearColor(0.85f, 0.95f, 1.f), false);
		LightA = AddLookPart(SpherePath, FVector(0, -0.4f * R, 0.62f * R), FVector(0.3f * U), FRotator::ZeroRotator, LightRed, false);
		LightB = AddLookPart(SpherePath, FVector(0, 0.4f * R, 0.62f * R), FVector(0.3f * U), FRotator::ZeroRotator, LightBlue, false);
	}
	else
	{
		// The cruiser: a long red hull with a hazard-stripe band, a white nose, white fins, a light bar and the beam dish under the nose.
		AddLookPart(CubePath, FVector::ZeroVector, FVector(2.2f * U, 1.0f * U, 0.6f * U), FRotator::ZeroRotator, EnfRed, false);
		AddLookPart(CubePath, FVector(0.f, 0.f, 0.05f * R), FVector(1.4f * U, 1.04f * U, 0.22f * U), FRotator::ZeroRotator, EnfWhite, true);
		AddLookPart(ConePath, FVector(1.2f * R, 0.f, 0.f), FVector(0.8f * U, 0.8f * U, 0.9f * U), FRotator(-90.f, 0.f, 0.f), EnfWhite, false);
		AddLookPart(CubePath, FVector(-0.8f * R, 0.f, 0.f), FVector(0.4f * U, 2.2f * U, 0.08f * U), FRotator::ZeroRotator, EnfWhite, false);
		AddLookPart(CubePath, FVector(-0.2f * R, 0.f, 0.4f * R), FVector(0.5f * U, 1.2f * U, 0.12f * U), FRotator::ZeroRotator, EnfWhite, false);
		LightA = AddLookPart(SpherePath, FVector(-0.2f * R, -0.5f * R, 0.55f * R), FVector(0.28f * U), FRotator::ZeroRotator, LightRed, false);
		LightB = AddLookPart(SpherePath, FVector(-0.2f * R, 0.5f * R, 0.55f * R), FVector(0.28f * U), FRotator::ZeroRotator, LightBlue, false);
		AddLookPart(SpherePath, FVector(1.0f * R, 0.f, -0.25f * R), FVector(0.5f * U), FRotator::ZeroRotator, FLinearColor(1.f, 0.9f, 0.3f), false);
	}

	// The tractor beam: a translucent cylinder from the dish to the ship, set up every frame while on.
	BeamMesh = NewObject<UStaticMeshComponent>(this);
	BeamMesh->SetStaticMesh(LoadQuietly<UStaticMesh>(CylinderPath));
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetCastShadow(false);
	BeamMesh->SetupAttachment(Root);
	BeamMesh->SetVisibility(false);
	UMaterialInterface* BeamBase = LoadQuietly<UMaterialInterface>(BeamMatPath);
	if (!BeamBase) { BeamBase = LoadQuietly<UMaterialInterface>(ColourMatPath); }
	if (BeamBase)
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BeamBase, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 1.f, 0.55f));
			BeamMesh->SetMaterial(0, MID);
		}
	}
	BeamMesh->RegisterComponent();

	// The stagger spark.
	SparkMesh = NewObject<UStaticMeshComponent>(this);
	SparkMesh->SetStaticMesh(LoadQuietly<UStaticMesh>(SpherePath));
	SparkMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SparkMesh->SetCastShadow(false);
	SparkMesh->SetupAttachment(Root);
	SparkMesh->SetVisibility(false);
	if (UMaterialInterface* Base = LoadQuietly<UMaterialInterface>(ColourMatPath))
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.95f, 0.5f));
			SparkMesh->SetMaterial(0, MID);
		}
	}
	SparkMesh->RegisterComponent();
}

void AEnforcerShip::Place(float InDistCm, float X, float Y)
{
	ATunnelTrack* T = TrackPtr.Get();
	if (!T) { return; }
	const FTunnelFrame F = T->GetTunnelFrameAt(InDistCm);
	FVector P = F.Center + F.Right * X + F.Up * Y;
	P = T->ClampInside(P, Spec.RadiusCm);
	FQuat Q = FRotationMatrix::MakeFromXZ(F.Forward, F.Up).ToQuat();
	if (StaggerLeft > 0.f)
	{
		Q = Q * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(FMath::Sin(Age * 40.f) * 25.f));
	}
	SetActorLocationAndRotation(P, Q);
}

void AEnforcerShip::Stagger(float Seconds)
{
	StaggerLeft = Seconds;   // restarts, never stacks
	SinceStagger = 0.f;
	bBeamOn = false;
	if (Mode == EMode::Lunge)
	{
		Mode = EMode::Recoil;
		ModeLeft = 1.f;
	}
}

void AEnforcerShip::SetTractorBeam(bool bOn)
{
	bBeamOn = bOn && Kind == EEnforcerKind::Cruiser && IsChasing();
}

void AEnforcerShip::BeginLeaving()
{
	bLeaving = true;
	bBeamOn = false;
	LeaveLeft = 3.f;
}

void AEnforcerShip::Tick(float DeltaSeconds)
{
	// Not ATrafficObject::Tick: a chaser has no lane, does not move by lane speed, and its contact is handled here (RamDamage, never the authored 40).
	AActor::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	SinceStagger += DeltaSeconds;
	StaggerLeft = FMath::Max(0.f, StaggerLeft - DeltaSeconds);
	if (bLeaving) { LeaveLeft -= DeltaSeconds; }
	TickMotion(DeltaSeconds);
	TickLook(DeltaSeconds);
}

void AEnforcerShip::TickMotion(float DeltaSeconds)
{
	ATunnelTrack* T = TrackPtr.Get();
	ACrustBucketPawn* Pawn = PawnPtr.Get();
	UHeatComponent* H = Heat.Get();
	if (!T || !Pawn || !H) { return; }

	const FVector ShipLoc = Pawn->GetActorLocation();
	const float ShipDist = T->GetClosestDistanceAlongTunnel(ShipLoc);
	const FTunnelFrame SF = T->GetTunnelFrameAt(ShipDist);
	const FVector Rel = ShipLoc - SF.Center;
	const float ShipX = static_cast<float>(FVector::DotProduct(Rel, SF.Right));
	const float ShipY = static_cast<float>(FVector::DotProduct(Rel, SF.Up));
	const float ShipSpeed = Pawn->GetFlightModel().GetSpeed();
	const float HeatNow = H->GetHeat();

	float Speed = ShipSpeed;
	float TargetX = LatX, TargetY = LatY, LatRate = 2.f;
	const float Gap = GetSlotGapCm();
	if (bLeaving)
	{
		Speed = ShipSpeed * 0.35f;
	}
	else if (StaggerLeft > 0.f)
	{
		Speed = ShipSpeed * 0.55f;
	}
	else if (Mode == EMode::Lunge)
	{
		Speed = ShipSpeed + FMath::Clamp((ShipDist - Dist) * 2.5f, -2500.f, 9000.f);
		TargetX = ShipX;
		TargetY = ShipY;
		LatRate = 4.f;
		ModeLeft -= DeltaSeconds;
		if (FVector::Dist(GetActorLocation(), ShipLoc) < Spec.RadiusCm + Pawn->GetShipRadius())
		{
			Pawn->ApplyHullDamage(H->RamDamage);
			Mode = EMode::Recoil;
			ModeLeft = 2.f;
			RamLeft = H->RamIntervalSec + 1.5f * Slot;
		}
		else if (ModeLeft <= 0.f)
		{
			Mode = EMode::Recoil;
			ModeLeft = 1.f;
			RamLeft = 3.f;
		}
	}
	else
	{
		const float Extra = Mode == EMode::Recoil ? 3500.f : 0.f;
		const float Desired = ShipDist - Gap - Extra;
		Speed = ShipSpeed + FMath::Clamp((Desired - Dist) * 1.5f, -2500.f, 5000.f);
		TargetX = FMath::Sin(Age * 0.8f + Slot * 2.1f) * 900.f + ShipX * 0.3f;
		TargetY = FMath::Sin(Age * 0.6f + Slot * 1.3f) * 500.f + ShipY * 0.3f;
		if (Mode == EMode::Recoil)
		{
			ModeLeft -= DeltaSeconds;
			if (ModeLeft <= 0.f) { Mode = EMode::Chase; }
		}
		else if (HeatNow >= 2.f - 1.0e-4f)
		{
			// Two stars and up: shoot every ShotIntervalSec and now and then ram.
			ShotLeft -= DeltaSeconds;
			if (ShotLeft <= 0.f)
			{
				ShotLeft = H->ShotIntervalSec;
				Fire();
			}
			RamLeft -= DeltaSeconds;
			if (RamLeft <= 0.f)
			{
				Mode = EMode::Lunge;
				ModeLeft = 2.5f;
			}
		}
	}

	Dist = FMath::Clamp(Dist + Speed * DeltaSeconds, 0.f, T->GetLengthCm());
	LatX = FMath::FInterpTo(LatX, TargetX, DeltaSeconds, LatRate);
	LatY = FMath::FInterpTo(LatY, TargetY, DeltaSeconds, LatRate);
	Place(Dist, LatX, LatY);
}

void AEnforcerShip::Fire()
{
	ACrustBucketPawn* Pawn = PawnPtr.Get();
	UHeatComponent* H = Heat.Get();
	UWorld* World = GetWorld();
	if (!Pawn || !H || !World) { return; }
	const FVector Start = GetActorLocation() + GetActorForwardVector() * Spec.RadiusCm;
	const FVector ShipVel = Pawn->GetFlightModel().GetForward() * Pawn->GetFlightModel().GetSpeed();
	float Time = FVector::Dist(Start, Pawn->GetActorLocation()) / BoltSpeed;
	for (int32 i = 0; i < 3; ++i)
	{
		Time = static_cast<float>(FVector::Dist(Start, Pawn->GetActorLocation() + ShipVel * Time)) / BoltSpeed;
	}
	const FVector Aim = Pawn->GetActorLocation() + ShipVel * Time;
	const FVector Dir = (Aim - Start).GetSafeNormal();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AEnforcerBolt* Bolt = World->SpawnActor<AEnforcerBolt>(AEnforcerBolt::StaticClass(), Start, Dir.Rotation(), Params))
	{
		Bolt->Launch(Pawn, Dir * BoltSpeed, H->ShootDamage);
	}
}

void AEnforcerShip::TickLook(float DeltaSeconds)
{
	// Flashing red / blue light while it chases.
	const bool bPhase = FMath::Fmod(Age, 0.3f) < 0.15f;
	if (bLeaving)
	{
		SetPartColour(LightA, LightOff);
		SetPartColour(LightB, LightOff);
	}
	else
	{
		SetPartColour(LightA, bPhase ? LightRed : LightOff);
		SetPartColour(LightB, bPhase ? LightOff : LightBlue);
	}

	if (SparkMesh)
	{
		const bool bSpark = SinceStagger < 0.3f;
		SparkMesh->SetVisibility(bSpark);
		if (bSpark)
		{
			const float T = SinceStagger / 0.3f;
			SparkMesh->SetRelativeLocation(FVector(Spec.RadiusCm * 0.6f, 0.f, Spec.RadiusCm * 0.2f));
			SparkMesh->SetRelativeScale3D(FVector(Spec.RadiusCm / 100.f * (0.5f + 1.8f * T)));
		}
	}

	if (BeamMesh)
	{
		ACrustBucketPawn* Pawn = PawnPtr.Get();
		const bool bShow = bBeamOn && Pawn;
		BeamMesh->SetVisibility(bShow);
		if (bShow)
		{
			const FVector From = GetActorLocation() + GetActorForwardVector() * Spec.RadiusCm * 0.9f - GetActorUpVector() * Spec.RadiusCm * 0.25f;
			const FVector To = Pawn->GetActorLocation();
			const FVector Axis = To - From;
			const float Len = static_cast<float>(Axis.Size());
			const float Pulse = 1.f + 0.15f * FMath::Sin(Age * 14.f);
			BeamMesh->SetWorldLocationAndRotation((From + To) * 0.5, FRotationMatrix::MakeFromZ(Axis.GetSafeNormal()).Rotator());
			BeamMesh->SetWorldScale3D(FVector(BeamWidthCm / 100.f * Pulse, BeamWidthCm / 100.f * Pulse, FMath::Max(Len, 1.f) / 100.f));
		}
	}
}
