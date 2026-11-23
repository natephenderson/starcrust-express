// T-035 (code task T-036): the new control scheme (T-034 Design Doc "Controls" table), binding by binding.
//
//   Action                       Gamepad                         Keyboard and mouse
//   Steer (pitch and yaw)        Left stick                      Mouse, or W/S and A/D
//   Roll left / right            LB / RB                         Q / E
//   Thruster                     A                               Space           (thrust up; with left/right = barrel roll)
//   Boost                        B                               Left Shift
//   Airbrake                     LT                              Left Ctrl
//   Use power-up                 X                               F
//   Cycle power-up slot          Y                               Mouse wheel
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
// ASSUME action names (the tests match on a part of the name, so IA_Foo or IA_FooAction both work): Steer, Roll, Thruster, Boost, Airbrake,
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
		{ TEXT("Roll left"), EKeys::Gamepad_LeftShoulder, TEXT("Roll"), true },
		{ TEXT("Roll right"), EKeys::Gamepad_RightShoulder, TEXT("Roll"), true },
		{ TEXT("Roll left"), EKeys::Q, TEXT("Roll"), true },
		{ TEXT("Roll right"), EKeys::E, TEXT("Roll"), true } });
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

CONTROLS_TEST(FMapAirbrake, "Test.Controls.Map.AirbrakeIsLeftTriggerAndLeftCtrl")
bool FMapAirbrake::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Airbrake"), EKeys::Gamepad_LeftTriggerAxis, TEXT("Airbrake"), true },
		{ TEXT("Airbrake"), EKeys::LeftControl, TEXT("Airbrake"), true } });
	return true;
}

CONTROLS_TEST(FMapUsePowerUp, "Test.Controls.Map.UsePowerUpIsXAndF")
bool FMapUsePowerUp::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Use power-up"), EKeys::Gamepad_FaceButton_Left, TEXT("UsePowerUp"), true },
		{ TEXT("Use power-up"), EKeys::F, TEXT("UsePowerUp"), true } });
	return true;
}

CONTROLS_TEST(FMapCycle, "Test.Controls.Map.CyclePowerUpIsYAndMouseWheel")
bool FMapCycle::RunTest(const FString&)
{
	CheckRows(*this, {
		{ TEXT("Cycle power-up"), EKeys::Gamepad_FaceButton_Top, TEXT("Cycle"), true },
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
	TestFalse(TEXT("X is use power-up, not honk"), AnyNameContains(ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Left), TEXT("Honk")));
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
		T.TestTrue(FString::Printf(TEXT("%s: cruising before boost (%f)"), Label, P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 1.f));
		W.Press(Button);
		Wait(W, 0.4f);   // T-032: kept under 0.56 s so the ship does not reach 5225 cm/s (Extra Crispy holds speed after release)
		T.TestTrue(FString::Printf(TEXT("%s: speed %f above cruise %f"), Label, P->GetFlightModel().GetSpeed(), P->CruiseSpeed), P->GetFlightModel().GetSpeed() > P->CruiseSpeed + 500.f);
		T.TestTrue(FString::Printf(TEXT("%s: boost meter drains (%f)"), Label, P->GetFlightModel().GetBoostMeter()), P->GetFlightModel().GetBoostMeter() < 0.97f);
		W.Release(Button);
		Wait(W, 2.f);
		T.TestTrue(FString::Printf(TEXT("%s: released, back to cruise (%f)"), Label, P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 5.f));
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
	TestTrue(FString::Printf(TEXT("RT held fully for 1.5 s: still at cruise (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 1.f));
	TestTrue(FString::Printf(TEXT("Boost meter untouched (%f)"), P->GetFlightModel().GetBoostMeter()), P->GetFlightModel().GetBoostMeter() > 0.999f);
	TestEqual(TEXT("RT fires no power-up"), Ev.UsePowerUp, 0);
	TestEqual(TEXT("RT fires no roll"), Ev.Rolls, 0);
	TestEqual(TEXT("RT fires no honk"), Ev.Honk, 0);
	return true;
}

CONTROLS_TEST(FAirbrakeLT, "Test.Controls.Airbrake.LeftTriggerBrakes")
bool FAirbrakeLT::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 0.5f);
	FSticks S;
	S.LT = 1.f;
	Run(W, S, 0.5f);
	TestTrue(FString::Printf(TEXT("LT: speed %f below cruise %f"), P->GetFlightModel().GetSpeed(), P->CruiseSpeed), P->GetFlightModel().GetSpeed() < P->CruiseSpeed - 500.f);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Released: back to cruise (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 5.f));
	return true;
}

CONTROLS_TEST(FAirbrakeCtrl, "Test.Controls.Airbrake.LeftCtrlBrakes")
bool FAirbrakeCtrl::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	Wait(W, 0.5f);
	W.Press(EKeys::LeftControl);
	Wait(W, 0.5f);
	TestTrue(FString::Printf(TEXT("Left Ctrl: speed %f below cruise %f"), P->GetFlightModel().GetSpeed(), P->CruiseSpeed), P->GetFlightModel().GetSpeed() < P->CruiseSpeed - 500.f);
	W.Release(EKeys::LeftControl);
	Wait(W, 2.f);
	TestTrue(FString::Printf(TEXT("Released: back to cruise (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 5.f));
	return true;
}

CONTROLS_TEST(FPowerUpX, "Test.Controls.PowerUp.XUsesThePowerUp")
bool FPowerUpX::RunTest(const FString&)
{
	CheckPowerUpButton(*this, EKeys::Gamepad_FaceButton_Left, TEXT("X"));
	return true;
}

CONTROLS_TEST(FPowerUpF, "Test.Controls.PowerUp.FUsesThePowerUp")
bool FPowerUpF::RunTest(const FString&)
{
	CheckPowerUpButton(*this, EKeys::F, TEXT("F"));
	return true;
}

CONTROLS_TEST(FPowerUpNotOnThruster, "Test.Controls.PowerUp.AAndSpaceNoLongerUseThePowerUp")
bool FPowerUpNotOnThruster::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Bottom, EKeys::SpaceBar })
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

CONTROLS_TEST(FPowerUpNoCharge, "Test.Controls.PowerUp.XWithNoChargeDoesNotWarp")
bool FPowerUpNoCharge::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.1f);
	W.Release(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.1f);
	TestFalse(TEXT("No charge: no warp"), P->IsWarping());
	return true;
}

// ---- held buttons fire once per press

CONTROLS_TEST(FOnceUsePowerUp, "Test.Controls.Once.HoldingUsePowerUpFiresOnce")
bool FOnceUsePowerUp::RunTest(const FString&)
{
	for (const FKey& K : { EKeys::Gamepad_FaceButton_Left, EKeys::F })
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
	W.Press(EKeys::Gamepad_FaceButton_Top);   // Y
	Wait(W, 1.5f);
	W.Release(EKeys::Gamepad_FaceButton_Top);
	Wait(W, 0.1f);
	TestEqual(TEXT("Y held 1.5 s: one cycle"), Ev.Cycle, 1);
	W.Press(EKeys::Gamepad_FaceButton_Top);
	Wait(W, 0.1f);
	W.Release(EKeys::Gamepad_FaceButton_Top);
	Wait(W, 0.1f);
	TestEqual(TEXT("A second press cycles again"), Ev.Cycle, 2);
	TestEqual(TEXT("Y does not use the power-up"), Ev.UsePowerUp, 0);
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

CONTROLS_TEST(FOnceHonkNotOnX, "Test.Controls.Once.XDoesNotHonkAndDPadRightDoesNotCycle")
bool FOnceHonkNotOnX::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.2f);
	W.Release(EKeys::Gamepad_FaceButton_Left);
	W.Press(EKeys::Gamepad_DPad_Left);
	Wait(W, 0.2f);
	W.Release(EKeys::Gamepad_DPad_Left);
	W.Press(EKeys::Tab);
	Wait(W, 0.2f);
	W.Release(EKeys::Tab);
	TestEqual(TEXT("X is not honk"), Ev.Honk, 0);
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
