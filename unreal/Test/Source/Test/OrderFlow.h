#pragma once

#include "CoreMinimal.h"
#include "DeliveryRules.h"
#include "OrderFlow.generated.h"

/** Where one order is in its life: called in at a shop, picked up (delivery timer running), or delivered. */
UENUM(BlueprintType)
enum class EOrderState : uint8
{
	None,
	Called,
	PickedUp,
	Delivered
};

/** What a hatch pass did. */
UENUM(BlueprintType)
enum class EPickupResult : uint8
{
	Ignored,
	WrongShop,
	PickedUp,
	PickedUpQuick
};

/** One authored order: which shop to collect from, which customer to bring it to, and its numbers (all TUNE). */
USTRUCT(BlueprintType)
struct TEST_API FOrderSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ShopId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName CustomerId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Fare = 100;
	/** Delivery timer in seconds, from pickup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TimerSec = 60.f;
	/** Seconds from the call in which reaching the hatch earns the Quick Pickup bonus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PickupParSec = 30.f;
};

/** State machine for ONE order (Design Doc: Order pickup at Plorzod's). Pure logic: no world. */
struct TEST_API FOrderFlow
{
	/** Calls the order in: waiting for pickup, pickup clock at 0, delivery timer not running. */
	void Call(const FOrderSpec& InSpec);
	/** Called: the pickup clock runs. PickedUp: the delivery timer runs (past zero too, never pauses). */
	void Tick(float Dt);
	/** Wrong shop changes nothing. The right shop starts the delivery timer and freezes the pickup clock. */
	EPickupResult TryPickup(FName ShopId);
	/** Only while PickedUp and for the right customer. Outputs are untouched on failure. */
	bool TryDeliver(FName CustomerId, FDeliveryPayout& OutPayout, EDeliveryTier& OutTier);

	EOrderState GetState() const { return State; }
	const FOrderSpec& GetSpec() const { return Spec; }
	/** The shop while Called, the customer while PickedUp, otherwise None. */
	FName GetTargetId() const;
	float GetPickupElapsedSec() const { return PickupElapsed; }
	/** The full timer before pickup (shown greyed as the par time), counting down after. */
	float GetDeliveryRemainingSec() const { return Remaining; }
	bool IsDeliveryTimerRunning() const { return State == EOrderState::PickedUp; }
	bool WasQuickPickup() const { return bQuick; }

private:
	FOrderSpec Spec;
	EOrderState State = EOrderState::None;
	float PickupElapsed = 0.f;
	float Remaining = 0.f;
	bool bQuick = false;
};
