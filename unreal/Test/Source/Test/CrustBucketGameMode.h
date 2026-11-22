#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CrustBucketGameMode.generated.h"

/** Spawns the Crust Bucket as the player's pawn. */
UCLASS()
class TEST_API ACrustBucketGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACrustBucketGameMode();
};
