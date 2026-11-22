#include "OrderFlow.h"

void FOrderFlow::Call(const FOrderSpec& InSpec)
{
	Spec = InSpec;
	State = EOrderState::Called;
	PickupElapsed = 0.f;
	Remaining = InSpec.TimerSec;
	bQuick = false;
}

void FOrderFlow::Tick(float Dt)
{
	if (State == EOrderState::Called)
	{
		PickupElapsed += Dt;
	}
	else if (State == EOrderState::PickedUp)
	{
		Remaining -= Dt;
	}
}

EPickupResult FOrderFlow::TryPickup(FName ShopId)
{
	if (State != EOrderState::Called)
	{
		return EPickupResult::Ignored;
	}
	if (ShopId.IsNone() || ShopId != Spec.ShopId)
	{
		return EPickupResult::WrongShop;
	}
	State = EOrderState::PickedUp;
	Remaining = Spec.TimerSec;
	bQuick = FDeliveryRules::IsQuickPickup(PickupElapsed, Spec.PickupParSec);
	return bQuick ? EPickupResult::PickedUpQuick : EPickupResult::PickedUp;
}

bool FOrderFlow::TryDeliver(FName CustomerId, FDeliveryPayout& OutPayout, EDeliveryTier& OutTier)
{
	if (State != EOrderState::PickedUp || CustomerId != Spec.CustomerId)
	{
		return false;
	}
	OutTier = FDeliveryRules::GetTier(Spec.TimerSec > 0.f ? Remaining / Spec.TimerSec : 0.f);
	OutPayout = FDeliveryRules::ComputePayout(Spec.Fare, OutTier, bQuick);
	State = EOrderState::Delivered;
	return true;
}

FName FOrderFlow::GetTargetId() const
{
	switch (State)
	{
	case EOrderState::Called: return Spec.ShopId;
	case EOrderState::PickedUp: return Spec.CustomerId;
	default: return NAME_None;
	}
}
