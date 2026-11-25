// T-081 (code task T-082, M2 round 4, spec section 3, Nate: "Reduce the tractor beam from 0.5s to 0.3s"): EvadeWindowSec is 0.3 (was 0.5), everything else is unchanged. The timings below were CHANGED from 0.5 to 0.3;
// the thrust inputs use the A + stick remap (ThrUp / ThrDown).
// T-078 (code task T-079): EVADE I-FRAMES, the pawn side (spec work/T-069/m2_round3_spec.md section 4). Starting a barrel roll or firing any style ability opens a 0.5 s evade window
// measured from activation. Hazards may opt into it; for now only the tractor beam does (the beam tests are in EnforcerBeamTests.cpp). Collisions, Enforcer bolts and walls ignore it.
// API and rules: Round3Helpers.h.

#include "StyleTestHelpers.h"
#include "Round3Helpers.h"

using namespace StyleTest;
using namespace R3;

namespace EvadeT
{
	/** The thruster pressed with the stick right on one frame, then let go: the roll starts on the next tick. True while rolling. */
	inline bool RollNow(FStyleRig& R)
	{
		FShipInput In = FlightTest::MakeInput();
		In.Steer = FVector2D(1.0, 0.0);
		In.bThruster = true;
		R.P->SetDebugInput(In);
		R.W.Tick(Frame);
		In.bThruster = false;
		In.Steer = FVector2D::ZeroVector;
		R.P->SetDebugInput(In);
		return R.P->GetFlightModel().IsBarrelRolling();
	}
}
using namespace EvadeT;

R3_TEST(FEvadeDefaults, "Test.Evade.Pawn.TheWindowIsThreeTenthsOfASecondAndClosedAtTheStart")
bool FEvadeDefaults::RunTest(const FString&)
{
	TestEqual(TEXT("EvadeWindowSec 0.3"), GetDefault<ACrustBucketPawn>()->EvadeWindowSec, 0.3f);
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestFalse(TEXT("Not evading at the start"), R.P->IsEvading());
	TestEqual(TEXT("Nothing left"), R.P->GetEvadeSecondsLeft(), 0.f);
	return true;
}

R3_TEST(FEvadeRoll, "Test.Evade.Pawn.ABarrelRollStartOpensAThreeTenthsWindowMeasuredFromActivationNotFromTheRollEnd")
bool FEvadeRoll::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("The roll started (set up)"), RollNow(R));
	TestTrue(TEXT("The window is open at once"), R.P->IsEvading());
	TestTrue(FString::Printf(TEXT("About 0.3 s left (%f)"), R.P->GetEvadeSecondsLeft()), R.P->GetEvadeSecondsLeft() > 0.25f && R.P->GetEvadeSecondsLeft() <= 0.3f + 0.001f);
	R.W.Tick(0.2f);
	TestTrue(TEXT("Open at 0.2 s"), R.P->IsEvading());
	TestTrue(FString::Printf(TEXT("and running down (%f)"), R.P->GetEvadeSecondsLeft()), R.P->GetEvadeSecondsLeft() > 0.03f && R.P->GetEvadeSecondsLeft() < 0.12f);
	R.W.Tick(0.14f);   // 0.35 s after the start: the 0.6 s roll is still spinning, the window is not
	TestTrue(TEXT("The roll is still running at 0.35 s (set up)"), R.P->GetFlightModel().IsBarrelRolling());
	TestFalse(TEXT("but the evade window closed at 0.3 s"), R.P->IsEvading());
	TestEqual(TEXT("Nothing left"), R.P->GetEvadeSecondsLeft(), 0.f);
	return true;
}

R3_TEST(FEvadeStyle, "Test.Evade.Pawn.EveryStyleAbilityOpensAThreeTenthsWindowFromTheFire")
bool FEvadeStyle::RunTest(const FString&)
{
	for (const EStyleAbility A : { EStyleAbility::Blink, EStyleAbility::CrustShield, EStyleAbility::Warp })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		TestFalse(TEXT("Closed before the fire (set up)"), R.P->IsEvading());
		if (!TestTrue(TEXT("The ability fired (set up)"), R.Fire(A))) { return false; }
		R.W.Tick(Frame);
		TestTrue(FString::Printf(TEXT("Ability %d: open at once"), static_cast<int32>(A)), R.P->IsEvading());
		R.W.Tick(0.2f);
		TestTrue(FString::Printf(TEXT("Ability %d: open at 0.2 s"), static_cast<int32>(A)), R.P->IsEvading());
		R.W.Tick(0.15f);
		TestTrue(FString::Printf(TEXT("Ability %d: still running at 0.37 s (set up)"), static_cast<int32>(A)), R.S->IsAbilityActive());
		TestFalse(FString::Printf(TEXT("Ability %d: but the window is closed (0.3 s from the fire)"), static_cast<int32>(A)), R.P->IsEvading());
	}
	return true;
}

R3_TEST(FEvadeNotFromOthers, "Test.Evade.Pawn.ThrustBoostAndBrakeDoNotOpenIt")
bool FEvadeNotFromOthers::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	bool bEver = false;
	auto Hold = [&](const FShipInput& In, float Seconds)
	{
		R.P->SetDebugInput(In);
		for (int32 i = 0; i < FMath::RoundToInt(Seconds / Frame); ++i) { R.W.Tick(Frame); bEver = bEver || R.P->IsEvading(); }
	};
	Hold(ThrUp(), 1.f);
	Hold(ThrDown(), 1.f);
	Hold(FlightTest::MakeInput(true), 0.5f);
	Hold(FlightTest::MakeBrake(), 0.5f);
	Hold(FlightTest::MakeInput(), 0.2f);
	TestFalse(TEXT("The window never opened"), bEver);
	return true;
}

R3_TEST(FEvadeRefusedRoll, "Test.Evade.Pawn.ARollRefusedForBoostDoesNotOpenIt")
bool FEvadeRefusedRoll::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetDebugInput(FlightTest::MakeInput(true));
	for (int32 i = 0; i < 12 * 60 && R.P->GetBoostFraction() > 0.05f; ++i) { R.W.Tick(Frame); }
	R.P->SetDebugInput(FlightTest::MakeInput());
	R.W.Tick(0.2f);
	if (!TestTrue(FString::Printf(TEXT("Set up: under 10 percent (%f)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() < 0.095f)) { return false; }
	TestFalse(TEXT("The roll is refused (set up)"), RollNow(R));
	TestFalse(TEXT("and no evade window opened"), R.P->IsEvading());
	R.W.Tick(0.3f);
	TestFalse(TEXT("not later either"), R.P->IsEvading());
	return true;
}

R3_TEST(FEvadeRestarts, "Test.Evade.Pawn.ANewRollOrAbilityRestartsTheWindowFromItsOwnActivation")
bool FEvadeRestarts::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Roll (set up)"), RollNow(R));
	R.W.Tick(0.2f);
	TestTrue(TEXT("A Blink 0.2 s in"), R.Fire(EStyleAbility::Blink));
	R.W.Tick(0.2f);   // 0.4 s after the roll, 0.2 s after the Blink
	TestTrue(TEXT("The Blink's window is open at 0.4 s after the roll (the roll's own window closed at 0.3 s)"), R.P->IsEvading());
	R.W.Tick(0.15f);   // 0.35 s after the Blink
	TestFalse(TEXT("and closed 0.35 s after the Blink"), R.P->IsEvading());
	// A roll again after the cooldown.
	R.W.Tick(1.f);
	TestTrue(TEXT("A second roll (set up)"), RollNow(R));
	TestTrue(TEXT("opens it again"), R.P->IsEvading());
	return true;
}

R3_TEST(FEvadeTunable, "Test.Evade.Pawn.TheWindowLengthIsATunable")
bool FEvadeTunable::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->EvadeWindowSec = 1.0f;
	TestTrue(TEXT("Roll (set up)"), RollNow(R));
	R.W.Tick(0.45f);
	R.W.Tick(0.45f);   // 0.9 s
	TestTrue(TEXT("Open at 0.9 s with a 1 s window (the roll is long over)"), R.P->IsEvading() && !R.P->GetFlightModel().IsBarrelRolling());
	R.W.Tick(0.2f);
	TestFalse(TEXT("Closed at 1.1 s"), R.P->IsEvading());
	R.P->EvadeWindowSec = 0.2f;
	R.W.Tick(1.f);
	TestTrue(TEXT("Second roll (set up)"), RollNow(R));
	R.W.Tick(0.3f);
	TestFalse(TEXT("A 0.2 s window is closed at 0.3 s"), R.P->IsEvading());
	return true;
}

R3_TEST(FEvadeHullDamage, "Test.Evade.Pawn.CollisionsAndBoltsIgnoreItHullDamageStillApplies")
bool FEvadeHullDamage::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Roll (set up)"), RollNow(R));
	if (!TestTrue(TEXT("Evading (set up)"), R.P->IsEvading())) { return false; }
	// ApplyHullDamage is the one entry point for every damage source (collisions, walls, Enforcer bolts).
	TestTrue(TEXT("Damage applies during the evade window"), R.P->ApplyHullDamage(10.f));
	TestEqual(TEXT("Hull lost 10"), R.P->GetHull(), R.P->GetMaxHull() - 10.f);
	TestTrue(TEXT("and the window is still open: damage does not close it"), R.P->IsEvading());
	return true;
}

R3_TEST(FEvadeCollision, "Test.Evade.Pawn.AnAsteroidRammedDuringTheEvadeWindowStillDamagesTheHull")
bool FEvadeCollision::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Roll (set up)"), RollNow(R));
	// A big asteroid right on the ship, flying with it, at the start of the roll.
	ATrafficObject* O = R.Obj(ETrafficType::MediumAsteroid, 0.f, R.P->GetFlightModel().GetSpeed());
	if (!TestNotNull(TEXT("Asteroid"), O)) { return false; }
	bool bHit = false, bEvadingAtHit = false;
	for (int32 i = 0; i < 24 && !bHit; ++i)
	{
		R.W.Tick(Frame);
		if (R.P->GetHull() < R.P->GetMaxHull()) { bHit = true; bEvadingAtHit = R.P->IsEvading(); }
	}
	TestTrue(FString::Printf(TEXT("The ram cost hull (%f of %f)"), R.P->GetHull(), R.P->GetMaxHull()), bHit);
	TestTrue(TEXT("and it landed inside the evade window"), bEvadingAtHit);
	return true;
}

R3_TEST(FEvadeRestartRun, "Test.Evade.Restart.RestartRunClosesTheWindow")
bool FEvadeRestartRun::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Roll (set up)"), RollNow(R));
	R.W.Tick(0.1f);
	if (!TestTrue(TEXT("Evading (set up)"), R.P->IsEvading())) { return false; }
	R.T->RestartRun();
	TestFalse(TEXT("Not evading right after the restart"), R.P->IsEvading());
	TestEqual(TEXT("Nothing left"), R.P->GetEvadeSecondsLeft(), 0.f);
	R.W.Tick(0.2f);
	TestFalse(TEXT("and it does not come back"), R.P->IsEvading());
	// An ability's window dies with the restart too.
	TestTrue(TEXT("A Blink (set up)"), R.Fire(EStyleAbility::Blink));
	R.W.Tick(0.1f);
	TestTrue(TEXT("Evading (set up)"), R.P->IsEvading());
	R.T->RestartRun();
	TestFalse(TEXT("closed again by the restart"), R.P->IsEvading());
	return true;
}
