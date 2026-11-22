#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OrderFlow.h"
#include "OrderDirector.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDirectorOrderDelivered, const FDeliveryPayout&, EDeliveryTier);

/** Auto-Plorzod: runs the zone's shift. Calls in the authored orders one at a time (shop, then customer) and pays each drop. */
UCLASS()
class TEST_API AOrderDirector : public AActor
{
	GENERATED_BODY()

public:
	AOrderDirector();

	virtual void Tick(float DeltaSeconds) override;

	/** The shift: shop and customer pairs in flight order. Set by the map. */
	UPROPERTY(EditAnywhere, Category = "Orders") TArray<FOrderSpec> Orders;
	/** BeginPlay starts the shift when this is set and there are orders. */
	UPROPERTY(EditAnywhere, Category = "Orders") bool bAutoStartShift = true;

	/** (Re)starts at order 0 and calls it in at once. No-op when there are no orders. */
	void StartShift();

	const FOrderFlow& GetFlow() const { return Flow; }
	int32 GetOrderIndex() const { return Index; }
	int32 GetDeliveredCount() const { return Delivered; }
	int32 GetQuickPickupCount() const { return QuickPickups; }
	bool IsShiftComplete() const { return bShiftComplete; }
	const FDeliveryPayout& GetLastPayout() const { return LastPayout; }
	EDeliveryTier GetLastTier() const { return LastTier; }
	EPickupResult GetLastPickupResult() const { return LastResult; }
	FName GetLastPickupShopId() const { return LastShopId; }
	float GetSecondsSinceLastPickupResult() const { return SinceResult; }

	/** The shop hatch while Called, the customer zone while PickedUp. False when there is no target. */
	bool GetMarkerTargetLocation(FVector& Out) const;

	/** Advances the order clock without the ship moving (console and playtest helper). */
	void AdvanceClock(float Seconds) { Flow.Tick(Seconds); }

	/** What shops call when the ship passes through their hatch. */
	EPickupResult NotifyHatchPassed(FName ShopId);
	/** What customer zones call when the ship is inside them. True when it delivered the order. */
	bool NotifyCustomerReached(FName CustomerId);

	/** Fired at each successful drop (the HUD shows the payout). */
	FOnDirectorOrderDelivered OnOrderDelivered;

protected:
	virtual void BeginPlay() override;

private:
	FOrderFlow Flow;
	int32 Index = 0;
	int32 Delivered = 0;
	int32 QuickPickups = 0;
	bool bShiftComplete = false;
	FDeliveryPayout LastPayout;
	EDeliveryTier LastTier = EDeliveryTier::Blazing;
	EPickupResult LastResult = EPickupResult::Ignored;
	FName LastShopId;
	float SinceResult = 1000.f;
};
