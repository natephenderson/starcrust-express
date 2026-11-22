#pragma once

#include "CoreMinimal.h"
#include "DeliveryRules.generated.h"

/** Tip tiers by share of the timer remaining at the drop (Design Doc, Systems: Tip curve). */
UENUM(BlueprintType)
enum class EDeliveryTier : uint8
{
	Blazing,
	Hot,
	Warm,
	Lukewarm,
	Late
};

/** What an order pays: base fare and tip, in Cheddar. */
USTRUCT(BlueprintType)
struct TEST_API FDeliveryPayout
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 Fare = 0;
	UPROPERTY(BlueprintReadOnly) int32 Tip = 0;
	/** Quick Pickup bonus (+10% of fare for reaching the shop hatch within the pickup par). */
	UPROPERTY(BlueprintReadOnly) int32 QuickBonus = 0;

	int32 Total() const { return Fare + Tip + QuickBonus; }
};

/** Pure delivery rules. */
struct TEST_API FDeliveryRules
{
	/** Par distance / cruise speed + grace, in seconds. */
	static float ComputeTimer(float ParDistanceCm, float CruiseSpeedCmPerSec, float GraceSec = 10.f);

	/** >=0.70 Blazing, >=0.40 Hot, >=0.15 Warm, >0 Lukewarm, <=0 Late. */
	static EDeliveryTier GetTier(float RemainingFraction);

	/** Tip share 1.0/0.6/0.3/0.1 of fare, plus the Quick Pickup bonus when earned. Late pays nothing at all. */
	static FDeliveryPayout ComputePayout(int32 Fare, EDeliveryTier Tier, bool bQuickPickup = false);

	/** 10% of the fare. */
	static int32 ComputeQuickPickupBonus(int32 Fare);

	/** Reaching the hatch at or before the par counts. */
	static bool IsQuickPickup(float ElapsedSec, float ParSec);
};
