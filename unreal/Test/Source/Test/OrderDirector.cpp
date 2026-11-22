#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "DeliveryDropZone.h"
#include "EngineUtils.h"

AOrderDirector::AOrderDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AOrderDirector::BeginPlay()
{
	Super::BeginPlay();
	if (bAutoStartShift && Orders.Num() > 0)
	{
		StartShift();
	}
}

void AOrderDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Flow.Tick(DeltaSeconds);
	SinceResult += DeltaSeconds;
}

void AOrderDirector::StartShift()
{
	Index = 0;
	Delivered = 0;
	QuickPickups = 0;
	bShiftComplete = false;
	LastPayout = FDeliveryPayout();
	LastTier = EDeliveryTier::Blazing;
	LastResult = EPickupResult::Ignored;
	LastShopId = NAME_None;
	SinceResult = 1000.f;
	Flow = FOrderFlow();
	if (Orders.Num() > 0)
	{
		Flow.Call(Orders[0]);
	}
}

EPickupResult AOrderDirector::NotifyHatchPassed(FName ShopId)
{
	const EPickupResult Result = Flow.TryPickup(ShopId);
	if (Result != EPickupResult::Ignored)
	{
		LastResult = Result;
		LastShopId = ShopId;
		SinceResult = 0.f;
	}
	if (Result == EPickupResult::PickedUpQuick)
	{
		++QuickPickups;
	}
	return Result;
}

bool AOrderDirector::NotifyCustomerReached(FName CustomerId)
{
	FDeliveryPayout Payout;
	EDeliveryTier Tier = EDeliveryTier::Blazing;
	if (!Flow.TryDeliver(CustomerId, Payout, Tier))
	{
		return false;
	}
	LastPayout = Payout;
	LastTier = Tier;
	++Delivered;
	if (Index + 1 < Orders.Num())
	{
		++Index;
		Flow.Call(Orders[Index]); // the next call comes right after the drop
	}
	else
	{
		bShiftComplete = true;
	}
	OnOrderDelivered.Broadcast(Payout, Tier);
	return true;
}

bool AOrderDirector::GetMarkerTargetLocation(FVector& Out) const
{
	UWorld* World = GetWorld();
	const FName Id = Flow.GetTargetId();
	if (!World || Id.IsNone())
	{
		return false;
	}
	if (Flow.GetState() == EOrderState::Called)
	{
		for (TActorIterator<APlorzodShop> It(World); It; ++It)
		{
			if (It->ShopId == Id)
			{
				Out = It->GetActorLocation();
				return true;
			}
		}
	}
	else
	{
		for (TActorIterator<ADeliveryDropZone> It(World); It; ++It)
		{
			if (It->CustomerId == Id)
			{
				Out = It->GetActorLocation();
				return true;
			}
		}
	}
	return false;
}
