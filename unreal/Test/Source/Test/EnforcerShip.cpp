#include "EnforcerShip.h"
#include "EnforcerComponent.h"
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

	/** Enforcer bolt speed (cm/s, along the tunnel, backwards). Slow enough to see coming and leave the line; the ship's own speed closes the gap. */
	constexpr float BoltSpeed = 3200.f;   // T-077: slowest the tests allow (3000+). The ship's own 11000 closes the gap, so a bolt from 75 m ahead arrives in about 0.5 s: leave the line or barrel roll.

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
	auto MakeOrb = [this](const FVector& Scale, const FLinearColor& Colour) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(LoadQuietly<UStaticMesh>(SpherePath));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(RootComponent);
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
		return C;
	};
	// A big red orb with a hot white-yellow core: easy to read as it comes at the camera.
	Mesh = MakeOrb(FVector(3.2f), FLinearColor(1.f, 0.1f, 0.05f));
	Core = MakeOrb(FVector(1.6f), FLinearColor(1.f, 0.9f, 0.45f));
}

void AEnforcerBolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const FVector From = GetActorLocation();
	const FVector To = From + Vel * DeltaSeconds;
	SetActorLocation(To);
	const float Pulse = 1.f + 0.2f * FMath::Sin(Age * 30.f);
	if (Mesh) { Mesh->SetRelativeScale3D(FVector(3.2f * Pulse)); }
	if (ACrustBucketPawn* P = Target.Get())
	{
		const double R = P->GetShipRadius() + 160.0;
		if (FMath::PointDistToSegment(P->GetActorLocation(), From, To) <= R)
		{
			P->ApplyHullDamage(Damage);
			Destroy();
			return;
		}
		// Past the ship (it flew by without hitting): gone.
		if (FVector::DotProduct(To - P->GetActorLocation(), Vel.GetSafeNormal()) > 1500.0)
		{
			Destroy();
			return;
		}
	}
	if (Age > 8.f || !Target.IsValid())
	{
		Destroy();
	}
}

// ------------------------------------------------------------------------------------------------ enforcer

AEnforcerShip::AEnforcerShip()
{
	PrimaryActorTick.bCanEverTick = true;
}

float AEnforcerShip::StationAheadFor(int32 InSlot, float MinCm, float MaxCm)
{
	// Spread over the band so neighbouring slots are never side by side.
	static const float Fractions[5] = { 0.3f, 0.8f, 0.55f, 1.0f, 0.05f };
	return FMath::Lerp(MinCm, MaxCm, Fractions[FMath::Abs(InSlot) % 5]);
}

void AEnforcerShip::GetStation(float& OutAhead, float& OutRight, float& OutUp) const
{
	const UEnforcerComponent* Lock = Owner.Get();
	const bool bHoldsLock = Lock && Lock->IsLockedDown() && Lock->GetLockdownShip() == this;
	if (bOverride)
	{
		OutAhead = bHoldsLock ? Lock->LockdownHoldAheadCm : OverrideAhead; OutRight = OverrideRight; OutUp = OverrideUp;
		return;
	}
	const UEnforcerComponent* H = Owner.Get();
	OutAhead = StationAheadFor(Slot, H ? H->StationAheadMinCm : 6000.f, H ? H->StationAheadMaxCm : 9000.f);
	const ATunnelTrack* T = TrackPtr.Get();
	const ACrustBucketPawn* Pawn = PawnPtr.Get();
	float TubeR = 6000.f;
	if (T && Pawn)
	{
		TubeR = T->GetRadiusAt(T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation()) + OutAhead);
	}
	// A ring well clear of the centre line: a ship flying straight never touches a station.
	const float Room = FMath::Max(TubeR - Spec.RadiusCm - 100.f, 0.f);
	const float Radius = FMath::Min(FMath::Max(0.35f * (TubeR - Spec.RadiusCm), Spec.RadiusCm + 300.f), Room);
	const float Angle = FMath::DegreesToRadians(60.f + 137.5f * Slot);
	OutRight = FMath::Cos(Angle) * Radius;
	OutUp = FMath::Sin(Angle) * Radius;
	if (bHoldsLock)
	{
		// The locking Cruiser holds a fixed distance ahead of the ship (60 m), whatever its default station was.
		OutAhead = Lock->LockdownHoldAheadCm;
	}
}

void AEnforcerShip::InitChaser(UEnforcerComponent* InOwner, ATunnelTrack* InTrack, ACrustBucketPawn* InPawn, EEnforcerKind InKind, float InDistCm, int32 InSlot)
{
	Owner = InOwner;
	TrackPtr = InTrack;
	PawnPtr = InPawn;
	Kind = InKind;
	Slot = InSlot;
	Type = ETrafficType::Enforcer;
	Spec = FTrafficSpec::For(ETrafficType::Enforcer);   // the authored row is the Cruiser: 12 hits, 40 hull
	if (Kind == EEnforcerKind::Patrol)
	{
		Spec.Toughness = 6;
		Spec.HullDamage = 20.f;
	}
	Spec.RadiusCm = Kind == EEnforcerKind::Cruiser ? CruiserRadiusCm : PatrolRadiusCm;
	bAvoidOnly = Spec.bAvoidOnly;
	Dist = InDistCm;
	float Ahead, Right, Up;
	GetStation(Ahead, Right, Up);
	LatX = Right;
	LatY = Up;
	ShotLeft = 1.2f + 0.8f * Slot;
	BuildEnforcerLook();
	// The ships are drawn bigger than their collision spheres so they read clearly 60 to 90 m ahead.
	SetActorScale3D(FVector(1.7f));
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
		// T-077: the dish hangs below the hull (it used to sit half inside it and the charge swell overlapped the nose).
		Dish = AddLookPart(SpherePath, FVector(0.7f * R, 0.f, -0.75f * R), FVector(0.5f * U), FRotator::ZeroRotator, FLinearColor(1.f, 0.9f, 0.3f), false);
	}

	// The tractor beam: a translucent cylinder from the dish to the ship, set up every frame while charging or on.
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
}

void AEnforcerShip::Place(float InDistCm, float X, float Y)
{
	ATunnelTrack* T = TrackPtr.Get();
	if (!T) { return; }
	const FTunnelFrame F = T->GetTunnelFrameAt(InDistCm);
	FVector P = F.Center + F.Right * X + F.Up * Y;
	P = T->ClampInside(P, Spec.RadiusCm);
	// It faces back at the ship (the nose and the beam dish point at Pip).
	FVector Facing = F.Forward;
	if (const ACrustBucketPawn* Pawn = PawnPtr.Get())
	{
		const FVector To = Pawn->GetActorLocation() - P;
		if (To.SizeSquared() > 100.0) { Facing = To.GetSafeNormal(); }
	}
	SetActorLocationAndRotation(P, FRotationMatrix::MakeFromXZ(Facing, F.Up).ToQuat());
}

float AEnforcerShip::GetAheadCm() const
{
	const ATunnelTrack* T = TrackPtr.Get();
	const ACrustBucketPawn* Pawn = PawnPtr.Get();
	if (!T || !Pawn) { return 0.f; }
	return T->GetClosestDistanceAlongTunnel(GetActorLocation()) - T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation());
}

bool AEnforcerShip::IsOnStation() const
{
	if (bBroken || bLeaving || bDestroyed) { return false; }
	if (bParked) { return false; }
	const UEnforcerComponent* H = Owner.Get();
	float Ahead, Right, Up;
	GetStation(Ahead, Right, Up);
	return FMath::Abs(GetAheadCm() - Ahead) <= (H ? H->StationToleranceCm : 1000.f);
}

void AEnforcerShip::SetStationOverride(float AheadCm, float RightCm, float UpCm)
{
	bOverride = true;
	OverrideAhead = AheadCm;
	OverrideRight = RightCm;
	OverrideUp = UpCm;
	bBroken = false;
	// Snap onto it (a test hook: the pinned ship is where the test wants it at once).
	const ATunnelTrack* T = TrackPtr.Get();
	const ACrustBucketPawn* Pawn = PawnPtr.Get();
	if (T && Pawn)
	{
		Dist = FMath::Clamp(T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation()) + AheadCm, 0.f, T->GetLengthCm());
		LatX = RightCm;
		LatY = UpCm;
		Place(Dist, LatX, LatY);
	}
}

void AEnforcerShip::ClearStationOverride()
{
	bOverride = false;
}

void AEnforcerShip::BeginBeamCharge(float Seconds)
{
	bCharging = true;
	ChargeTotal = FMath::Max(Seconds, KINDA_SMALL_NUMBER);
	ChargeLeft = ChargeTotal;
}

void AEnforcerShip::CancelBeamCharge()
{
	bCharging = false;
	ChargeLeft = 0.f;
}

void AEnforcerShip::BeginCooldown(float Seconds)
{
	CooldownLeft = Seconds;
}

void AEnforcerShip::TickBeamTimers(float DeltaSeconds)
{
	if (bCharging) { ChargeLeft -= DeltaSeconds; }
	CooldownLeft = FMath::Max(0.f, CooldownLeft - DeltaSeconds);
}

void AEnforcerShip::SetTractorBeam(bool bOn)
{
	bBeamOn = bOn && Kind == EEnforcerKind::Cruiser && !bLeaving && !bDestroyed;
}

void AEnforcerShip::BeginLeaving()
{
	bLeaving = true;
	bBeamOn = false;
	bCharging = false;
	bParked = false;
	bTellLights = false;
	LeaveLeft = 3.f;
}

void AEnforcerShip::StartAt(float DistCm, float Right, float Up)
{
	Dist = DistCm;
	LatX = Right;
	LatY = Up;
	Place(Dist, LatX, LatY);
}

void AEnforcerShip::ParkAt(float DistCm, float Right, float Up, float TellSec, bool bInRoadblock)
{
	bParked = true;
	bRoadblock = bInRoadblock;
	bTellLights = TellSec > 0.f;
	ParkTellLeft = TellSec;
	ParkRight = Right;
	ParkUp = Up;
	StartAt(DistCm, Right, Up);
}

void AEnforcerShip::Release()
{
	bParked = false;
	bTellLights = false;
	// A shot-up alcove or block ship starts its bolt timer fresh.
	ShotLeft = FMath::Max(ShotLeft, 0.8f);
}

void AEnforcerShip::DestroyNow()
{
	if (bDestroyed) { return; }
	LaserHitsTaken = FMath::Max(0, Spec.Toughness - 1);
	ApplyLaserHit();
}

void AEnforcerShip::Tick(float DeltaSeconds)
{
	// Not ATrafficObject::Tick: an Enforcer has no lane and does not move by lane speed. Its contact with the ship is the ordinary traffic collision.
	AActor::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (bDestroyed)
	{
		if (!bWasDestroyed)
		{
			bWasDestroyed = true;
			bBeamOn = false;
			bCharging = false;
			if (BeamMesh) { BeamMesh->SetVisibility(false); }
			if (LightA) { LightA->SetVisibility(false); }
			if (LightB) { LightB->SetVisibility(false); }
		}
		TickPop(DeltaSeconds);
		return;
	}
	if (bLeaving) { LeaveLeft -= DeltaSeconds; }
	TickMotion(DeltaSeconds);
	TickLook(DeltaSeconds);
	TickPlayerCollision();
}

void AEnforcerShip::TickMotion(float DeltaSeconds)
{
	ATunnelTrack* T = TrackPtr.Get();
	ACrustBucketPawn* Pawn = PawnPtr.Get();
	UEnforcerComponent* H = Owner.Get();
	if (!T || !Pawn || !H) { return; }

	const float ShipDist = T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation());
	const float ShipSpeed = Pawn->GetFlightModel().GetSpeed();
	float TargetAhead, TargetX, TargetY;
	GetStation(TargetAhead, TargetX, TargetY);

	if (bParked)
	{
		// Sitting still along the tunnel (an alcove or a roadblock). A stakeout launches after its tell; a roadblock ship is released once the ship has passed it.
		if (ParkTellLeft > 0.f)
		{
			ParkTellLeft -= DeltaSeconds;
			if (ParkTellLeft <= 0.f) { Release(); }
		}
		else if (bRoadblock && Dist - ShipDist < -400.f)
		{
			Release();
		}
		if (bParked)
		{
			Place(Dist, ParkRight, ParkUp);
			return;
		}
	}

	float Speed = ShipSpeed;
	if (bLeaving)
	{
		Speed = ShipSpeed * 1.6f;   // flies off ahead
	}
	else if (Pawn->IsWarping())
	{
		// A Warp breaks the station: the Enforcer carries on at the old speed and the ship leaves it far behind.
		bBroken = true;
		RetakeLeft = H->RetakeStationSec;
		Speed = HeldSpeed > 0.f ? HeldSpeed : ShipSpeed;
	}
	else
	{
		HeldSpeed = ShipSpeed;
		const float Gap = (ShipDist + TargetAhead) - Dist;   // positive: the station is further ahead than the Enforcer
		if (bBroken)
		{
			// Catching up: closes the gap so that the station is re-taken about RetakeStationSec after the jump ended.
			RetakeLeft -= DeltaSeconds;
			Speed = FMath::Clamp(ShipSpeed + Gap / FMath::Max(RetakeLeft, 0.25f), 0.f, ShipSpeed + 80000.f);
			if (FMath::Abs(Gap) <= H->StationToleranceCm) { bBroken = false; }
		}
		else
		{
			// Matches the ship's speed (so a boost or a brake never moves the station) and eases onto the station.
			Speed = ShipSpeed + FMath::Clamp(Gap * 1.5f, -6000.f, 6000.f);
		}
	}

	// On station, it shoots backwards (the whole wave holds fire during a lockdown).
	if (!bLeaving && !bBroken && !Pawn->IsBlownUp() && !H->IsLockedDown() && !bParked)
	{
		ShotLeft -= DeltaSeconds;
		if (ShotLeft <= 0.f)
		{
			ShotLeft = H->ShotIntervalSec;
			Fire();
		}
	}

	Dist = FMath::Clamp(Dist + Speed * DeltaSeconds, 0.f, T->GetLengthCm());
	LatX = FMath::FInterpTo(LatX, TargetX, DeltaSeconds, 2.5f);
	LatY = FMath::FInterpTo(LatY, TargetY, DeltaSeconds, 2.5f);
	Place(Dist, LatX, LatY);
}

void AEnforcerShip::Fire()
{
	ACrustBucketPawn* Pawn = PawnPtr.Get();
	ATunnelTrack* T = TrackPtr.Get();
	UEnforcerComponent* H = Owner.Get();
	UWorld* World = GetWorld();
	if (!Pawn || !T || !H || !World) { return; }
	const FVector Start = GetActorLocation() + GetActorForwardVector() * Spec.RadiusCm;
	// The bolt is aimed at where the ship will be if it keeps flying straight down the tunnel: leaving the line in time dodges it.
	const FTunnelFrame F = T->GetTunnelFrameAt(T->GetClosestDistanceAlongTunnel(Pawn->GetActorLocation()));
	const FVector V = F.Forward * FVector::DotProduct(Pawn->GetFlightModel().GetVelocity(), F.Forward);
	const FVector Rel = Pawn->GetActorLocation() - Start;
	// Intercept: |Rel + V t| = BoltSpeed t, the smallest positive t.
	const double A = V.SizeSquared() - static_cast<double>(BoltSpeed) * BoltSpeed;
	const double B = 2.0 * FVector::DotProduct(Rel, V);
	const double C = Rel.SizeSquared();
	double Time = Rel.Size() / BoltSpeed;
	if (FMath::Abs(A) < 1.0)
	{
		if (B < -1.0) { Time = -C / B; }
	}
	else
	{
		const double Disc = B * B - 4.0 * A * C;
		if (Disc >= 0.0)
		{
			const double Sq = FMath::Sqrt(Disc);
			const double R1 = (-B - Sq) / (2.0 * A), R2 = (-B + Sq) / (2.0 * A);
			const double Lo = FMath::Min(R1, R2), Hi = FMath::Max(R1, R2);
			if (Lo > 0.0) { Time = Lo; } else if (Hi > 0.0) { Time = Hi; }
		}
	}
	Time = FMath::Clamp(Time, 0.05, 3.0);
	const FVector Aim = Pawn->GetActorLocation() + V * Time;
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
	// Flashing red / blue lights (faster while the beam charges).
	const float Period = bCharging ? 0.14f : 0.3f;
	const bool bPhase = FMath::Fmod(Age, Period) < Period * 0.5f;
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

	// The beam dish swells and glows red as the charge closes.
	if (Dish)
	{
		const float Frac = bCharging ? GetBeamChargeFraction() : 0.f;
		const float U = Spec.RadiusCm / 100.f;
		const float Swell = (bCharging || bBeamOn) ? (1.f + 0.45f * (bBeamOn ? 1.f : Frac) + 0.05f * FMath::Sin(Age * 25.f)) : 1.f;
		Dish->SetRelativeScale3D(FVector(0.5f * U * Swell));
		SetPartColour(Dish, bBeamOn ? FLinearColor(0.35f, 1.f, 0.55f) : FMath::Lerp(FLinearColor(1.f, 0.9f, 0.3f), FLinearColor(1.f, 0.1f, 0.05f), Frac));
	}

	if (BeamMesh)
	{
		ACrustBucketPawn* Pawn = PawnPtr.Get();
		const bool bShow = (bBeamOn || bCharging) && Pawn;
		BeamMesh->SetVisibility(bShow);
		if (bShow)
		{
			const FVector From = Dish ? Dish->GetComponentLocation() : GetActorLocation() + GetActorForwardVector() * Spec.RadiusCm * 0.9f - GetActorUpVector() * Spec.RadiusCm * 0.25f;
			const FVector To = Pawn->GetActorLocation();
			const FVector Axis = To - From;
			const float Len = static_cast<float>(Axis.Size());
			// Charging: a thin flickering aiming line that thickens; fired: the full ship-width beam.
			const float Width = bBeamOn ? BeamWidthCm * (1.f + 0.15f * FMath::Sin(Age * 14.f))
				: FMath::Lerp(25.f, 90.f, GetBeamChargeFraction()) * (0.7f + 0.3f * FMath::Sin(Age * 40.f));
			BeamMesh->SetWorldLocationAndRotation((From + To) * 0.5, FRotationMatrix::MakeFromZ(Axis.GetSafeNormal()).Rotator());
			BeamMesh->SetWorldScale3D(FVector(Width / 100.f, Width / 100.f, FMath::Max(Len, 1.f) / 100.f));
			if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(BeamMesh->GetMaterial(0)))
			{
				MID->SetVectorParameterValue(TEXT("Color"), bBeamOn ? FLinearColor(0.35f, 1.f, 0.55f) : FLinearColor(1.f, 0.25f, 0.1f));
			}
		}
	}
}
