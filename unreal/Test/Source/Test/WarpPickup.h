#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WarpPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/** Floating style pickup (the M1 zone's old Warp Drive charge; v2 retired the power-up slot). Charges the style meter by StyleCharge if it is not full; respawns after RespawnSec. */
UCLASS()
class TEST_API AWarpPickup : public AActor
{
	GENERATED_BODY()

public:
	AWarpPickup();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Pickup") float RespawnSec = 10.f;
	UPROPERTY(EditAnywhere, Category = "Pickup") float StyleCharge = 25.f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;

	bool IsAvailable() const { return bAvailable; }

private:
	void SetAvailable(bool bNewAvailable);

	bool bAvailable = true;
	FTimerHandle RespawnTimer;
};
