#include "PowerUpInventoryComponent.h"

bool UPowerUpInventoryComponent::AddCharge()
{
	if (Charges >= Slots)
	{
		return false;
	}
	++Charges;
	return true;
}

bool UPowerUpInventoryComponent::ConsumeCharge()
{
	if (Charges <= 0)
	{
		return false;
	}
	--Charges;
	return true;
}
