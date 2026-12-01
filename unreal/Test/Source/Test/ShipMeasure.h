// Debug-only measurement harness (T-159): runs the real FShipFlightModel offline with scripted input and returns the flight path.
// Called from editor Python (unreal/Test/Scripts/measure_t159.py). Nothing here is used by gameplay.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ShipMeasure.generated.h"

/** One scripted input segment: the same input is held for Duration seconds. */
USTRUCT(BlueprintType)
struct FShipMeasureStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Duration = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteerX = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteerY = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Roll = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBoost = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBrake = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSharpLeft = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSharpRight = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bThruster = false;
};

UCLASS()
class TEST_API UShipMeasure : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Number of floats per sample returned by Simulate. */
	UFUNCTION(BlueprintCallable, Category = "Measure") static int32 SampleStride() { return 14; }

	/**
	 * Steps a default FShipFlightModel (nose +X, cruise speed, full boost meter) through the steps at fixed Dt and integrates the position the way the pawn does (Position += GetVelocity() * Dt).
	 * Returns SampleStride() floats per frame, after each Step: time (s), position xyz (cm), nose xyz, world velocity xyz (cm/s), forward speed (cm/s), boost meter, rolling flag (0 or 1), pitch (deg).
	 */
	UFUNCTION(BlueprintCallable, Category = "Measure") static TArray<float> Simulate(const TArray<FShipMeasureStep>& Steps, float Dt = 0.0166666667f);
};

