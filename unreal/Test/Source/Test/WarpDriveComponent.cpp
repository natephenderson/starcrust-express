#include "WarpDriveComponent.h"
#include "PowerUpInventoryComponent.h"
#include "GameFramework/Actor.h"

UWarpDriveComponent::UWarpDriveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UWarpDriveComponent::TryUse(const FVector& Forward)
{
	AActor* Owner = GetOwner();
	if (!Owner || Model.IsWarping())
	{
		return false;
	}
	UPowerUpInventoryComponent* Inv = Owner->FindComponentByClass<UPowerUpInventoryComponent>();
	if (!Inv || Inv->GetCharges() <= 0)
	{
		return false;
	}
	if (!Model.Start(Owner->GetActorLocation(), Forward.GetSafeNormal()))
	{
		return false;
	}
	Inv->ConsumeCharge();
	return true;
}

void UWarpDriveComponent::Advance(float Dt)
{
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorLocation(Model.Step(Dt), false);
	}
}
