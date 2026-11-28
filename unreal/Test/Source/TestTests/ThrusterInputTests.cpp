// T-085 (code task T-086, M2 round 5): the roll is a physical impulse (RollImpulseTests.cpp), measured here on the WEIGHTY pawn (the real handling) 4 s after the press, when it has settled: about 2500 cm to the
// roll side (2000 to 3100 here, the model tests pin 2500 +-15 percent). A press refused for the cooldown adds no velocity (it used to be "no slide": the first roll's momentum is still there now).
// T-081 (code task T-082, M2 round 4): the slide is 2500 cm turned 20 degrees toward the nose plus a carry (distance checks updated to about 2350 cm to the side plus the drift); the weak sideways push
// no longer thrusts up (CHANGED: FThrInWeakStick). The thrust tests are in ThrustInputTests.cpp.
// T-078 (code task T-079): THRUST RETURNS (M2 round 3). The T-041 "thrust up is removed" tests in this file were REVERSED or RETIRED: A / Space with no sideways stick now thrusts up (held), and a weak sideways push,
// stick up or stick down on the press is thrust up too. The full thrust tests are in ThrustInputTests.cpp; the barrel roll tests below are unchanged. See the T-078 handoff.
// T-035 (code task T-036): thruster maneuvers through the pawn's real input path (injected key and axis events on a local player's controller).
// T-041 (code task T-042): THRUST UP IS REMOVED. The thruster button with no direction, up or down does nothing; barrel roll left/right is unchanged.
// Numbers (TUNE): barrel roll 30 m in 0.6 s, cooldown 0.6 s after it ends (T-043; was 1.0 s), hitbox 30 percent smaller during the roll.
//
// Gamepad: A (Gamepad_FaceButton_Bottom). Keyboard: Space. Direction from the left stick, or from A / D, read on the press.
// A stick push is injected on the press frame and the next one, then the stick springs back to centre (a thumb flick).
//
// API: nothing new. Uses IA_Thruster (name contains "Thruster"), ACrustBucketPawn::OnBarrelRollStarted, Collision radius, FShipFlightModel::GetManeuverVelocity().
// The ship in these tests is held at top speed (CtlTest::Setup sets Accelerate on the pawn's debug input by default; see ControlsTestHelpers.h).

#include "ControlsTestHelpers.h"

using namespace CtlTest;

namespace ThrusterInput
{
	inline FVector Delta(const ACrustBucketPawn* P, const FVector& Start) { return P->GetActorLocation() - Start; }

	inline float LateralAlong(const FVector& D, const FVector& Right, int32 Dir) { return static_cast<float>(FVector::DotProduct(D, Right * static_cast<double>(Dir))); }
}
using namespace ThrusterInput;

// ---------------------------------------------------------------- thrust up is removed (T-041)

namespace ThrusterInput
{
	/** Holds the button for Seconds (already pressed by the caller) and reports the largest maneuver speed seen on any frame. */
	inline float MaxManeuverSpeed(FQaPlayerWorld& W, const ACrustBucketPawn* P, float Seconds)
	{
		float Max = 0.f;
		const int32 Frames = FMath::RoundToInt(Seconds * 60.f);
		for (int32 i = 0; i < Frames; ++i)
		{
			W.Tick(Frame);
			Max = FMath::Max(Max, static_cast<float>(P->GetFlightModel().GetManeuverVelocity().Size()));
		}
		return Max;
	}
}

// ---------------------------------------------------------------- thrust down is not bound

CONTROLS_TEST(FThrInWeakStick, "Test.Thruster.Input.GamepadAWithAWeakSidewaysPushIsNeitherARollNorAThrust")
bool FThrInWeakStick::RunTest(const FString&)
{
	// T-081: was "it thrusts up". Now only a vertical stick thrusts; a 30 percent sideways push is not past the roll threshold and not vertical: nothing.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	const float Meter0 = P->GetBoostFraction();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, -0.3f, 0.f);   // inside the 50 percent threshold
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	TestEqual(TEXT("A 30 percent push is not a direction: no roll"), Ev.Rolls, 0);
	TestTrue(FString::Printf(TEXT("and no thrust (%f cm of height)"), P->GetActorLocation().Z - Start.Z), FMath::Abs(P->GetActorLocation().Z - Start.Z) < 5.0);
	TestTrue(FString::Printf(TEXT("and no drain (%f -> %f)"), Meter0, P->GetBoostFraction()), P->GetBoostFraction() >= Meter0 - 0.001f);
	return true;
}

CONTROLS_TEST(FThrInNoThrustDownButtons, "Test.Thruster.Input.NoButtonThrustsDown")
bool FThrInNoThrustDownButtons::RunTest(const FString&)
{
	// Thrust down was cut. D-pad down, D-pad up (old thrust buttons) and R (old thrust key) must do nothing to the ship's height.
	for (const FKey& K : { EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Up, EKeys::R, EKeys::Gamepad_RightTrigger })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		W.Press(K);
		Wait(W, 1.f);
		W.Release(K);
		Wait(W, 0.5f);
		TestTrue(FString::Printf(TEXT("%s does not move the ship up or down (Z change %f)"), *K.ToString(), Delta(P, Start).Z), FMath::Abs(Delta(P, Start).Z) < 5.0);
		TestEqual(FString::Printf(TEXT("%s does not roll"), *K.ToString()), Ev.Rolls, 0);
	}
	return true;
}

// ---------------------------------------------------------------- barrel roll

namespace ThrusterInput
{
	// Runs one gamepad roll from a fresh world and checks the common things. Dir -1 left, +1 right.
	inline void CheckGamepadRoll(FAutomationTestBase& T, int32 Dir, const FKey& Button, float StickX)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P, true)) { return; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		const FVector Right0 = P->GetActorRightVector();
		const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
		PressWithLeftStick(W, Button, StickX, 0.f);
		W.Release(Button);
		Wait(W, 4.f);   // roll 0.6 s, then the momentum settles
		const FVector D = Delta(P, Start);
		const float Along = LateralAlong(D, Right0, Dir);
		T.TestEqual(TEXT("One roll started"), Ev.Rolls, 1);
		T.TestEqual(TEXT("In the stick's direction"), Ev.LastRollDirection, Dir);
		T.TestTrue(FString::Printf(TEXT("T-085: moved about 2500 cm to the roll side once settled (got %f)"), Along), Along > 2000.f && Along < 3100.f);
		T.TestTrue(FString::Printf(TEXT("No climb or dive from the roll (%f)"), D.Z), FMath::Abs(D.Z) < 150.0);
		T.TestTrue(FString::Printf(TEXT("Heading not turned by the roll (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) < 6.f);
		T.TestTrue(FString::Printf(TEXT("Ship is level again (roll %f, pitch %f)"), P->GetFlightModel().GetRollDeg(), P->GetFlightModel().GetPitchDeg()),
			FMath::Abs(P->GetFlightModel().GetRollDeg()) < 3.f && FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 3.f);
		T.TestTrue(FString::Printf(TEXT("Forward speed untouched (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f));
	}
}

CONTROLS_TEST(FThrInRollLeftA, "Test.Thruster.Input.GamepadAWithStickLeftBarrelRollsLeft")
bool FThrInRollLeftA::RunTest(const FString&)
{
	CheckGamepadRoll(*this, -1, EKeys::Gamepad_FaceButton_Bottom, -1.f);
	return true;
}

CONTROLS_TEST(FThrInRollRightA, "Test.Thruster.Input.GamepadAWithStickRightBarrelRollsRight")
bool FThrInRollRightA::RunTest(const FString&)
{
	CheckGamepadRoll(*this, 1, EKeys::Gamepad_FaceButton_Bottom, 1.f);
	return true;
}

CONTROLS_TEST(FThrInRollKeyboard, "Test.Thruster.Input.SpaceWithAOrDBarrelRollsLeftOrRight")
bool FThrInRollKeyboard::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FKey Side = (Dir < 0) ? EKeys::A : EKeys::D;
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P, true)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		const FVector Right0 = P->GetActorRightVector();
		W.Press(Side);
		W.Press(EKeys::SpaceBar);
		W.Tick(2 * Frame);
		W.Release(Side);   // A / D steer too, so let go once the press has read it
		W.Release(EKeys::SpaceBar);
		Wait(W, 4.f);
		const float Along = LateralAlong(Delta(P, Start), Right0, Dir);
		TestEqual(FString::Printf(TEXT("Space + %s: one roll"), *Side.ToString()), Ev.Rolls, 1);
		TestEqual(FString::Printf(TEXT("Space + %s: direction"), *Side.ToString()), Ev.LastRollDirection, Dir);
		TestTrue(FString::Printf(TEXT("Space + %s: T-085: about 2500 cm to the roll side once settled (got %f)"), *Side.ToString(), Along), Along > 2000.f && Along < 3100.f);
		TestTrue(FString::Printf(TEXT("Space + %s: no climb (%f)"), *Side.ToString(), Delta(P, Start).Z), FMath::Abs(Delta(P, Start).Z) < 150.0);
	}
	return true;
}

CONTROLS_TEST(FThrInRollSpinsTheShip, "Test.Thruster.Input.BarrelRollSpinsTheShipOnce")
bool FThrInRollSpinsTheShip::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	// Left stick left on the press, then centre: sample the up vector every frame; it must go fully upside down and come back.
	float MinUpZ = 1.f;
	float RollSpinDeg = 0.f;
	float PrevRoll = P->GetFlightModel().GetRollDeg();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, -1.f, 0.f);
	RollSpinDeg += FMath::UnwindDegrees(P->GetFlightModel().GetRollDeg() - PrevRoll);
	PrevRoll = P->GetFlightModel().GetRollDeg();
	for (int32 i = 0; i < 40; ++i)
	{
		W.Tick(Frame);
		MinUpZ = FMath::Min(MinUpZ, static_cast<float>(P->GetActorUpVector().Z));
		const float R = P->GetFlightModel().GetRollDeg();
		RollSpinDeg += FMath::UnwindDegrees(R - PrevRoll);
		PrevRoll = R;
	}
	TestTrue(FString::Printf(TEXT("Went upside down (min up.Z %f)"), MinUpZ), MinUpZ < -0.9f);
	TestTrue(FString::Printf(TEXT("A left roll is a +360 spin like Q (got %f)"), RollSpinDeg), FMath::Abs(RollSpinDeg - 360.f) < 25.f);
	return true;
}

CONTROLS_TEST(FThrInRollOncePerPress, "Test.Thruster.Input.HoldingTheThrusterAfterARollDoesNotRollAgain")
bool FThrInRollOncePerPress::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	FSticks Hold;
	Hold.LX = 1.f;   // and even with the stick pushed again while the button is still down
	Run(W, Hold, 4.f);
	TestEqual(TEXT("Exactly one roll in 4 s of holding"), Ev.Rolls, 1);
	return true;
}

CONTROLS_TEST(FThrInRollDirectionAtPress, "Test.Thruster.Input.TheStickIsReadWhenTheButtonIsPressedNotAfter")
bool FThrInRollDirectionAtPress::RunTest(const FString&)
{
	// Press with the stick centred, then push left while holding: thrust up continues, no roll.
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.3f);
	FSticks Left;
	Left.LX = -1.f;
	Run(W, Left, 0.3f);
	TestEqual(TEXT("Stick pushed left after the press: no roll"), Ev.Rolls, 0);
	return true;
}

CONTROLS_TEST(FThrInRollCooldown, "Test.Thruster.Input.SecondRollWaitsForTheCooldown")
bool FThrInRollCooldown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P, true)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, -1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.9f);   // t = 0.9 s: roll over (0.6 s), about 0.3 s of the cooldown left (ends at 1.2 s)
	const FVector Before = P->GetActorLocation();
	const float VyBefore = static_cast<float>(P->GetFlightModel().GetVelocity().Y);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.1f);   // t = 1.05 s: still inside the cooldown
	TestEqual(TEXT("Press during the cooldown: no second roll"), Ev.Rolls, 1);
	TestTrue(FString::Printf(TEXT("T-085: no new impulse from it: the ship is still drifting LEFT from the first roll (Y velocity %f, it was %f), a roll right would have turned it right"), P->GetFlightModel().GetVelocity().Y, VyBefore), VyBefore < -200.f && P->GetFlightModel().GetVelocity().Y < 0.0);
	TestTrue(FString::Printf(TEXT("And no thrust up (%f)"), P->GetActorLocation().Z - Before.Z), FMath::Abs(P->GetActorLocation().Z - Before.Z) < 100.0);
	Wait(W, 0.4f);   // t = 1.45 s: cooldown over (1.2 s); the old 1.0 s cooldown would still block until 1.6 s
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.2f);
	TestEqual(TEXT("After the cooldown a roll works again"), Ev.Rolls, 2);
	TestEqual(TEXT("To the right"), Ev.LastRollDirection, 1);
	return true;
}

CONTROLS_TEST(FThrInRollHitbox, "Test.Thruster.Input.HitboxIs30PercentSmallerDuringTheRollOnly")
bool FThrInRollHitbox::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const float Normal = P->Collision->GetScaledSphereRadius();
	if (!TestTrue(FString::Printf(TEXT("Has a collision sphere (%f)"), Normal), Normal > 1.f)) { return false; }
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	W.Tick(0.15f);
	const float Mid = P->Collision->GetScaledSphereRadius();
	TestTrue(FString::Printf(TEXT("Mid-roll the hitbox is 70 percent (%f of %f)"), Mid, Normal), FMath::IsNearlyEqual(Mid / Normal, 0.7f, 0.02f));
	Wait(W, 0.6f);
	TestTrue(FString::Printf(TEXT("After the roll it is back to normal (%f of %f)"), P->Collision->GetScaledSphereRadius(), Normal),
		FMath::IsNearlyEqual(P->Collision->GetScaledSphereRadius() / Normal, 1.f, 0.01f));
	return true;
}

CONTROLS_TEST(FThrInRollDuringBoost, "Test.Thruster.Input.BarrelRollWorksDuringBoostAndKeepsTheBoost")
bool FThrInRollDuringBoost::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P, true)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_FaceButton_Right);   // B: boost
	Wait(W, 0.2f);
	const FVector Start = P->GetActorLocation();
	const FVector Right0 = P->GetActorRightVector();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.2f);
	TestTrue(FString::Printf(TEXT("Still boosting after starting a roll (speed %f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() > P->TopSpeed + 500.f);
	W.Release(EKeys::Gamepad_FaceButton_Right);
	Wait(W, 3.5f);
	TestEqual(TEXT("The roll happened"), Ev.Rolls, 1);
	TestTrue(FString::Printf(TEXT("T-085: moved about 2500 cm sideways once settled (%f)"), LateralAlong(Delta(P, Start), Right0, 1)), LateralAlong(Delta(P, Start), Right0, 1) > 2000.f);
	return true;
}
