// T-035 (code task T-036): thruster maneuvers through the pawn's real input path (injected key and axis events on a local player's controller).
// Spec: Design Doc "Controls" table and "Thruster maneuvers" (T-034, changed by T-037 / T-038). Numbers (TUNE): thrust up is a 0.35 s burst peaking at 2500 cm/s
// (a climb of a few hundred cm) with a 1.2 s cooldown, holding does nothing more; barrel roll 30 m in 0.6 s, cooldown 1.0 s after it ends, hitbox 30 percent smaller during the roll.
//
// Gamepad: A (Gamepad_FaceButton_Bottom). Keyboard: Space. Direction from the left stick, or from A / D, read on the press.
// A stick push is injected on the press frame and the next one, then the stick springs back to centre (a thumb flick); that keeps the
// ship's own steering out of the measurements, which allow a little tolerance for those two frames of yaw or pitch.
//
// API the Programmer is expected to provide (ASSUME; see the T-035 handoff):
//   Enhanced Input action IA_Thruster (name contains "Thruster"), mapped to Gamepad_FaceButton_Bottom and SpaceBar.
//   ACrustBucketPawn::OnBarrelRollStarted   TMulticastDelegate<void(int32)>: -1 left, +1 right, fired once per roll.
//   ACrustBucketPawn::Collision radius (USphereComponent, GetScaledSphereRadius) is 70 percent during a roll.
//   The pawn applies FShipFlightModel::GetManeuverVelocity() to its movement.

#include "ControlsTestHelpers.h"

using namespace CtlTest;

namespace ThrusterInput
{
	inline FVector Delta(const ACrustBucketPawn* P, const FVector& Start) { return P->GetActorLocation() - Start; }

	inline float LateralAlong(const FVector& D, const FVector& Right, int32 Dir) { return static_cast<float>(FVector::DotProduct(D, Right * static_cast<double>(Dir))); }
}
using namespace ThrusterInput;

// ---------------------------------------------------------------- thrust up

CONTROLS_TEST(FThrInGamepadA, "Test.Thruster.Input.GamepadAWithNoDirectionThrustsUp")
bool FThrInGamepadA::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.5f);
	const FVector D = Delta(P, Start);
	TestTrue(FString::Printf(TEXT("One burst: climbed a few hundred cm (got %f)"), D.Z), D.Z > 150.0 && D.Z < 700.0);
	TestTrue(FString::Printf(TEXT("Sideways drift is nothing (%f)"), D.Y), FMath::Abs(D.Y) < 50.0);
	TestEqual(TEXT("No barrel roll"), Ev.Rolls, 0);
	TestTrue(FString::Printf(TEXT("Heading unchanged (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) < 0.5f);
	TestTrue(FString::Printf(TEXT("Pitch unchanged (%f deg)"), P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.5f);
	TestTrue(FString::Printf(TEXT("Still flying at cruise speed (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 1.f));
	return true;
}

CONTROLS_TEST(FThrInSpace, "Test.Thruster.Input.SpaceWithNoDirectionThrustsUp")
bool FThrInSpace::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	W.Press(EKeys::SpaceBar);
	Wait(W, 1.f);
	W.Release(EKeys::SpaceBar);
	Wait(W, 0.5f);
	const FVector D = Delta(P, Start);
	TestTrue(FString::Printf(TEXT("One burst: climbed a few hundred cm (got %f)"), D.Z), D.Z > 150.0 && D.Z < 700.0);
	TestEqual(TEXT("No barrel roll"), Ev.Rolls, 0);
	TestEqual(TEXT("Space does not use the power-up"), Ev.UsePowerUp, 0);
	return true;
}

CONTROLS_TEST(FThrInStopsOnRelease, "Test.Thruster.Input.ThrustUpStopsWhenTheButtonIsReleased")
bool FThrInStopsOnRelease::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.5f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.3f);   // ramp-out done
	const double Z0 = P->GetActorLocation().Z;
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("No more climbing after release (%f cm in 1 s)"), P->GetActorLocation().Z - Z0), FMath::Abs(P->GetActorLocation().Z - Z0) < 5.0);
	return true;
}

CONTROLS_TEST(FThrInHeldKeepsThrusting, "Test.Thruster.Input.HoldingTheButtonWithNoDirectionGivesOnlyOneBurst")
bool FThrInHeldKeepsThrusting::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.6f);
	const double BurstGain = P->GetActorLocation().Z - Start.Z;
	TestTrue(FString::Printf(TEXT("The burst climbed a few hundred cm (%f)"), BurstGain), BurstGain > 150.0 && BurstGain < 700.0);
	const double Z0 = P->GetActorLocation().Z;
	Wait(W, 3.f);   // still held, past the 1.2 s cooldown
	TestTrue(FString::Printf(TEXT("Holding for 3 more seconds climbs nothing more (%f cm)"), P->GetActorLocation().Z - Z0), FMath::Abs(P->GetActorLocation().Z - Z0) < 5.0);
	TestEqual(TEXT("Holding never rolls"), Ev.Rolls, 0);
	return true;
}

CONTROLS_TEST(FThrInCooldown, "Test.Thruster.Input.SecondThrusterPressWithinTheCooldownDoesNothingAndAfterItBurstsAgain")
bool FThrInCooldown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	const FVector Start = P->GetActorLocation();
	W.Press(EKeys::SpaceBar);
	Wait(W, 0.1f);
	W.Release(EKeys::SpaceBar);
	Wait(W, 0.85f);   // t = about 0.95 s: the burst is over, the cooldown is not
	const double AfterFirst = P->GetActorLocation().Z - Start.Z;
	TestTrue(FString::Printf(TEXT("First burst climbed (%f)"), AfterFirst), AfterFirst > 150.0 && AfterFirst < 700.0);
	W.Press(EKeys::SpaceBar);
	Wait(W, 0.1f);
	W.Release(EKeys::SpaceBar);
	Wait(W, 0.4f);   // t = about 1.45 s: still inside 0.35 + 1.2
	TestTrue(FString::Printf(TEXT("A press inside the cooldown climbs nothing (%f cm)"), P->GetActorLocation().Z - Start.Z - AfterFirst), FMath::Abs(P->GetActorLocation().Z - Start.Z - AfterFirst) < 5.0);
	Wait(W, 0.4f);    // t = about 1.85 s: cooldown over
	const double Before = P->GetActorLocation().Z;
	W.Press(EKeys::SpaceBar);
	Wait(W, 0.1f);
	W.Release(EKeys::SpaceBar);
	Wait(W, 0.5f);
	TestTrue(FString::Printf(TEXT("A press after the cooldown bursts again (%f cm)"), P->GetActorLocation().Z - Before), P->GetActorLocation().Z - Before > 150.0 && P->GetActorLocation().Z - Before < 700.0);
	return true;
}

CONTROLS_TEST(FThrInStickUp, "Test.Thruster.Input.GamepadAWithStickUpIsThrustUp")
bool FThrInStickUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 0.f, 1.f);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.5f);
	TestTrue(FString::Printf(TEXT("Climbed one burst (%f cm)"), Delta(P, Start).Z), Delta(P, Start).Z > 150.0 && Delta(P, Start).Z < 700.0);
	TestEqual(TEXT("No roll"), Ev.Rolls, 0);
	return true;
}

CONTROLS_TEST(FThrInWeakStick, "Test.Thruster.Input.GamepadAWithAWeakSidewaysPushIsThrustUpNotARoll")
bool FThrInWeakStick::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, -0.3f, 0.f);   // inside the 50 percent threshold
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.5f);
	TestEqual(TEXT("A 30 percent push is not a direction: no roll"), Ev.Rolls, 0);
	TestTrue(FString::Printf(TEXT("Thrust up instead (%f cm)"), Delta(P, Start).Z), Delta(P, Start).Z > 150.0 && Delta(P, Start).Z < 700.0);
	return true;
}

CONTROLS_TEST(FThrInSpaceW, "Test.Thruster.Input.SpaceWithWIsThrustUp")
bool FThrInSpaceW::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	W.Press(EKeys::W);
	W.Press(EKeys::SpaceBar);
	W.Tick(2 * Frame);
	W.Release(EKeys::W);
	Wait(W, 1.f);
	W.Release(EKeys::SpaceBar);
	Wait(W, 0.5f);
	TestEqual(TEXT("Space + W is not a roll"), Ev.Rolls, 0);
	TestTrue(FString::Printf(TEXT("Thrust up (%f cm)"), Delta(P, Start).Z), Delta(P, Start).Z > 150.0 && Delta(P, Start).Z < 700.0);
	return true;
}

// ---------------------------------------------------------------- thrust down is not bound

CONTROLS_TEST(FThrInStickDown, "Test.Thruster.Input.GamepadAWithStickDownDoesNothing")
bool FThrInStickDown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 0.f, -1.f);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.5f);
	const FVector D = Delta(P, Start);
	TestEqual(TEXT("No roll"), Ev.Rolls, 0);
	// The two frames of stick-down pitch the nose a few degrees (a dive of a hundred cm or so). No thrust: neither up nor down (a burst would be a few hundred cm).
	TestTrue(FString::Printf(TEXT("No thrust up and no thrust down (Z change %f)"), D.Z), FMath::Abs(D.Z) < 450.0);
	TestTrue(FString::Printf(TEXT("No sideways slide (%f)"), D.Y), FMath::Abs(D.Y) < 100.0);
	return true;
}

CONTROLS_TEST(FThrInSpaceS, "Test.Thruster.Input.SpaceWithSDoesNothing")
bool FThrInSpaceS::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const FVector Start = P->GetActorLocation();
	W.Press(EKeys::S);
	W.Press(EKeys::SpaceBar);
	W.Tick(2 * Frame);
	W.Release(EKeys::S);
	Wait(W, 1.f);
	W.Release(EKeys::SpaceBar);
	Wait(W, 0.5f);
	TestEqual(TEXT("No roll"), Ev.Rolls, 0);
	TestTrue(FString::Printf(TEXT("No thrust up and no thrust down (Z change %f)"), Delta(P, Start).Z), FMath::Abs(Delta(P, Start).Z) < 450.0);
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
		if (!Setup(T, W, P)) { return; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		const FVector Right0 = P->GetActorRightVector();
		const float Yaw0 = YawDeg(P->GetFlightModel().GetForward());
		PressWithLeftStick(W, Button, StickX, 0.f);
		W.Release(Button);
		Wait(W, 0.9f);   // roll 0.6 s, then settle
		const FVector D = Delta(P, Start);
		const float Along = LateralAlong(D, Right0, Dir);
		T.TestEqual(TEXT("One roll started"), Ev.Rolls, 1);
		T.TestEqual(TEXT("In the stick's direction"), Ev.LastRollDirection, Dir);
		T.TestTrue(FString::Printf(TEXT("Slid about 3000 cm in the roll direction (got %f)"), Along), Along > 2500.f && Along < 3500.f);
		T.TestTrue(FString::Printf(TEXT("No climb or dive from the roll (%f)"), D.Z), FMath::Abs(D.Z) < 150.0);
		T.TestTrue(FString::Printf(TEXT("Heading not turned by the roll (%f deg)"), YawDeltaDeg(P, Yaw0)), YawDeltaDeg(P, Yaw0) < 6.f);
		T.TestTrue(FString::Printf(TEXT("Ship is level again (roll %f, pitch %f)"), P->GetFlightModel().GetRollDeg(), P->GetFlightModel().GetPitchDeg()),
			FMath::Abs(P->GetFlightModel().GetRollDeg()) < 3.f && FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 3.f);
		T.TestTrue(FString::Printf(TEXT("Forward speed untouched (%f)"), P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->CruiseSpeed, 1.f));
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
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		const FVector Right0 = P->GetActorRightVector();
		W.Press(Side);
		W.Press(EKeys::SpaceBar);
		W.Tick(2 * Frame);
		W.Release(Side);   // A / D steer too, so let go once the press has read it
		W.Release(EKeys::SpaceBar);
		Wait(W, 0.9f);
		const float Along = LateralAlong(Delta(P, Start), Right0, Dir);
		TestEqual(FString::Printf(TEXT("Space + %s: one roll"), *Side.ToString()), Ev.Rolls, 1);
		TestEqual(FString::Printf(TEXT("Space + %s: direction"), *Side.ToString()), Ev.LastRollDirection, Dir);
		TestTrue(FString::Printf(TEXT("Space + %s: slid about 3000 cm (got %f)"), *Side.ToString(), Along), Along > 2500.f && Along < 3500.f);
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
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, -1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.9f);   // t = 0.9 s: roll over (0.6 s), about 0.7 s of the cooldown left
	const FVector Before = P->GetActorLocation();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.3f);   // t = 1.25 s: still inside the cooldown
	TestEqual(TEXT("Press during the cooldown: no second roll"), Ev.Rolls, 1);
	TestTrue(FString::Printf(TEXT("No slide from it (%f)"), P->GetActorLocation().Y - Before.Y), FMath::Abs(P->GetActorLocation().Y - Before.Y) < 100.0);
	TestTrue(FString::Printf(TEXT("And no thrust up (%f)"), P->GetActorLocation().Z - Before.Z), FMath::Abs(P->GetActorLocation().Z - Before.Z) < 100.0);
	Wait(W, 0.6f);   // t = 1.85 s: cooldown over (1.6 s)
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
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	W.Press(EKeys::Gamepad_FaceButton_Right);   // B: boost
	Wait(W, 0.2f);
	const FVector Start = P->GetActorLocation();
	const FVector Right0 = P->GetActorRightVector();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.2f);
	TestTrue(FString::Printf(TEXT("Still boosting after starting a roll (speed %f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() > P->CruiseSpeed + 500.f);
	W.Release(EKeys::Gamepad_FaceButton_Right);
	Wait(W, 0.6f);
	TestEqual(TEXT("The roll happened"), Ev.Rolls, 1);
	TestTrue(FString::Printf(TEXT("Slid about 3000 cm sideways (%f)"), LateralAlong(Delta(P, Start), Right0, 1)), LateralAlong(Delta(P, Start), Right0, 1) > 2500.f);
	return true;
}
