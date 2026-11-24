// T-028: the left stick needs a radial dead zone so a resting DualSense (drift of a few percent) steers nothing (T-041: roll auto-level is gone, so a resting stick must also not level the ship).
// Cause found in the playtest: Gamepad_Left2D has no dead-zone modifier, so drift keeps Steer non-zero and FShipFlightModel::Step
// (which only auto-levels roll when Steer == 0) never levels. Tests go through the real input path (FQaPlayerWorld injects stick samples
// every frame, as a device does). Every test releases its axes at the end (HoldAxes back to 0), and no test leaves a key down.
//
// Contract (Design Doc "Controls"; TUNE): the Gamepad_Left2D mapping carries a UInputModifierDeadZone, Type Radial, LowerThreshold about 0.2
// (accepted 0.16..0.30: it must clear the 0.15 drift the criteria name), UpperThreshold 1.0, so output is rescaled (full deflection = 1.0).
// Keyboard and mouse mappings are not affected.

#include "Misc/AutomationTest.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "EnhancedActionKeyMapping.h"
#include "InputCoreTypes.h"
#include "CrustBucketPawn.h"
#include "PlayerWorldHelpers.h"

#define DEADZONE_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define DEADZONE_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, DEADZONE_FLAGS)

namespace DeadZoneTest
{
	inline bool Setup(FAutomationTestBase& T, FQaPlayerWorld& W, ACrustBucketPawn*& OutPawn)
	{
		if (!T.TestTrue(TEXT("Test world began play"), W.IsReady()) || !T.TestNotNull(TEXT("Local player"), W.LocalPlayer) || !T.TestNotNull(TEXT("Player controller"), W.PC)) { return false; }
		OutPawn = W.SpawnAndPossess<ACrustBucketPawn>();
		if (!T.TestNotNull(TEXT("Pawn"), OutPawn) || !T.TestNotNull(TEXT("Enhanced player input"), W.GetEnhancedInput())) { return false; }
		W.Tick(0.1f);
		return true;
	}

	inline void Stick(FQaPlayerWorld& W, float X, float Y, float Seconds) { W.HoldAxes(EKeys::Gamepad_LeftX, X, EKeys::Gamepad_LeftY, Y, Seconds); }
	inline void Release(FQaPlayerWorld& W) { Stick(W, 0.f, 0.f, 0.1f); }

	inline float YawDeg(const ACrustBucketPawn* P)
	{
		const FVector F = P->GetFlightModel().GetForward();
		return FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(F.Y), static_cast<float>(F.X)));
	}
	inline float AbsRoll(const ACrustBucketPawn* P) { return FMath::Abs(P->GetFlightModel().GetRollDeg()); }

	// Typical resting DualSense drift, all with magnitude <= 0.15.
	struct FDrift { float X, Y; };
	const FDrift Drifts[] = { { 0.08f, -0.06f }, { 0.15f, 0.f }, { 0.f, -0.15f }, { -0.10f, 0.10f }, { -0.05f, 0.14f } };
}
using namespace DeadZoneTest;

DEADZONE_TEST(FDeadZoneModifier, "Test.Input.DeadZone.LeftStickMappingHasARadialDeadZoneAboutPointTwo")
bool FDeadZoneModifier::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	const UInputModifierDeadZone* DZ = nullptr;
	bool bFound = false;
	for (const FEnhancedActionKeyMapping& M : W.GetEnhancedInput()->GetEnhancedActionMappingsView())
	{
		if (M.Key != EKeys::Gamepad_Left2D) { continue; }
		bFound = true;
		for (const UInputModifier* Mod : M.Modifiers)
		{
			if (const UInputModifierDeadZone* D = Cast<UInputModifierDeadZone>(Mod)) { DZ = D; }
		}
	}
	if (!TestTrue(TEXT("Gamepad_Left2D is mapped"), bFound)) { return false; }
	if (!TestNotNull(TEXT("The Gamepad_Left2D mapping has a dead-zone modifier"), DZ)) { return false; }
	TestTrue(TEXT("Dead zone is radial (a stick is two axes)"), DZ->Type == EDeadZoneType::Radial);
	TestTrue(FString::Printf(TEXT("LowerThreshold %f is about 0.2 (0.16..0.30)"), DZ->LowerThreshold), DZ->LowerThreshold >= 0.16f && DZ->LowerThreshold <= 0.30f);
	TestTrue(FString::Printf(TEXT("UpperThreshold %f is full scale"), DZ->UpperThreshold), DZ->UpperThreshold >= 0.95f);
	return true;
}

DEADZONE_TEST(FDeadZoneRestingNoSteer, "Test.Input.DeadZone.RestingStickDriftSteersNothing")
bool FDeadZoneRestingNoSteer::RunTest(const FString&)
{
	for (const FDrift& D : Drifts)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		const FVector F0 = P->GetFlightModel().GetForward();
		Stick(W, D.X, D.Y, 1.5f);
		const FVector F1 = P->GetFlightModel().GetForward();
		TestTrue(FString::Printf(TEXT("Drift (%f, %f): heading unchanged after 1.5 s (dot %f)"), D.X, D.Y, F0 | F1), (F0 | F1) > 0.99999);
		TestTrue(FString::Printf(TEXT("Drift (%f, %f): pitch stays 0 (%f)"), D.X, D.Y, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.05f);
		Release(W);
	}
	return true;
}

DEADZONE_TEST(FDeadZoneLevelsAfterBumperRoll, "Test.Input.DeadZone.RollHoldsItsAngleWithARestingDriftingStickAfterABumperRoll")
bool FDeadZoneLevelsAfterBumperRoll::RunTest(const FString&)
{
	// T-041: roll auto-level is removed. A resting (drifting) stick must neither steer nor level the ship: the bank just stays.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	Stick(W, 0.08f, -0.06f, 0.1f);                 // the stick is resting, drifting, the whole time
	W.Press(EKeys::Gamepad_LeftShoulder);
	Stick(W, 0.08f, -0.06f, 0.7f);
	W.Release(EKeys::Gamepad_LeftShoulder);
	Stick(W, 0.08f, -0.06f, 0.1f);                 // let the release register
	const float R0 = P->GetFlightModel().GetRollDeg();
	TestTrue(FString::Printf(TEXT("Rolled well over 66 deg by the bumper (%f)"), FMath::Abs(R0)), FMath::Abs(R0) > 70.f);
	const float Yaw0 = YawDeg(P);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();

	Stick(W, 0.08f, -0.06f, 3.f);
	TestTrue(FString::Printf(TEXT("Roll unchanged after 3 s with a drifting stick (%f -> %f)"), R0, P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg() - R0) < 0.5f);
	TestTrue(FString::Printf(TEXT("Heading unchanged (%f -> %f)"), Yaw0, YawDeg(P)), FMath::Abs(FMath::UnwindDegrees(YawDeg(P) - Yaw0)) < 0.05f);
	TestTrue(FString::Printf(TEXT("Pitch unchanged (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.05f);
	Release(W);
	return true;
}

DEADZONE_TEST(FDeadZoneLevelsAfterStickTurn, "Test.Input.DeadZone.ShipHoldsItsAttitudeAfterAStickTurnWithARestingStick")
bool FDeadZoneLevelsAfterStickTurn::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	// Turn with the stick and lean with the right bumper at the same time (the ship ends up rolled), then let the stick rest with drift.
	W.Press(EKeys::Gamepad_RightShoulder);
	Stick(W, 1.f, 0.f, 0.5f);
	W.Release(EKeys::Gamepad_RightShoulder);
	Stick(W, -0.06f, 0.07f, 0.1f);
	const float R0 = P->GetFlightModel().GetRollDeg();
	TestTrue(FString::Printf(TEXT("Rolled by the manoeuvre (%f)"), FMath::Abs(R0)), FMath::Abs(R0) > 30.f);

	const float Yaw0 = YawDeg(P);
	const float Pitch0 = P->GetFlightModel().GetPitchDeg();
	Stick(W, -0.06f, 0.07f, 2.5f);
	TestTrue(FString::Printf(TEXT("Still rolled with a resting stick (%f -> %f)"), R0, P->GetFlightModel().GetRollDeg()), FMath::Abs(P->GetFlightModel().GetRollDeg() - R0) < 0.5f);
	TestTrue(FString::Printf(TEXT("Heading does not drift (%f -> %f)"), Yaw0, YawDeg(P)), FMath::Abs(FMath::UnwindDegrees(YawDeg(P) - Yaw0)) < 0.05f);
	TestTrue(FString::Printf(TEXT("Pitch does not drift (%f -> %f)"), Pitch0, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitch0) < 0.05f);
	Release(W);
	return true;
}

DEADZONE_TEST(FDeadZonePitchHolds, "Test.Input.DeadZone.PitchStillHoldsWithARestingStick")
bool FDeadZonePitchHolds::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	Stick(W, 0.f, 1.f, 0.4f);                       // nose up
	Stick(W, 0.05f, -0.08f, 0.1f);                  // stick springs back to a drifting rest
	const float Pitched = P->GetFlightModel().GetPitchDeg();
	TestTrue(FString::Printf(TEXT("Pitched up (%f)"), Pitched), Pitched > 20.f);
	Stick(W, 0.05f, -0.08f, 5.f);
	TestTrue(FString::Printf(TEXT("Pitch held after 5 s (%f -> %f)"), Pitched, P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg() - Pitched) < 0.1f);
	Release(W);
	return true;
}

DEADZONE_TEST(FDeadZoneFullDeflection, "Test.Input.DeadZone.FullDeflectionStillGivesFullSteer")
bool FDeadZoneFullDeflection::RunTest(const FString&)
{
	struct FCase { const TCHAR* Name; float X, Y; };
	const FCase Cases[] = { { TEXT("full right"), 1.f, 0.f }, { TEXT("full left"), -1.f, 0.f } };
	for (const FCase& C : Cases)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		const float Y0 = YawDeg(P);
		Stick(W, C.X, C.Y, 0.5f);
		const float Turned = FMath::Abs(FMath::UnwindDegrees(YawDeg(P) - Y0));
		TestTrue(FString::Printf(TEXT("%s: turned %f deg in 0.5 s (TurnRate %f x 0.5 = %f, within 3)"), C.Name, Turned, P->TurnRate, P->TurnRate * 0.5f), FMath::Abs(Turned - P->TurnRate * 0.5f) < 3.f);
		Release(W);
	}
	return true;
}

DEADZONE_TEST(FDeadZoneRescaled, "Test.Input.DeadZone.PartialDeflectionIsRescaledNotJumped")
bool FDeadZoneRescaled::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	const float Y0 = YawDeg(P);
	Stick(W, 0.6f, 0.f, 0.5f);
	const float Turned = FMath::Abs(FMath::UnwindDegrees(YawDeg(P) - Y0));
	const float Full = P->TurnRate * 0.5f;
	// Rescaled from the dead zone edge: 0.6 with a 0.2 edge is 0.5 of full (0.467 with 0.25). Not 0.6 (unscaled), and not jumping to full.
	TestTrue(FString::Printf(TEXT("0.6 deflection turned %f deg: between 0.30 and 0.58 of full (%f)"), Turned, Full), Turned >= Full * 0.30f && Turned <= Full * 0.58f);
	Release(W);
	return true;
}

DEADZONE_TEST(FDeadZoneJustOutside, "Test.Input.DeadZone.DeflectionJustPastTheDeadZoneSteersASmallAmount")
bool FDeadZoneJustOutside::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	const float Y0 = YawDeg(P);
	Stick(W, 0.35f, 0.f, 0.5f);
	const float Turned = FMath::Abs(FMath::UnwindDegrees(YawDeg(P) - Y0));
	TestTrue(FString::Printf(TEXT("0.35 deflection does steer (%f deg)"), Turned), Turned > 3.f);
	TestTrue(FString::Printf(TEXT("...but gently, well under full (%f deg of %f)"), Turned, P->TurnRate * 0.5f), Turned < P->TurnRate * 0.5f * 0.5f);
	Release(W);
	return true;
}

DEADZONE_TEST(FDeadZoneKeyboardUnchanged, "Test.Input.DeadZone.KeyboardSteeringIsUnaffected")
bool FDeadZoneKeyboardUnchanged::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	const float Y0 = YawDeg(P);
	W.Press(EKeys::D);
	W.Tick(0.5f);
	W.Release(EKeys::D);
	W.Tick(0.05f);
	const float Turned = FMath::Abs(FMath::UnwindDegrees(YawDeg(P) - Y0));
	TestTrue(FString::Printf(TEXT("D for 0.5 s turns about 45 deg (%f)"), Turned), FMath::Abs(Turned - P->TurnRate * 0.5f) < 3.f);
	return true;
}
