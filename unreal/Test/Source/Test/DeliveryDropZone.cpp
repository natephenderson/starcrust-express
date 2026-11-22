#include "DeliveryDropZone.h"
#include "DeliveryOrder.h"
#include "CrustBucketPawn.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ADeliveryDropZone::ADeliveryDropZone()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(500.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	RootComponent = Trigger;

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Trigger);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetRelativeScale3D(FVector(10.f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Marker->SetStaticMesh(Cube.Object);
	}
	Marker->SetVisibility(false);
}

void ADeliveryDropZone::BeginPlay()
{
	Super::BeginPlay();
	if (AutoStartFare > 0)
	{
		StartOrder(AutoStartFare, AutoStartTimerSec);
	}
}

UDeliveryOrder* ADeliveryDropZone::StartOrder(int32 Fare, float TimerSec)
{
	ActiveOrder = NewObject<UDeliveryOrder>(this);
	ActiveOrder->Start(Fare, TimerSec);
	return ActiveOrder;
}

void ADeliveryDropZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (ActiveOrder)
	{
		ActiveOrder->Tick(DeltaSeconds);
	}
}

void ADeliveryDropZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (ActiveOrder && !ActiveOrder->IsComplete() && Cast<ACrustBucketPawn>(OtherActor))
	{
		const EDeliveryTier Tier = ActiveOrder->GetTier();
		const FDeliveryPayout Payout = ActiveOrder->Complete();
		OnOrderDelivered.Broadcast(Payout, Tier);
	}
}
