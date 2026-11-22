#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WarpPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/** Floating Warp Drive charge. Consumed only if the pawn's inventory accepts it; respawns after RespawnSec. */
UCLASS()
class TEST_API AWarpPickup : public AActor
{
	GENERATED_BODY()

public:
	AWarpPickup();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Pickup") float RespawnSec = 10.f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;

	bool IsAvailable() const { return bAvailable; }

private:
	void SetAvailable(bool bNewAvailable);

	bool bAvailable = true;
	FTimerHandle RespawnTimer;
};
