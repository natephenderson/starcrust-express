// Input modifier: zeroes an input while another key is held. Used so the mouse steers the ship, except while the right mouse
// button is held, when the same mouse movement pans the camera instead (T-036, Design Doc Controls).

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "InputModifiers.h"
class ACrustBucketPawn;

#include "MouseGateModifier.generated.h"

UCLASS()
class TEST_API UInputModifierZeroWhileKeyHeld : public UInputModifier
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Settings")
	FKey Key = EKeys::RightMouseButton;

	/** If set, the zeroed value is handed to this pawn as camera pan movement (counts) instead of being thrown away. */
	UPROPERTY()
	TWeakObjectPtr<ACrustBucketPawn> NudgeTarget;

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};

/** Input modifier: the mapping stays in the context (it shows as a binding) but contributes nothing. Works on boolean actions, unlike a zero Scalar. */
UCLASS()
class TEST_API UInputModifierAlwaysZero : public UInputModifier
{
	GENERATED_BODY()

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};
