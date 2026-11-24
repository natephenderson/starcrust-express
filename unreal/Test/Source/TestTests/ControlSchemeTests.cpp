// T-035 (code task T-036): the new control scheme (T-034 Design Doc "Controls" table), binding by binding.
//
//   Action                       Gamepad                         Keyboard and mouse
//   Steer (pitch and yaw)        Left stick                      Mouse, or W/S and A/D
//   Roll left / right            LB / RB                         Q / E           (T-043: held with same-side steer they also sharpen the turn)
//   Thruster                     A                               Space           (with left/right = barrel roll; alone it does nothing)
//   Boost                        B                               Left Shift
//   Brake                        LT (held past 30 percent)       Left Ctrl       (T-043: was Accelerate (T-041); the ship auto-accelerates to top speed now)
//   Use power-up                 Y / Triangle                    F               (T-041: was X)
//   Cycle power-up slot          X / Square                      Mouse wheel     (T-041: was Y)
//   Camera pan                   Right stick                     Hold right mouse button and move the mouse
//   Recentre camera              L3                              Middle mouse button
//   Look back (hold)             R3                              V
//   Level out                    L3 + R3 together                C
//   Honk                         D-pad right                     H
//   RT                           unbound (reserved)              none
//   Pause                        Start                           Esc
//
// Part 1: mapping context checks, one test per row. Part 2: unbound keys. Part 3: behaviour through injected input
// (boost, airbrake, power-up, cycle, honk), including "a held button fires once per press".
//
// NEW for T-044: the action IA_Brake (name contains "Brake"; Boolean, held; the left trigger counts as held past 30 percent pull, TUNE)
// and its FShipInput::bBrake. IA_Accelerate is REMOVED (no mapping, no FShipInput::bAccelerate). IA_Airbrake stays removed.
// LB / RB / Q / E keep the Roll action and may ALSO map a sharp-turn action (the tests match on a part of the name, so those four rows are not exclusive).
// ASSUME action names (the tests match on a part of the name, so IA_Foo or IA_FooAction both work): Steer, Roll, Thruster, Boost, Brake,
// UsePowerUp, CyclePowerUp, CameraPan, Recentre, LookBack, LevelOut, Honk, Pause.
// ASSUME pawn delegates (all TMulticastDelegate<void()>): OnUsePowerUpRequested (exists), OnCyclePowerUpRequested, OnHonkRequested.
// NOT AUTOMATED: a real controller (DualSense / Xbox device detection, glyphs), the mouse wheel notch (needs a device event), the Pause menu.

#include "ControlsTestHelpers.h"

using namespace CtlTest;

namespace SchemeTest
{
	struct FRow
	{
		const TCHAR* Label;
		FKey Key;
		const TCHAR* ActionPart;   // the action name must contain this
		bool bExclusive;           // true: the key maps to this one action only (no leftovers from the old scheme)
	};

	inline void CheckRows(FAutomationTestBase& T, const TArray<FRow>& Rows)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		for (const FRow& R : Rows)
		{
			const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), R.Key);
			T.TestTrue(FString::Printf(TEXT("%s (%s) maps to '%s' (got: %s)"), R.Label, *R.Key.ToString(), R.ActionPart, *Join(Names)), AnyNameContains(Names, R.ActionPart));
			if (R.bExclusive)
			{
				T.TestTrue(FString::Printf(TEXT("%s (%s) maps to nothing else (got: %s)"), R.Label, *R.Key.ToString(), *Join(Names)), Names.Num() == 1);
			}
		}
	}

	inline void CheckUnbound(FAutomationTestBase& T, const TArray<TPair<FKey, const TCHAR*>>& Keys)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		for (const TPair<FKey, const TCHAR*>& K : Keys)
		{
			const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K.Key);
			T.TestTrue(FString::Printf(TEXT("%s (%s) is unbound (got: %s)"), K.Value, *K.Key.ToString(), *Join(Names)), Names.Num() == 0);
		}
	}
}
using namespace SchemeTest;

// ---------------------------------------------------------------- Part 1: the mapping table

CONTROLS_TEST(FMapSteer, "Test.Controls.Map.SteerLeftStickMouseAndWASD")
bool FMapSteer::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Steer"), EKeys::Gamepad_Left2D, TEXT("Steer"), true },
		{ TEXT("Steer"), EKeys::Mouse2D, TEXT("Steer"), true },
		{ TEXT("Pitch up"), EKeys::W, TEXT("Steer"), true },
		{ TEXT("Pitch down"), EKeys::S, TEXT("Steer"), true },
		{ TEXT("Yaw left"), EKeys::A, TEXT("Steer"), true },
		{ TEXT("Yaw right"), EKeys::D, TEXT("Steer"), true } });
	return true;
}

CONTROLS_TEST(FMapRoll, "Test.Controls.Map.RollBumpersAndQE")
bool FMapRoll::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Roll left"), EKeys::Gamepad_LeftShoulder, TEXT("Roll"), false },
		{ TEXT("Roll right"), EKeys::Gamepad_RightShoulder, TEXT("Roll"), false },
		{ TEXT("Roll left"), EKeys::Q, TEXT("Roll"), false },
		{ TEXT("Roll right"), EKeys::E, TEXT("Roll"), false } });
	return true;
}

CONTROLS_TEST(FMapThruster, "Test.Controls.Map.ThrusterIsAAndSpace")
bool FMapThruster::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Thruster"), EKeys::Gamepad_FaceButton_Bottom, TEXT("Thruster"), true },
		{ TEXT("Thruster"), EKeys::SpaceBar, TEXT("Thruster"), true } });
	return true;
}

CONTROLS_TEST(FMapBoost, "Test.Controls.Map.BoostIsBAndLeftShift")
bool FMapBoost::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Boost"), EKeys::Gamepad_FaceButton_Right, TEXT("Boost"), true },
		{ TEXT("Boost"), EKeys::LeftShift, TEXT("Boost"), true } });
	return true;
}

CONTROLS_TEST(FMapAccelerate, "Test.Controls.Map.BrakeIsLeftTriggerAndLeftCtrl")
bool FMapAccelerate::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Brake"), EKeys::Gamepad_LeftTriggerAxis, TEXT("Brake"), true },
		{ TEXT("Brake"), EKeys::LeftControl, TEXT("Brake"), true } });
	return true;
}

namespace SchemeTest
{
	// Compile-time probe: true if FShipInput still has a member called bAccelerate.
	template <class T, class = void> struct THasAccelerateField : std::false_type {};
	template <class T> struct THasAccelerateField<T, std::void_t<decltype(std::declval<T&>().bAccelerate)>> : std::true_type {};
}

CONTROLS_TEST(FMapAccelerateRemoved, "Test.Controls.Map.NoAccelerateInputActionOrShipInputFieldExists")
bool FMapAccelerateRemoved::RunTest(const FString&)
{
	TestFalse(TEXT("FShipInput has no bAccelerate field (it was renamed bBrake)"), THasAccelerateField<FShipInput>::value);
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	int32 Count = 0;
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (M.Action)
		{
			++Count;
			TestFalse(FString::Printf(TEXT("%s on %s is not an accelerate action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("Accelerate")));
		}
	}
	TestTrue(TEXT("There are mappings to look at"), Count > 10);
	return true;
}

CONTROLS_TEST(FMapAirbrakeRemoved, "Test.Controls.Map.TheAirbrakeActionIsGone")
bool FMapAirbrakeRemoved::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	int32 Count = 0;
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (M.Action)
		{
			++Count;
			TestFalse(FString::Printf(TEXT("%s on %s is not an airbrake action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("Airbrake")));
		}
	}
	TestTrue(TEXT("There are mappings to look at"), Count > 10);
	return true;
}

CONTROLS_TEST(FMapUsePowerUp, "Test.Controls.Map.UsePowerUpIsYTriangleAndF")
bool FMapUsePowerUp::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Use power-up (Y / Triangle)"), EKeys::Gamepad_FaceButton_Top, TEXT("UsePowerUp"), true },
		{ TEXT("Use power-up"), EKeys::F, TEXT("UsePowerUp"), true } });
	return true;
}

CONTROLS_TEST(FMapCycle, "Test.Controls.Map.CyclePowerUpIsXSquareAndMouseWheel")
bool FMapCycle::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Cycle power-up (X / Square)"), EKeys::Gamepad_FaceButton_Left, TEXT("Cycle"), true },
		{ TEXT("Cycle power-up"), EKeys::MouseWheelAxis, TEXT("Cycle"), true } });
	return true;
}

CONTROLS_TEST(FMapCameraPan, "Test.Controls.Map.CameraPanIsRightStickAndRightMouseButton")
bool FMapCameraPan::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Camera pan"), EKeys::Gamepad_Right2D, TEXT("Pan"), true },
		{ TEXT("Camera pan (hold)"), EKeys::RightMouseButton, TEXT("Pan"), true } });
	return true;
}

CONTROLS_TEST(FMapRecentre, "Test.Controls.Map.RecentreIsL3AndMiddleMouse")
bool FMapRecentre::RunTest(const FString&)
{
	// L3 is also half of the level-out chord, so it is not required to be exclusive.
	CheckRows(*this, {
		{ TEXT("Recentre"), EKeys::Gamepad_LeftThumbstick, TEXT("Recentre"), false },
		{ TEXT("Recentre"), EKeys::MiddleMouseButton, TEXT("Recentre"), true } });
	return true;
}

CONTROLS_TEST(FMapLookBack, "Test.Controls.Map.LookBackIsR3AndV")
bool FMapLookBack::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Look back"), EKeys::Gamepad_RightThumbstick, TEXT("LookBack"), false },
		{ TEXT("Look back"), EKeys::V, TEXT("LookBack"), true } });
	return true;
}

CONTROLS_TEST(FMapLevelOut, "Test.Controls.Map.LevelOutIsCAndTheL3R3Chord")
bool FMapLevelOut::RunTest(const FString&)
{
	CheckRows(*this, { { TEXT("Level out"), EKeys::C, TEXT("LevelOut"), true } });
	// L3 and R3 alone are NOT level out: each is Recentre / Look back on its own (the chord is tested in Test.Input.Chord.*).
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	for (const FKey& K : { EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick })
	{
		const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K);
		TestFalse(FString::Printf(TEXT("%s alone does not map to level out (got: %s)"), *K.ToString(), *Join(Names)), AnyNameContains(Names, TEXT("LevelOut")));
	}
	return true;
}

CONTROLS_TEST(FMapHonk, "Test.Controls.Map.HonkIsDPadRightAndH")
bool FMapHonk::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Honk"), EKeys::Gamepad_DPad_Right, TEXT("Honk"), true },
		{ TEXT("Honk"), EKeys::H, TEXT("Honk"), true } });
	return true;
}

CONTROLS_TEST(FMapPause, "Test.Controls.Map.PauseIsStartAndEscape")
bool FMapPause::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Pause"), EKeys::Gamepad_Special_Right, TEXT("Pause"), true },
		{ TEXT("Pause"), EKeys::Escape, TEXT("Pause"), true } });
	return true;
}

// ---------------------------------------------------------------- Part 2: things that must be unbound

CONTROLS_TEST(FMapRightTriggerUnbound, "Test.Controls.Map.RightTriggerIsUnboundReservedForShooting")
bool FMapRightTriggerUnbound::RunTest(const FString&)
{
	CheckUnbound(*this, {
		{ EKeys::Gamepad_RightTriggerAxis, TEXT("RT axis") },
		{ EKeys::Gamepad_RightTrigger, TEXT("RT button") } });
	return true;
}

CONTROLS_TEST(FMapThrustDownUnbound, "Test.Controls.Map.ThrustDownIsNotBound")
bool FMapThrustDownUnbound::RunTest(const FString&)
{
	CheckUnbound(*this, {
		{ EKeys::Gamepad_DPad_Down, TEXT("D-pad down (old thrust down)") },
		{ EKeys::Gamepad_DPad_Up, TEXT("D-pad up (old thrust up)") },
		{ EKeys::R, TEXT("R (old thrust key)") } });
	// No action anywhere is named for thrust down.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (M.Action)
		{
			TestFalse(FString::Printf(TEXT("%s on %s is not a thrust down action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("ThrustDown")) || M.Action->GetName().Contains(TEXT("Descend")));
		}
	}
	return true;
}

CONTROLS_TEST(FMapRemovedBindings, "Test.Controls.Map.RemovedBindingsAreGone")
bool FMapRemovedBindings::RunTest(const FString&)
{
	// Old D-pad left/right cycle aliases (D-pad right is Honk now), Tab cycle, X honk, B look back, double-tap roll have no key of their own.
	CheckUnbound(*this, {
		{ EKeys::Gamepad_DPad_Left, TEXT("D-pad left (old cycle alias)") },
		{ EKeys::Tab, TEXT("Tab (old cycle key)") } });
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	TestFalse(TEXT("D-pad right is Honk, not cycle"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_DPad_Right), TEXT("Cycle")));
	TestFalse(TEXT("X is cycle, not honk"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Left), TEXT("Honk")));
	TestFalse(TEXT("X is cycle, no longer use power-up"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Left), TEXT("UsePowerUp")));
	TestFalse(TEXT("Y is use power-up, no longer cycle"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Top), TEXT("Cycle")));
	TestFalse(TEXT("B is boost, not look back"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Right), TEXT("LookBack")));
	TestFalse(TEXT("A is the thruster, not use power-up"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Bottom), TEXT("PowerUp")));
	TestFalse(TEXT("Space is the thruster, not use power-up"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::SpaceBar), TEXT("PowerUp")));
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (M.Action)
		{
			TestFalse(FString::Printf(TEXT("%s on %s is not a double-tap action"), *M.Action->GetName(), *M.Key.ToString()), M.Action->GetName().Contains(TEXT("DoubleTap")));
		}
	}
	return true;
}

// ---------------------------------------------------------------- Part 3: behaviour through injected input

namespace SchemeTest
{
	inline void CheckBoostButton(FAutomationTestBase& T, const FKey& Button, const TCHAR* Label)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		FReleaseAll Guard(W);
		Wait(W, 0.5f);
		T.TestTrue(FString::Printf(TEXT("%s: flying at top speed before boost (%f)"), Label, P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f));
		W.Press(Button);
		Wait(W, 0.4f);   // T-041: from 5500, 0.4 s of boost reaches 7100, under the 7837.5 cm/s Extra Crispy entry (which would hold speed after release)
		T.TestTrue(FString::Printf(TEXT("%s: speed %f above top speed %f"), Label, P->GetFlightModel().GetSpeed(), P->TopSpeed), P->GetFlightModel().GetSpeed() > P->TopSpeed + 500.f);
		T.TestTrue(FString::Printf(TEXT("%s: boost meter drains (%f)"), Label, P->GetFlightModel().GetBoostMeter()), P->GetFlightModel().GetBoostMeter() < 0.97f);
		W.Release(Button);
		Wait(W, 2.f);
		T.TestTrue(FString::Printf(TEXT("%s: released, back to top speed (%f)"), Label, P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 5.f));
	}

	inline void CheckPowerUpButton(FAutomationTestBase& T, const FKey& Button, const TCHAR* Label)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		P->GetInventory()->AddCharge();
		W.Press(Button);
		Wait(W, 0.1f);
		W.Release(Button);
		Wait(W, 0.05f);
		T.TestEqual(FString::Printf(TEXT("%s: use-power-up request fired once"), Label), Ev.UsePowerUp, 1);
		T.TestTrue(FString::Printf(TEXT("%s: warp started"), Label), P->IsWarping());
		T.TestEqual(FString::Printf(TEXT("%s: charge consumed"), Label), P->GetInventory()->GetCharges(), 0);
	}
}

CONTROLS_TEST(FBoostB, "Test.Controls.Boost.BButtonBoosts")
bool FBoostB::RunTest(const FString&)
{
	CheckBoostButton(*this, EKeys::Gamepad_FaceButton_Right, TEXT("B"));
	return true;
}

CONTROLS_TEST(FBoostShift, "Test.Controls.Boost.LeftShiftBoosts")
bool FBoostShift::RunTest(const FString&)
{
	CheckBoostButton(*this, EKeys::LeftShift, TEXT("Left Shift"));
	return true;
}

CONTROLS_TEST(FBoostRTDoesNothing, "Test.Controls.Boost.RightTriggerDoesNotBoost")
bool FBoostRTDoesNothing::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_RightTrigger);
	FSticks S;
	S.RT = 1.f;
	Run(W, S, 1.5f);
	W.Release(EKeys::Gamepad_RightTrigger);
	TestTrue(FString::Printf(TEXT("RT held fully for 1.5 s: still at top speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f));
	TestTrue(FString::Printf(TEXT("Boost meter untouched (%f)"), P->GetFlightModel().GetBoostMeter()), P->GetFlightModel().GetBoostMeter() > 0.999f);
	TestEqual(TEXT("RT fires no power-up"), Ev.UsePowerUp, 0);
	TestEqual(TEXT("RT fires no roll"), Ev.Rolls, 0);
	TestEqual(TEXT("RT fires no honk"), Ev.Honk, 0);
	return true;
}

namespace SchemeTest
{
	/** Setup, then lets the ship cruise (it starts at top speed anyway). */
	inline bool SetupCruising(FAutomationTestBase& T, FQaPlayerWorld& W, ACrustBucketPawn*& P)
	{
		if (!Setup(T, W, P)) { return false; }
		Wait(W, 1.f);
		return T.TestTrue(FString::Printf(TEXT("Set up: cruising at top speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f));
	}

	inline bool AtDrift(const ACrustBucketPawn* P) { return FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), 800.f, 2.f); }
	inline bool AtCruise(const ACrustBucketPawn* P) { return FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f); }

	/** Heading change (deg) after Seconds with the stick pushed to StickX and the given keys held. Fresh world each time. */
	inline float YawWithKeys(FAutomationTestBase& T, float StickX, float Seconds, const TArray<FKey>& Keys)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return 0.f; }
		FReleaseAll Guard(W);
		const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
		for (const FKey& K : Keys) { W.Press(K); }
		FSticks S;
		S.LX = StickX;
		Run(W, S, Seconds);
		return YawDeltaDeg(P, Yaw0);
	}

	inline float Ratio(float Sharp, float Plain) { return Sharp / FMath::Max(Plain, 0.001f); }
}

CONTROLS_TEST(FAccelerateLT, "Test.Controls.Brake.HoldingTheLeftTriggerSlowsToTheDriftAndReleasingReturnsToTopSpeed")
bool FAccelerateLT::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!SetupCruising(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FSticks S;
	S.LT = 1.f;
	Run(W, S, 0.5f);
	TestTrue(FString::Printf(TEXT("LT held 0.5 s: slowing (%f, expect about 3500)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() > 3000.f && P->GetFlightModel().GetSpeed() < 4200.f);
	Run(W, S, 1.5f);
	TestTrue(FString::Printf(TEXT("LT held 2 s: at the drift speed 800 (%f)"), P->GetFlightModel().GetSpeed()), AtDrift(P));
	Run(W, S, 3.f);
	TestTrue(FString::Printf(TEXT("LT held 5 s: still drifting, never stopped (%f)"), P->GetFlightModel().GetSpeed()), AtDrift(P));
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Released: back at top speed (%f)"), P->GetFlightModel().GetSpeed()), AtCruise(P));
	return true;
}

CONTROLS_TEST(FAccelerateLTThreshold, "Test.Controls.Brake.TheLeftTriggerCountsAsHeldPastThirtyPercentOnly")
bool FAccelerateLTThreshold::RunTest(const FString&)
{
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!SetupCruising(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FSticks S;
		S.LT = 0.2f;
		Run(W, S, 1.f);
		TestTrue(FString::Printf(TEXT("A 20 percent pull is not Brake (speed %f)"), P->GetFlightModel().GetSpeed()), AtCruise(P));
	}
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!SetupCruising(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FSticks S;
		S.LT = 0.45f;
		Run(W, S, 2.f);
		TestTrue(FString::Printf(TEXT("A 45 percent pull is Brake (speed %f)"), P->GetFlightModel().GetSpeed()), AtDrift(P));
		S.LT = 0.1f;
		Run(W, S, 2.f);
		TestTrue(FString::Printf(TEXT("Easing the trigger back under 30 percent releases it (speed %f)"), P->GetFlightModel().GetSpeed()), AtCruise(P));
	}
	return true;
}

CONTROLS_TEST(FAccelerateCtrl, "Test.Controls.Brake.HoldingLeftCtrlSlowsToTheDriftAndReleasingReturnsToTopSpeed")
bool FAccelerateCtrl::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!SetupCruising(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::LeftControl);
	Wait(W, 0.5f);
	TestTrue(FString::Printf(TEXT("Left Ctrl held 0.5 s: slowing (%f, expect about 3500)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() > 3000.f && P->GetFlightModel().GetSpeed() < 4200.f);
	Wait(W, 1.5f);
	TestTrue(FString::Printf(TEXT("Left Ctrl held 2 s: at the drift speed (%f)"), P->GetFlightModel().GetSpeed()), AtDrift(P));
	W.Release(EKeys::LeftControl);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Released: back at top speed (%f)"), P->GetFlightModel().GetSpeed()), AtCruise(P));
	return true;
}

CONTROLS_TEST(FAutobrakePawn, "Test.Controls.Cruise.WithNothingHeldTheShipHoldsTopSpeedAndKeepsMoving")
bool FAutobrakePawn::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!SetupCruising(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FVector Where = P->GetActorLocation();
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Still at top speed after 2 s (%f)"), P->GetFlightModel().GetSpeed()), AtCruise(P));
	const float Flown = static_cast<float>(FVector::Dist(Where, P->GetActorLocation()));
	TestTrue(FString::Printf(TEXT("Flew about 11000 cm in 2 s (%f cm)"), Flown), FMath::IsNearlyEqual(Flown, 11000.f, 400.f));
	return true;
}

CONTROLS_TEST(FBrakeDriftStillSteers, "Test.Controls.Brake.AtTheDriftSpeedSteeringStillTurnsTheShip")
bool FBrakeDriftStillSteers::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!SetupCruising(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::LeftControl);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Set up: drifting (%f)"), P->GetFlightModel().GetSpeed()), AtDrift(P));
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
	W.Press(EKeys::D);
	Wait(W, 0.5f);
	W.Release(EKeys::D);
	TestTrue(FString::Printf(TEXT("Steering while braking turns the ship (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) > 20.f);
	TestTrue(FString::Printf(TEXT("Still drifting (%f)"), P->GetFlightModel().GetSpeed()), AtDrift(P));
	return true;
}

CONTROLS_TEST(FBoostWithoutAccelerate, "Test.Controls.Boost.BoostFromCruisePastTopSpeed")
bool FBoostWithoutAccelerate::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!SetupCruising(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Right);
	Wait(W, 3.f);
	TestTrue(FString::Printf(TEXT("B held alone for 3 s: boost speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->BoostSpeed, 1.f));
	TestTrue(TEXT("Extra Crispy"), P->IsExtraCrispy());
	return true;
}

// ---------------------------------------------------------------- LB / RB sharp turn (T-043)
// 0.15 s runs: the bumpers also roll the ship, which tilts the yaw axis a little, so the ratio is a band around 1.75, not exact (the exact check is in FlightModelTests).

CONTROLS_TEST(FSharpTurnRight, "Test.Controls.SharpTurn.HoldingRBWithRightSteerYawsAboutOnePointSevenFiveTimesFaster")
bool FSharpTurnRight::RunTest(const FString&)
{
	const float Plain = YawWithKeys(*this, 1.f, 0.15f, {});
	const float Sharp = YawWithKeys(*this, 1.f, 0.15f, { EKeys::Gamepad_RightShoulder });
	TestTrue(FString::Printf(TEXT("Plain turn works (%f deg)"), Plain), Plain > 3.f);
	TestTrue(FString::Printf(TEXT("RB + right steer: %f deg vs %f plain, ratio %f (expect about 1.75)"), Sharp, Plain, Ratio(Sharp, Plain)), Ratio(Sharp, Plain) > 1.5f && Ratio(Sharp, Plain) < 1.95f);
	return true;
}

CONTROLS_TEST(FSharpTurnLeft, "Test.Controls.SharpTurn.HoldingLBWithLeftSteerYawsAboutOnePointSevenFiveTimesFaster")
bool FSharpTurnLeft::RunTest(const FString&)
{
	const float Plain = YawWithKeys(*this, -1.f, 0.15f, {});
	const float Sharp = YawWithKeys(*this, -1.f, 0.15f, { EKeys::Gamepad_LeftShoulder });
	TestTrue(FString::Printf(TEXT("Plain turn works (%f deg)"), Plain), Plain > 3.f);
	TestTrue(FString::Printf(TEXT("LB + left steer: %f deg vs %f plain, ratio %f (expect about 1.75)"), Sharp, Plain, Ratio(Sharp, Plain)), Ratio(Sharp, Plain) > 1.5f && Ratio(Sharp, Plain) < 1.95f);
	return true;
}

CONTROLS_TEST(FSharpTurnKeyboard, "Test.Controls.SharpTurn.EWithRightSteerAndQWithLeftSteerSharpenTheTurnOnTheKeyboardToo")
bool FSharpTurnKeyboard::RunTest(const FString&)
{
	const float PlainR = YawWithKeys(*this, 1.f, 0.15f, {});
	const float SharpR = YawWithKeys(*this, 1.f, 0.15f, { EKeys::E });
	TestTrue(FString::Printf(TEXT("E + right steer: ratio %f (expect about 1.75)"), Ratio(SharpR, PlainR)), Ratio(SharpR, PlainR) > 1.5f && Ratio(SharpR, PlainR) < 1.95f);
	const float PlainL = YawWithKeys(*this, -1.f, 0.15f, {});
	const float SharpL = YawWithKeys(*this, -1.f, 0.15f, { EKeys::Q });
	TestTrue(FString::Printf(TEXT("Q + left steer: ratio %f (expect about 1.75)"), Ratio(SharpL, PlainL)), Ratio(SharpL, PlainL) > 1.5f && Ratio(SharpL, PlainL) < 1.95f);
	return true;
}

CONTROLS_TEST(FSharpTurnOppositeSide, "Test.Controls.SharpTurn.TheBumperOnTheOtherSideDoesNotChangeTheYawRate")
bool FSharpTurnOppositeSide::RunTest(const FString&)
{
	const float Plain = YawWithKeys(*this, 1.f, 0.15f, {});
	const float LbRight = YawWithKeys(*this, 1.f, 0.15f, { EKeys::Gamepad_LeftShoulder });
	TestTrue(FString::Printf(TEXT("LB + right steer: ratio %f (expect about 1.0)"), Ratio(LbRight, Plain)), Ratio(LbRight, Plain) > 0.88f && Ratio(LbRight, Plain) < 1.08f);
	const float PlainL = YawWithKeys(*this, -1.f, 0.15f, {});
	const float RbLeft = YawWithKeys(*this, -1.f, 0.15f, { EKeys::Gamepad_RightShoulder });
	TestTrue(FString::Printf(TEXT("RB + left steer: ratio %f (expect about 1.0)"), Ratio(RbLeft, PlainL)), Ratio(RbLeft, PlainL) > 0.88f && Ratio(RbLeft, PlainL) < 1.08f);
	return true;
}

CONTROLS_TEST(FSharpTurnStillRolls, "Test.Controls.SharpTurn.TheBumpersStillRollTheShipWhileSharpening")
bool FSharpTurnStillRolls::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_RightShoulder);
	FSticks S;
	S.LX = 1.f;
	Run(W, S, 0.4f);
	TestTrue(FString::Printf(TEXT("RB + right steer for 0.4 s: rolled right (%f deg, expect about -48)"), P->GetFlightModel().GetRollDeg()), P->GetFlightModel().GetRollDeg() < -25.f);
	return true;
}

CONTROLS_TEST(FSharpTurnNoSpeedChange, "Test.Controls.SharpTurn.HoldingABumperDoesNotChangeTheSpeed")
bool FSharpTurnNoSpeedChange::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!SetupCruising(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_LeftShoulder);
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("LB held: still at top speed (%f)"), P->GetFlightModel().GetSpeed()), AtCruise(P));
	return true;
}

CONTROLS_TEST(FPowerUpX, "Test.Controls.PowerUp.YUsesThePowerUp")
bool FPowerUpX::RunTest(const FString&)
{
	CheckPowerUpButton(*this, EKeys::Gamepad_FaceButton_Top, TEXT("Y"));
	return true;
}

CONTROLS_TEST(FPowerUpF, "Test.Controls.PowerUp.FUsesThePowerUp")
bool FPowerUpF::RunTest(const FString&)
{
	CheckPowerUpButton(*this, EKeys::F, TEXT("F"));
	return true;
}

CONTROLS_TEST(FPowerUpNotOnThruster, "Test.Controls.PowerUp.AAndSpaceAndXDoNotUseThePowerUp")
bool FPowerUpNotOnThruster::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Bottom, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Left })   // X is the cycle button now
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		P->GetInventory()->AddCharge();
		W.Press(K);
		Wait(W, 0.1f);
		W.Release(K);
		Wait(W, 0.2f);
		TestEqual(FString::Printf(TEXT("%s: no use-power-up request"), *K.ToString()), Ev.UsePowerUp, 0);
		TestFalse(FString::Printf(TEXT("%s: no warp"), *K.ToString()), P->IsWarping());
		TestEqual(FString::Printf(TEXT("%s: the charge is still there"), *K.ToString()), P->GetInventory()->GetCharges(), 1);
	}
	return true;
}

CONTROLS_TEST(FPowerUpNoCharge, "Test.Controls.PowerUp.YWithNoChargeDoesNotWarp")
bool FPowerUpNoCharge::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Top);
	Wait(W, 0.1f);
	W.Release(EKeys::Gamepad_FaceButton_Top);
	Wait(W, 0.1f);
	TestFalse(TEXT("No charge: no warp"), P->IsWarping());
	return true;
}

// ---- held buttons fire once per press

CONTROLS_TEST(FOnceUsePowerUp, "Test.Controls.Once.HoldingUsePowerUpFiresOnce")
bool FOnceUsePowerUp::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Top, EKeys::F })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		P->GetInventory()->Slots = 2;   // default is 1 slot; two charges so a repeat fire would be visible
		P->GetInventory()->AddCharge();
		P->GetInventory()->AddCharge();
		W.Press(K);
		Wait(W, 1.5f);
		W.Release(K);
		Wait(W, 0.1f);
		TestEqual(FString::Printf(TEXT("%s held 1.5 s: one request"), *K.ToString()), Ev.UsePowerUp, 1);
		TestEqual(FString::Printf(TEXT("%s held 1.5 s: one charge used"), *K.ToString()), P->GetInventory()->GetCharges(), 1);
	}
	return true;
}

CONTROLS_TEST(FOnceCycle, "Test.Controls.Once.HoldingCycleFiresOncePerPress")
bool FOnceCycle::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_FaceButton_Left);   // X
	Wait(W, 1.5f);
	W.Release(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.1f);
	TestEqual(TEXT("X held 1.5 s: one cycle"), Ev.Cycle, 1);
	W.Press(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.1f);
	W.Release(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.1f);
	TestEqual(TEXT("A second press cycles again"), Ev.Cycle, 2);
	TestEqual(TEXT("X does not use the power-up"), Ev.UsePowerUp, 0);
	return true;
}

CONTROLS_TEST(FOnceHonk, "Test.Controls.Once.HoldingHonkFiresOncePerPress")
bool FOnceHonk::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_DPad_Right, EKeys::H })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		W.Press(K);
		Wait(W, 1.5f);
		W.Release(K);
		Wait(W, 0.1f);
		TestEqual(FString::Printf(TEXT("%s held 1.5 s: one honk"), *K.ToString()), Ev.Honk, 1);
		W.Press(K);
		Wait(W, 0.1f);
		W.Release(K);
		Wait(W, 0.1f);
		TestEqual(FString::Printf(TEXT("%s: a second press honks again"), *K.ToString()), Ev.Honk, 2);
		TestEqual(FString::Printf(TEXT("%s: not a cycle"), *K.ToString()), Ev.Cycle, 0);
	}
	return true;
}

CONTROLS_TEST(FOnceHonkNotOnX, "Test.Controls.Once.YDoesNotHonkAndDPadLeftAndTabDoNotCycle")
bool FOnceHonkNotOnX::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_FaceButton_Top);
	Wait(W, 0.2f);
	W.Release(EKeys::Gamepad_FaceButton_Top);
	W.Press(EKeys::Gamepad_DPad_Left);
	Wait(W, 0.2f);
	W.Release(EKeys::Gamepad_DPad_Left);
	W.Press(EKeys::Tab);
	Wait(W, 0.2f);
	W.Release(EKeys::Tab);
	TestEqual(TEXT("Y is not honk"), Ev.Honk, 0);
	TestEqual(TEXT("D-pad left and Tab are not cycle"), Ev.Cycle, 0);
	return true;
}

CONTROLS_TEST(FOnceLevelOutAndRecentre, "Test.Controls.Once.HoldingCAndMiddleMouseFireOnce")
bool FOnceLevelOutAndRecentre::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::C);
	Wait(W, 1.5f);
	W.Release(EKeys::C);
	W.Press(EKeys::MiddleMouseButton);
	Wait(W, 1.5f);
	W.Release(EKeys::MiddleMouseButton);
	Wait(W, 0.1f);
	TestEqual(TEXT("C held 1.5 s: one level out"), Ev.LevelOut, 1);
	TestEqual(TEXT("Middle mouse held 1.5 s: one recentre"), Ev.Recentre, 1);
	return true;
}

CONTROLS_TEST(FOnceRecentreL3, "Test.Controls.Once.HoldingL3FiresOneRecentre")
bool FOnceRecentreL3::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 2.f);
	W.Release(EKeys::Gamepad_LeftThumbstick);
	Wait(W, 0.1f);
	TestEqual(TEXT("L3 held 2 s: one recentre"), Ev.Recentre, 1);
	TestEqual(TEXT("L3 held 2 s: no level out"), Ev.LevelOut, 0);
	return true;
}

CONTROLS_TEST(FOnceBarrelRoll, "Test.Controls.Once.HoldingThrusterWithADirectionRollsOnce")
bool FOnceBarrelRoll::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Bottom, EKeys::SpaceBar })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		PressWithLeftStick(W, K, 1.f, 0.f);
		FSticks Held;
		Held.LX = 1.f;
		Run(W, Held, 4.f);
		W.Release(K);
		TestEqual(FString::Printf(TEXT("%s held 4 s with the stick right: one roll"), *K.ToString()), Ev.Rolls, 1);
	}
	return true;
}
