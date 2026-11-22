#include "DeliveryRules.h"

float FDeliveryRules::ComputeTimer(float ParDistanceCm, float CruiseSpeedCmPerSec, float GraceSec)
{
	const float Travel = CruiseSpeedCmPerSec > KINDA_SMALL_NUMBER ? ParDistanceCm / CruiseSpeedCmPerSec : 0.f;
	return Travel + GraceSec;
}

EDeliveryTier FDeliveryRules::GetTier(float RemainingFraction)
{
	if (RemainingFraction >= 0.70f) return EDeliveryTier::Blazing;
	if (RemainingFraction >= 0.40f) return EDeliveryTier::Hot;
	if (RemainingFraction >= 0.15f) return EDeliveryTier::Warm;
	if (RemainingFraction > 0.f) return EDeliveryTier::Lukewarm;
	return EDeliveryTier::Late;
}

FDeliveryPayout FDeliveryRules::ComputePayout(int32 Fare, EDeliveryTier Tier, bool bQuickPickup)
{
	FDeliveryPayout Out;
	float Share = 0.f;
	switch (Tier)
	{
	case EDeliveryTier::Blazing:  Share = 1.0f; break;
	case EDeliveryTier::Hot:      Share = 0.6f; break;
	case EDeliveryTier::Warm:     Share = 0.3f; break;
	case EDeliveryTier::Lukewarm: Share = 0.1f; break;
	case EDeliveryTier::Late:     return Out;
	}
	Out.Fare = Fare;
	Out.Tip = FMath::RoundToInt(static_cast<double>(Fare) * Share);
	Out.QuickBonus = bQuickPickup ? ComputeQuickPickupBonus(Fare) : 0;
	return Out;
}

int32 FDeliveryRules::ComputeQuickPickupBonus(int32 Fare)
{
	return FMath::RoundToInt(static_cast<double>(Fare) * 0.1);
}

bool FDeliveryRules::IsQuickPickup(float ElapsedSec, float ParSec)
{
	return ElapsedSec <= ParSec;
}
