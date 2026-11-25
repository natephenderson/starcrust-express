// T-078 (code task T-079): THRUSTERS RETURN through the pawn's real input path (spec work/T-069/m2_round3_spec.md section 1) and the barrel roll cost seen from the pawn (section 2).
// Thrust up = A (Cross) with no sideways stick, or Space with no A/D; thrust down = X (Square) or Left Alt; both together cancel. A with left/right is still the barrel roll.
// API and rules: Round3Helpers.h. The old "thrust up is removed" tests in ThrusterInputTests.cpp were reversed (see the T-078 handoff).

#include "ControlsTestHelpers.h"
#include "Round3Helpers.h"
#include "TunnelTrack.h"

using namespace CtlTest;
using namespace R3;

namespace ThrustInput
{
	inline float Z(const ACrustBucketPawn* P) { return static_cast<float>(P->GetActorLocation().Z); }
	inline float X(const ACrustBucketPawn* P) { return static_cast<float>(P->GetActorLocation().X); }

	/** Holds the key(s) for Seconds from a settled pawn and reports how far it climbed (Z) and flew (X). */
	struct FHold { float Dz = 0.f; float Dx = 0.f; float Meter0 = 0.f; float Meter1 = 0.f; };

	inline FHold HoldKeys(FQaPlayerWorld& W, ACrustBucketPawn* P, const TArray<FKey>& Keys, float Seconds)
	{
		FHold H;
		H.Meter0 = P->GetBoostFraction();
		const FVector Start = P->GetActorLocation();
		for (const FKey& K : Keys) { W.Press(K); }
		Wait(W, Seconds);
		H.Meter1 = P->GetBoostFraction();
		for (const FKey& K : Keys) { W.Release(K); }
		H.Dz = static_cast<float>(P->GetActorLocation().Z - Start.Z);
		H.Dx = static_cast<float>(P->GetActorLocation().X - Start.X);
		return H;
	}
}
using namespace ThrustInput;

// ---------------------------------------------------------------- the bindings

CONTROLS_TEST(FThrustMapUp, "Test.Thrust.Map.ThrustUpIsAAndSpaceAndNotTheDownAction")
bool FThrustMapUp::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Bottom), FKey(EKeys::SpaceBar) })
	{
		const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K);
		TestTrue(FString::Printf(TEXT("%s is the thruster (got: %s)"), *K.ToString(), *Join(Names)), AnyNameContains(Names, TEXT("Thruster")));
		TestFalse(FString::Printf(TEXT("%s is not the down action (got: %s)"), *K.ToString(), *Join(Names)), AnyNameContains(Names, TEXT("Down")));
		TestEqual(FString::Printf(TEXT("%s maps to nothing else (got: %s)"), *K.ToString(), *Join(Names)), Names.Num(), 1);
	}
	return true;
}

CONTROLS_TEST(FThrustMapDown, "Test.Thrust.Map.ThrustDownIsXAndLeftAlt")
bool FThrustMapDown::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Left), FKey(EKeys::LeftAlt) })
	{
		const TArray<FString> Names = ActionNamesForKey(W.GetEnhancedInput(), K);
		TestTrue(FString::Printf(TEXT("%s maps to a ThrusterDown action (got: %s)"), *K.ToString(), *Join(Names)), AnyNameContains(Names, TEXT("ThrusterDown")));
		TestEqual(FString::Printf(TEXT("%s maps to nothing else (got: %s)"), *K.ToString(), *Join(Names)), Names.Num(), 1);
	}
	// X is not honk, not the style ability, not the old cycle.
	const TArray<FString> X = ActionNamesForKey(W.GetEnhancedInput(), EKeys::Gamepad_FaceButton_Left);
	for (const TCHAR* Bad : { TEXT("Honk"), TEXT("Style"), TEXT("Cycle"), TEXT("PowerUp") })
	{
		TestFalse(FString::Printf(TEXT("X is not %s"), Bad), AnyNameContains(X, Bad));
	}
	return true;
}

// ---------------------------------------------------------------- motion by the real buttons

namespace ThrustInput
{
	inline void CheckClimb(FAutomationTestBase& T, const FKey& Key, float Sign, const TCHAR* Label)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(T, W, P)) { return; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FHold H = HoldKeys(W, P, { Key }, 1.f);
		// 4000 cm/s for 1 s less the ramp-in (about 0.075 s of it lost): about 3700 cm.
		T.TestTrue(FString::Printf(TEXT("%s held 1 s: moved %f cm along the up axis (about 3700)"), Label, H.Dz * Sign), H.Dz * Sign > 3300.f && H.Dz * Sign < 4000.f);
		T.TestTrue(FString::Printf(TEXT("%s: forward flight went on at cruise speed (%f cm in 1 s)"), Label, H.Dx), H.Dx > 10300.f && H.Dx < 11300.f);
		T.TestEqual(FString::Printf(TEXT("%s: no roll"), Label), Ev.Rolls, 0);
		T.TestTrue(FString::Printf(TEXT("%s: no style ability"), Label), Ev.StyleFired == 0 && Ev.Honk == 0);
		T.TestTrue(FString::Printf(TEXT("%s: the meter paid 0.2 (%f -> %f)"), Label, H.Meter0, H.Meter1), Near(H.Meter0 - H.Meter1, 0.2f, 0.02f));
		T.TestTrue(FString::Printf(TEXT("%s: the speed is untouched (%f)"), Label, P->GetFlightModel().GetSpeed()), Near(P->GetFlightModel().GetSpeed(), P->TopSpeed, 1.f));
	}
}

CONTROLS_TEST(FThrustInA, "Test.Thrust.Input.GamepadAWithNoStickThrustsUpWhileHeldAndCostsBoost")
bool FThrustInA::RunTest(const FString&) { CheckClimb(*this, EKeys::Gamepad_FaceButton_Bottom, 1.f, TEXT("A")); return true; }

CONTROLS_TEST(FThrustInSpace, "Test.Thrust.Input.SpaceWithNoADThrustsUpWhileHeld")
bool FThrustInSpace::RunTest(const FString&) { CheckClimb(*this, EKeys::SpaceBar, 1.f, TEXT("Space")); return true; }

CONTROLS_TEST(FThrustInX, "Test.Thrust.Input.GamepadXThrustsDownWhileHeldAndCostsBoost")
bool FThrustInX::RunTest(const FString&) { CheckClimb(*this, EKeys::Gamepad_FaceButton_Left, -1.f, TEXT("X")); return true; }

CONTROLS_TEST(FThrustInAlt, "Test.Thrust.Input.LeftAltThrustsDownWhileHeld")
bool FThrustInAlt::RunTest(const FString&) { CheckClimb(*this, EKeys::LeftAlt, -1.f, TEXT("Left Alt")); return true; }

CONTROLS_TEST(FThrustInKeepsGoing, "Test.Thrust.Input.HoldingKeepsThrustingForAsLongAsTheMeterLasts")
bool FThrustInKeepsGoing::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 1.f);
	const float Z1 = Z(P);
	Wait(W, 1.f);
	const float Z2 = Z(P);
	Wait(W, 1.f);
	const float Z3 = Z(P);
	TestTrue(FString::Printf(TEXT("It keeps climbing 4000 cm every second (%f, %f)"), Z2 - Z1, Z3 - Z2), Near(Z2 - Z1, 4000.f, 120.f) && Near(Z3 - Z2, 4000.f, 120.f));
	return true;
}

CONTROLS_TEST(FThrustInRelease, "Test.Thrust.Input.ReleasingEasesTheClimbOutOverAboutTwoTenthsThenTheShipHoldsItsHeight")
bool FThrustInRelease::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 1.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	const float ZRelease = Z(P);
	Wait(W, 0.1f);
	const float Z01 = Z(P);
	Wait(W, 0.5f);
	const float Z06 = Z(P);
	Wait(W, 0.5f);
	const float Z11 = Z(P);
	// Linear ease-out from 4000 over 0.2 s: 400 cm in all, about 300 in the first 0.1 s.
	TestTrue(FString::Printf(TEXT("It coasted up after the release (%f cm in 0.1 s)"), Z01 - ZRelease), Z01 - ZRelease > 150.f && Z01 - ZRelease < 420.f);
	TestTrue(FString::Printf(TEXT("and the whole ease-out is a few hundred cm (%f cm), not a drift"), Z06 - ZRelease), Z06 - ZRelease > 250.f && Z06 - ZRelease < 650.f);
	TestTrue(FString::Printf(TEXT("then it holds its height (%f cm in the next 0.5 s)"), Z11 - Z06), FMath::Abs(Z11 - Z06) < 2.f);
	TestTrue(FString::Printf(TEXT("and the climb has no pitch in it (pitch %f)"), P->GetFlightModel().GetPitchDeg()), FMath::Abs(P->GetFlightModel().GetPitchDeg()) < 0.5f);
	return true;
}

CONTROLS_TEST(FThrustInCancel, "Test.Thrust.Input.UpAndDownHeldTogetherCancelNoMovementAndNoDrain")
bool FThrustInCancel::RunTest(const FString&)
{
	const TArray<TArray<FKey>> Pairs = { { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Left }, { EKeys::SpaceBar, EKeys::LeftAlt }, { EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Left } };
	for (const TArray<FKey>& Pair : Pairs)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		const FHold H = HoldKeys(W, P, Pair, 1.5f);
		const FString Name = Pair[0].ToString() + TEXT(" + ") + Pair[1].ToString();
		TestTrue(FString::Printf(TEXT("%s: no climb and no dive (%f cm)"), *Name, H.Dz), FMath::Abs(H.Dz) < 30.f);
		TestTrue(FString::Printf(TEXT("%s: no drain (%f -> %f)"), *Name, H.Meter0, H.Meter1), H.Meter1 >= H.Meter0 - 0.001f);
	}
	return true;
}

CONTROLS_TEST(FThrustInCancelThenOne, "Test.Thrust.Input.LettingGoOfOneOfTheTwoLeavesTheOtherInControl")
bool FThrustInCancelThenOne::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	W.Press(EKeys::Gamepad_FaceButton_Left);
	Wait(W, 0.5f);
	const float Z0 = Z(P);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);   // X still held
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("X alone dives after A is let go (%f cm)"), Z(P) - Z0), Z(P) - Z0 < -3300.f);
	return true;
}

CONTROLS_TEST(FThrustInRollStillRolls, "Test.Thrust.Input.AWithAStickSidewaysIsStillTheBarrelRollAndHoldingAfterwardsNeverThrusts")
bool FThrustInRollStillRolls::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, static_cast<float>(Dir), 0.f);
		Wait(W, 3.f);   // A is held the whole 3 s
		TestEqual(FString::Printf(TEXT("Dir %d: one roll"), Dir), Ev.Rolls, 1);
		TestTrue(FString::Printf(TEXT("Dir %d: and no climb at all while A stayed down (%f cm)"), Dir, Z(P) - static_cast<float>(Start.Z)), FMath::Abs(Z(P) - static_cast<float>(Start.Z)) < 150.f);
		W.Release(EKeys::Gamepad_FaceButton_Bottom);
	}
	return true;
}

CONTROLS_TEST(FThrustInKeyboardRoll, "Test.Thrust.Input.SpaceWithAOrDStaysTheKeyboardRollAndSpaceAloneThrusts")
bool FThrustInKeyboardRoll::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FKey Side = Dir < 0 ? EKeys::A : EKeys::D;
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		W.Press(Side);
		W.Press(EKeys::SpaceBar);
		W.Tick(2 * Frame);
		W.Release(Side);
		Wait(W, 2.f);
		TestEqual(FString::Printf(TEXT("Space + %s: one roll"), *Side.ToString()), Ev.Rolls, 1);
		TestTrue(FString::Printf(TEXT("Space + %s: and Space held on afterwards does not climb (%f cm)"), *Side.ToString(), Z(P) - static_cast<float>(Start.Z)), FMath::Abs(Z(P) - static_cast<float>(Start.Z)) < 150.f);
		W.Release(EKeys::SpaceBar);
	}
	return true;
}

CONTROLS_TEST(FThrustInStickUpIsThrust, "Test.Thrust.Input.AWithTheStickUpOrDownIsStillThrustUpNotARoll")
bool FThrustInStickUpIsThrust::RunTest(const FString&)
{
	for (const float Y : { 1.f, -1.f })
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		if (!Setup(*this, W, P)) { return false; }
		FReleaseAll Guard(W);
		FPawnEvents Ev(*P);
		const FVector Start = P->GetActorLocation();
		PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 0.f, Y);
		Wait(W, 1.f);
		W.Release(EKeys::Gamepad_FaceButton_Bottom);
		TestEqual(FString::Printf(TEXT("Stick Y %g: no roll"), Y), Ev.Rolls, 0);
		// The two stick frames pitch the nose a few degrees (a hundred cm or so) on top of the thrust.
		TestTrue(FString::Printf(TEXT("Stick Y %g: it thrusts up (%f cm)"), Y, Z(P) - static_cast<float>(Start.Z)), Z(P) - static_cast<float>(Start.Z) > 3000.f);
	}
	return true;
}

// ---------------------------------------------------------------- the meter gates it

namespace ThrustInput
{
	/** Boosts (B held) until the meter is at or below Target (bounded 12 s). Leaves B released. */
	inline bool BoostDownTo(FQaPlayerWorld& W, const ACrustBucketPawn* P, float Target)
	{
		W.Press(EKeys::Gamepad_FaceButton_Right);
		for (int32 i = 0; i < 12 * 60 && P->GetBoostFraction() > Target; ++i) { W.Tick(Frame); }
		W.Release(EKeys::Gamepad_FaceButton_Right);
		return P->GetBoostFraction() <= Target + 0.005f;
	}
}

CONTROLS_TEST(FThrustInEmpty, "Test.Thrust.Input.NoThrustWhileTheMeterIsEmptyOrRecharging")
bool FThrustInEmpty::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	if (!TestTrue(TEXT("Set up: boosted the meter to 0"), BoostDownTo(W, P, 0.f))) { return false; }
	Wait(W, 0.3f);
	if (!TestTrue(TEXT("Set up: locked out"), P->GetBoostState() == EBoostState::Recharging || P->GetBoostState() == EBoostState::Empty)) { return false; }
	for (const FKey& K : { FKey(EKeys::Gamepad_FaceButton_Bottom), FKey(EKeys::Gamepad_FaceButton_Left) })
	{
		const float Z0 = Z(P);
		const float M0 = P->GetBoostFraction();
		W.Press(K);
		Wait(W, 1.f);
		W.Release(K);
		TestTrue(FString::Printf(TEXT("%s with the meter locked out: no vertical movement (%f cm)"), *K.ToString(), Z(P) - Z0), FMath::Abs(Z(P) - Z0) < 1.f);
		TestTrue(FString::Printf(TEXT("%s: no drain (%f -> %f)"), *K.ToString(), M0, P->GetBoostFraction()), P->GetBoostFraction() >= M0);
	}
	return true;
}

CONTROLS_TEST(FThrustInBackAfterRecharge, "Test.Thrust.Input.ThrustWorksAgainOnceTheMeterIsBackAtTwentyFivePercent")
bool FThrustInBackAfterRecharge::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	if (!TestTrue(TEXT("Set up: boosted the meter to 0"), BoostDownTo(W, P, 0.f))) { return false; }
	Wait(W, 6.f);   // 0.05 per second: about 0.3
	if (!TestTrue(FString::Printf(TEXT("Set up: refilled past 25 percent (%f)"), P->GetBoostFraction()), P->GetBoostFraction() > 0.27f && P->GetBoostState() == EBoostState::Ready)) { return false; }
	const float Z0 = Z(P);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.5f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	TestTrue(FString::Printf(TEXT("It thrusts again (%f cm in 0.5 s)"), Z(P) - Z0), Z(P) - Z0 > 1500.f);
	return true;
}

CONTROLS_TEST(FThrustInRunsDry, "Test.Thrust.Input.ThrustingUntilTheMeterIsEmptyStopsTheClimbAndLocksTheMeter")
bool FThrustInRunsDry::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	W.Press(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 5.6f);   // the meter lasts 5 s of thrust
	const float Z1 = Z(P);
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("The climb stopped by itself with the button still held (%f cm in the last second)"), Z(P) - Z1), FMath::Abs(Z(P) - Z1) < 2.f);
	TestTrue(FString::Printf(TEXT("The meter is empty and locked (%f)"), P->GetBoostFraction()), P->GetBoostFraction() < 0.12f && P->GetBoostState() != EBoostState::Ready);
	TestTrue(FString::Printf(TEXT("It climbed about 20000 cm in all (%f)"), Z1), Z1 > 17000.f && Z1 < 21000.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	// Boost is locked out too.
	W.Press(EKeys::Gamepad_FaceButton_Right);
	Wait(W, 1.f);
	TestTrue(FString::Printf(TEXT("Boost is refused in the lockout (speed %f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() <= P->TopSpeed + 1.f);
	return true;
}

// ---------------------------------------------------------------- the tunnel wall

namespace ThrustInput
{
	inline void CheckWall(FAutomationTestBase& T, const FKey& Key, float Sign, const TCHAR* Label)
	{
		FQaPlayerWorld W;
		if (!W.IsReady() || !W.PC) { T.AddError(TEXT("World")); return; }
		ATunnelTrack* Track = W.Spawn<ATunnelTrack>();
		if (!T.TestNotNull(TEXT("Tunnel"), Track)) { return; }
		TArray<FVector> Pts;
		for (int32 i = 0; i <= 40; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
		Track->BuildFromPoints(Pts, 6000.f);
		ACrustBucketPawn* P = W.SpawnAndPossess<ACrustBucketPawn>();
		if (!T.TestNotNull(TEXT("Pawn"), P)) { return; }
		FReleaseAll Guard(W);
		W.Tick(0.1f);
		Track->StartRun(100);
		float MaxAbsZ = 0.f;
		bool bInside = true;
		W.Press(Key);
		for (int32 i = 0; i < 4 * 60; ++i)   // 4 s: 16000 cm of thrust into a tunnel 6000 cm in radius
		{
			W.Tick(Frame);
			MaxAbsZ = FMath::Max(MaxAbsZ, FMath::Abs(Z(P)));
			bInside = bInside && Track->IsInside(P->GetActorLocation());
		}
		W.Release(Key);
		T.TestTrue(FString::Printf(TEXT("%s: the ship never left the tube"), Label), bInside);
		T.TestTrue(FString::Printf(TEXT("%s: the wall stopped it (max height %f of a 6000 cm radius)"), Label, MaxAbsZ), MaxAbsZ < 6000.f);
		T.TestTrue(FString::Printf(TEXT("%s: and it did get up to the wall (%f)"), Label, MaxAbsZ), MaxAbsZ > 4000.f);
		T.TestTrue(FString::Printf(TEXT("%s: still on the right side (%f)"), Label, Z(P)), Z(P) * Sign > 0.f);
	}
}

CONTROLS_TEST(FThrustInWallUp, "Test.Thrust.Wall.ThrustUpIntoTheTunnelCeilingIsStoppedByTheWall")
bool FThrustInWallUp::RunTest(const FString&) { CheckWall(*this, EKeys::Gamepad_FaceButton_Bottom, 1.f, TEXT("Up")); return true; }

CONTROLS_TEST(FThrustInWallDown, "Test.Thrust.Wall.ThrustDownIntoTheTunnelFloorIsStoppedByTheWall")
bool FThrustInWallDown::RunTest(const FString&) { CheckWall(*this, EKeys::Gamepad_FaceButton_Left, -1.f, TEXT("Down")); return true; }

// ================================================================ barrel roll cost through the pawn (section 2)

CONTROLS_TEST(FRollCostInput, "Test.RollCost.Input.ARealRollSpendsTenPercentAtOnce")
bool FRollCostInput::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	const float Before = P->GetBoostFraction();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	TestEqual(TEXT("One roll"), Ev.Rolls, 1);
	TestTrue(FString::Printf(TEXT("The meter dropped 10 percent at the start (%f -> %f)"), Before, P->GetBoostFraction()), Near(Before - P->GetBoostFraction(), 0.10f, 0.01f));
	TestEqual(TEXT("No refusal"), P->GetSecondsSinceNoBoost() > 1.0e5f, true);
	return true;
}

CONTROLS_TEST(FRollCostRefusedInput, "Test.RollCost.Input.BelowTenPercentTheRollDoesNotHappenAndTheNoBoostCueIsExposed")
bool FRollCostRefusedInput::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	if (!TestTrue(TEXT("Set up: meter down to 2 percent"), BoostDownTo(W, P, 0.02f))) { return false; }
	Wait(W, 0.2f);
	const float Before = P->GetBoostFraction();
	if (!TestTrue(FString::Printf(TEXT("Set up: under 10 percent (%f)"), Before), Before < 0.05f)) { return false; }
	Hud->UpdateHudData(P, nullptr);
	TestTrue(TEXT("No cue before the press"), Hud->GetHudData().NoBoostText.IsEmpty());
	const FVector Start = P->GetActorLocation();
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.1f);
	TestEqual(TEXT("No roll"), Ev.Rolls, 0);
	TestFalse(TEXT("Not rolling"), P->GetFlightModel().IsBarrelRolling());
	Wait(W, 0.8f);
	TestTrue(FString::Printf(TEXT("No 30 m slide (%f cm sideways; the two stick frames turn the nose a couple of degrees)"), P->GetActorLocation().Y - Start.Y), FMath::Abs(P->GetActorLocation().Y - Start.Y) < 900.0);
	TestTrue(FString::Printf(TEXT("The no-boost cue was raised (%f s ago)"), P->GetSecondsSinceNoBoost()), P->GetSecondsSinceNoBoost() < 1.5f);
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, 1.f, 0.f);   // a second try, the cue restarts
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.1f);
	TestTrue(FString::Printf(TEXT("A second refusal restarts it (%f s)"), P->GetSecondsSinceNoBoost()), P->GetSecondsSinceNoBoost() < 0.3f);
	Hud->UpdateHudData(P, nullptr);
	TestEqual(TEXT("The HUD flashes UI_HUD_NO_BOOST"), Hud->GetHudData().NoBoostText, UiText(TEXT("UI_HUD_NO_BOOST")));
	TestTrue(TEXT("The row exists (not the raw id)"), HasRow(Hud->GetHudData().NoBoostText, TEXT("UI_HUD_NO_BOOST")));
	Wait(W, 3.f);
	Hud->UpdateHudData(P, nullptr);
	TestTrue(TEXT("The cue is gone 3 s later: it is a brief flash"), Hud->GetHudData().NoBoostText.IsEmpty());
	return true;
}

CONTROLS_TEST(FRollCostRechargingInput, "Test.RollCost.Input.TheRechargingLockoutDoesNotBlockARollWhenTheMeterHasTenPercent")
bool FRollCostRechargingInput::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!Setup(*this, W, P)) { return false; }
	FReleaseAll Guard(W);
	FPawnEvents Ev(*P);
	if (!TestTrue(TEXT("Set up: boosted the meter to 0"), BoostDownTo(W, P, 0.f))) { return false; }
	Wait(W, 3.f);   // about 0.15, still locked out (needs 0.25)
	if (!TestTrue(FString::Printf(TEXT("Set up: Recharging with %f"), P->GetBoostFraction()), P->GetBoostState() == EBoostState::Recharging && P->GetBoostFraction() > 0.11f)) { return false; }
	PressWithLeftStick(W, EKeys::Gamepad_FaceButton_Bottom, -1.f, 0.f);
	W.Release(EKeys::Gamepad_FaceButton_Bottom);
	Wait(W, 0.2f);
	TestEqual(TEXT("The roll happened in the lockout"), Ev.Rolls, 1);
	TestTrue(FString::Printf(TEXT("The meter fell to about 0.05 (%f)"), P->GetBoostFraction()), P->GetBoostFraction() < 0.09f);
	return true;
}
