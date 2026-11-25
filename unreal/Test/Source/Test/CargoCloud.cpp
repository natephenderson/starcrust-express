#include "CargoCloud.h"
#include "CrustBucketPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

ACargoCloud::ACargoCloud()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACargoCloud::BeginPlay()
{
	Super::BeginPlay();
	// Greybox look: a sparkly, translucent blob of little boxes that twinkle.
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/T2/M_EnforcerBeam.M_EnforcerBeam"), nullptr, LOAD_Quiet | LOAD_NoWarn);
	FRandomStream Rand(GetUniqueID());
	const FLinearColor Colours[] = { FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(1.f, 0.4f, 0.9f), FLinearColor(0.4f, 1.f, 0.9f) };
	for (int32 i = 0; i < BoxCount; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Cube);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(RootComponent);
		if (Base)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this))
			{
				MID->SetVectorParameterValue(TEXT("Color"), Colours[i % 3]);
				MID->SetScalarParameterValue(TEXT("Opacity"), 0.6f);
				C->SetMaterial(0, MID);
			}
		}
		C->RegisterComponent();
		FBox B;
		B.Comp = C;
		B.Home = Rand.VRand() * RadiusCm * 0.8f * FMath::Pow(Rand.FRand(), 0.4f);
		B.Phase = Rand.FRand() * 6.28f;
		B.Size = Rand.FRandRange(0.6f, 2.2f);
		C->SetRelativeLocation(B.Home);
		Boxes.Add(B);
	}
}

void ACargoCloud::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	for (FBox& B : Boxes)
	{
		const float Twinkle = 0.5f + 0.5f * FMath::Sin(Age * 7.f + B.Phase);
		B.Comp->SetRelativeScale3D(FVector(B.Size * (0.3f + 0.7f * Twinkle)));
		B.Comp->SetRelativeLocation(B.Home + FVector(0.f, 0.f, 60.f * FMath::Sin(Age * 1.5f + B.Phase)));
		B.Comp->AddLocalRotation(FRotator(90.f, 140.f, 0.f) * DeltaSeconds);
	}
	if (!bCollected)
	{
		for (TActorIterator<ACrustBucketPawn> It(GetWorld()); It; ++It)
		{
			ACrustBucketPawn* Pawn = *It;
			if (FVector::Dist(Pawn->GetActorLocation(), GetActorLocation()) < RadiusCm + Pawn->GetShipRadius())
			{
				bCollected = true;
				Pawn->NotifyCargoCloudCollected();
				break;
			}
		}
	}
	if (bCollected || Age > LifeSec)
	{
		Destroy();
	}
}
