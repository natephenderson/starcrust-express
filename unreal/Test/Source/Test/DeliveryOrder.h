#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DeliveryRules.h"
#include "DeliveryOrder.generated.h"

/** One pizza order: a countdown timer that never pauses, paid out by tier at the drop. */
UCLASS()
class TEST_API UDeliveryOrder : public UObject
{
	GENERATED_BODY()

public:
	void Start(int32 InFare, float InTimerSec);
	/** Advances the timer. Keeps running past zero (Late) until Complete. */
	void Tick(float Dt);
	/** Stops the timer and returns the payout. A second call returns an empty payout. */
	FDeliveryPayout Complete();

	/** Seconds left; can be negative once Late. */
	float GetRemaining() const { return Remaining; }
	EDeliveryTier GetTier() const;
	bool IsComplete() const { return bComplete; }
	int32 GetFare() const { return Fare; }
	float GetTimerSec() const { return TimerSec; }

private:
	int32 Fare = 0;
	float TimerSec = 0.f;
	float Remaining = 0.f;
	bool bComplete = false;
};
