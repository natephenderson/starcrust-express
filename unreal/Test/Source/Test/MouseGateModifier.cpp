#include "MouseGateModifier.h"
#include "EnhancedPlayerInput.h"
#include "CrustBucketPawn.h"

FInputActionValue UInputModifierZeroWhileKeyHeld::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	if (PlayerInput && PlayerInput->IsPressed(Key))
	{
		if (ACrustBucketPawn* Pawn = NudgeTarget.Get())
		{
			const FVector2D Move = CurrentValue.Get<FVector2D>();
			Pawn->AddMouseNudge(Move.X, Move.Y);
		}
		return FInputActionValue(CurrentValue.GetValueType(), FVector::ZeroVector);
	}
	return CurrentValue;
}

FInputActionValue UInputModifierAlwaysZero::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	return FInputActionValue(CurrentValue.GetValueType(), FVector::ZeroVector);
}
