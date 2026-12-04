#include "CrustBucketPawn.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "StarcrustAudio.h"
#include "MenuFlowSubsystem.h"
#include "MetaRules.h"
#include "ProfileStore.h"
#include "StarcrustSaveGame.h"
#include "TunnelTrack.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "CbSpringArm.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "GameFramework/PlayerInput.h"
#include "MouseGateModifier.h"
#include "StyleDriveComponent.h"
#include "EnforcerComponent.h"
#include "ShipLeanComponent.h"
#include "DeliveryDropZone.h"
#include "DeliveryOrder.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TrafficObject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "BoostGate.h"
#include "Engine/Engine.h"
#include "CargoCloud.h"
#include "RunScoring.h"

ACrustBucketPawn::ACrustBucketPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(160.f);
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Collision;

	// Crust Bucket art (T-016/T-017, restyled in T-117 and imported to /Game/Art/M3 in T-119): four meshes authored on one shared origin, so all four sit at the same relative transform.
	// The common offset only recentres the saucer on the collision sphere.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HullAsset(TEXT("/Game/Art/M3/SM_CrustBucket_Hull.SM_CrustBucket_Hull"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DomeAsset(TEXT("/Game/Art/M3/SM_CrustBucket_Dome.SM_CrustBucket_Dome"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TopperAsset(TEXT("/Game/Art/M3/SM_CrustBucket_Topper.SM_CrustBucket_Topper"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PilotAsset(TEXT("/Game/Art/M3/SM_Pip_Seated.SM_Pip_Seated"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	auto MakeMesh = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Collision);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetRelativeLocation(FVector(0.f, 0.f, -60.f));
		C->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // models are authored with the thrusters on +Y; the ship flies along +X
		// The restyled hull is 4.1 m long with its big thrusters (the saucer disc is 3.2 m): drawn at 92 percent so the whole ship stays within 20 percent of the 3.2 m collision diameter.
		C->SetRelativeScale3D(FVector(0.92f));
		C->SetStaticMesh(Mesh);
		// The vehicle outline (T-119): the post-process draws a line round everything that renders custom depth with stencil >= 1.
		C->SetRenderCustomDepth(true);
		C->SetCustomDepthStencilValue(1);
		return C;
	};
	SaucerMesh = MakeMesh(TEXT("Saucer"), HullAsset.Object);
	DomeMesh = MakeMesh(TEXT("Dome"), DomeAsset.Object);
	PilotMesh = MakeMesh(TEXT("Pilot"), PilotAsset.Object);
	// Company topper sign on top of the dome; a separate component so it can be swapped later.
	TopperMesh = MakeMesh(TEXT("Topper"), TopperAsset.Object);

	SpringArm = CreateDefaultSubobject<UCbSpringArm>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(Collision);
	SpringArm->TargetArmLength = CameraArmLength;
	SpringArm->SocketOffset = FVector(0.f, 0.f, CameraHeightCm);
	SpringArm->bDoCollisionTest = true;
	SpringArm->ProbeSize = 20.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = CameraLagSpeedBase;
	SpringArm->bEnableCameraRotationLag = true;
	SpringArm->CameraRotationLagSpeed = 6.f;
	// The arm is aimed in world space (UpdateCameraAim) from the ship's orientation without the barrel roll's spin: it follows loops, pitch and
	// manual roll but ignores the 360 degree spin of a barrel roll.
	SpringArm->bInheritPitch = true;
	SpringArm->bInheritYaw = true;
	SpringArm->bInheritRoll = true;
	SpringArm->SetUsingAbsoluteRotation(true);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->SetRelativeRotation(FRotator(CameraLookAheadPitch, 0.f, 0.f)); // look slightly ahead of the ship, not at it
	Camera->FieldOfView = 75.f;

	StyleDrive = CreateDefaultSubobject<UStyleDriveComponent>(TEXT("StyleDrive"));
	Lean = CreateDefaultSubobject<UShipLeanComponent>(TEXT("Lean"));
	EnforcerComp = CreateDefaultSubobject<UEnforcerComponent>(TEXT("EnforcerComp"));

	WarpTrail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WarpTrail"));
	WarpTrail->SetupAttachment(Collision);
	WarpTrail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WarpTrail->SetRelativeLocation(FVector(-1200.f, 0.f, 0.f));
	WarpTrail->SetRelativeScale3D(FVector(24.f, 1.f, 1.f));
	WarpTrail->SetVisibility(false);
	if (CubeMesh.Succeeded())
	{
		WarpTrail->SetStaticMesh(CubeMesh.Object);
	}
	CrispyTrail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrispyTrail"));
	CrispyTrail->SetupAttachment(Collision);
	CrispyTrail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrispyTrail->SetCastShadow(false);
	CrispyTrail->SetRelativeLocation(FVector(-1000.f, 0.f, 0.f));
	CrispyTrail->SetRelativeScale3D(FVector(10.f, 0.5f, 0.5f));
	CrispyTrail->SetVisibility(false);
	if (CubeMesh.Succeeded())
	{
		CrispyTrail->SetStaticMesh(CubeMesh.Object);
	}
	RollStreak = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RollStreak"));
	RollStreak->SetupAttachment(Collision);
	RollStreak->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RollStreak->SetCastShadow(false);
	RollStreak->SetRelativeScale3D(FVector(0.4f, 6.f, 0.4f));
	RollStreak->SetVisibility(false);
	if (CubeMesh.Succeeded())
	{
		RollStreak->SetStaticMesh(CubeMesh.Object);
	}
	LaserBeam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LaserBeam"));
	LaserBeam->SetupAttachment(Collision);
	LaserBeam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LaserBeam->SetCastShadow(false);
	LaserBeam->SetVisibility(false);
	if (CubeMesh.Succeeded())
	{
		LaserBeam->SetStaticMesh(CubeMesh.Object);
	}
	// Glowing palette-blue trail (the instance is created by Scripts/build_m1_greybox.py; without it the plain cube shows).
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TrailMaterial(TEXT("/Game/Art/M1/MI_WarpTrail.MI_WarpTrail"));
	if (TrailMaterial.Succeeded())
	{
		WarpTrail->SetMaterial(0, TrailMaterial.Object);
		RollStreak->SetMaterial(0, TrailMaterial.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlameMaterial(TEXT("/Game/Art/M1/MI_CrispyTrail.MI_CrispyTrail"));
	if (FlameMaterial.Succeeded())
	{
		CrispyTrail->SetMaterial(0, FlameMaterial.Object);
	}
}

void ACrustBucketPawn::CbFire(int32 Held)
{
	Input.bLaser = Held != 0;
}

void ACrustBucketPawn::CbStyle(float Value)
{
	StyleDrive->SetStyle(Value);
}

void ACrustBucketPawn::CbSpawnNearMiss(float AheadMeters)
{
	ATunnelTrack* Tunnel = nullptr;
	for (TActorIterator<ATunnelTrack> It(GetWorld()); It; ++It) { Tunnel = *It; break; }
	if (!Tunnel) { return; }
	if (ATrafficObject* O = GetWorld()->SpawnActor<ATrafficObject>())
	{
		const float Dist = Tunnel->GetClosestDistanceAlongTunnel(GetActorLocation()) + AheadMeters * 100.f;
		O->InitOnTrack(Tunnel, ETrafficType::SmallDebris, ETunnelLane::Centre, Dist, 0.f);
		// The object rides its lane, so the ship steps aside instead: it ends 1.5 m (surface to surface) from the object's line.
		const FTunnelFrame F = Tunnel->GetTunnelFrameAt(Dist);
		const FVector Rel = GetActorLocation() - O->GetActorLocation();
		SetActorLocation(O->GetActorLocation() + F.Forward * FVector::DotProduct(Rel, F.Forward) + F.Right * (GetShipRadius() + O->GetCollisionRadius() + 150.f));
	}
}

void ACrustBucketPawn::CbStyleFire()
{
	if (!StyleDrive->HasWarpCharge()) { StyleDrive->AddStyleCharge(StyleDrive->MaxStyle); }
	StyleDrive->FireWarp();
}

void ACrustBucketPawn::CbSkipTime(float Seconds)
{
	for (TActorIterator<AOrderDirector> Dir(GetWorld()); Dir; ++Dir)
	{
		Dir->AdvanceClock(Seconds);
	}
	for (TActorIterator<ADeliveryDropZone> It(GetWorld()); It; ++It)
	{
		if (UDeliveryOrder* Order = It->GetActiveOrder())
		{
			Order->Tick(Seconds);
		}
	}
	for (TActorIterator<ATunnelTrack> It(GetWorld()); It; ++It)
	{
		// The tunnel judges the timer on its next tick.
		if (UDeliveryOrder* Order = It->GetActiveOrder())
		{
			if (!Order->IsComplete() && !It->GetRunOutcome().bFinished) { Order->Tick(Seconds); }
		}
	}
}

void ACrustBucketPawn::CbToDropZone()
{
	for (TActorIterator<ADeliveryDropZone> It(GetWorld()); It; ++It)
	{
		SetActorLocation(It->GetActorLocation());
		break;
	}
}

void ACrustBucketPawn::CbToShop()
{
	for (TActorIterator<AOrderDirector> Dir(GetWorld()); Dir; ++Dir)
	{
		const FName Id = Dir->GetFlow().GetTargetId();
		for (TActorIterator<APlorzodShop> Shop(GetWorld()); Shop; ++Shop)
		{
			if (Shop->ShopId == Id)
			{
				const FVector Fwd = Shop->GetActorForwardVector();
				SetActorLocation(Shop->GetActorLocation() - Fwd * 24000.0);
				Flight.SetOrientation(Fwd.ToOrientationQuat());
				SetActorRotation(Flight.GetOrientation());
				return;
			}
		}
	}
}

void ACrustBucketPawn::CbToCustomer()
{
	for (TActorIterator<AOrderDirector> Dir(GetWorld()); Dir; ++Dir)
	{
		FVector Target;
		if (Dir->GetFlow().GetState() == EOrderState::PickedUp && Dir->GetMarkerTargetLocation(Target))
		{
			SetActorLocation(Target);
		}
	}
}

void ACrustBucketPawn::CbThruster(float StickX, int32 HoldFrames)
{
	Input.Steer = FVector2D(StickX, 0.f);
	Input.bThruster = true;
	DebugThrusterFrames = FMath::Max(HoldFrames, 2);
}

void ACrustBucketPawn::CbSlowMo(int32 Enabled)
{
	bSlowMoEnabled = Enabled != 0;
}

void ACrustBucketPawn::CbReticleInvertY(int32 Invert)
{
	bReticleInvertY = Invert != 0;
}

void ACrustBucketPawn::CbSteer(float X, float Y)
{
	Input.Steer = FVector2D(X, Y);
}

void ACrustBucketPawn::CbBoost(int32 Held)
{
	Input.bBoost = Held != 0;
}

void ACrustBucketPawn::CbParry()
{
	TryParry();
}

void ACrustBucketPawn::CbBrake(int32 Held)
{
	Input.bBrake = Held != 0;
}

void ACrustBucketPawn::CbReticle(float X, float Y)
{
	Input.Reticle = FVector2D(X, Y);
}

void ACrustBucketPawn::CbTeleport(float XMeters, float YMeters, float ZMeters)
{
	SetActorLocation(FVector(XMeters, YMeters, ZMeters) * 100.0);
}

void ACrustBucketPawn::CbPlace(float XMeters, float YMeters, float ZMeters, float YawDeg, float PitchDeg)
{
	Flight.SetOrientation(FRotator(PitchDeg, YawDeg, 0.f).Quaternion());
	SetActorLocationAndRotation(FVector(XMeters, YMeters, ZMeters) * 100.0, Flight.GetOrientation(), false, nullptr, ETeleportType::TeleportPhysics);
}

void ACrustBucketPawn::CbCity()
{
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/M4_CityBlock")));
}

float ACrustBucketPawn::GetVisualLeanDeg() const
{
	return Lean ? Lean->GetLeanDeg() : 0.f;
}

float ACrustBucketPawn::KickValue(float PerTenK, float MaxValue) const
{
	if (IsWarping()) { return 0.f; }
	const float Raw = KickAccel * PerTenK / 10000.f;
	return Raw >= 0.f ? FMath::Min(Raw, MaxValue) : FMath::Max(0.5f * Raw, -0.5f * MaxValue);
}

float ACrustBucketPawn::GetCameraKickCm() const { return KickValue(CamKickCmPer10k, CamKickMaxCm); }
float ACrustBucketPawn::GetCameraKickFOV() const { return KickValue(CamKickFOVPer10k, CamKickFOVMaxDeg); }

bool ACrustBucketPawn::IsWarping() const
{
	return StyleDrive && StyleDrive->IsWarpJumping();
}

bool ACrustBucketPawn::IsPhasing() const
{
	return StyleDrive && StyleDrive->IsPhasing();
}

void ACrustBucketPawn::StyleMoveShip(const FVector& NewLocation, const FQuat& NewOrientation, bool bSetOrientation)
{
	if (bSetOrientation)
	{
		Flight.SetOrientation(NewOrientation);
		SetActorLocationAndRotation(NewLocation, Flight.GetOrientation(), false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		SetActorLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ACrustBucketPawn::CbToTunnel(float DistanceMeters)
{
	for (TActorIterator<ATunnelTrack> It(GetWorld()); It; ++It)
	{
		const FTunnelFrame F = It->GetTunnelFrameAt(DistanceMeters * 100.f);
		Flight.SetOrientation(FRotationMatrix::MakeFromXZ(F.Forward, F.Up).ToQuat());
		SetActorLocationAndRotation(F.Center, Flight.GetOrientation(), false);
		break;
	}
}

float ACrustBucketPawn::GetShipRadius() const
{
	return Collision ? Collision->GetUnscaledSphereRadius() : 160.f;
}

void ACrustBucketPawn::ApplyTunnelWallResponse(const FVector& NewLocation, const FVector& HeadingVelocityDelta)
{
	SetActorLocation(NewLocation, false);
	if (HeadingVelocityDelta.IsNearlyZero(0.01) || HeadingVelocityDelta.ContainsNaN())
	{
		return;
	}
	const FVector OldForward = Flight.GetVelocityDirection();
	const FVector NewHeading = OldForward * Flight.GetSpeed() + HeadingVelocityDelta;
	const FVector NewForward = NewHeading.GetSafeNormal();
	if (NewForward.IsNearlyZero())
	{
		return;
	}
	// Rotate the whole orientation by the heading change, so the ship keeps its roll and up vector.
	const FQuat Turn = FQuat::FindBetweenNormals(OldForward, NewForward);
	Flight.SetOrientation(Turn * Flight.GetOrientation());
	SetActorRotation(Flight.GetOrientation());
}


// ------------------------------------------------------------------------------------------------ world collision (T-163)

namespace
{
	/** An episode of wall contact ends this long after the last contact. */
	constexpr float WallEpisodeGapSec = 0.3f;
	/** A gap under this (cm) counts as touching the surface. */
	constexpr float WallTouchCm = 15.f;
	/** Pressed against a surface and moving slower than this (cm/s) counts as stuck. */
	constexpr float WallStuckSpeedCm = 400.f;
	constexpr int32 KindGraze = 1, KindHit = 2, KindHeadOn = 3;
}

bool ACrustBucketPawn::ProbeWalls(float Radius, FVector& Normal, float& Depth) const
{
	UWorld* World = GetWorld();
	if (!World || !Collision) { return false; }
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CbWallProbe), false, this);
	const FVector Loc = GetActorLocation();
	FVector Dir = Flight.GetVelocityDirection();
	if (Dir.IsNearlyZero()) { Dir = GetActorForwardVector(); }
	FHitResult Hit;
	const bool bHit = World->SweepSingleByChannel(Hit, Loc, Loc + Dir, FQuat::Identity, Collision->GetCollisionObjectType(), FCollisionShape::MakeSphere(Radius), Params);
	if (!bHit || !Hit.bStartPenetrating || !(Hit.PenetrationDepth > 0.f) || Hit.Normal.IsNearlyZero()) { return false; }
	Normal = Hit.Normal.GetSafeNormal();
	Depth = Hit.PenetrationDepth;
	return true;
}

void ACrustBucketPawn::ApplyWallHull(float Amount, bool bContinuous)
{
	if (!bContinuous) { ApplyHullDamage(Amount); return; }
	if (!(Amount > 0.f) || bBlownUp || InvulnLeft > 0.f || (StyleDrive && StyleDrive->GrantsInvulnerability())) { return; }
	const float HullBefore = Hull;
	Hull = FMath::Clamp(Hull - Amount, 0.f, MaxHull);
	HullDamageTaken += FMath::Max(0.f, HullBefore - Hull);
	SecondsSinceHullDamage = 0.f;
	if (Hull <= 0.f) { BlowUp(); }
}

void ACrustBucketPawn::SpawnWallSparks(const FVector& Point, const FVector& Normal, int32 Count, float Speed)
{
	const FVector Along = Flight.GetVelocityDirection();
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Vel = (Normal * 0.6f + Along * 0.5f + FMath::VRand() * 0.6f) * Speed + Flight.GetVelocity() * 0.5f;
		SpawnLaserFx(Point + FMath::VRand() * 40.f, 1.0f, 0.15f, FMath::FRandRange(0.18f, 0.4f), FLinearColor(1.f, 0.65f, 0.12f), Vel, true, true);
	}
}

void ACrustBucketPawn::RegisterWallContact(int32 Kind, const FVector& Point, const FVector& Normal, float DeltaSeconds)
{
	WallEpisodeIdleSec = 0.f;
	if (Kind > WallEpisodeKind)
	{
		WallEpisodeKind = Kind;
		const float Loss = Kind == KindGraze ? WallGrazeSpeedLoss : (Kind == KindHit ? WallHitSpeedLoss : WallHeadOnSpeedLoss);
		const float Speed = Flight.GetSpeed();
		Flight.ForceSpeed(FMath::Max(Speed * (1.f - FMath::Clamp(Loss, 0.f, 0.95f)), FMath::Min(Speed, Flight.MinSpeedAfterHazard)));
		if (Kind != KindGraze)
		{
			ApplyWallHull(Kind == KindHit ? WallHitHullDamage : WallHeadOnHullDamage, false);
			SpawnWallSparks(Point, Normal, Kind == KindHeadOn ? 16 : 10, 1800.f);
			HazardCooldownLeft = HazardCooldown;
		}
		if (Kind == KindHeadOn) { ShakeLeftSec = HeadOnShakeSec; }
	}
	if (WallEpisodeKind == KindGraze)
	{
		// The graze's small continuous cost, capped for fairness (a long slide never costs more than one star).
		const float Cap = WallGrazeMaxTotalPizzaCost * MaxHull;
		const float Add = FMath::Min(WallGrazeHullPerSec * DeltaSeconds, FMath::Max(0.f, Cap - WallGrazeHullTotal));
		if (Add > 0.f)
		{
			WallGrazeHullTotal += Add;
			ApplyWallHull(Add, true);
		}
		WallSparkCooldown -= DeltaSeconds;
		if (WallSparkCooldown <= 0.f)
		{
			WallSparkCooldown = 0.04f;
			SpawnWallSparks(Point, Normal, 3, 900.f);
		}
	}
}

void ACrustBucketPawn::ApplyAirspace(float DeltaSeconds)
{
	const FVector P = GetActorLocation();
	FVector Excess(P.X > AirspaceMaxCm.X ? P.X - AirspaceMaxCm.X : (P.X < AirspaceMinCm.X ? P.X - AirspaceMinCm.X : 0.0),
		P.Y > AirspaceMaxCm.Y ? P.Y - AirspaceMaxCm.Y : (P.Y < AirspaceMinCm.Y ? P.Y - AirspaceMinCm.Y : 0.0),
		P.Z > AirspaceMaxCm.Z ? P.Z - AirspaceMaxCm.Z : 0.0);
	const double Dist = Excess.Size();
	if (Dist <= 0.0) { return; }
	const FVector Out = Excess / Dist;
	const FVector Dir = Flight.GetVelocityDirection();
	// Aim a little better than parallel to the limit: the tangential part kept, half the length pointing back inside.
	FVector Tangent = Dir - Out * FVector::DotProduct(Dir, Out);
	FVector Target = (Tangent * 0.6 - Out * 0.8).GetSafeNormal();
	if (Tangent.SizeSquared() < 1.0e-4) { Target = -Out; }
	if (FVector::DotProduct(Dir, Out) <= FVector::DotProduct(Target, Out)) { return; }
	const double Ramp = FMath::Clamp(Dist / FMath::Max(AirspaceRampCm, 1.f), 0.4, 1.0);
	const double MaxStep = FMath::DegreesToRadians(AirspaceTurnDegPerSec) * Ramp * DeltaSeconds;
	const double Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Dir, Target), -1.0, 1.0));
	FVector Axis = FVector::CrossProduct(Dir, Target);
	if (Axis.SizeSquared() < 1.0e-6) { Axis = FVector::CrossProduct(Dir, GetActorRightVector()); }
	if (Axis.SizeSquared() < 1.0e-6) { Axis = FVector::UpVector; }
	Flight.TurnVelocity(FQuat(Axis.GetSafeNormal(), FMath::Min(Angle, MaxStep)).RotateVector(Dir));
	SetActorRotation(Flight.GetOrientation());
}

void ACrustBucketPawn::TickWorldCollision(float DeltaSeconds)
{
	const FVector StartLoc = GetActorLocation();
	WallEpisodeIdleSec += DeltaSeconds;
	if (WallEpisodeKind != 0 && WallEpisodeIdleSec > WallEpisodeGapSec)
	{
		WallEpisodeKind = 0;
		WallGrazeHullTotal = 0.f;
	}
	ApplyAirspace(DeltaSeconds);

	const float R = GetShipRadius();
	const float Band = bWallCushionEnabled ? FMath::Max(WallCushionCm, 20.f) : 20.f;
	bool bTouching = false;
	FVector TouchNormal = FVector::ZeroVector;

	// Rule 3 (and spawn or teleport overlaps): a ship sunk into a surface is lifted out along its normal.
	FVector Normal = FVector::ZeroVector;
	float Depth = 0.f;
	for (int32 Iter = 0; Iter < 4; ++Iter)
	{
		if (!ProbeWalls(R + Band, Normal, Depth) || Depth - Band <= 0.f) { break; }
			AddActorWorldOffset(Normal * (Depth - Band + 0.2f), false);
		bTouching = true;
		TouchNormal = Normal;
	}

	// Rule 4: the cushion. Inside the band a shallow approach has its speed into the wall limited, so it slides without touching.
	float Gap = 1.0e9f;
	if (ProbeWalls(R + Band, Normal, Depth))
	{
		Gap = Band - Depth;
		const FVector Vel = Flight.GetVelocity();
		const double Spd = Vel.Size();
		if (Spd > 1.0 && Gap <= WallTouchCm) { bTouching = true; TouchNormal = Normal; }
		if (bWallCushionEnabled && Spd > 1.0)
		{
			const double VIn = -FVector::DotProduct(Vel, Normal);
			const double ThetaDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(VIn / Spd, -1.0, 1.0)));
			bool bOnCourse = false;
			if (VIn > 0.0 && ThetaDeg < WallGrazeMaxDeg)
			{
				// Only a ship that is really heading into a surface is nudged: a clear pass beside an edge is left alone.
				FCollisionQueryParams Params(SCENE_QUERY_STAT(CbCushionAhead), false, this);
				FHitResult Ahead;
				const FVector Dir = Vel / Spd;
				bOnCourse = GetWorld() && GetWorld()->SweepSingleByChannel(Ahead, GetActorLocation(), GetActorLocation() + Dir * (Spd * 0.3 + Band), FQuat::Identity, Collision->GetCollisionObjectType(), FCollisionShape::MakeSphere(R), Params);
			}
			if (bOnCourse)
			{
				const FVector D = Flight.GetVelocityDirection();
				const double DIn = -FVector::DotProduct(D, Normal);
				const double Allowed = FMath::Max(0.f, Gap - WallCushionStandoffCm) / FMath::Max(WallCushionSec, 0.01f);
				const double DInNew = FMath::Min(DIn, Allowed / FMath::Max<double>(Flight.GetSpeed(), 1.0));
				if (DIn > DInNew + 1.0e-6)
				{
					FVector Tan = D + Normal * DIn;
					const double TanLen = Tan.Size();
					if (TanLen > 1.0e-3)
					{
						Flight.TurnVelocity(Tan / TanLen * FMath::Sqrt(FMath::Max(0.0, 1.0 - DInNew * DInNew)) - Normal * DInNew);
						SetActorRotation(Flight.GetOrientation());
					}
					if (VIn >= WallSoftTouchSpeedCm)
					{
						RegisterWallContact(KindGraze, GetActorLocation() - Normal * (R + FMath::Max(Gap, 0.f)), Normal, DeltaSeconds);
					}
					bTouching = bTouching || Gap <= WallTouchCm;
					TouchNormal = Normal;
				}
			}
		}
	}

	// Rule 1: the sweep. The ship's sphere moves along its velocity; on a block the response depends on the angle (rule 2), then the rest of the frame slides.
	FVector Delta = Flight.GetVelocity() * DeltaSeconds;
	for (int32 Iter = 0; Iter < 3 && !Delta.IsNearlyZero(0.01); ++Iter)
	{
		FHitResult Hit;
		AddActorWorldOffset(Delta, true, &Hit);
		if (!Hit.bBlockingHit) { break; }
		const FVector N = Hit.ImpactNormal.GetSafeNormal();
		if (Hit.bStartPenetrating)
		{
			AddActorWorldOffset(N * (FMath::Max(Hit.PenetrationDepth, 0.f) + 0.2f), false);
			bTouching = true;
			TouchNormal = N;
			break;
		}
		bTouching = true;
		TouchNormal = N;
		const FVector Left = Delta * (1.f - Hit.Time);
		const FVector Vel = Flight.GetVelocity();
		const double Spd = Vel.Size();
		const double VIn = -FVector::DotProduct(Vel, N);
		if (Spd < 1.0 || VIn <= 0.0)
		{
			Delta = Left - N * FVector::DotProduct(Left, N);
			continue;
		}
		const FVector D = Flight.GetVelocityDirection();
		const FVector Slide = D - N * FVector::DotProduct(D, N);
		const double ThetaDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(VIn / Spd, 0.0, 1.0)));
		const bool bSoft = VIn < WallSoftTouchSpeedCm;
		const int32 Kind = ThetaDeg < WallGrazeMaxDeg ? KindGraze : (ThetaDeg < WallHeadOnMinDeg ? KindHit : KindHeadOn);
		if (!bSoft) { RegisterWallContact(Kind, Hit.ImpactPoint, N, DeltaSeconds); }
		if (bSoft || Kind == KindGraze)
		{
			// Slide: the velocity loses its part into the wall and the rest of the frame follows the wall.
			if (Slide.SizeSquared() > 1.0e-4)
			{
				Flight.TurnVelocity(Slide);
				SetActorRotation(Flight.GetOrientation());
			}
			Delta = Left - N * FVector::DotProduct(Left, N);
		}
		else
		{
			// Bounce: the heading is reflected off the surface; the rest of the frame is dropped.
			Flight.TurnVelocity(D - 2.0 * FVector::DotProduct(D, N) * N);
			SetActorRotation(Flight.GetOrientation());
			Delta = FVector::ZeroVector;
		}
	}

	// Rule 3: a ship pressed against a surface for WallNoStickSec while hardly moving is pushed out along the surface normal.
	if (bTouching && DeltaSeconds > KINDA_SMALL_NUMBER && (GetActorLocation() - StartLoc).Size() / DeltaSeconds < WallStuckSpeedCm)
	{
		WallStuckSec += DeltaSeconds;
		if (WallStuckSec > WallNoStickSec && !TouchNormal.IsNearlyZero())
		{
			AddActorWorldOffset(TouchNormal.GetSafeNormal() * WallNoStickPushCm, false);
			WallStuckSec = 0.f;
		}
	}
	else
	{
		WallStuckSec = 0.f;
	}
}

// ------------------------------------------------------------------------------------------------ hull, damage and retry

namespace
{
	ATunnelTrack* FindTunnelIn(UWorld* World)
	{
		if (World)
		{
			for (TActorIterator<ATunnelTrack> It(World); It; ++It)
			{
				return *It;
			}
		}
		return nullptr;
	}
}

float ACrustBucketPawn::GetPizzaCondition() const
{
	return FRunScoring::PizzaCondition(HullDamageTaken, MaxHull);
}

void ACrustBucketPawn::NotifyScrapCollected(int32 Value)
{
	Scrap += FMath::Max(0, Value);
	SecondsSinceScrapPickup = 0.f;
	if (Value > 0) { FStarcrustAudio::PlaySfx(FName(TEXT("SFX_SCRAP_PICKUP"))); }
}

void ACrustBucketPawn::SetDebugInput(const FShipInput& In)
{
	// A boost that goes from released to held is a press (the same thing the real button does), so tests can mash through the debug input.
	if (In.bBoost && !Input.bBoost) { NotifyBoostPress(); }
	Input = In;
}

void ACrustBucketPawn::NotifyBoostPress()
{
	if (EnforcerComp && !bBlownUp) { EnforcerComp->MashBoostTap(); }
}

void ACrustBucketPawn::SetBoostFraction(float Value)
{
	Flight.SetBoostMeter(Value);
}

void ACrustBucketPawn::ApplyLockdownDamage(float Amount)
{
	if (!(Amount > 0.f) || bBlownUp)
	{
		return;
	}
	const float HullBefore = Hull;
	Hull = FMath::Clamp(Hull - Amount, 0.f, MaxHull);
	HullDamageTaken += FMath::Max(0.f, HullBefore - Hull);
	if (Hull <= 0.f)
	{
		BlowUp();
	}
}

// ------------------------------------------------------------------------------------------------ parry

bool ACrustBucketPawn::TryParry()
{
	if (bBlownUp || ParryWindowLeft > 0.f || ParryCooldownLeft > 0.f)
	{
		return false;
	}
	ParryWindowLeft = ParryWindowSec;
	bParryConnected = false;
	OnParryRequested.Broadcast();
	return true;
}

void ACrustBucketPawn::TickParry(float DeltaSeconds)
{
	if (ParryWindowLeft > 0.f)
	{
		ParryWindowLeft -= DeltaSeconds;
		if (ParryWindowLeft <= 0.f)
		{
			// The window ends. With no beam in it the parry was mistimed: it costs boost (a perfect parry costs nothing).
			ParryWindowLeft = 0.f;
			ParryCooldownLeft = ParryCooldownSec;
			if (!bParryConnected)
			{
				FStarcrustAudio::PlaySfx(FName(TEXT("SFX_PARRY_WHIFF")));
				SecondsSinceParryMiss = 0.f;
				Flight.SetBoostMeter(Flight.GetBoostMeter() - ParryMissBoostCost);
			}
			bParryConnected = false;
		}
	}
	else
	{
		ParryCooldownLeft = FMath::Max(0.f, ParryCooldownLeft - DeltaSeconds);
	}
}

void ACrustBucketPawn::NotifyPerfectParry()
{
	bParryConnected = true;
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_PERFECT_PARRY")));
	++PerfectParryCount;
	bHadPerfectParry = true;
	const UWorld* World = GetWorld();
	LastPerfectParryReal = World ? World->GetRealTimeSeconds() : 0.0;
	if (StyleDrive) { StyleDrive->StartPerfectParry(); }
}

float ACrustBucketPawn::GetSecondsSincePerfectParry() const
{
	const UWorld* World = GetWorld();
	if (!bHadPerfectParry || !World) { return 1.0e6f; }
	return static_cast<float>(World->GetRealTimeSeconds() - LastPerfectParryReal);
}

bool ACrustBucketPawn::ApplyHullDamage(float Amount)
{
	if (!(Amount > 0.f) || bBlownUp || InvulnLeft > 0.f || (StyleDrive && StyleDrive->GrantsInvulnerability()))
	{
		return false;
	}
	const float HullBefore = Hull;
	Hull = FMath::Clamp(Hull - Amount, 0.f, MaxHull);
	HullDamageTaken += FMath::Max(0.f, HullBefore - Hull);
	SecondsSinceHullDamage = 0.f;
	InvulnLeft = InvulnerabilitySec;
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_HULL_HIT")));
	if (Hull <= 0.f)
	{
		BlowUp();
	}
	return true;
}

ERunFailReason ACrustBucketPawn::GetFailReason() const
{
	const ATunnelTrack* Tunnel = FindTunnelIn(GetWorld());
	return Tunnel ? Tunnel->GetRunOutcome().FailReason : ERunFailReason::None;
}

void ACrustBucketPawn::RequestRetry()
{
	// In a real game the menu flow owns Retry (Back on the Tunnel and the Fail screen restarts the run and keeps the flow in step).
	if (UMenuFlowSubsystem* Menu = UMenuFlowSubsystem::Get(this))
	{
		const EMenuScreen S = Menu->GetFlow().GetScreen();
		if (S == EMenuScreen::Tunnel || S == EMenuScreen::FailScreen) { Menu->GetFlow().Back(); return; }
		if (S == EMenuScreen::Pause || S == EMenuScreen::Payout || S == EMenuScreen::Countdown || S == EMenuScreen::ReviewCard) { return; }
	}
	if (ATunnelTrack* Tunnel = FindTunnelIn(GetWorld()))
	{
		Tunnel->RestartRun();
	}
}

void ACrustBucketPawn::RequestContinue()
{
	// The review card goes on to the payout screen (a widget); every other flow screen ignores Continue.
	if (UMenuFlowSubsystem* Menu = UMenuFlowSubsystem::Get(this))
	{
		const EMenuScreen S = Menu->GetFlow().GetScreen();
		if (S == EMenuScreen::ReviewCard) { Menu->GetFlow().Advance(); return; }
		if (S == EMenuScreen::Tunnel || S == EMenuScreen::Pause || S == EMenuScreen::Payout || S == EMenuScreen::Countdown || S == EMenuScreen::FailScreen) { return; }
	}
	if (ATunnelTrack* Tunnel = FindTunnelIn(GetWorld()))
	{
		Tunnel->ContinueRun();
	}
}

void ACrustBucketPawn::CbHurt(float Amount)
{
	ApplyHullDamage(Amount);
}

void ACrustBucketPawn::CbUpgrades(int32 Level)
{
	TArray<int32>& Levels = FProfileStore::Get().UpgradeLevels;
	for (int32& L : Levels) { L = FMath::Clamp(Level, 0, FMetaRules::MaxUpgradeLevel); }
	ApplyUpgradeLevels(Levels);
	RestoreFullHull();
}

void ACrustBucketPawn::SetShipVisible(bool bVisible)
{
	for (UStaticMeshComponent* C : { SaucerMesh.Get(), DomeMesh.Get(), TopperMesh.Get(), PilotMesh.Get() })
	{
		if (C) { C->SetVisibility(bVisible, true); }
	}
	if (!bVisible)
	{
		for (UStaticMeshComponent* C : { WarpTrail.Get(), CrispyTrail.Get(), RollStreak.Get() })
		{
			if (C) { C->SetVisibility(false); }
		}
	}
}

void ACrustBucketPawn::BlowUp()
{
	bBlownUp = true;
	Hull = 0.f;
	Input = FShipInput();
	SetShipVisible(false);
	ClearBurst();
	ClearLaserFx();

	// Greybox pop: a flash and a spray of chunks in pizza colours. Meshes are the engine cube and sphere; colour comes from the traffic material.
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/T2/M_TrafficColour.M_TrafficColour"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	const FLinearColor Colours[4] = { FLinearColor(1.f, 0.45f, 0.05f), FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(0.9f, 0.1f, 0.05f), FLinearColor(0.95f, 0.9f, 0.75f) };
	FRandomStream Rng(7);
	for (int32 i = 0; i < 15; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Sphere);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(RootComponent);
		const bool bFlash = i == 0;
		C->SetRelativeScale3D(FVector(bFlash ? 3.f : Rng.FRandRange(0.5f, 1.6f)));
		if (Base)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
			{
				MID->SetVectorParameterValue(TEXT("Color"), bFlash ? FLinearColor(1.f, 0.95f, 0.6f) : Colours[i % 4]);
				C->SetMaterial(0, MID);
			}
		}
		C->RegisterComponent();
		BurstParts.Add(C);
		BurstVelocity.Add(bFlash ? FVector::ZeroVector : Rng.VRand() * Rng.FRandRange(1500.f, 3800.f));
	}
	BurstAge = 0.f;

	if (ATunnelTrack* Tunnel = FindTunnelIn(GetWorld()))
	{
		Tunnel->FailRun(ERunFailReason::BlownUp);
	}
}

void ACrustBucketPawn::TickBurst(float DeltaSeconds)
{
	BurstAge += DeltaSeconds;
	constexpr float Life = 1.4f;
	for (int32 i = 0; i < BurstParts.Num(); ++i)
	{
		UStaticMeshComponent* C = BurstParts[i];
		if (!C) { continue; }
		if (i == 0)
		{
			// The flash swells fast and is gone in a third of a second.
			const float T = FMath::Clamp(BurstAge / 0.35f, 0.f, 1.f);
			C->SetRelativeScale3D(FVector(3.f + 22.f * T));
			C->SetVisibility(T < 1.f);
			continue;
		}
		C->AddRelativeLocation(BurstVelocity[i] * DeltaSeconds);
		BurstVelocity[i] *= FMath::Max(0.f, 1.f - 1.5f * DeltaSeconds);
		C->SetVisibility(BurstAge < Life);
		C->AddRelativeRotation(FRotator(240.f, 180.f, 90.f) * DeltaSeconds);
	}
}

void ACrustBucketPawn::ClearBurst()
{
	for (UStaticMeshComponent* C : BurstParts)
	{
		if (C) { C->DestroyComponent(); }
	}
	BurstParts.Reset();
	BurstVelocity.Reset();
	BurstAge = 0.f;
}

void ACrustBucketPawn::ResetForRetry(const FTransform& Start)
{
	const FQuat Rot = Start.GetRotation();
	Flight = FShipFlightModel();
	ApplyFlightTunables();
	Flight.SetOrientation(Rot);
	SetActorLocationAndRotation(Start.GetLocation(), Rot, false, nullptr, ETeleportType::TeleportPhysics);
	Hull = MaxHull;
	HullDamageTaken = 0.f;
	SecondsSinceHullDamage = 1.0e6f;
	Scrap = 0;
	SecondsSinceScrapPickup = 1.0e6f;
	InvulnLeft = 0.f;
	bBlownUp = false;
	ClearBurst();
	SetShipVisible(true);
	HazardCooldownLeft = 0.f;
	WallEpisodeKind = 0;
	WallEpisodeIdleSec = 1.0e6f;
	WallGrazeHullTotal = 0.f;
	WallStuckSec = 0.f;
	ShakeLeftSec = 0.f;
	SecondsSinceRingHit = 1.0e6f;
	bLastRingExtended = false;
	KickAccel = 0.f;
	KickLastSpeed = Flight.GetSpeed();
	SeenRollCount = Flight.GetBarrelRollCount();
	SecondsSinceRoll = 1.0e6f;
	DebugThrusterFrames = 0;
	ReticleOffset = FVector2D::ZeroVector;
	MousePanPending = FVector2D::ZeroVector;
	ClearLock(false);
	SecondsSinceLockLost = SecondsSinceBoostRefill = SecondsSinceCargoCloud = SecondsSinceSpeedLoss = 1.0e6f;
	Input.bLevelOut = false;
	Input.bThruster = false;
	SeenRefusedCount = Flight.GetRollRefusedCount();
	ParryWindowLeft = 0.f;
	ParryCooldownLeft = 0.f;
	bParryConnected = false;
	PerfectParryCount = 0;
	bHadPerfectParry = false;
	LastPerfectParryReal = 0.0;
	SecondsSinceParryMiss = 1.0e6f;
	SecondsSinceNoBoost = 1.0e6f;
	LaserCoil = 0.f;
	bLaserOverheated = false;
	LaserCooldown = 0.f;
	CivilianKills = 0;
	CiviliansHit = 0;
	SecondsSinceKill = 1.0e6f;
	bLastKillRaisedHeat = false;
	if (EnforcerComp) { EnforcerComp->ResetForRetry(); }
	if (StyleDrive) { StyleDrive->ResetForRetry(); }
	ClearStyleFx();
	ClearLaserFx();
	UpdateCameraAim();
	SnapCameraLag();
}

void ACrustBucketPawn::CaptureUpgradeBase()
{
	UpgradeBase.TopSpeed = TopSpeed; UpgradeBase.BoostSpeed = BoostSpeed;
	UpgradeBase.BoostDrain = BoostDrainPerSec; UpgradeBase.BoostRefill = BoostRefillPerSec;
	UpgradeBase.TurnRate = TurnRate; UpgradeBase.VelocityLag = VelocityLagSec; UpgradeBase.BrakeDecel = BrakeDecel;
	UpgradeBase.MaxHull = MaxHull;
	UpgradeBase.LaserFullSeconds = LaserFullSeconds; UpgradeBase.LaserCool = LaserCoolPerSec;
	UpgradeBase.MagnetRadius = ScrapMagnetRadiusCm; UpgradeBase.MissBehind = ScrapMissBehindCm;
	bUpgradeBaseCaptured = true;
}

void ACrustBucketPawn::ApplyUpgradeLevels(const TArray<int32>& Levels)
{
	if (!bUpgradeBaseCaptured) { CaptureUpgradeBase(); }
	if (bUpgradeApplied)
	{
		// A value that is not what the last apply wrote was overridden from outside (a test, a Blueprint): keep it as the base of that tunable.
		auto Adopt = [](float Current, float Applied, float& Base) { if (!FMath::IsNearlyEqual(Current, Applied, 1.0e-4f)) { Base = Current; } };
		Adopt(TopSpeed, UpgradeApplied.TopSpeed, UpgradeBase.TopSpeed);
		Adopt(BoostSpeed, UpgradeApplied.BoostSpeed, UpgradeBase.BoostSpeed);
		Adopt(BoostDrainPerSec, UpgradeApplied.BoostDrain, UpgradeBase.BoostDrain);
		Adopt(BoostRefillPerSec, UpgradeApplied.BoostRefill, UpgradeBase.BoostRefill);
		Adopt(TurnRate, UpgradeApplied.TurnRate, UpgradeBase.TurnRate);
		Adopt(VelocityLagSec, UpgradeApplied.VelocityLag, UpgradeBase.VelocityLag);
		Adopt(BrakeDecel, UpgradeApplied.BrakeDecel, UpgradeBase.BrakeDecel);
		Adopt(MaxHull, UpgradeApplied.MaxHull, UpgradeBase.MaxHull);
		Adopt(LaserFullSeconds, UpgradeApplied.LaserFullSeconds, UpgradeBase.LaserFullSeconds);
		Adopt(LaserCoolPerSec, UpgradeApplied.LaserCool, UpgradeBase.LaserCool);
		Adopt(ScrapMagnetRadiusCm, UpgradeApplied.MagnetRadius, UpgradeBase.MagnetRadius);
		Adopt(ScrapMissBehindCm, UpgradeApplied.MissBehind, UpgradeBase.MissBehind);
	}
	const FMetaTuning& T = FMetaRules::GetTuning();
	const FUpgradeBase Prev = bUpgradeApplied ? UpgradeApplied : UpgradeBase;
	auto LevelOf = [&Levels](EUpgradeId Id)
	{
		const int32 Ix = static_cast<int32>(Id);
		return Levels.IsValidIndex(Ix) ? FMath::Clamp(Levels[Ix], 0, FMetaRules::MaxUpgradeLevel) : 0;
	};
	const int32 Engine = LevelOf(EUpgradeId::Engine);
	TopSpeed = Engine > 0 ? T.EngineTopSpeedBase + T.EngineTopSpeedStep * Engine : UpgradeBase.TopSpeed;
	BoostSpeed = Engine > 0 ? TopSpeed * T.BoostSpeedPerTopSpeed : UpgradeBase.BoostSpeed;
	const int32 Tank = LevelOf(EUpgradeId::BoostTank);
	BoostDrainPerSec = Tank > 0 ? T.BoostDrainBase + T.BoostDrainStep * Tank : UpgradeBase.BoostDrain;
	BoostRefillPerSec = Tank > 0 ? T.BoostRefillBase + T.BoostRefillStep * Tank : UpgradeBase.BoostRefill;
	const int32 Steer = LevelOf(EUpgradeId::Steering);
	TurnRate = Steer > 0 ? T.TurnRateBase + T.TurnRateStep * Steer : UpgradeBase.TurnRate;
	VelocityLagSec = Steer > 0 ? T.VelocityLagBase + T.VelocityLagStep * Steer : UpgradeBase.VelocityLag;
	const int32 Brakes = LevelOf(EUpgradeId::Brakes);
	BrakeDecel = Brakes > 0 ? T.BrakeDecelBase + T.BrakeDecelStep * Brakes : UpgradeBase.BrakeDecel;
	const int32 HullLevel = LevelOf(EUpgradeId::HullPlating);
	MaxHull = HullLevel > 0 ? T.MaxHullBase + T.MaxHullStep * HullLevel : UpgradeBase.MaxHull;
	const int32 Coil = LevelOf(EUpgradeId::LaserCoil);
	LaserFullSeconds = Coil > 0 ? T.LaserFullSecondsBase + T.LaserFullSecondsStep * Coil : UpgradeBase.LaserFullSeconds;
	LaserCoolPerSec = Coil > 0 ? T.LaserCoolBase + T.LaserCoolStep * Coil : UpgradeBase.LaserCool;
	const int32 Magnet = LevelOf(EUpgradeId::ScrapMagnet);
	ScrapMagnetRadiusCm = Magnet > 0 ? T.ScrapMagnetRadiusBase + T.ScrapMagnetRadiusStep * Magnet : UpgradeBase.MagnetRadius;
	ScrapMissBehindCm = Magnet > 0 ? T.ScrapMissBehindBase + T.ScrapMissBehindStep * Magnet : UpgradeBase.MissBehind;
	UpgradeApplied.TopSpeed = TopSpeed; UpgradeApplied.BoostSpeed = BoostSpeed;
	UpgradeApplied.BoostDrain = BoostDrainPerSec; UpgradeApplied.BoostRefill = BoostRefillPerSec;
	UpgradeApplied.TurnRate = TurnRate; UpgradeApplied.VelocityLag = VelocityLagSec; UpgradeApplied.BrakeDecel = BrakeDecel;
	UpgradeApplied.MaxHull = MaxHull;
	UpgradeApplied.LaserFullSeconds = LaserFullSeconds; UpgradeApplied.LaserCool = LaserCoolPerSec;
	UpgradeApplied.MagnetRadius = ScrapMagnetRadiusCm; UpgradeApplied.MissBehind = ScrapMissBehindCm;
	bUpgradeApplied = true;
	// The flight model's copies change only where this call changed the pawn's value, so a test's own tweaks to the model (an instant-turn setup) survive level 0.
	auto Sync = [](float NewValue, float OldValue, float& FlightValue) { if (!FMath::IsNearlyEqual(NewValue, OldValue, 1.0e-6f)) { FlightValue = NewValue; } };
	Sync(TopSpeed, Prev.TopSpeed, Flight.TopSpeed);
	Sync(BoostSpeed, Prev.BoostSpeed, Flight.BoostSpeed);
	Sync(BoostDrainPerSec, Prev.BoostDrain, Flight.BoostDrainPerSec);
	Sync(BoostRefillPerSec, Prev.BoostRefill, Flight.BoostRefillPerSec);
	Sync(TurnRate, Prev.TurnRate, Flight.TurnRate);
	Sync(VelocityLagSec, Prev.VelocityLag, Flight.VelocityLagSec);
	Sync(BrakeDecel, Prev.BrakeDecel, Flight.BrakeDecel);
}

void ACrustBucketPawn::NotifyHazardHit()
{
	if (!IsWarping())
	{
		Flight.OnHazardHit();
	}
}

void ACrustBucketPawn::NotifyPepperoniRingHit()
{
	bLastRingExtended = Flight.IsExtraCrispy();
	SecondsSinceRingHit = 0.f;
	Flight.OnPepperoniRingHit();
}

void ACrustBucketPawn::ApplyFlightTunables()
{
	Flight.TopSpeed = TopSpeed;
	Flight.BoostSpeed = BoostSpeed;
	Flight.Accel = Accel;
	Flight.BrakeDecel = BrakeDecel;
	Flight.TurnRate = TurnRate;
	Flight.TurnRampSec = TurnRampSec;
	Flight.VelocityLagSec = VelocityLagSec;
	Flight.LevelOutRate = LevelOutRate;
	Flight.BoostDrainPerSec = BoostDrainPerSec;
	Flight.BoostRefillPerSec = BoostRefillPerSec;
	Flight.ExtraCrispySpeedFraction = ExtraCrispySpeedFraction;
	Flight.ExtraCrispyHoldSec = ExtraCrispyHoldSec;
	Flight.ExtraCrispyEaseSec = ExtraCrispyEaseSec;
	Flight.ExtraCrispyMaxHoldSec = ExtraCrispyMaxHoldSec;
	Flight.RingMeterBonus = RingMeterBonus;
	Flight.RingHoldExtendSec = RingHoldExtendSec;
	Flight.RingHoldSec = RingHoldSec;
	Flight.ThrustSpeed = ThrustSpeed;
	Flight.ThrustRampInSec = ThrustRampInSec;
	Flight.ThrustEaseOutSec = ThrustEaseOutSec;
	Flight.ThrustDrainPerSec = ThrustDrainPerSec;
	Flight.BarrelRollBoostCost = BarrelRollBoostCost;
	Flight.BarrelRollForwardAngleDeg = BarrelRollForwardAngleDeg;
	Flight.RollImpulse = RollImpulse;
	Flight.RollGripSec = RollGripSec;
	Flight.RollLooseSec = RollLooseSec;
	Flight.ThrustConeDeg = ThrustConeDeg;
	Flight.RollVerticalScale = RollVerticalScale;
	Flight.GateRampSecMin = GateRampSecMin;
	Flight.GateRampSecMax = GateRampSecMax;
	Flight.FOVSmoothSec = FOVSmoothSec;
}

void ACrustBucketPawn::BeginPlay()
{
	Super::BeginPlay();

	ApplyFlightTunables();
	Flight.SetOrientation(GetActorQuat());
	Lean->SetTargets({ SaucerMesh, DomeMesh, TopperMesh, PilotMesh });

	SpringArm->TargetArmLength = CameraArmLength;
	SpringArm->SocketOffset.Z = CameraHeightCm;
	Camera->SetRelativeRotation(FRotator(CameraLookAheadPitch, 0.f, 0.f));
	Camera->PostProcessBlendWeight = 1.f;
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = MotionBlurAmount;
	BaseCollisionRadius = Collision->GetUnscaledSphereRadius();
	Hull = MaxHull;
	SnapCameraLag();
}

void ACrustBucketPawn::SnapCameraLag()
{
	// Lag and rotation lag off for two frames: the arm is aimed first, so the camera starts behind the ship.
	UpdateCameraAim();
	SpringArm->bEnableCameraLag = false;
	SpringArm->bEnableCameraRotationLag = false;
	bHaveLagLoc = false;
	CameraTrailSpeed = static_cast<float>(Flight.GetVelocity().Size());
	SpringArm->CameraLagSpeed = FMath::Clamp(CameraTrailSpeed / FMath::Max(CameraLagMaxCm, 100.f), CameraLagSpeedBase, 200.f);
	LagWarmupFrames = 2;
}

void ACrustBucketPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SecondsSinceRingHit += DeltaSeconds;
	SecondsSinceRoll += DeltaSeconds;
	SecondsSinceNoBoost += DeltaSeconds;
	InvulnLeft = FMath::Max(0.f, InvulnLeft - DeltaSeconds);
	SecondsSinceParryMiss += DeltaSeconds;
	TickParry(DeltaSeconds);

	UpdateChord(DeltaSeconds);
	UpdateReticle(DeltaSeconds);
	UpdateLock(DeltaSeconds);
	UpdateCameraAim();
	SecondsSinceLockLost += DeltaSeconds;
	SecondsSinceBoostRefill += DeltaSeconds;
	SecondsSinceCargoCloud += DeltaSeconds;
	SecondsSinceSpeedLoss += DeltaSeconds;
	SecondsSinceScrapPickup += DeltaSeconds;
	SecondsSinceHullDamage += DeltaSeconds;
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) { RequestContinue(); }
	}

	if (LagWarmupFrames > 0 && --LagWarmupFrames == 0)
	{
		SpringArm->bEnableCameraLag = true;
		SpringArm->bEnableCameraRotationLag = true;
	}
	// Camera lag that does not grow with speed (T-061): the lag distance is about speed / lag speed, so the lag speed rises with the ship's real speed
	// (Boost, Extra Crispy and the Warp jump included) and the camera trails by at most about CameraLagMaxCm. The speed is low-passed (T-082) so a sudden
	// speed change (a boost ring from drift, a hazard hit) moves the lag gradually: no pop.
	if (DeltaSeconds > KINDA_SMALL_NUMBER)
	{
		const FVector Now = GetActorLocation();
		const float MoveSpeed = bHaveLagLoc ? static_cast<float>((Now - LastLagLoc).Size()) / DeltaSeconds : 0.f;
		LastLagLoc = Now;
		bHaveLagLoc = true;
		const float Raw = IsWarping() ? MoveSpeed : static_cast<float>(Flight.GetVelocity().Size());
		const float K = CameraSpeedSmoothSec > UE_KINDA_SMALL_NUMBER ? 1.f - FMath::Exp(-DeltaSeconds / CameraSpeedSmoothSec) : 1.f;
		CameraTrailSpeed += (Raw - CameraTrailSpeed) * K;
		SpringArm->CameraLagSpeed = FMath::Clamp(CameraTrailSpeed / FMath::Max(CameraLagMaxCm, 100.f), CameraLagSpeedBase, 200.f);
	}
	SecondsSinceKill += DeltaSeconds;
	TickLaserFx(DeltaSeconds);
	if (AutoMode > 0) { TickAutopilot(DeltaSeconds); }

	if (bBlownUp)
	{
		// Wrecked: no flight, no input; the burst plays out and the camera stays put.
		TickBurst(DeltaSeconds);
		UpdateCameraAim();
		return;
	}

	// Visual lean: from the yaw input only (a steer vector longer than 1 is scaled down like the flight model does).
	{
		FVector2D Steer = Input.Steer.ContainsNaN() ? FVector2D::ZeroVector : Input.Steer;
		const double Len = Steer.Size();
		if (Len > 1.0)
		{
			Steer /= Len;
		}
		Lean->Advance(DeltaSeconds, (IsWarping() || StyleDrive->IsSteeringLocked()) ? 0.f : static_cast<float>(Steer.X));
	}

	const bool bLockdown = EnforcerComp && EnforcerComp->IsLockedDown();
	TickLaser(DeltaSeconds, Input.bLaser && !IsWarping() && !bLockdown);

	if (IsWarping())
	{
		// Locked to the warp: steering is ignored, nothing is swept (hazards are passed through), flight speed is untouched.
		StyleDrive->AdvanceWarp(DeltaSeconds);
		const float Pop = FMath::Sin(StyleDrive->GetActiveProgress() * PI);
		Camera->SetFieldOfView(Flight.GetCameraFOV() + WarpFOVPop * Pop);
		KickAccel = 0.f;
		KickLastSpeed = Flight.GetSpeed();
		TickStyleFx(DeltaSeconds);
		UpdateCameraAim();
		return;
	}
	TickStyleFx(DeltaSeconds);

	// The Warp steering lock: stick, roll, thruster and sharp turns are ignored.
	FShipInput Eff = Input;
	if (StyleDrive->IsSteeringLocked())
	{
		Eff.Steer = FVector2D::ZeroVector;
		Eff.Roll = 0.f;
		Eff.bThruster = false;
		Eff.bSharpTurnLeft = Eff.bSharpTurnRight = false;
	}
	if (bLockdown)
	{
		// Tractor lockdown: no steering, roll, thrust, boost or brake (the boost button only mashes the break free bar).
		Eff.Steer = FVector2D::ZeroVector;
		Eff.Roll = 0.f;
		Eff.bThruster = false;
		Eff.bSharpTurnLeft = Eff.bSharpTurnRight = false;
		Eff.bBoost = false;
		Eff.bBrake = false;
	}
	Flight.bForceBoostSpeed = StyleDrive->IsPerfectDodgeBurstActive();

	if (DebugThrusterFrames > 0 && --DebugThrusterFrames == 0)
	{
		// A CbThruster tap ends after its frames (a real button release is handled by the input action).
		Flight.Step(DeltaSeconds, Eff);
		Input.bThruster = false;
		Input.Steer = FVector2D::ZeroVector;
	}
	else
	{
		Flight.Step(DeltaSeconds, Eff);
	}
	if (bLockdown)
	{
		// The ship eases to cruise speed over LockdownEaseSec and stays there, whatever the model made of the input.
		const float Ease = FMath::Max(EnforcerComp->LockdownEaseSec, UE_KINDA_SMALL_NUMBER);
		const float T = FMath::Clamp(EnforcerComp->GetLockdownSeconds() / Ease, 0.f, 1.f);
		const float Target = FMath::Lerp(EnforcerComp->GetLockdownStartSpeed(), TopSpeed, T);
		if (Flight.GetSpeed() > Target) { Flight.ForceSpeed(Target); }
	}
	Input.bLevelOut = false; // a tap: consumed (the model latches it)
	if (Flight.GetBarrelRollCount() != SeenRollCount)
	{
		SeenRollCount = Flight.GetBarrelRollCount();
		SecondsSinceRoll = 0.f;
		OnBarrelRollStarted.Broadcast(Flight.GetLastBarrelRollDirection());
	}
	if (Flight.GetRollRefusedCount() != SeenRefusedCount)
	{
		SeenRefusedCount = Flight.GetRollRefusedCount();
		SecondsSinceNoBoost = 0.f;
	}
	// Hitbox: 30 percent smaller during a barrel roll.
	{
		const float Radius = BaseCollisionRadius * Flight.GetHitboxScale();
		if (!FMath::IsNearlyEqual(Collision->GetUnscaledSphereRadius(), Radius, 0.01f))
		{
			Collision->SetSphereRadius(Radius);
		}
	}
	HazardCooldownLeft = FMath::Max(0.f, HazardCooldownLeft - DeltaSeconds);

	SetActorRotation(Flight.GetOrientation());

	TickWorldCollision(DeltaSeconds);

	// Acceleration kick: the forward speed's change per second (throttle, boost, gate ramp; the roll impulse is not part of Speed), low-passed fast on the way up and slow on the way down.
	if (DeltaSeconds > KINDA_SMALL_NUMBER)
	{
		const float FwdAccel = (Flight.GetSpeed() - KickLastSpeed) / DeltaSeconds;
		const float Tau = FwdAccel > KickAccel ? CamKickRiseSec : CamKickFallSec;
		const float K = Tau > UE_KINDA_SMALL_NUMBER ? 1.f - FMath::Exp(-DeltaSeconds / Tau) : 1.f;
		KickAccel += (FwdAccel - KickAccel) * K;
	}
	KickLastSpeed = Flight.GetSpeed();
	UpdateAlleyAmount(DeltaSeconds);
	UpdateCameraLead(DeltaSeconds);
	SpringArm->TargetArmLength = CameraArmLength + GetCameraKickCm() - AlleyAmount * AlleyArmShortenCm;
	UpdateCameraAim();
	Camera->SetFieldOfView(Flight.GetCameraFOV() + GetCameraKickFOV() + AlleyAmount * AlleyFovDeltaDeg);
	// Extra Crispy flame trail: full length through the hold, shrinking away over the ease-down.
	{
		const float Len = Flight.IsExtraCrispy() ? 1.f : (Flight.IsCoolingDown() ? FMath::Clamp((Flight.GetSpeed() - Flight.TopSpeed) / FMath::Max(Flight.BoostSpeed - Flight.TopSpeed, 1.f), 0.f, 1.f) : 0.f);
		CrispyTrail->SetVisibility(Len > 0.01f);
		// About 10 m long at full length, thin enough that the chase camera still sees past it.
		CrispyTrail->SetRelativeScale3D(FVector(10.f * FMath::Max(Len, 0.01f), 0.5f, 0.5f));
		CrispyTrail->SetRelativeLocation(FVector(-160.f - 500.f * Len, 0.f, -40.f));
	}
	// Placeholder streak on the side a barrel roll came from.
	{
		const bool bRolling = Flight.IsBarrelRolling();
		RollStreak->SetVisibility(bRolling);
		if (bRolling)
		{
			RollStreak->SetRelativeLocation(FVector(-100.f, -static_cast<float>(Flight.GetBarrelRollDirection()) * 420.f, 0.f));
		}
	}
	// Swing the camera out into the turn so the player can see where they are heading.
	const float TargetY = Input.Steer.X * CameraSwingOut;
	SpringArm->SocketOffset.Y = FMath::FInterpTo(SpringArm->SocketOffset.Y, TargetY, DeltaSeconds, 3.f);
	// Head-on camera shake (placeholder): a decaying jitter of the camera on its arm.
	if (ShakeLeftSec > 0.f)
	{
		ShakeLeftSec = FMath::Max(0.f, ShakeLeftSec - DeltaSeconds);
		const float Fade = HeadOnShakeSec > UE_KINDA_SMALL_NUMBER ? ShakeLeftSec / HeadOnShakeSec : 0.f;
		Camera->SetRelativeLocation(FVector(0.f, FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)) * (HeadOnShakeCm * Fade));
	}
}

void ACrustBucketPawn::BuildInputAssets()
{
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_CrustBucket"));
	SteerAction = NewObject<UInputAction>(this, TEXT("IA_Steer"));
	SteerAction->ValueType = EInputActionValueType::Axis2D;
	RollAction = NewObject<UInputAction>(this, TEXT("IA_Roll"));
	RollAction->ValueType = EInputActionValueType::Axis1D;
	RollAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative; // Q+E cancel (net 0)
	BoostAction = NewObject<UInputAction>(this, TEXT("IA_Boost"));
	BoostAction->ValueType = EInputActionValueType::Boolean;
	BrakeAction = NewObject<UInputAction>(this, TEXT("IA_Brake"));
	BrakeAction->ValueType = EInputActionValueType::Boolean;
	SharpTurnLeftAction = NewObject<UInputAction>(this, TEXT("IA_SharpTurnLeft"));
	SharpTurnLeftAction->ValueType = EInputActionValueType::Boolean;
	SharpTurnRightAction = NewObject<UInputAction>(this, TEXT("IA_SharpTurnRight"));
	SharpTurnRightAction->ValueType = EInputActionValueType::Boolean;
	WarpAction = NewObject<UInputAction>(this, TEXT("IA_Warp"));
	WarpAction->ValueType = EInputActionValueType::Boolean;
	ParryAction = NewObject<UInputAction>(this, TEXT("IA_Parry"));
	ParryAction->ValueType = EInputActionValueType::Boolean;
	LevelOutAction = NewObject<UInputAction>(this, TEXT("IA_LevelOut"));
	LevelOutAction->ValueType = EInputActionValueType::Boolean;
	ThrusterAction = NewObject<UInputAction>(this, TEXT("IA_Thruster"));
	ThrusterAction->ValueType = EInputActionValueType::Boolean;
	ReticleAction = NewObject<UInputAction>(this, TEXT("IA_Reticle"));
	ReticleAction->ValueType = EInputActionValueType::Axis2D;
	LookBackAction = NewObject<UInputAction>(this, TEXT("IA_LookBack"));
	LookBackAction->ValueType = EInputActionValueType::Boolean;
	HonkAction = NewObject<UInputAction>(this, TEXT("IA_Honk"));
	HonkAction->ValueType = EInputActionValueType::Boolean;
	PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
	PauseAction->ValueType = EInputActionValueType::Boolean;
	RetryAction = NewObject<UInputAction>(this, TEXT("IA_Retry"));
	RetryAction->ValueType = EInputActionValueType::Boolean;
	ContinueAction = NewObject<UInputAction>(this, TEXT("IA_Continue"));
	ContinueAction->ValueType = EInputActionValueType::Boolean;
	LaserAction = NewObject<UInputAction>(this, TEXT("IA_Laser"));
	LaserAction->ValueType = EInputActionValueType::Boolean;

	auto Add = [this](UInputAction* Action, const FKey& Key, bool bSwizzle, bool bNegate, float Scale = 1.f)
	{
		FEnhancedActionKeyMapping& M = MappingContext->MapKey(Action, Key);
		if (bSwizzle)
		{
			UInputModifierSwizzleAxis* Swz = NewObject<UInputModifierSwizzleAxis>(this);
			Swz->Order = EInputAxisSwizzle::YXZ;
			M.Modifiers.Add(Swz);
		}
		if (bNegate)
		{
			UInputModifierNegate* Neg = NewObject<UInputModifierNegate>(this);
			M.Modifiers.Add(Neg);
		}
		if (Scale != 1.f)
		{
			UInputModifierScalar* Scl = NewObject<UInputModifierScalar>(this);
			Scl->Scalar = FVector(Scale);
			M.Modifiers.Add(Scl);
		}
	};

	// Steer: left stick; mouse; W/S pitch, A/D yaw. (Y positive = nose up.)
	{
		// Radial dead zone so resting stick drift (DualSense) doesn't count as steering. TUNE.
		FEnhancedActionKeyMapping& Stick = MappingContext->MapKey(SteerAction, EKeys::Gamepad_Left2D);
		UInputModifierDeadZone* DZ = NewObject<UInputModifierDeadZone>(this);
		DZ->Type = EDeadZoneType::Radial;
		DZ->LowerThreshold = 0.2f;
		DZ->UpperThreshold = 1.0f;
		Stick.Modifiers.Insert(DZ, 0);
	}
	{
		// The mouse steers, except while the right mouse button is held: then the same movement nudges the reticle (read in UpdateReticle).
		FEnhancedActionKeyMapping& Mouse = MappingContext->MapKey(SteerAction, EKeys::Mouse2D);
		UInputModifierZeroWhileKeyHeld* Gate = NewObject<UInputModifierZeroWhileKeyHeld>(this);
		Gate->Key = EKeys::RightMouseButton;
		Gate->NudgeTarget = this;
		Mouse.Modifiers.Add(Gate);
		UInputModifierScalar* Scl = NewObject<UInputModifierScalar>(this);
		Scl->Scalar = FVector(MouseSteerScale);
		Mouse.Modifiers.Add(Scl);
	}
	Add(SteerAction, EKeys::W, true, false);
	Add(SteerAction, EKeys::S, true, true);
	Add(SteerAction, EKeys::D, false, false);
	Add(SteerAction, EKeys::A, false, true);

	// Roll / lean: bumpers, Q/E.
	// Roll > 0 puts the left wing down: Q / left bumper roll left, E / right bumper roll right.
	Add(RollAction, EKeys::Gamepad_LeftShoulder, false, false);
	Add(RollAction, EKeys::Gamepad_RightShoulder, false, true);
	Add(RollAction, EKeys::Q, false, false);
	Add(RollAction, EKeys::E, false, true);
	// The same buttons also sharpen the turn on their side (LB / Q left, RB / E right).
	Add(SharpTurnLeftAction, EKeys::Gamepad_LeftShoulder, false, false);
	Add(SharpTurnLeftAction, EKeys::Q, false, false);
	Add(SharpTurnRightAction, EKeys::Gamepad_RightShoulder, false, false);
	Add(SharpTurnRightAction, EKeys::E, false, false);

	// Thruster (A / Space): the stick on the press picks the maneuver: sideways = barrel roll, up or down = thrust while held, neutral = nothing (flight model).
	Add(ThrusterAction, EKeys::Gamepad_FaceButton_Bottom, false, false);
	Add(ThrusterAction, EKeys::SpaceBar, false, false);
	// Left Alt is unbound (T-082): thrust up and down come from A / Space with the stick (or W / S) up or down. X is the Warp (round 7).
	// Laser (T-054): R2 / RT (held past 30 percent pull, TUNE) and the left mouse button. The right mouse button nudges the reticle.
	{
		FEnhancedActionKeyMapping& Trigger = MappingContext->MapKey(LaserAction, EKeys::Gamepad_RightTriggerAxis);
		UInputTriggerDown* Down = NewObject<UInputTriggerDown>(this);
		Down->ActuationThreshold = 0.3f;
		Trigger.Triggers.Add(Down);
	}
	Add(LaserAction, EKeys::LeftMouseButton, false, false);
	// Boost: B, Left Shift.
	Add(BoostAction, EKeys::Gamepad_FaceButton_Right, false, false);
	Add(BoostAction, EKeys::LeftShift, false, false);
	// Brake: L2 / LT (held past 30 percent pull, TUNE) and Left Ctrl. Digital for now.
	{
		FEnhancedActionKeyMapping& Trigger = MappingContext->MapKey(BrakeAction, EKeys::Gamepad_LeftTriggerAxis);
		UInputTriggerDown* Down = NewObject<UInputTriggerDown>(this);
		Down->ActuationThreshold = 0.3f;
		Trigger.Triggers.Add(Down);
	}
	Add(BrakeAction, EKeys::LeftControl, false, false);

	// Reticle (T-074): right stick (radial dead zone, TUNE). Holding the right mouse button nudges with the mouse; that key is mapped here so it
	// shows up as the reticle binding, but its value is zeroed: UpdateReticle reads the button and the mouse delta directly.
	{
		FEnhancedActionKeyMapping& Stick = MappingContext->MapKey(ReticleAction, EKeys::Gamepad_Right2D);
		UInputModifierDeadZone* DZ = NewObject<UInputModifierDeadZone>(this);
		DZ->Type = EDeadZoneType::Radial;
		DZ->LowerThreshold = ReticleDeadZone;
		DZ->UpperThreshold = 1.0f;
		Stick.Modifiers.Insert(DZ, 0);
	}
	MappingContext->MapKey(ReticleAction, EKeys::RightMouseButton).Modifiers.Add(NewObject<UInputModifierAlwaysZero>(this));
	// R3: Look back acts through the chord timing in UpdateChord (it must wait to see whether L3 follows for the Level out chord), so the mapping
	// carries a zero value and never fires the action by itself. L3 alone does nothing. V acts at once.
	MappingContext->MapKey(LookBackAction, EKeys::Gamepad_RightThumbstick).Modifiers.Add(NewObject<UInputModifierAlwaysZero>(this));

	// Press-once actions: holding the button must not repeat-fire.
	auto AddPressed = [this](UInputAction* Action, const FKey& Key)
	{
		FEnhancedActionKeyMapping& M = MappingContext->MapKey(Action, Key);
		M.Triggers.Add(NewObject<UInputTriggerPressed>(this));
	};
	// Round 7: X / F fire the Warp, Y / R parry. D-pad left / right and 1 / 2 / 3 are free (the ability select is gone).
	AddPressed(WarpAction, EKeys::Gamepad_FaceButton_Left);
	AddPressed(WarpAction, EKeys::F);
	AddPressed(ParryAction, EKeys::Gamepad_FaceButton_Top);
	AddPressed(ParryAction, EKeys::R);
	Add(LookBackAction, EKeys::V, false, false);
	AddPressed(LevelOutAction, EKeys::C);
	AddPressed(HonkAction, EKeys::Gamepad_DPad_Down);
	AddPressed(HonkAction, EKeys::H);
	AddPressed(PauseAction, EKeys::Gamepad_Special_Right);
	AddPressed(PauseAction, EKeys::Escape);
	AddPressed(RetryAction, EKeys::BackSpace);
	AddPressed(RetryAction, EKeys::Gamepad_Special_Left);
	// Continue after a delivery (T-060): Enter here; the A button is polled in Tick because A stays mapped to the thruster alone (Test.Controls.Map).
	AddPressed(ContinueAction, EKeys::Enter);
}

bool ACrustBucketPawn::IsInputMapped() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	return Subsystem && MappingContext && Subsystem->HasMappingContext(MappingContext);
}

bool ACrustBucketPawn::EnsureInputMapped()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Subsystem) { return false; }
	if (!MappingContext) { return false; }   // SetupPlayerInputComponent never ran: the caller re-possesses
	if (!Subsystem->HasMappingContext(MappingContext)) { Subsystem->AddMappingContext(MappingContext, 0); }
	return Subsystem->HasMappingContext(MappingContext);
}

void ACrustBucketPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInputAssets();

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->AddMappingContext(MappingContext, 0);
			}
		}
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(SteerAction, ETriggerEvent::Triggered, this, &ACrustBucketPawn::OnSteer);
		EIC->BindAction(SteerAction, ETriggerEvent::Completed, this, &ACrustBucketPawn::OnSteer);
		EIC->BindAction(RollAction, ETriggerEvent::Triggered, this, &ACrustBucketPawn::OnRoll);
		EIC->BindAction(RollAction, ETriggerEvent::Completed, this, &ACrustBucketPawn::OnRoll);

		EIC->BindActionInstanceLambda(BoostAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { NotifyBoostPress(); });
		EIC->BindActionInstanceLambda(BoostAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bBoost = true; });
		EIC->BindActionInstanceLambda(BoostAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bBoost = false; });
		EIC->BindActionInstanceLambda(BrakeAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bBrake = true; });
		EIC->BindActionInstanceLambda(BrakeAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bBrake = false; });
		EIC->BindActionInstanceLambda(LaserAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bLaser = true; });
		EIC->BindActionInstanceLambda(LaserAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bLaser = false; });
		EIC->BindActionInstanceLambda(SharpTurnLeftAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bSharpTurnLeft = true; });
		EIC->BindActionInstanceLambda(SharpTurnLeftAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bSharpTurnLeft = false; });
		EIC->BindActionInstanceLambda(SharpTurnRightAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bSharpTurnRight = true; });
		EIC->BindActionInstanceLambda(SharpTurnRightAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bSharpTurnRight = false; });

		EIC->BindActionInstanceLambda(ThrusterAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bThruster = true; });
		EIC->BindActionInstanceLambda(ThrusterAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bThruster = false; });

		EIC->BindActionInstanceLambda(WarpAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { StyleDrive->FireWarp(); });
		EIC->BindActionInstanceLambda(ParryAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { TryParry(); });
		EIC->BindActionInstanceLambda(HonkAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { OnHonkRequested.Broadcast(); });
		EIC->BindActionInstanceLambda(PauseAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { OnPauseRequested.Broadcast(); });
		EIC->BindActionInstanceLambda(RetryAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { RequestRetry(); });
		EIC->BindActionInstanceLambda(ContinueAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { RequestContinue(); });
		EIC->BindActionInstanceLambda(LevelOutAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { RequestLevelOut(); });
		EIC->BindActionInstanceLambda(LookBackAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { bLookBackKey = true; });
		EIC->BindActionInstanceLambda(LookBackAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { bLookBackKey = false; });
		EIC->BindAction(ReticleAction, ETriggerEvent::Triggered, this, &ACrustBucketPawn::OnReticleInput);
		EIC->BindAction(ReticleAction, ETriggerEvent::Completed, this, &ACrustBucketPawn::OnReticleInput);
	}
}

void ACrustBucketPawn::OnSteer(const FInputActionValue& Value)
{
	Input.Steer = Value.Get<FVector2D>();
}

void ACrustBucketPawn::OnRoll(const FInputActionValue& Value)
{
	Input.Roll = Value.Get<float>();
}

void ACrustBucketPawn::OnReticleInput(const FInputActionValue& Value)
{
	Input.Reticle = Value.Get<FVector2D>();
	// Nate's pad reports the right stick Y so that pushing up moves the reticle down: flip it here (bReticleInvertY flips it back).
	if (!bReticleInvertY) { Input.Reticle.Y = -Input.Reticle.Y; }
	// Diagnostic for pads that report the stick differently: one line per push (stick up should log a positive Y).
	static bool bLoggedPush = false;
	const bool bPushed = FMath::Abs(Input.Reticle.Y) > 0.5;
	if (bPushed && !bLoggedPush) { UE_LOG(LogTemp, Display, TEXT("T079 reticle stick (%.2f, %.2f) invertY=%d"), Input.Reticle.X, Input.Reticle.Y, bReticleInvertY ? 1 : 0); }
	bLoggedPush = bPushed;
}

void ACrustBucketPawn::AddMouseNudge(float Mx, float My)
{
	MousePanPending += FVector2D(Mx, My);
}

void ACrustBucketPawn::RequestLevelOut()
{
	Input.bLevelOut = true;
	OnLevelOutRequested.Broadcast();
}

void ACrustBucketPawn::UpdateChord(float DeltaSeconds)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bL3 = PC && PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);
	const bool bR3 = PC && PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
	const bool bL3Pressed = bL3 && !ChordL3.bDown;
	const bool bR3Pressed = bR3 && !ChordR3.bDown;
	ChordL3.bDown = bL3;
	ChordR3.bDown = bR3;

	// Presses: a click that arrives while the other is still waiting out its window makes the chord (level out) and cancels both.
	auto Press = [this](FChordClick& Click, FChordClick& Other)
	{
		if (Other.bPending)
		{
			Other.bPending = false;
			Click.bPending = false;
			RequestLevelOut();
		}
		else
		{
			Click.bPending = true;
			Click.Held = 0.f;
		}
	};
	if (bL3Pressed && bR3Pressed)
	{
		RequestLevelOut();
		ChordL3.bPending = ChordR3.bPending = false;
	}
	else if (bL3Pressed)
	{
		Press(ChordL3, ChordR3);
	}
	else if (bR3Pressed)
	{
		Press(ChordR3, ChordL3);
	}

	// A short R3 tap does nothing (look back lasts while held). A short L3 tap does nothing either.
	if (!bR3)
	{
		ChordR3.bPending = false;
		bLookBackR3 = false;
	}

	if (ChordL3.bPending)
	{
		ChordL3.Held += DeltaSeconds;
		if (ChordL3.Held >= ChordWindowSec)
		{
			ChordL3.bPending = false;
		}
	}
	if (ChordR3.bPending)
	{
		ChordR3.Held += DeltaSeconds;
		if (ChordR3.Held >= ChordWindowSec)
		{
			ChordR3.bPending = false;
			bLookBackR3 = true;
		}
	}
}

void ACrustBucketPawn::UpdateReticle(float DeltaSeconds)
{
	if (!bReticleNudgeEnabled)
	{
		ReticleOffset = FVector2D::ZeroVector;
		MousePanPending = FVector2D::ZeroVector;
		return;
	}
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bMouseDrag = PC && PC->IsInputKeyDown(EKeys::RightMouseButton);
	if (bMouseDrag)
	{
		// The mouse adds to the offset and it stays where the mouse left it until the button is released.
		ReticleOffset += MousePanPending * ReticleMouseScale;
	}
	else
	{
		// A stick push of s targets s * cone in its direction. Let go and the reticle springs back to centre.
		FVector2D Stick = Input.Reticle.ContainsNaN() ? FVector2D::ZeroVector : Input.Reticle;
		const double StickLen = Stick.Size();
		if (StickLen > 1.0) { Stick /= StickLen; }
		const FVector2D Target = Stick * ReticleConeDeg;
		const float Alpha = 1.f - FMath::Exp(-DeltaSeconds / FMath::Max(ReticleEaseSec, UE_KINDA_SMALL_NUMBER));
		ReticleOffset += (Target - ReticleOffset) * Alpha;
		if (Target.IsNearlyZero() && ReticleOffset.IsNearlyZero(0.02))
		{
			ReticleOffset = FVector2D::ZeroVector;
		}
	}
	MousePanPending = FVector2D::ZeroVector;
	const double Len = ReticleOffset.Size();
	if (Len > ReticleConeDeg) { ReticleOffset *= ReticleConeDeg / Len; }
}

FVector ACrustBucketPawn::GetAimDirection() const
{
	const double Deg = ReticleOffset.Size();
	if (Deg < 1.0e-6) { return Flight.GetForward(); }
	const double Rad = FMath::DegreesToRadians(Deg);
	// Local frame: X forward, Y right, Z up. Yaw is toward +Y, pitch toward +Z.
	const FVector Local(FMath::Cos(Rad), FMath::Sin(Rad) * ReticleOffset.X / Deg, FMath::Sin(Rad) * ReticleOffset.Y / Deg);
	return Flight.GetOrientation().RotateVector(Local).GetSafeNormal();
}

namespace
{
	double AngleBetweenDeg(const FVector& A, const FVector& B)
	{
		const double D = FVector::DotProduct(A.GetSafeNormal(), B.GetSafeNormal());
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(D, -1.0, 1.0)));
	}
}

float ACrustBucketPawn::GetLockProgress() const
{
	if (IsLockedOn()) { return 1.f; }
	return CandidatePtr.IsValid() ? FMath::Clamp(LockBuildSec / FMath::Max(LockOnSeconds, UE_KINDA_SMALL_NUMBER), 0.f, 1.f) : 0.f;
}

void ACrustBucketPawn::ClearLock(bool bLost)
{
	if (bLost) { SecondsSinceLockLost = 0.f; }
	bLocked = false;
	LockTargetPtr.Reset();
	CandidatePtr.Reset();
	LockBuildSec = 0.f;
}

void ACrustBucketPawn::UpdateLock(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World) { return; }
	const FVector Origin = GetActorLocation();

	if (bLocked)
	{
		// Held while the target lives, stays in range and stays inside the cone around the NOSE (the reticle may move away).
		const ATrafficObject* Target = LockTargetPtr.Get();
		if (!IsValid(Target) || Target->IsDestroyed()) { ClearLock(false); return; }
		const FVector To = Target->GetActorLocation() - Origin;
		if (To.Size() > LaserRangeCm || AngleBetweenDeg(Flight.GetForward(), To) > ReticleConeDeg) { ClearLock(true); }
		return;
	}

	// Candidate: the nearest live object in range within the tolerance of the aim. An indestructible one in front blocks the lock.
	const FVector Aim = GetAimDirection();
	ATrafficObject* Best = nullptr;
	double BestDist = TNumericLimits<double>::Max();
	for (TActorIterator<ATrafficObject> It(World); It; ++It)
	{
		ATrafficObject* O = *It;
		if (!IsValid(O) || O->IsDestroyed()) { continue; }
		const FVector To = O->GetActorLocation() - Origin;
		const double Dist = To.Size();
		if (Dist > LaserRangeCm || Dist < 1.0 || Dist >= BestDist) { continue; }
		if (AngleBetweenDeg(Aim, To) > LockToleranceDeg) { continue; }
		BestDist = Dist;
		Best = O;
	}
	if (!Best || Best->IsIndestructible())
	{
		CandidatePtr.Reset();
		LockBuildSec = 0.f;
		return;
	}
	if (CandidatePtr.Get() != Best)
	{
		CandidatePtr = Best;
		LockBuildSec = 0.f;
	}
	LockBuildSec += DeltaSeconds;
	if (LockBuildSec >= LockOnSeconds - 1.0e-4f)
	{
		bLocked = true;
		LockTargetPtr = Best;
	}
}

void ACrustBucketPawn::NotifyTrafficSpeedLoss(float CruiseFraction)
{
	if (IsPhasing()) { return; }
	Flight.OnCollisionSpeedLoss(CruiseFraction);
	SecondsSinceSpeedLoss = 0.f;
}

void ACrustBucketPawn::NotifyCargoCloudCollected()
{
	SecondsSinceCargoCloud = 0.f;
}

void ACrustBucketPawn::UpdateAlleyAmount(float DeltaSeconds)
{
	// Alley rule (T-165): trace to both sides of the ship along its right vector. Walls on both sides, close together, mean an alley. Works anywhere, no tags.
	float Target = 0.f;
	UWorld* World = GetWorld();
	if (World && AlleyTraceCm > 1.f)
	{
		const FVector Pos = GetActorLocation();
		const FVector Right = GetActorRightVector();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(CbAlleyTrace), false, this);
		FHitResult L, R;
		const bool bL = World->LineTraceSingleByChannel(L, Pos, Pos - Right * AlleyTraceCm, ECC_Camera, Q);
		const bool bR = World->LineTraceSingleByChannel(R, Pos, Pos + Right * AlleyTraceCm, ECC_Camera, Q);
		if (bL && bR)
		{
			const float Width = L.Distance + R.Distance;
			Target = 1.f - FMath::SmoothStep(AlleyFullWidthCm, FMath::Max(AlleyNoneWidthCm, AlleyFullWidthCm + 1.f), Width);
		}
	}
	AlleyAmount = FMath::FInterpConstantTo(AlleyAmount, Target, DeltaSeconds, FMath::Max(AlleyBlendPerSec, 0.01f));
}

void ACrustBucketPawn::UpdateCameraLead(float DeltaSeconds)
{
	// Corner look-ahead (T-165): yaw the camera into the turn in proportion to how fast the velocity direction is turning.
	const FVector Vel = Flight.GetVelocity();
	float TargetLead = 0.f;
	if (DeltaSeconds > KINDA_SMALL_NUMBER && Vel.Size() > CameraLeadMinSpeed && !IsLookingBack())
	{
		const FVector Dir = Vel.GetSafeNormal();
		if (!LeadPrevVelDir.IsZero())
		{
			const FVector Up = (Flight.GetCameraOrientation().GetUpVector());
			const FVector Cross = FVector::CrossProduct(LeadPrevVelDir, Dir);
			const float Rate = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(FVector::DotProduct(Cross, Up)), -1.f, 1.f))) / DeltaSeconds;
			const float K = CameraLeadSmoothSec > UE_KINDA_SMALL_NUMBER ? 1.f - FMath::Exp(-DeltaSeconds / CameraLeadSmoothSec) : 1.f;
			LeadRateDegSec += (Rate - LeadRateDegSec) * K;
		}
		LeadPrevVelDir = Dir;
		TargetLead = FMath::Clamp(LeadRateDegSec * CameraLeadSec, -CameraLeadMaxDeg, CameraLeadMaxDeg);
	}
	else
	{
		LeadPrevVelDir = FVector::ZeroVector;
		LeadRateDegSec = 0.f;
	}
	const float K2 = 1.f - FMath::Exp(-DeltaSeconds / 0.1f);
	CameraLeadYawDeg += (TargetLead - CameraLeadYawDeg) * K2;
}

void ACrustBucketPawn::UpdateCameraAim()
{
	// The spring arm orbits the ship; its own rotation lag smooths the swing. Look back points the arm straight along the tail.
	// It follows the ship's orientation WITHOUT the barrel roll's spin (loops, pitch and manual roll still count; the lean is mesh-only).
	const FRotator Back(0.f, IsLookingBack() ? 180.f : 0.f, 0.f);
	const FQuat Lead(FVector::UpVector, FMath::DegreesToRadians(IsLookingBack() ? 0.f : CameraLeadYawDeg));
	SpringArm->SetWorldRotation(Flight.GetCameraOrientation() * Lead * Back.Quaternion());
}

// ------------------------------------------------------------------------------------------------ laser (T-054)

namespace
{
	UMaterialInterface* LaserFxMaterial()
	{
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/T2/M_TrafficColour.M_TrafficColour"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	}
}

void ACrustBucketPawn::TickLaser(float DeltaSeconds, bool bWantFire)
{
	LaserCooldown = FMath::Max(LaserCooldown - DeltaSeconds, -DeltaSeconds);
	bool bCanFire = bWantFire && !bLaserOverheated;
	if (!bCanFire)
	{
		// Idle or locked out: the coil cools. Firing never cools it.
		LaserCoil = FMath::Max(0.f, LaserCoil - LaserCoolPerSec * DeltaSeconds);
	}
	if (bLaserOverheated && LaserCoil <= LaserResumeFraction)
	{
		bLaserOverheated = false;
		bCanFire = bWantFire;
	}
	if (bCanFire && LaserCooldown <= 0.f && LaserFireRate > 0.f)
	{
		LaserCooldown += 1.f / LaserFireRate;
		FireLaserBolt();
	}
}

void ACrustBucketPawn::FireLaserBolt()
{
	const FVector Origin = GetActorLocation();
	FVector Dir = GetAimDirection();
	FLaserBoltEvent Bolt;
	float HitDist = LaserRangeCm;
	ATrafficObject* Locked = GetLockTarget();
	if (Locked && !Locked->IsDestroyed())
	{
		// Locked: the bolt homes onto the target, whatever stands in the line.
		const FVector To = Locked->GetActorLocation() - Origin;
		Dir = To.GetSafeNormal();
		Bolt.Target = Locked;
		HitDist = FMath::Clamp(static_cast<float>(To.Size() - Locked->GetCollisionRadius()), 0.f, LaserRangeCm);
	}
	else if (UWorld* World = GetWorld())
	{
		// Nearest live traffic object whose sphere the ray crosses within range. Gates, the shell and everything else are ignored.
		for (TActorIterator<ATrafficObject> It(World); It; ++It)
		{
			ATrafficObject* O = *It;
			if (!IsValid(O) || O->IsDestroyed()) { continue; }
			const FVector ToC = O->GetActorLocation() - Origin;
			const double R = O->GetCollisionRadius();
			const double Along = FVector::DotProduct(ToC, Dir);
			const double PerpSq = ToC.SizeSquared() - Along * Along;
			if (PerpSq > R * R || Along + R < 0.0) { continue; }
			const double Entry = FMath::Max(0.0, Along - FMath::Sqrt(R * R - PerpSq));
			if (Entry > LaserRangeCm || Entry >= HitDist) { continue; }
			HitDist = static_cast<float>(Entry);
			Bolt.Target = O;
		}
	}
	const FVector HitPoint = Origin + Dir * HitDist;
	bool bRaisesHeat = false;
	if (Bolt.Target)
	{
		Bolt.bBlocked = Bolt.Target->IsIndestructible();
		if (!Bolt.bBlocked)
		{
			Bolt.bKilled = Bolt.Target->ApplyLaserHit();
		}
		bRaisesHeat = Bolt.Target->GetLaserRule() == ETrafficLaserRule::RaisesHeat;
	}

	// Heat: every bolt, hit or miss.
	LaserCoil = FMath::Min(1.f, LaserCoil + 1.f / FMath::Max(KINDA_SMALL_NUMBER, LaserFireRate * LaserFullSeconds));
	if (LaserCoil >= 1.f - 1.0e-4f)
	{
		LaserCoil = 1.f;
		bLaserOverheated = true;
	}

	// Greybox look: the bolt line from the topper, a spark where it lands, a flash on a kill.
	BeamEndLocal = GetActorTransform().InverseTransformPosition(HitPoint);
	BeamAge = 0.f;
	if (LaserBeam)
	{
		LaserBeam->SetVisibility(true);
		if (!Cast<UMaterialInstanceDynamic>(LaserBeam->GetMaterial(0)))
		{
			if (UMaterialInterface* Base = LaserFxMaterial())
			{
				if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
				{
					MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.35f, 0.9f));
					LaserBeam->SetMaterial(0, MID);
				}
			}
		}
	}
	if (Bolt.Target && Bolt.bBlocked)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			SpawnLaserFx(HitPoint, 1.2f, 0.2f, 0.35f, FLinearColor(1.f, 0.7f, 0.15f), (-Dir + FMath::VRand() * 0.9f) * 2200.f, true);
		}
		SpawnLaserFx(HitPoint, 1.5f, 4.5f, 0.14f, FLinearColor(1.f, 0.95f, 0.7f));
	}
	else if (Bolt.Target)
	{
		SpawnLaserFx(HitPoint, 1.5f, 5.f, 0.16f, FLinearColor(1.f, 0.95f, 0.6f));
		if (Bolt.bKilled)
		{
			SpawnLaserFx(Bolt.Target->GetActorLocation(), 1.5f, Bolt.Target->GetTrafficType() == ETrafficType::Enforcer ? 16.f : 6.f, Bolt.Target->GetTrafficType() == ETrafficType::Enforcer ? 0.6f : 0.35f, bRaisesHeat ? FLinearColor(1.f, 0.1f, 0.05f) : FLinearColor(1.f, 0.8f, 0.2f));
		}
	}

	OnLaserBolt.Broadcast(Bolt);
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_LASER_FIRE")));
	if (Bolt.bKilled)
	{
		SecondsSinceKill = 0.f;
		bLastKillRaisedHeat = bRaisesHeat;
		if (bRaisesHeat && Bolt.Target->IsCivilian()) { ++CivilianKills; }
		if (Bolt.Target->IsCivilian()) { ++CiviliansHit; }
		FLaserKillEvent Kill;
		Kill.Type = Bolt.Target->GetTrafficType();
		Kill.bRaisesHeat = bRaisesHeat;
		Kill.Object = Bolt.Target;
		OnLaserKill.Broadcast(Kill);
		FStarcrustAudio::PlaySfx(FName(TEXT("SFX_LASER_KILL_POP")));

		// Risk and reward (T-074): a kill refills the boost meter. (Scrap and the cargo cloud spill from ATrafficObject::ApplyLaserHit.)
		const FTrafficSpec KillSpec = FTrafficSpec::For(Kill.Type);
		if (KillSpec.KillBoostRefill > 0.f)
		{
			Flight.AddBoostMeter(KillSpec.KillBoostRefill);
			SecondsSinceBoostRefill = 0.f;
		}
	}
}

void ACrustBucketPawn::SpawnLaserFx(const FVector& WorldPos, float StartScale, float EndScale, float Life, const FLinearColor& Colour, const FVector& WorldVel, bool bCube, bool bWorldSpace)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, bCube ? TEXT("/Engine/BasicShapes/Cube.Cube") : TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	if (!bWorldSpace) { C->SetupAttachment(RootComponent); }
	C->SetRelativeLocation(bWorldSpace ? WorldPos : GetActorTransform().InverseTransformPosition(WorldPos));
	C->SetRelativeScale3D(FVector(StartScale));
	if (UMaterialInterface* Base = LaserFxMaterial())
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Colour);
			C->SetMaterial(0, MID);
		}
	}
	C->RegisterComponent();
	FLaserFx Fx;
	Fx.Comp = C;
	Fx.LocalVel = bWorldSpace ? WorldVel : GetActorTransform().InverseTransformVectorNoScale(WorldVel);
	Fx.StartScale = StartScale;
	Fx.EndScale = EndScale;
	Fx.Life = Life;
	LaserFx.Add(Fx);
}

void ACrustBucketPawn::TickLaserFx(float DeltaSeconds)
{
	BeamAge += DeltaSeconds;
	constexpr float BeamLife = 0.11f;
	if (LaserBeam)
	{
		if (BeamAge < BeamLife)
		{
			const FVector Start = TopperMesh ? GetActorTransform().InverseTransformPosition(TopperMesh->Bounds.Origin) : FVector::ZeroVector;
			const FVector Delta = BeamEndLocal - Start;
			const float Len = static_cast<float>(Delta.Size());
			const float Thick = 0.7f * (1.f - BeamAge / BeamLife * 0.6f);
			LaserBeam->SetRelativeLocation(Start + Delta * 0.5f);
			LaserBeam->SetRelativeRotation(Delta.Rotation());
			LaserBeam->SetRelativeScale3D(FVector(Len / 100.f, Thick, Thick));
		}
		else if (LaserBeam->IsVisible())
		{
			LaserBeam->SetVisibility(false);
		}
	}
	for (int32 i = LaserFx.Num() - 1; i >= 0; --i)
	{
		FLaserFx& Fx = LaserFx[i];
		Fx.Age += DeltaSeconds;
		UStaticMeshComponent* C = Fx.Comp.Get();
		if (!C || Fx.Age >= Fx.Life)
		{
			if (C) { C->DestroyComponent(); }
			LaserFx.RemoveAtSwap(i);
			continue;
		}
		const float T = Fx.Age / Fx.Life;
		C->SetRelativeScale3D(FVector(FMath::Lerp(Fx.StartScale, Fx.EndScale, T)));
		if (!Fx.LocalVel.IsNearlyZero())
		{
			C->AddRelativeLocation(Fx.LocalVel * DeltaSeconds);
			C->AddRelativeRotation(FRotator(500.f, 300.f, 200.f) * DeltaSeconds);
		}
	}
}

void ACrustBucketPawn::ClearLaserFx()
{
	for (FLaserFx& Fx : LaserFx)
	{
		if (UStaticMeshComponent* C = Fx.Comp.Get()) { C->DestroyComponent(); }
	}
	LaserFx.Reset();
	BeamAge = 1.0e6f;
	if (LaserBeam) { LaserBeam->SetVisibility(false); }
}

void ACrustBucketPawn::CbSpawnTraffic(int32 Type, int32 Lane, float AheadMeters, float Speed)
{
	ATunnelTrack* Tunnel = FindTunnelIn(GetWorld());
	if (!Tunnel) { return; }
	if (ATrafficObject* O = GetWorld()->SpawnActor<ATrafficObject>())
	{
		O->InitOnTrack(Tunnel, static_cast<ETrafficType>(FMath::Clamp(Type, 0, 6)), static_cast<ETunnelLane>(FMath::Clamp(Lane, 0, 4)),
			Tunnel->GetClosestDistanceAlongTunnel(GetActorLocation()) + AheadMeters * 100.f, Speed);
	}
}

// ------------------------------------------------------------------------------------------------ Warp greybox look

void ACrustBucketPawn::ClearStyleFx()
{
	if (WarpTrail) { WarpTrail->SetVisibility(false); }
}

void ACrustBucketPawn::TickStyleFx(float DeltaSeconds)
{
	if (!StyleDrive)
	{
		return;
	}
	const bool bAlive = !bBlownUp;

	// Warp: the blue streak behind the ship, stretching and then trailing off through the jump.
	const bool bJump = bAlive && StyleDrive->IsWarpJumping();
	WarpTrail->SetVisibility(bJump);
	if (bJump)
	{
		const float P = StyleDrive->GetActiveProgress();
		WarpTrail->SetRelativeLocation(FVector(-1200.f - 2000.f * FMath::Sin(P * PI), 0.f, 0.f));
		WarpTrail->SetRelativeScale3D(FVector(24.f + 40.f * FMath::Sin(P * PI), 1.f, 1.f));
	}
}
