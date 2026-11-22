#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PowerUpInventoryComponent.generated.h"

/** Power-up charges carried by the ship: Slots capacity, starts empty. */
UCLASS(ClassGroup = (PowerUps), meta = (BlueprintSpawnableComponent))
class TEST_API UPowerUpInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Capacity: 1 at start, up to 3 with upgrades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PowerUps") int32 Slots = 1;

	/** Returns false when full. */
	bool AddCharge();
	/** Returns false when there are no charges. */
	bool ConsumeCharge();
	int32 GetCharges() const { return Charges; }

private:
	int32 Charges = 0;
};
