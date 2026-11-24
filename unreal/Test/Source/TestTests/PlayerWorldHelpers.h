// T-024: a transient world that has a real local player (ULocalPlayer + APlayerController + Enhanced Input subsystem),
// so tests can inject key input exactly as a keyboard or gamepad would and see the pawn react. Headless (-nullrhi) safe.

#pragma once

#include "WorldTestHelpers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "InputKeyEventArgs.h"
#include "EnhancedPlayerInput.h"
#include "EnhancedInputSubsystems.h"

struct FQaPlayerWorld : FQaTestWorld
{
	UGameInstance* GameInstance = nullptr;
	ULocalPlayer* LocalPlayer = nullptr;
	APlayerController* PC = nullptr;

	FQaPlayerWorld()
	{
		if (!IsReady() || !GEngine || !GEngine->LocalPlayerClass) { return; }
		// A local player must be owned by a game instance (engine code walks LocalPlayer -> GameInstance), so make a bare one.
		GameInstance = NewObject<UGameInstance>(GEngine);
		GameInstance->AddToRoot();
		if (FWorldContext* Ctx = GEngine->GetWorldContextFromWorld(World))
		{
			Ctx->OwningGameInstance = GameInstance;
		}
		World->SetGameInstance(GameInstance);
		GameInstance->Init();

		LocalPlayer = NewObject<ULocalPlayer>(GEngine, GEngine->LocalPlayerClass);
		GameInstance->AddLocalPlayer(LocalPlayer, FPlatformUserId::CreateFromInternalId(0));   // creates the player's subsystems (Enhanced Input)
		PC = World->SpawnActor<APlayerController>();
		if (PC)
		{
			PC->SetPlayer(LocalPlayer);
		}
	}

	~FQaPlayerWorld()
	{
		if (GameInstance)
		{
			GameInstance->Shutdown();
			GameInstance->RemoveFromRoot();
		}
	}

	/**
	 * Spawns T at the origin and has the local player possess it (which makes the pawn set up its input).
	 * T-071: by default the pawn gets the OLD instant handling (TurnRampSec and VelocityLagSec 0): the control, camera and level-out tests steer and measure the
	 * turn, and they are not about the weighty handling. Pass bWeighty = true for the real defaults (WeightyHandlingTests.cpp does).
	 */
	template <class T>
	T* SpawnAndPossess(bool bWeighty = false)
	{
		T* P = SpawnWith<T>([bWeighty](T* Pawn)
		{
			if (!bWeighty)
			{
				Pawn->TurnRampSec = 0.f;
				Pawn->VelocityLagSec = 0.f;
			}
		});
		if (P && PC)
		{
			PC->Possess(P);
			// In a running game the Enhanced Input module's frame tick applies newly added mapping contexts; this bare world
			// is ticked by hand, so apply them now.
			if (UEnhancedInputLocalPlayerSubsystem* Sub = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				FModifyContextOptions Now;
				Now.bForceImmediately = true;
				Sub->RequestRebuildControlMappings(Now);
			}
		}
		return P;
	}

	UEnhancedPlayerInput* GetEnhancedInput() const { return PC ? Cast<UEnhancedPlayerInput>(PC->PlayerInput) : nullptr; }

	/** Simulates a key going down (stays down until Release). */
	bool Press(const FKey& Key) { return PC && PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f)); }
	bool Release(const FKey& Key) { return PC && PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.f)); }

	/** Simulates an analog axis (stick axis, trigger) held at Value for Seconds: a sample is injected every frame, as a real device does. */
	void HoldAxis(const FKey& Key, float Value, float Seconds)
	{
		HoldAxes(Key, Value, Key, Value, Seconds);
	}

	/** Holds two axes at once (a stick is X and Y). */
	void HoldAxes(const FKey& KeyA, float ValueA, const FKey& KeyB, float ValueB, float Seconds)
	{
		const int32 Frames = FMath::RoundToInt(Seconds * 60.f);
		for (int32 i = 0; i < Frames; ++i)
		{
			if (PC)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(KeyA, IE_Axis, ValueA));
				if (KeyB != KeyA)
				{
					PC->InputKey(FInputKeyEventArgs::CreateSimulated(KeyB, IE_Axis, ValueB));
				}
			}
			Tick(1.f / 60.f);
		}
	}
};
