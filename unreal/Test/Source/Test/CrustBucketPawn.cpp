#include "CrustBucketPawn.h"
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
#include "WarpDriveComponent.h"
#include "PowerUpInventoryComponent.h"
#include "ShipLeanComponent.h"
#include "DeliveryDropZone.h"
#include "DeliveryOrder.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "EngineUtils.h"

ACrustBucketPawn::ACrustBucketPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(160.f);
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Collision;

	// Crust Bucket art (T-016/T-017): four meshes authored on one shared origin, so all four sit at the same relative transform.
	// The common offset only recentres the saucer on the collision sphere.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HullAsset(TEXT("/Game/Art/CrustBucket/SM_CrustBucket_Hull.SM_CrustBucket_Hull"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DomeAsset(TEXT("/Game/Art/CrustBucket/SM_CrustBucket_Dome.SM_CrustBucket_Dome"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TopperAsset(TEXT("/Game/Art/CrustBucket/SM_CrustBucket_Topper.SM_CrustBucket_Topper"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PilotAsset(TEXT("/Game/Art/CrustBucket/SM_Pip_Seated.SM_Pip_Seated"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	auto MakeMesh = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Collision);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetRelativeLocation(FVector(0.f, 0.f, -60.f));
		C->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // models are authored with the thrusters on +Y; the ship flies along +X
		C->SetStaticMesh(Mesh);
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
	SpringArm->SocketOffset = FVector(0.f, 0.f, 200.f);
	SpringArm->bDoCollisionTest = true;
	SpringArm->ProbeSize = 20.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 8.f;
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

	WarpDrive = CreateDefaultSubobject<UWarpDriveComponent>(TEXT("WarpDrive"));
	Inventory = CreateDefaultSubobject<UPowerUpInventoryComponent>(TEXT("Inventory"));
	Lean = CreateDefaultSubobject<UShipLeanComponent>(TEXT("Lean"));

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

void ACrustBucketPawn::CbGiveWarp()
{
	Inventory->AddCharge();
}

void ACrustBucketPawn::CbWarp()
{
	UsePowerUp();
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

void ACrustBucketPawn::CbSteer(float X, float Y)
{
	Input.Steer = FVector2D(X, Y);
}

void ACrustBucketPawn::CbBrake(int32 Held)
{
	Input.bBrake = Held != 0;
}

void ACrustBucketPawn::CbPan(float X, float Y)
{
	PanStick = FVector2D(X, Y);
}

void ACrustBucketPawn::CbTeleport(float XMeters, float YMeters, float ZMeters)
{
	SetActorLocation(FVector(XMeters, YMeters, ZMeters) * 100.0);
}

float ACrustBucketPawn::GetVisualLeanDeg() const
{
	return Lean ? Lean->GetLeanDeg() : 0.f;
}

bool ACrustBucketPawn::IsWarping() const
{
	return WarpDrive && WarpDrive->IsWarping();
}

bool ACrustBucketPawn::UsePowerUp()
{
	OnUsePowerUpRequested.Broadcast();
	return WarpDrive && WarpDrive->TryUse(Flight.GetForward());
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
	const FVector OldForward = Flight.GetForward();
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

void ACrustBucketPawn::BeginPlay()
{
	Super::BeginPlay();

	Flight.TopSpeed = TopSpeed;
	Flight.BoostSpeed = BoostSpeed;
	Flight.Accel = Accel;
	Flight.BrakeDecel = BrakeDecel;
	Flight.TurnRate = TurnRate;
	Flight.LevelOutRate = LevelOutRate;
	Flight.BoostDrainPerSec = BoostDrainPerSec;
	Flight.BoostRefillPerSec = BoostRefillPerSec;
	Flight.ExtraCrispySpeedFraction = ExtraCrispySpeedFraction;
	Flight.ExtraCrispyHoldSec = ExtraCrispyHoldSec;
	Flight.ExtraCrispyEaseSec = ExtraCrispyEaseSec;
	Flight.ExtraCrispyMaxHoldSec = ExtraCrispyMaxHoldSec;
	Flight.RingMeterBonus = RingMeterBonus;
	Flight.RingHoldExtendSec = RingHoldExtendSec;
	Flight.SetOrientation(GetActorQuat());
	Lean->SetTargets({ SaucerMesh, DomeMesh, TopperMesh, PilotMesh });

	SpringArm->TargetArmLength = CameraArmLength;
	Camera->SetRelativeRotation(FRotator(CameraLookAheadPitch, 0.f, 0.f));
	Camera->PostProcessBlendWeight = 1.f;
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = MotionBlurAmount;
	BaseCollisionRadius = Collision->GetUnscaledSphereRadius();
}

void ACrustBucketPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SecondsSinceRingHit += DeltaSeconds;
	SecondsSinceRoll += DeltaSeconds;

	UpdateChord(DeltaSeconds);
	UpdateCameraPan(DeltaSeconds);

	// Visual lean: from the yaw input only (a steer vector longer than 1 is scaled down like the flight model does).
	{
		FVector2D Steer = Input.Steer.ContainsNaN() ? FVector2D::ZeroVector : Input.Steer;
		const double Len = Steer.Size();
		if (Len > 1.0)
		{
			Steer /= Len;
		}
		Lean->Advance(DeltaSeconds, IsWarping() ? 0.f : static_cast<float>(Steer.X));
	}

	if (IsWarping())
	{
		// Locked to the warp: steering is ignored, nothing is swept (hazards are passed through), flight speed is untouched.
		WarpDrive->Advance(DeltaSeconds);
		const float Pop = FMath::Sin(WarpDrive->GetProgress() * PI);
		Camera->SetFieldOfView(Flight.GetCameraFOV() + WarpFOVPop * Pop);
		WarpTrail->SetVisibility(WarpDrive->IsWarping());
		UpdateCameraAim();
		return;
	}
	WarpTrail->SetVisibility(false);

	if (DebugThrusterFrames > 0 && --DebugThrusterFrames == 0)
	{
		// A CbThruster tap ends after its frames (a real button release is handled by the input action).
		Flight.Step(DeltaSeconds, Input);
		Input.bThruster = false;
		Input.Steer = FVector2D::ZeroVector;
	}
	else
	{
		Flight.Step(DeltaSeconds, Input);
	}
	Input.bLevelOut = false; // a tap: consumed (the model latches it)
	if (Flight.GetBarrelRollCount() != SeenRollCount)
	{
		SeenRollCount = Flight.GetBarrelRollCount();
		SecondsSinceRoll = 0.f;
		OnBarrelRollStarted.Broadcast(Flight.GetLastBarrelRollDirection());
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

	FHitResult Hit;
	AddActorWorldOffset((Flight.GetForward() * Flight.GetSpeed() + Flight.GetManeuverVelocity()) * DeltaSeconds, true, &Hit);
	if (Hit.bBlockingHit)
	{
		if (HazardCooldownLeft <= 0.f)
		{
			NotifyHazardHit();
			HazardCooldownLeft = HazardCooldown;
		}
		// Bounce: reflect heading off the surface, keeping the ship's up vector.
		const FVector Fwd = Flight.GetForward();
		const FVector Reflected = (Fwd - 2.0 * FVector::DotProduct(Fwd, Hit.ImpactNormal) * Hit.ImpactNormal).GetSafeNormal();
		if (!Reflected.IsNearlyZero())
		{
			Flight.SetOrientation(FRotationMatrix::MakeFromXZ(Reflected, GetActorUpVector()).ToQuat());
			SetActorRotation(Flight.GetOrientation());
		}
		AddActorWorldOffset(Hit.ImpactNormal * 10.0);
	}

	UpdateCameraAim();
	Camera->SetFieldOfView(Flight.GetCameraFOV());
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
	UsePowerUpAction = NewObject<UInputAction>(this, TEXT("IA_UsePowerUp"));
	UsePowerUpAction->ValueType = EInputActionValueType::Boolean;
	LevelOutAction = NewObject<UInputAction>(this, TEXT("IA_LevelOut"));
	LevelOutAction->ValueType = EInputActionValueType::Boolean;
	ThrusterAction = NewObject<UInputAction>(this, TEXT("IA_Thruster"));
	ThrusterAction->ValueType = EInputActionValueType::Boolean;
	CyclePowerUpAction = NewObject<UInputAction>(this, TEXT("IA_CyclePowerUp"));
	CyclePowerUpAction->ValueType = EInputActionValueType::Boolean;
	CameraPanAction = NewObject<UInputAction>(this, TEXT("IA_CameraPan"));
	CameraPanAction->ValueType = EInputActionValueType::Axis2D;
	RecentreAction = NewObject<UInputAction>(this, TEXT("IA_Recentre"));
	RecentreAction->ValueType = EInputActionValueType::Boolean;
	LookBackAction = NewObject<UInputAction>(this, TEXT("IA_LookBack"));
	LookBackAction->ValueType = EInputActionValueType::Boolean;
	HonkAction = NewObject<UInputAction>(this, TEXT("IA_Honk"));
	HonkAction->ValueType = EInputActionValueType::Boolean;
	PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
	PauseAction->ValueType = EInputActionValueType::Boolean;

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
		// The mouse steers, except while the right mouse button is held: then the same movement pans the camera (read in UpdateCameraPan).
		FEnhancedActionKeyMapping& Mouse = MappingContext->MapKey(SteerAction, EKeys::Mouse2D);
		UInputModifierZeroWhileKeyHeld* Gate = NewObject<UInputModifierZeroWhileKeyHeld>(this);
		Gate->Key = EKeys::RightMouseButton;
		Gate->PanTarget = this;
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

	// Thruster: one button, the direction held with it picks the maneuver (read by the flight model on the press).
	Add(ThrusterAction, EKeys::Gamepad_FaceButton_Bottom, false, false);
	Add(ThrusterAction, EKeys::SpaceBar, false, false);
	// Boost: B, Left Shift. The right trigger is deliberately unbound (reserved for shooting).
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

	// Camera pan: right stick (radial dead zone, TUNE). Holding the right mouse button pans with the mouse; that key is mapped here so it
	// shows up as the pan binding, but its value is zeroed: UpdateCameraPan reads the button and the mouse delta directly.
	{
		FEnhancedActionKeyMapping& Stick = MappingContext->MapKey(CameraPanAction, EKeys::Gamepad_Right2D);
		UInputModifierDeadZone* DZ = NewObject<UInputModifierDeadZone>(this);
		DZ->Type = EDeadZoneType::Radial;
		DZ->LowerThreshold = CameraPanDeadZone;
		DZ->UpperThreshold = 1.0f;
		Stick.Modifiers.Insert(DZ, 0);
	}
	MappingContext->MapKey(CameraPanAction, EKeys::RightMouseButton).Modifiers.Add(NewObject<UInputModifierAlwaysZero>(this));
	// L3 and R3: Recentre and Look back act through the chord timing in UpdateChord (they must wait to see whether the other click follows),
	// so these two mappings carry a zero value and never fire the actions by themselves. Middle mouse and V act at once.
	MappingContext->MapKey(RecentreAction, EKeys::Gamepad_LeftThumbstick).Modifiers.Add(NewObject<UInputModifierAlwaysZero>(this));
	MappingContext->MapKey(LookBackAction, EKeys::Gamepad_RightThumbstick).Modifiers.Add(NewObject<UInputModifierAlwaysZero>(this));

	// Press-once actions: holding the button must not repeat-fire.
	auto AddPressed = [this](UInputAction* Action, const FKey& Key)
	{
		FEnhancedActionKeyMapping& M = MappingContext->MapKey(Action, Key);
		M.Triggers.Add(NewObject<UInputTriggerPressed>(this));
	};
	AddPressed(UsePowerUpAction, EKeys::Gamepad_FaceButton_Top);
	AddPressed(UsePowerUpAction, EKeys::F);
	AddPressed(CyclePowerUpAction, EKeys::Gamepad_FaceButton_Left);
	AddPressed(CyclePowerUpAction, EKeys::MouseWheelAxis);
	AddPressed(RecentreAction, EKeys::MiddleMouseButton);
	Add(LookBackAction, EKeys::V, false, false);
	AddPressed(LevelOutAction, EKeys::C);
	AddPressed(HonkAction, EKeys::Gamepad_DPad_Right);
	AddPressed(HonkAction, EKeys::H);
	AddPressed(PauseAction, EKeys::Gamepad_Special_Right);
	AddPressed(PauseAction, EKeys::Escape);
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

		EIC->BindActionInstanceLambda(BoostAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bBoost = true; });
		EIC->BindActionInstanceLambda(BoostAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bBoost = false; });
		EIC->BindActionInstanceLambda(BrakeAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bBrake = true; });
		EIC->BindActionInstanceLambda(BrakeAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bBrake = false; });
		EIC->BindActionInstanceLambda(SharpTurnLeftAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bSharpTurnLeft = true; });
		EIC->BindActionInstanceLambda(SharpTurnLeftAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bSharpTurnLeft = false; });
		EIC->BindActionInstanceLambda(SharpTurnRightAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bSharpTurnRight = true; });
		EIC->BindActionInstanceLambda(SharpTurnRightAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bSharpTurnRight = false; });

		EIC->BindActionInstanceLambda(ThrusterAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bThruster = true; });
		EIC->BindActionInstanceLambda(ThrusterAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bThruster = false; });

		EIC->BindActionInstanceLambda(UsePowerUpAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { UsePowerUp(); });
		EIC->BindActionInstanceLambda(CyclePowerUpAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { OnCyclePowerUpRequested.Broadcast(); });
		EIC->BindActionInstanceLambda(HonkAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { OnHonkRequested.Broadcast(); });
		EIC->BindActionInstanceLambda(PauseAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { OnPauseRequested.Broadcast(); });
		EIC->BindActionInstanceLambda(LevelOutAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { RequestLevelOut(); });
		EIC->BindActionInstanceLambda(RecentreAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { RecentreCamera(); });
		EIC->BindActionInstanceLambda(LookBackAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { bLookBackKey = true; });
		EIC->BindActionInstanceLambda(LookBackAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { bLookBackKey = false; });
		EIC->BindAction(CameraPanAction, ETriggerEvent::Triggered, this, &ACrustBucketPawn::OnCameraPanInput);
		EIC->BindAction(CameraPanAction, ETriggerEvent::Completed, this, &ACrustBucketPawn::OnCameraPanInput);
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

void ACrustBucketPawn::OnCameraPanInput(const FInputActionValue& Value)
{
	PanStick = Value.Get<FVector2D>();
}

void ACrustBucketPawn::AddMousePan(float Mx, float My)
{
	MousePanPending += FVector2D(Mx, My);
}

void ACrustBucketPawn::RequestLevelOut()
{
	Input.bLevelOut = true;
	OnLevelOutRequested.Broadcast();
}

void ACrustBucketPawn::RecentreCamera()
{
	CameraPan = FVector2D::ZeroVector;
	OnCameraRecentred.Broadcast();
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

	// A short R3 tap does nothing (look back lasts while held). A short L3 tap still recentres when its window ends.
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
			RecentreCamera();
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

void ACrustBucketPawn::UpdateCameraPan(float DeltaSeconds)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bMouseDrag = bCameraPanEnabled && PC && PC->IsInputKeyDown(EKeys::RightMouseButton);
	const FVector2D Stick = bCameraPanEnabled ? PanStick : FVector2D::ZeroVector;

	if (bMouseDrag)
	{
		CameraPan += MousePanPending * CameraPanMouseScale;
	}
	else
	{
		// Stick at full push = the limit. Let go and it eases back to centre.
		const FVector2D Target(Stick.X * CameraPanMaxYaw, Stick.Y * (Stick.Y > 0.0 ? CameraPanMaxUp : CameraPanMaxDown));
		const float Alpha = 1.f - FMath::Exp(-DeltaSeconds / FMath::Max(CameraPanEaseSec, UE_KINDA_SMALL_NUMBER));
		CameraPan += (Target - CameraPan) * Alpha;
		if (Target.IsNearlyZero() && CameraPan.IsNearlyZero(0.05))
		{
			CameraPan = FVector2D::ZeroVector;
		}
	}
	MousePanPending = FVector2D::ZeroVector;
	CameraPan.X = FMath::Clamp(CameraPan.X, -CameraPanMaxYaw, CameraPanMaxYaw);
	CameraPan.Y = FMath::Clamp(CameraPan.Y, -CameraPanMaxDown, CameraPanMaxUp);

	UpdateCameraAim();
}

void ACrustBucketPawn::UpdateCameraAim()
{
	// The spring arm orbits the ship; its own rotation lag smooths the swing. Look back points the arm straight along the tail.
	// It follows the ship's orientation WITHOUT the barrel roll's spin (loops, pitch and manual roll still count; the lean is mesh-only).
	const bool bBack = IsLookingBack();
	const FRotator Pan(bBack ? 0.f : CameraPan.Y, bBack ? 180.f : CameraPan.X, 0.f);
	SpringArm->SetWorldRotation(Flight.GetCameraOrientation() * Pan.Quaternion());
}
