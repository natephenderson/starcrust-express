#include "EnforcerShip.h"
#include "EnforcerComponent.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"

namespace
{
	const TCHAR* const SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const CylinderPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const ColourMatPath = TEXT("/Game/Art/T2/M_TrafficColour.M_TrafficColour");
	// Made by Scripts/build_enforcer_materials.py; without it the beam falls back to the opaque colour material.
	const TCHAR* const BeamMatPath = TEXT("/Game/Art/T2/M_EnforcerBeam.M_EnforcerBeam");

	// Light slot colours of SM_Enforcer_* (linear, from the FBX).
	const FLinearColor LightRed(1.f, 0.023f, 0.023f);
	const FLinearColor LightBlue(0.023f, 0.254f, 1.f);
	const FLinearColor DishIdle(1.f, 0.527f, 0.117f);
	/** The dish of SM_Enforcer_Cruiser in the mesh's own units (cm): T-117 put it on the nose at (0, 10.9, 0) m in Blender; the Unreal import flips Y (nose on -Y). */
	const FVector DishMeshCm(0.f, -1090.f, 0.f);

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

void AEnforcerShip::SetLight(UMaterialInstanceDynamic* Light, const FLinearColor& Colour, bool bOn)
{
	if (!Light) { return; }
	Light->SetVectorParameterValue(TEXT("BaseColor"), bOn ? Colour : Colour * 0.12f);
	Light->SetVectorParameterValue(TEXT("EmissiveColor"), Colour);
	Light->SetScalarParameterValue(TEXT("EmissiveStrength"), bOn ? 2.f : 0.f);
}

FVector AEnforcerShip::GetBeamOriginWorld() const
{
	if (Kind != EEnforcerKind::Cruiser || !Body) { return GetActorLocation(); }
	return Body->GetComponentTransform().TransformPosition(DishMeshCm);
}

void AEnforcerShip::BuildEnforcerLook()
{
	for (UStaticMeshComponent* P : Parts)
	{
		if (P) { P->DestroyComponent(); }
	}
	Parts.Reset();
	// T-119: the imported ship (drawn 1.7 times its authored size by the actor scale). Its two light slots flash red and blue, the Cruiser's dish slot glows with the beam charge.
	Body = AddMeshPart(Kind == EEnforcerKind::Cruiser ? TEXT("SM_Enforcer_Cruiser") : TEXT("SM_Enforcer_Patrol"));
	auto SlotMid = [this](const TCHAR* Slot) -> UMaterialInstanceDynamic*
	{
		const int32 Index = Body && Body->GetStaticMesh() ? Body->GetMaterialIndex(FName(Slot)) : INDEX_NONE;
		return Index != INDEX_NONE ? Body->CreateDynamicMaterialInstance(Index) : nullptr;
	};
	LightA = SlotMid(TEXT("M_Enf_LightRed"));
	LightB = SlotMid(TEXT("M_Enf_LightBlue"));
	DishGlow = Kind == EEnforcerKind::Cruiser ? SlotMid(TEXT("M_Enf_Glow")) : nullptr;

	// The tractor beam: a translucent cylinder from the dish to the ship (the fired beam), and a thin aiming line of the same shape while it charges. Both are set up every frame.
	UMaterialInterface* BeamBase = LoadQuietly<UMaterialInterface>(BeamMatPath);
	if (!BeamBase) { BeamBase = LoadQuietly<UMaterialInterface>(ColourMatPath); }
	auto Dress = [&](UPrimitiveComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(Root);
		C->SetVisibility(false);
		if (BeamBase)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BeamBase, this))
			{
				MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 1.f, 0.55f));
				C->SetMaterial(0, MID);
			}
		}
		C->RegisterComponent();
	};
	BeamMesh = NewObject<UStaticMeshComponent>(this);
	BeamMesh->SetStaticMesh(LoadQuietly<UStaticMesh>(CylinderPath));
	Dress(BeamMesh);

	// The aiming line: the same 100 x 100 unit prism as the cylinder (8 sides, both faces), built as a dynamic mesh.
	AimLine = NewObject<UDynamicMeshComponent>(this);
	AimLine->EditMesh([](UE::Geometry::FDynamicMesh3& Mesh)
	{
		using namespace UE::Geometry;
		constexpr int32 Sides = 8;
		Mesh.Clear();
		Mesh.EnableVertexNormals(FVector3f::UpVector);
		for (int32 Face = 0; Face < 2; ++Face)
		{
			for (int32 Ring = 0; Ring < 2; ++Ring)
			{
				for (int32 k = 0; k < Sides; ++k)
				{
					const float A = 2.f * PI * k / Sides;
					Mesh.AppendVertex(FVertexInfo(FVector3d(50.0 * FMath::Cos(A), 50.0 * FMath::Sin(A), Ring == 0 ? -50.0 : 50.0), FVector3f(FMath::Cos(A), FMath::Sin(A), 0.f) * (Face == 0 ? 1.f : -1.f)));
				}
			}
		}
		for (int32 Face = 0; Face < 2; ++Face)
		{
			const int32 Base = Face * 2 * Sides;
			for (int32 k = 0; k < Sides; ++k)
			{
				const int32 A0 = Base + k, A1 = Base + (k + 1) % Sides, B0 = A0 + Sides, B1 = A1 + Sides;
				if (Face == 0) { Mesh.AppendTriangle(A0, B0, A1); Mesh.AppendTriangle(A1, B0, B1); }
				else { Mesh.AppendTriangle(A0, A1, B0); Mesh.AppendTriangle(A1, B1, B0); }
			}
		}
	});
	Dress(AimLine);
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
			if (AimLine) { AimLine->SetVisibility(false); }
			SetLight(LightA, LightRed, false);
			SetLight(LightB, LightBlue, false);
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
		SetLight(LightA, LightRed, false);
		SetLight(LightB, LightBlue, false);
	}
	else
	{
		SetLight(LightA, LightRed, bPhase);
		SetLight(LightB, LightBlue, !bPhase);
	}

	// The beam dish glows red as the charge closes, green while the beam is on.
	if (DishGlow)
	{
		const float Frac = bCharging ? GetBeamChargeFraction() : 0.f;
		const float Pulse = (bCharging || bBeamOn) ? 1.f + 0.25f * FMath::Sin(Age * 25.f) : 1.f;
		const FLinearColor C = bBeamOn ? FLinearColor(0.1f, 1.f, 0.25f) : FMath::Lerp(DishIdle, FLinearColor(1.f, 0.05f, 0.02f), Frac);
		DishGlow->SetVectorParameterValue(TEXT("BaseColor"), C);
		DishGlow->SetVectorParameterValue(TEXT("EmissiveColor"), C);
		DishGlow->SetScalarParameterValue(TEXT("EmissiveStrength"), 2.f * Pulse * (1.f + 0.6f * (bBeamOn ? 1.f : Frac)));
	}

	if (BeamMesh && AimLine)
	{
		ACrustBucketPawn* Pawn = PawnPtr.Get();
		const bool bShow = (bBeamOn || bCharging) && Pawn;
		BeamMesh->SetVisibility(bShow && bBeamOn);
		AimLine->SetVisibility(bShow && !bBeamOn);
		if (bShow)
		{
			UPrimitiveComponent* Line = bBeamOn ? static_cast<UPrimitiveComponent*>(BeamMesh.Get()) : static_cast<UPrimitiveComponent*>(AimLine.Get());
			const FVector From = GetBeamOriginWorld();
			const FVector To = Pawn->GetActorLocation();
			const FVector Axis = To - From;
			const float Len = static_cast<float>(Axis.Size());
			// Charging: a thin flickering aiming line that thickens; fired: the full ship-width beam.
			const float Width = bBeamOn ? BeamWidthCm * (1.f + 0.15f * FMath::Sin(Age * 14.f))
				: FMath::Lerp(25.f, 90.f, GetBeamChargeFraction()) * (0.7f + 0.3f * FMath::Sin(Age * 40.f));
			Line->SetWorldLocationAndRotation((From + To) * 0.5, FRotationMatrix::MakeFromZ(Axis.GetSafeNormal()).Rotator());
			Line->SetWorldScale3D(FVector(Width / 100.f, Width / 100.f, FMath::Max(Len, 1.f) / 100.f));
			if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Line->GetMaterial(0)))
			{
				MID->SetVectorParameterValue(TEXT("Color"), bBeamOn ? FLinearColor(0.35f, 1.f, 0.55f) : FLinearColor(1.f, 0.25f, 0.1f));
			}
		}
	}
}
