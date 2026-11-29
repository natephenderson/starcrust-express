// A cargo kill spills a cloud of goods at the wreck (T-074). It gives no style since round 7 (the scrap is the reward).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CargoCloud.generated.h"

class UStaticMeshComponent;

UCLASS()
class TEST_API ACargoCloud : public AActor
{
	GENERATED_BODY()

public:
	ACargoCloud();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	/** The pickup volume: the ship is in it when its centre is closer than this plus the ship radius. */
	float GetRadiusCm() const { return RadiusCm; }
	bool IsCollected() const { return bCollected; }

	UPROPERTY(EditAnywhere, Category = "Cloud") float RadiusCm = 1500.f;
	/** Seconds the cloud lives if nobody flies through it (at least 5). */
	UPROPERTY(EditAnywhere, Category = "Cloud") float LifeSec = 10.f;
	UPROPERTY(EditAnywhere, Category = "Cloud") int32 BoxCount = 36;

private:
	struct FBox
	{
		UStaticMeshComponent* Comp = nullptr;
		FVector Home = FVector::ZeroVector;
		float Phase = 0.f;
		float Size = 1.f;
	};
	TArray<FBox> Boxes;
	bool bCollected = false;
	float Age = 0.f;
};
