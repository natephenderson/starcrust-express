#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WarpDriveModel.h"
#include "WarpDriveComponent.generated.h"

/** Warp Drive on the Crust Bucket. The pawn calls Advance() each tick while IsWarping(); this component does not tick itself. */
UCLASS(ClassGroup = (PowerUps), meta = (BlueprintSpawnableComponent))
class TEST_API UWarpDriveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWarpDriveComponent();

	/** Consumes a charge from the owner's inventory and starts a warp along the owner's forward. False if no charge or already warping. */
	bool TryUse(const FVector& Forward);
	/** Moves the owner along the warp (no sweep, so small hazards are passed through). */
	void Advance(float Dt);

	bool IsWarping() const { return Model.IsWarping(); }
	float GetProgress() const { return Model.GetProgress(); }
	const FWarpDriveModel& GetModel() const { return Model; }
	FWarpDriveModel& GetModel() { return Model; }

private:
	FWarpDriveModel Model;
};
