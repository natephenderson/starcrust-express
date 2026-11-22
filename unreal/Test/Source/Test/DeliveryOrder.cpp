#include "DeliveryOrder.h"

void UDeliveryOrder::Start(int32 InFare, float InTimerSec)
{
	Fare = InFare;
	TimerSec = InTimerSec;
	Remaining = InTimerSec;
	bComplete = false;
}

void UDeliveryOrder::Tick(float Dt)
{
	if (!bComplete)
	{
		Remaining -= Dt;
	}
}

EDeliveryTier UDeliveryOrder::GetTier() const
{
	return FDeliveryRules::GetTier(TimerSec > 0.f ? Remaining / TimerSec : 0.f);
}

FDeliveryPayout UDeliveryOrder::Complete()
{
	if (bComplete)
	{
		return FDeliveryPayout();
	}
	bComplete = true;
	return FDeliveryRules::ComputePayout(Fare, GetTier());
}
