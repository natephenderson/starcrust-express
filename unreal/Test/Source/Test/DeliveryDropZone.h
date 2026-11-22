#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DeliveryRules.h"
#include "DeliveryDropZone.generated.h"

class UBoxComponent;
class UDeliveryOrder;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnOrderDelivered, const FDeliveryPayout&, EDeliveryTier);

/** Trigger box at the customer. Holds the active order, ticks its timer, and completes it when the Crust Bucket enters. */
UCLASS()
class TEST_API ADeliveryDropZone : public AActor
{
	GENERATED_BODY()

public:
	ADeliveryDropZone();

	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	/** Begins a new active order (replaces any previous one). */
	UDeliveryOrder* StartOrder(int32 Fare, float TimerSec);
	UDeliveryOrder* GetActiveOrder() const { return ActiveOrder; }

	FOnOrderDelivered OnOrderDelivered;

	/** Which customer this is. With an AOrderDirector in the world, the ship entering the zone delivers that customer's order. */
	UPROPERTY(EditAnywhere, Category = "Delivery") FName CustomerId;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Trigger;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Marker;

	/** Order started automatically at BeginPlay when AutoStartFare > 0. */
	UPROPERTY(EditAnywhere, Category = "Delivery") int32 AutoStartFare = 0;
	UPROPERTY(EditAnywhere, Category = "Delivery") float AutoStartTimerSec = 60.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient) TObjectPtr<UDeliveryOrder> ActiveOrder;
};
