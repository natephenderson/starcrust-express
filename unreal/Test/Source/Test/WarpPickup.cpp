#include "WarpPickup.h"
#include "StyleDriveComponent.h"
#include "CrustBucketPawn.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"

AWarpPickup::AWarpPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(250.f);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	RootComponent = Trigger;

	// Placeholder: a spinning cube.
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(1.5f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
}

void AWarpPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bAvailable)
	{
		Mesh->AddRelativeRotation(FRotator(0.f, 90.f * DeltaSeconds, 0.f));
	}
}

void AWarpPickup::SetAvailable(bool bNewAvailable)
{
	bAvailable = bNewAvailable;
	Mesh->SetVisibility(bNewAvailable);
	Trigger->SetGenerateOverlapEvents(bNewAvailable);
}

void AWarpPickup::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (!bAvailable || !Cast<ACrustBucketPawn>(OtherActor))
	{
		return;
	}
	UStyleDriveComponent* Style = OtherActor->FindComponentByClass<UStyleDriveComponent>();
	if (Style && !Style->IsStyleFull())
	{
		Style->AddStyleCharge(StyleCharge);
		SetAvailable(false);
		GetWorldTimerManager().SetTimer(RespawnTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { SetAvailable(true); }), RespawnSec, false);
	}
}
