// T-024 (M2): roll direction (Q left, E right, LB left, RB right) and gamepad input, tested through the player's real input path.
// T-035: updated to the T-034 control scheme. Boost moved from RT to B (west/east face buttons: B = Gamepad_FaceButton_Right),
// Use power-up moved from A to X (Gamepad_FaceButton_Left), RT is unbound. See Test.Controls.* for the full binding table.
// T-043 (code task T-044): the left trigger is BRAKE again (auto-cruise, no Accelerate), LB / RB also sharpen the turn. T-041 (code task T-042): use power-up is Y (Gamepad_FaceButton_Top), cycle is X (Gamepad_FaceButton_Left).
// Roll no longer auto-levels: releasing Q keeps the bank. The ship cruises at top speed with no input.
// The tests create a local player + player controller in a transient world, possess the Crust Bucket, and inject key events
// into the controller (APlayerController::InputKey with simulated events, which is what a device or viewport produces).
// That exercises the pawn's Enhanced Input mapping context, modifiers and bindings, not the SetDebugInput shortcut.
//
// Conventions asserted (Design Doc "Controls"):
//   Q / LB   : roll LEFT  = left wing down = the pawn's right vector Z > 0, flight model GetRollDeg() > 0 ("right wing up positive").
//   E / RB   : roll RIGHT = right wing down = right vector Z < 0.
//   Left stick (Gamepad_Left2D, i.e. Gamepad_LeftX / Gamepad_LeftY): steer. Right = yaw right (+Y when facing +X), up = nose up.
//   B (face button right): boost. Left trigger: brake. Y (face button top): use power-up. X (face button left): cycle. A (face button bottom): thruster. RT: unbound.
//
// ASSUME: the pawn's Enhanced Input actions keep the names IA_Steer, IA_Roll, IA_Boost, IA_UsePowerUp (as in M1); IA_Brake replaces IA_Accelerate (T-044); IA_Airbrake is gone.
// NOT AUTOMATED: a real controller in a packaged build (device detection, XInput/platform input), see the T-024 handoff.

#include "Misc/AutomationTest.h"
#include "InputAction.h"
#include "EnhancedActionKeyMapping.h"
#include "InputCoreTypes.h"
#include "CrustBucketPawn.h"
#include "PowerUpInventoryComponent.h"
#include "WarpDriveComponent.h"
#include "PlayerWorldHelpers.h"
#include "ControlsTestHelpers.h"   // T-035: CtlTest::FReleaseAll, so every test lets go of its buttons and axes

#define GAMEPAD_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define GAMEPAD_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, GAMEPAD_FLAGS)

namespace GamepadTest
{
	// Spawns the world, the local player and a possessed pawn, and lets input settle for a frame. Returns false (after reporting) if setup failed.
	inline bool Setup(FAutomationTestBase& T, FQaPlayerWorld& W, ACrustBucketPawn*& OutPawn)
	{
		if (!T.TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
		if (!T.TestNotNull(TEXT("Local player created"), W.LocalPlayer)) { return false; }
		if (!T.TestNotNull(TEXT("Player controller created"), W.PC)) { return false; }
		OutPawn = W.SpawnAndPossess<ACrustBucketPawn>();
		if (!T.TestNotNull(TEXT("Pawn spawned"), OutPawn)) { return false; }
		T.TestTrue(TEXT("Controller possesses the pawn"), W.PC->GetPawn() == OutPawn);
		if (!T.TestNotNull(TEXT("Player input is Enhanced Player Input"), W.GetEnhancedInput())) { return false; }
		if (!T.TestNotNull(TEXT("Enhanced Input subsystem exists for the local player"), W.LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())) { return false; }
		W.Tick(0.1f);
		return true;
	}

	// Finds the first applied mapping for Key; returns its action name ("" if the key is not mapped at all).
	inline FString ActionNameForKey(const UEnhancedPlayerInput* Input, const FKey& Key, const UInputAction** OutAction = nullptr)
	{
		for (const FEnhancedActionKeyMapping& M : Input->GetEnhancedActionMappingsView())
		{
			if (M.Key == Key && M.Action)
			{
				if (OutAction) { *OutAction = M.Action; }
				return M.Action->GetName();
			}
		}
		return FString();
	}

	inline float RightZ(const ACrustBucketPawn* P) { return static_cast<float>(P->GetActorRightVector().Z); }
}
using namespace GamepadTest;

// ---------------------------------------------------------------- the harness itself

GAMEPAD_TEST(FGamepadHarness, "Test.Input.Harness.LocalPlayerGetsPawnInputMappings")
bool FGamepadHarness::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	TestTrue(TEXT("The pawn added at least one mapping to the player's input"), W.GetEnhancedInput()->GetEnhancedActionMappingsView().Num() > 0);
	return true;
}

// ---------------------------------------------------------------- mapping context

GAMEPAD_TEST(FGamepadMapSteer, "Test.Input.Gamepad.MappingContextMapsLeftStickToSteer")
bool FGamepadMapSteer::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	const UInputAction* Action = nullptr;
	const FString Name = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_Left2D, &Action);
	TestTrue(FString::Printf(TEXT("Gamepad_Left2D maps to the steer action (got '%s')"), *Name), Name.Contains(TEXT("Steer")));
	if (Action)
	{
		TestTrue(TEXT("Steer action is a 2D axis"), Action->ValueType == EInputActionValueType::Axis2D);
	}
	return true;
}

GAMEPAD_TEST(FGamepadMapRoll, "Test.Input.Gamepad.MappingContextMapsShouldersToRoll")
bool FGamepadMapRoll::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	const FString L = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_LeftShoulder);
	const FString R = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_RightShoulder);
	TestTrue(FString::Printf(TEXT("Left shoulder maps to roll (got '%s')"), *L), L.Contains(TEXT("Roll")));
	TestTrue(FString::Printf(TEXT("Right shoulder maps to roll (got '%s')"), *R), R.Contains(TEXT("Roll")));
	return true;
}

GAMEPAD_TEST(FGamepadMapTriggers, "Test.Input.Gamepad.MappingContextMapsLeftTriggerToBrakeAndRightTriggerToTheLaser")
bool FGamepadMapTriggers::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	const FString RT = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_RightTriggerAxis);
	const FString LT = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_LeftTriggerAxis);
	TestTrue(FString::Printf(TEXT("Right trigger maps to the laser (T-053; got '%s')"), *RT), RT.Contains(TEXT("Laser")));
	TestTrue(FString::Printf(TEXT("Left trigger maps to brake (got '%s')"), *LT), LT.Contains(TEXT("Brake")));
	TestFalse(FString::Printf(TEXT("Left trigger is not an Accelerate action (got '%s')"), *LT), LT.Contains(TEXT("Accelerate")));
	return true;
}

GAMEPAD_TEST(FGamepadMapBoost, "Test.Input.Gamepad.MappingContextMapsFaceRightToBoost")
bool FGamepadMapBoost::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	const FString Name = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Right);
	TestTrue(FString::Printf(TEXT("Face button right (B / circle) maps to boost (got '%s')"), *Name), Name.Contains(TEXT("Boost")));
	return true;
}

GAMEPAD_TEST(FGamepadMapPowerUp, "Test.Input.Gamepad.MappingContextMapsFaceTopToPowerUpAndFaceLeftToCycle")
bool FGamepadMapPowerUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	const FString Name = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Top);
	TestTrue(FString::Printf(TEXT("Face button top (Y / triangle) maps to use power-up (got '%s')"), *Name), Name.Contains(TEXT("UsePowerUp")));
	const FString X = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Left);
	TestTrue(FString::Printf(TEXT("Face button left (X / square) maps to cycle power-up (got '%s')"), *X), X.Contains(TEXT("Cycle")));
	const FString A = ActionNameForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Bottom);
	TestFalse(FString::Printf(TEXT("Face button bottom (A) is the thruster now, not use power-up (got '%s')"), *A), A.Contains(TEXT("PowerUp")));
	return true;
}

GAMEPAD_TEST(FGamepadMapKeyboardKept, "Test.Input.Keyboard.MappingContextStillMapsQEAndWASD")
bool FGamepadMapKeyboardKept::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	for (const FKey& K : { EKeys::Q, EKeys::E })
	{
		TestTrue(FString::Printf(TEXT("%s maps to roll"), *K.ToString()), ActionNameForKey(W.GetEnhancedInput(), K).Contains(TEXT("Roll")));
	}
	for (const FKey& K : { EKeys::W, EKeys::A, EKeys::S, EKeys::D })
	{
		TestTrue(FString::Printf(TEXT("%s maps to steer"), *K.ToString()), ActionNameForKey(W.GetEnhancedInput(), K).Contains(TEXT("Steer")));
	}
	return true;
}

// ---------------------------------------------------------------- roll direction: keyboard

GAMEPAD_TEST(FRollQLeft, "Test.Input.Roll.QRollsLeftWingDown")
bool FRollQLeft::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	TestTrue(FString::Printf(TEXT("Starts level (right Z %f)"), RightZ(P)), FMath::Abs(RightZ(P)) < 0.01f);
	W.Press(EKeys::Q);
	W.Tick(0.4f);
	TestTrue(FString::Printf(TEXT("Q held: right vector Z %f > 0 (left wing down)"), RightZ(P)), RightZ(P) > 0.3f);
	TestTrue(FString::Printf(TEXT("Q held: flight model roll %f deg > 0"), P->GetFlightModel().GetRollDeg()), P->GetFlightModel().GetRollDeg() > 20.f);
	return true;
}

GAMEPAD_TEST(FRollERight, "Test.Input.Roll.ERollsRightWingDown")
bool FRollERight::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Press(EKeys::E);
	W.Tick(0.4f);
	TestTrue(FString::Printf(TEXT("E held: right vector Z %f < 0 (right wing down)"), RightZ(P)), RightZ(P) < -0.3f);
	TestTrue(FString::Printf(TEXT("E held: flight model roll %f deg < 0"), P->GetFlightModel().GetRollDeg()), P->GetFlightModel().GetRollDeg() < -20.f);
	return true;
}

GAMEPAD_TEST(FRollQThenRelease, "Test.Input.Roll.ReleasingQStopsRollingAndKeepsTheBank")
bool FRollQThenRelease::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Press(EKeys::Q);
	W.Tick(0.4f);
	W.Release(EKeys::Q);
	W.Tick(0.1f);
	const float Banked = P->GetFlightModel().GetRollDeg();
	TestTrue(FString::Printf(TEXT("Set up: banked about 48 deg (%f)"), Banked), Banked > 30.f);
	W.Tick(3.f);   // T-041: roll auto-level is removed, so the ship stays banked until the player rolls back or levels out
	TestTrue(FString::Printf(TEXT("Still banked after release (roll %f, was %f)"), P->GetFlightModel().GetRollDeg(), Banked), FMath::Abs(P->GetFlightModel().GetRollDeg() - Banked) < 0.5f);
	return true;
}

// ---------------------------------------------------------------- roll direction: gamepad

GAMEPAD_TEST(FRollLeftBumper, "Test.Input.Gamepad.LeftBumperRollsLeftWingDown")
bool FRollLeftBumper::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Press(EKeys::Gamepad_LeftShoulder);
	W.Tick(0.4f);
	TestTrue(FString::Printf(TEXT("LB held: right vector Z %f > 0 (left wing down)"), RightZ(P)), RightZ(P) > 0.3f);
	return true;
}

GAMEPAD_TEST(FRollRightBumper, "Test.Input.Gamepad.RightBumperRollsRightWingDown")
bool FRollRightBumper::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Press(EKeys::Gamepad_RightShoulder);
	W.Tick(0.4f);
	TestTrue(FString::Printf(TEXT("RB held: right vector Z %f < 0 (right wing down)"), RightZ(P)), RightZ(P) < -0.3f);
	return true;
}

// ---------------------------------------------------------------- gamepad steer / boost / airbrake / power-up through injected input

GAMEPAD_TEST(FGamepadStickYawRight, "Test.Input.Gamepad.LeftStickRightTurnsShipRight")
bool FGamepadStickYawRight::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	TestTrue(TEXT("Faces +X at the start"), P->GetFlightModel().GetForward().X > 0.99);
	W.HoldAxes(EKeys::Gamepad_LeftX, 1.f, EKeys::Gamepad_LeftY, 0.f, 0.5f);
	const FVector F = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Heading turned right: forward (%f, %f, %f), Y > 0.3"), F.X, F.Y, F.Z), F.Y > 0.3);
	TestTrue(FString::Printf(TEXT("No pitch from a pure yaw input (%f)"), F.Z), FMath::Abs(F.Z) < 0.05);
	return true;
}

GAMEPAD_TEST(FGamepadStickYawLeft, "Test.Input.Gamepad.LeftStickLeftTurnsShipLeft")
bool FGamepadStickYawLeft::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.HoldAxes(EKeys::Gamepad_LeftX, -1.f, EKeys::Gamepad_LeftY, 0.f, 0.5f);
	TestTrue(FString::Printf(TEXT("Heading turned left (Y %f)"), P->GetFlightModel().GetForward().Y), P->GetFlightModel().GetForward().Y < -0.3);
	return true;
}

GAMEPAD_TEST(FGamepadStickPitch, "Test.Input.Gamepad.LeftStickUpPitchesNoseUpAndDownPitchesDown")
bool FGamepadStickPitch::RunTest(const FString&)
{
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		CtlTest::FReleaseAll ReleaseGuard(W);
		W.HoldAxes(EKeys::Gamepad_LeftX, 0.f, EKeys::Gamepad_LeftY, 1.f, 0.4f);
		TestTrue(FString::Printf(TEXT("Stick up: nose up (%f deg)"), P->GetFlightModel().GetPitchDeg()), P->GetFlightModel().GetPitchDeg() > 20.f);
	}
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		CtlTest::FReleaseAll ReleaseGuard(W);
		W.HoldAxes(EKeys::Gamepad_LeftX, 0.f, EKeys::Gamepad_LeftY, -1.f, 0.4f);
		TestTrue(FString::Printf(TEXT("Stick down: nose down (%f deg)"), P->GetFlightModel().GetPitchDeg()), P->GetFlightModel().GetPitchDeg() < -20.f);
	}
	return true;
}

GAMEPAD_TEST(FGamepadStickReleaseStops, "Test.Input.Gamepad.ReleasingTheStickStopsSteering")
bool FGamepadStickReleaseStops::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.HoldAxes(EKeys::Gamepad_LeftX, 1.f, EKeys::Gamepad_LeftY, 0.f, 0.3f);
	W.HoldAxes(EKeys::Gamepad_LeftX, 0.f, EKeys::Gamepad_LeftY, 0.f, 0.2f);   // stick returns to centre (zero samples)
	const FVector F0 = P->GetFlightModel().GetForward();
	W.HoldAxes(EKeys::Gamepad_LeftX, 0.f, EKeys::Gamepad_LeftY, 0.f, 1.f);
	const FVector F1 = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Heading stable after release (%f)"), (F0 | F1)), (F0 | F1) > 0.9999);
	return true;
}

GAMEPAD_TEST(FGamepadBoost, "Test.Input.Gamepad.FaceRightButtonBoosts")
bool FGamepadBoost::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Tick(0.5f);
	TestTrue(FString::Printf(TEXT("Flying at top speed before boost (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f));
	W.Press(EKeys::Gamepad_FaceButton_Right);
	W.Tick(0.4f);   // T-041: 5500 + 1600 = 7100, under the 7837.5 cm/s Extra Crispy entry
	TestTrue(FString::Printf(TEXT("B held: speed %f above top speed %f"), P->GetFlightModel().GetSpeed(), P->TopSpeed), P->GetFlightModel().GetSpeed() > P->TopSpeed + 500.f);
	TestTrue(FString::Printf(TEXT("Boost meter drains (%f)"), P->GetFlightModel().GetBoostMeter()), P->GetFlightModel().GetBoostMeter() < 0.97f);
	W.Release(EKeys::Gamepad_FaceButton_Right);
	W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("Released: back to top speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 5.f));
	return true;
}

GAMEPAD_TEST(FGamepadAccelerate, "Test.Input.Gamepad.LeftTriggerBrakesToTheDriftSpeedAndReleasingItReturnsToCruise")
bool FGamepadAccelerate::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("Nothing held: cruising at top speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 5.f));
	W.HoldAxis(EKeys::Gamepad_LeftTriggerAxis, 1.f, 0.5f);
	TestTrue(FString::Printf(TEXT("Left trigger held 0.5 s: slowing (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() > 3000.f && P->GetFlightModel().GetSpeed() < 4200.f);
	W.HoldAxis(EKeys::Gamepad_LeftTriggerAxis, 1.f, 1.5f);
	TestTrue(FString::Printf(TEXT("Held 2 s: at the drift speed, not stopped (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), 800.f, 5.f));
	W.HoldAxis(EKeys::Gamepad_LeftTriggerAxis, 1.f, 2.f);
	TestTrue(FString::Printf(TEXT("Held 4 s: still drifting, never below (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), 800.f, 5.f));
	W.HoldAxis(EKeys::Gamepad_LeftTriggerAxis, 0.f, 2.f);
	TestTrue(FString::Printf(TEXT("Released: back to top speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 5.f));
	return true;
}

GAMEPAD_TEST(FGamepadPowerUp, "Test.Input.Gamepad.FaceButtonTopUsesPowerUp")
bool FGamepadPowerUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	P->GetInventory()->AddCharge();
	bool bRequested = false;
	P->OnUsePowerUpRequested.AddLambda([&bRequested]() { bRequested = true; });
	W.Press(EKeys::Gamepad_FaceButton_Top);
	W.Tick(0.1f);
	W.Release(EKeys::Gamepad_FaceButton_Top);
	W.Tick(0.05f);
	TestTrue(TEXT("Use-power-up request fired"), bRequested);
	TestTrue(TEXT("Warp started"), P->IsWarping());
	TestEqual(TEXT("Charge consumed"), P->GetInventory()->GetCharges(), 0);
	return true;
}

GAMEPAD_TEST(FGamepadFaceNoCharge, "Test.Input.Gamepad.FaceButtonTopWithNoChargeDoesNotWarp")
bool FGamepadFaceNoCharge::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll ReleaseGuard(W);
	W.Press(EKeys::Gamepad_FaceButton_Top);
	W.Tick(0.1f);
	W.Release(EKeys::Gamepad_FaceButton_Top);
	W.Tick(0.1f);
	TestFalse(TEXT("No charge: no warp"), P->IsWarping());
	return true;
}

