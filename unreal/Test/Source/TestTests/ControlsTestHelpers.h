// T-035: shared helpers for the new control scheme tests (T-034 Design Doc "Controls", code task T-036).
// Everything here drives the pawn through the real input path: simulated key and axis events on a local player's controller.
// Axes and buttons are always released: construct an FReleaseAll right after the world and the pawn setup and it lets go of everything
// a test could have touched when the test ends, pass or fail.

#pragma once

#include "Misc/AutomationTest.h"
#include "CrustBucketPawn.h"
#include "PowerUpInventoryComponent.h"
#include "WarpDriveComponent.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"
#include "InputAction.h"
#include "EnhancedActionKeyMapping.h"
#include "InputCoreTypes.h"
#include "Components/SphereComponent.h"
#include "Camera/CameraComponent.h"
#include "PlayerWorldHelpers.h"

#define CONTROLS_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define CONTROLS_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, CONTROLS_FLAGS)

namespace CtlTest
{
	constexpr float Frame = 1.f / 60.f;

	/**
	 * World, local player, possessed pawn, one settled frame. Returns false (after reporting) if setup failed.
	 * T-041 (code task T-042): the ship only holds top speed while Accelerate is held, otherwise it autobrakes to a stop. So by default the pawn's
	 * debug input has Accelerate held (the real key events then only change the fields they own). Pass bAccelerate = false for hands-off tests
	 * (autobrake, the Accelerate bindings): the ship then starts at top speed (see FShipFlightModel) and brakes from there.
	 */
	inline bool Setup(FAutomationTestBase& T, FQaPlayerWorld& W, ACrustBucketPawn*& OutPawn, bool bAccelerate = true)
	{
		if (!T.TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
		if (!T.TestNotNull(TEXT("Local player created"), W.LocalPlayer)) { return false; }
		if (!T.TestNotNull(TEXT("Player controller created"), W.PC)) { return false; }
		OutPawn = W.SpawnAndPossess<ACrustBucketPawn>();
		if (!T.TestNotNull(TEXT("Pawn spawned"), OutPawn)) { return false; }
		if (!T.TestNotNull(TEXT("Player input is Enhanced Player Input"), W.GetEnhancedInput())) { return false; }
		if (bAccelerate)
		{
			OutPawn->SetDebugInput(FlightTest::MakeInput());
		}
		W.Tick(0.1f);
		return true;
	}

	/** Every action name mapped to Key in the applied mapping context (empty if the key is unbound). */
	inline TArray<FString> ActionNamesForKey(const UEnhancedPlayerInput* Input, const FKey& Key)
	{
		TArray<FString> Names;
		for (const FEnhancedActionKeyMapping& M : Input->GetEnhancedActionMappingsView())
		{
			if (M.Key == Key && M.Action)
			{
				Names.AddUnique(M.Action->GetName());
			}
		}
		return Names;
	}

	inline bool AnyNameContains(const TArray<FString>& Names, const TCHAR* Part)
	{
		for (const FString& N : Names)
		{
			if (N.Contains(Part)) { return true; }
		}
		return false;
	}

	inline FString Join(const TArray<FString>& Names) { return Names.Num() ? FString::Join(Names, TEXT(", ")) : FString(TEXT("(unbound)")); }

	/** Every analog input the tests drive, fed once per frame like a real device does. */
	struct FSticks
	{
		float LX = 0.f, LY = 0.f;   // left stick
		float RX = 0.f, RY = 0.f;   // right stick
		float LT = 0.f, RT = 0.f;   // triggers
		float MX = 0.f, MY = 0.f;   // mouse delta this frame
	};

	inline void Axis(FQaPlayerWorld& W, const FKey& K, float V)
	{
		if (W.PC) { W.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Axis, V)); }
	}

	inline void Feed(FQaPlayerWorld& W, const FSticks& S)
	{
		Axis(W, EKeys::Gamepad_LeftX, S.LX);
		Axis(W, EKeys::Gamepad_LeftY, S.LY);
		Axis(W, EKeys::Gamepad_RightX, S.RX);
		Axis(W, EKeys::Gamepad_RightY, S.RY);
		Axis(W, EKeys::Gamepad_LeftTriggerAxis, S.LT);
		Axis(W, EKeys::Gamepad_RightTriggerAxis, S.RT);
		Axis(W, EKeys::MouseX, S.MX);
		Axis(W, EKeys::MouseY, S.MY);
	}

	/** Ticks Seconds of game time with the given analog state fed every frame. Buttons stay as they are. */
	inline void Run(FQaPlayerWorld& W, const FSticks& S, float Seconds)
	{
		const int32 Frames = FMath::RoundToInt(Seconds * 60.f);
		for (int32 i = 0; i < Frames; ++i)
		{
			Feed(W, S);
			W.Tick(Frame);
		}
	}

	/** Idle time: centred sticks, nothing pushed. */
	inline void Wait(FQaPlayerWorld& W, float Seconds) { Run(W, FSticks(), Seconds); }

	/** The thruster press with a direction held on the left stick: the stick is pushed on the press frame and for one more frame, then it springs back to centre. */
	inline void PressWithLeftStick(FQaPlayerWorld& W, const FKey& Button, float X, float Y)
	{
		FSticks S;
		S.LX = X;
		S.LY = Y;
		Feed(W, S);
		W.Press(Button);
		W.Tick(Frame);
		Feed(W, S);
		W.Tick(Frame);
		Feed(W, FSticks());
	}

	/** Lets go of every button and axis a control test can touch. */
	struct FReleaseAll
	{
		FQaPlayerWorld& W;
		explicit FReleaseAll(FQaPlayerWorld& InW) : W(InW) {}
		~FReleaseAll() { Now(); }
		void Now() const
		{
			const FKey Buttons[] = {
				EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
				EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick,
				EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right,
				EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger,
				EKeys::SpaceBar, EKeys::LeftShift, EKeys::LeftControl, EKeys::Escape, EKeys::Tab,
				EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Q, EKeys::E, EKeys::R, EKeys::F, EKeys::C, EKeys::V, EKeys::H, EKeys::B, EKeys::X,
				EKeys::RightMouseButton, EKeys::MiddleMouseButton, EKeys::LeftMouseButton };
			for (const FKey& K : Buttons) { W.Release(K); }
			Feed(W, FSticks());
		}
	};

	/** Counts what the pawn reports through its delegates (ASSUME names in the T-035 handoff). */
	struct FPawnEvents
	{
		int32 UsePowerUp = 0;
		int32 Cycle = 0;
		int32 Honk = 0;
		int32 Recentre = 0;
		int32 LevelOut = 0;
		int32 Rolls = 0;
		int32 LastRollDirection = 0;

		explicit FPawnEvents(ACrustBucketPawn& P)
		{
			P.OnUsePowerUpRequested.AddLambda([this]() { ++UsePowerUp; });
			P.OnCyclePowerUpRequested.AddLambda([this]() { ++Cycle; });
			P.OnHonkRequested.AddLambda([this]() { ++Honk; });
			P.OnCameraRecentred.AddLambda([this]() { ++Recentre; });
			P.OnLevelOutRequested.AddLambda([this]() { ++LevelOut; });
			P.OnBarrelRollStarted.AddLambda([this](int32 Dir) { ++Rolls; LastRollDirection = Dir; });
		}
	};

	inline float YawDeg(const FVector& F)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(F.Y), static_cast<float>(F.X)));
	}

	inline float YawDeltaDeg(const ACrustBucketPawn* P, float StartYaw)
	{
		return FMath::Abs(FMath::UnwindDegrees(YawDeg(P->GetFlightModel().GetForward()) - StartYaw));
	}
}
