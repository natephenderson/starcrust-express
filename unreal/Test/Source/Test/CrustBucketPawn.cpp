#include "CrustBucketPawn.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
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
#include "WarpDriveComponent.h"
#include "PowerUpInventoryComponent.h"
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

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(Collision);
	SpringArm->TargetArmLength = CameraArmLength;
	SpringArm->SocketOffset = FVector(0.f, 0.f, 200.f);
	SpringArm->bDoCollisionTest = true;
	SpringArm->ProbeSize = 20.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 8.f;
	SpringArm->bEnableCameraRotationLag = true;
	SpringArm->CameraRotationLagSpeed = 6.f;
	SpringArm->bInheritRoll = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->SetRelativeRotation(FRotator(CameraLookAheadPitch, 0.f, 0.f)); // look slightly ahead of the ship, not at it
	Camera->FieldOfView = 75.f;

	WarpDrive = CreateDefaultSubobject<UWarpDriveComponent>(TEXT("WarpDrive"));
	Inventory = CreateDefaultSubobject<UPowerUpInventoryComponent>(TEXT("Inventory"));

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
	// Glowing palette-blue trail (the instance is created by Scripts/build_m1_greybox.py; without it the plain cube shows).
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TrailMaterial(TEXT("/Game/Art/M1/MI_WarpTrail.MI_WarpTrail"));
	if (TrailMaterial.Succeeded())
	{
		WarpTrail->SetMaterial(0, TrailMaterial.Object);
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

void ACrustBucketPawn::CbTeleport(float XMeters, float YMeters, float ZMeters)
{
	SetActorLocation(FVector(XMeters, YMeters, ZMeters) * 100.0);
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

	Flight.CruiseSpeed = CruiseSpeed;
	Flight.BoostSpeed = BoostSpeed;
	Flight.AirbrakeSpeed = AirbrakeSpeed;
	Flight.Accel = Accel;
	Flight.TurnRate = TurnRate;
	Flight.MaxPitchDeg = MaxPitchDeg;
	Flight.AutoLevelRate = AutoLevelRate;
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

	SpringArm->TargetArmLength = CameraArmLength;
	Camera->SetRelativeRotation(FRotator(CameraLookAheadPitch, 0.f, 0.f));
}

void ACrustBucketPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SecondsSinceRingHit += DeltaSeconds;

	if (IsWarping())
	{
		// Locked to the warp: steering is ignored, nothing is swept (hazards are passed through), flight speed is untouched.
		WarpDrive->Advance(DeltaSeconds);
		const float Pop = FMath::Sin(WarpDrive->GetProgress() * PI);
		Camera->SetFieldOfView(Flight.GetCameraFOV() + WarpFOVPop * Pop);
		WarpTrail->SetVisibility(WarpDrive->IsWarping());
		return;
	}
	WarpTrail->SetVisibility(false);

	Flight.Step(DeltaSeconds, Input);
	Input.bLevelOut = false; // a tap: consumed (the model latches it)
	HazardCooldownLeft = FMath::Max(0.f, HazardCooldownLeft - DeltaSeconds);

	SetActorRotation(Flight.GetOrientation());

	FHitResult Hit;
	AddActorWorldOffset(Flight.GetForward() * Flight.GetSpeed() * DeltaSeconds, true, &Hit);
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

	Camera->SetFieldOfView(Flight.GetCameraFOV());
	// Extra Crispy flame trail: full length through the hold, shrinking away over the ease-down.
	{
		const float Len = Flight.IsExtraCrispy() ? 1.f : (Flight.IsCoolingDown() ? FMath::Clamp((Flight.GetSpeed() - Flight.CruiseSpeed) / FMath::Max(Flight.BoostSpeed - Flight.CruiseSpeed, 1.f), 0.f, 1.f) : 0.f);
		CrispyTrail->SetVisibility(Len > 0.01f);
		// About 10 m long at full length, thin enough that the chase camera still sees past it.
		CrispyTrail->SetRelativeScale3D(FVector(10.f * FMath::Max(Len, 0.01f), 0.5f, 0.5f));
		CrispyTrail->SetRelativeLocation(FVector(-160.f - 500.f * Len, 0.f, -40.f));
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
	AirbrakeAction = NewObject<UInputAction>(this, TEXT("IA_Airbrake"));
	AirbrakeAction->ValueType = EInputActionValueType::Boolean;
	UsePowerUpAction = NewObject<UInputAction>(this, TEXT("IA_UsePowerUp"));
	UsePowerUpAction->ValueType = EInputActionValueType::Boolean;
	LevelOutAction = NewObject<UInputAction>(this, TEXT("IA_LevelOut"));
	LevelOutAction->ValueType = EInputActionValueType::Boolean;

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
	Add(SteerAction, EKeys::Mouse2D, false, false, MouseSteerScale);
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

	Add(BoostAction, EKeys::Gamepad_RightTriggerAxis, false, false);
	Add(BoostAction, EKeys::LeftShift, false, false);
	Add(AirbrakeAction, EKeys::Gamepad_LeftTriggerAxis, false, false);
	Add(AirbrakeAction, EKeys::LeftControl, false, false);
	// Press-once actions: holding the button must not repeat-fire.
	auto AddPressed = [this](UInputAction* Action, const FKey& Key)
	{
		FEnhancedActionKeyMapping& M = MappingContext->MapKey(Action, Key);
		M.Triggers.Add(NewObject<UInputTriggerPressed>(this));
	};
	AddPressed(UsePowerUpAction, EKeys::Gamepad_FaceButton_Bottom);
	AddPressed(UsePowerUpAction, EKeys::SpaceBar);
	// Level out: tap C or click the left stick (L3).
	AddPressed(LevelOutAction, EKeys::C);
	AddPressed(LevelOutAction, EKeys::Gamepad_LeftThumbstick);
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
		EIC->BindActionInstanceLambda(AirbrakeAction, ETriggerEvent::Triggered, [this](const FInputActionInstance&) { Input.bAirbrake = true; });
		EIC->BindActionInstanceLambda(AirbrakeAction, ETriggerEvent::Completed, [this](const FInputActionInstance&) { Input.bAirbrake = false; });

		EIC->BindActionInstanceLambda(UsePowerUpAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { UsePowerUp(); });
		EIC->BindActionInstanceLambda(LevelOutAction, ETriggerEvent::Started, [this](const FInputActionInstance&) { Input.bLevelOut = true; });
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
