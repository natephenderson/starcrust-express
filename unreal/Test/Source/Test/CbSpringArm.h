#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SpringArmComponent.h"
#include "CbSpringArm.generated.h"

class ATunnelTrack;

/** The chase camera's spring arm. In a warp tunnel it keeps the camera inside the tube (T-067): the arm end is pulled toward the centre line. */
UCLASS()
class TEST_API UCbSpringArm : public USpringArmComponent
{
	GENERATED_BODY()

public:
	/** How far inside the wall the camera is kept (cm). The tests require 300. */
	UPROPERTY(EditAnywhere, Category = "Camera") float TunnelMarginCm = 450.f;

protected:
	virtual FVector BlendLocations(const FVector& DesiredArmLocation, const FVector& TraceHitLocation, bool bHitSomething, float DeltaTime) override;

private:
	const ATunnelTrack* FindTrack();

	TWeakObjectPtr<ATunnelTrack> CachedTrack;
	double NextSearchTime = 0.0;
};
