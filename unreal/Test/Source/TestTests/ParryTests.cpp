// T-092 (code task T-093): the PARRY (spec work/T-069/m2_round7_spec.md section 5; Design Doc: Enforcers and encounters, Style drive and Warp, HUD). Y / R raises a 0.2 s shield with a 0.4 s cooldown. A tractor beam
// that connects inside the window is a perfect parry: the Cruiser dies and drops its 60 scrap, +30 style with the chain rules, 0.3 time dilation for 0.4 s of real time, PERFECT PARRY! and no boost cost. A window
// with no connect costs 15 percent of the boost meter (or empties it and applies the usual lockout). Bolts are not affected. The cue "PARRY... NOW!" shows with ParryCueSec (0.35 s) or less of the charge left.
// The key bindings (Y / R, one action named Parry) are pinned by Round7AControlsTests.cpp. API and rules: Round7BHelpers.h. Test names: Test.Parry.<Area>.<Behaviour>.

#include "Round7BHelpers.h"

using namespace EnfTest;

#define PARRY_TEST(Class, Name) ENF_TEST(Class, Name)

namespace ParryTest
{
	/** A beam charging with Remaining seconds or less left (3 s charge). Null if not reached. */
	inline AEnforcerShip* Charging(FEnfRig& R, float Remaining) { return R7B::GoToRemaining(R, Remaining, 3.f); }

	/** Ticks until the beam has resolved (the charge is over). */
	inline void Resolve(FEnfRig& R) { R.WaitForFire(6.f); R.Run(Frame * 3.f); }
}
using namespace ParryTest;

// ---------------------------------------------------------------- data

PARRY_TEST(FParryDefaults, "Test.Parry.Tunables.DefaultsMatchTheSpec")
bool FParryDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("A 0.2 s window"), P->ParryWindowSec, 0.2f);
	TestEqual(TEXT("A 0.4 s cooldown"), P->ParryCooldownSec, 0.4f);
	TestEqual(TEXT("A miss costs 15 percent of the meter"), P->ParryMissBoostCost, 0.15f);
	TestEqual(TEXT("The cue shows with 0.35 s left"), P->ParryCueSec, 0.35f);
	const UStyleDriveComponent* S = GetDefault<UStyleDriveComponent>();
	TestEqual(TEXT("The perfect parry's bullet time is 0.4 s of real time"), S->ParrySlowMoSec, 0.4f);
	TestEqual(TEXT("at the dodge's 0.3 scale"), S->SlowMoScale, 0.3f);
	return true;
}

// ---------------------------------------------------------------- the shield: window and cooldown

PARRY_TEST(FParryWindow, "Test.Parry.Shield.TheShieldStaysUpForTheWindowThenCoolsDownBeforeAnotherPress")
bool FParryWindow::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestFalse(TEXT("No shield at the start"), R.P->IsParryUp());
	TestTrue(TEXT("A press raises it"), R.P->TryParry());
	TestTrue(TEXT("It is up"), R.P->IsParryUp());
	TestTrue(FString::Printf(TEXT("with 0.2 s left (%.3f)"), R.P->GetParryWindowLeftSec()), FMath::Abs(R.P->GetParryWindowLeftSec() - 0.2f) < 0.02f);
	R.Run(0.1f);
	TestTrue(TEXT("Still up at 0.1 s"), R.P->IsParryUp());
	TestFalse(TEXT("A press inside the window is ignored"), R.P->TryParry());
	R.Run(0.11f);
	TestFalse(TEXT("Down at 0.21 s"), R.P->IsParryUp());
	TestTrue(FString::Printf(TEXT("The cooldown runs from the end of the window (%.3f left)"), R.P->GetParryCooldownLeftSec()), R.P->GetParryCooldownLeftSec() > 0.33f && R.P->GetParryCooldownLeftSec() <= 0.4f);
	R.Run(0.24f);
	TestFalse(TEXT("A press at 0.45 s is in the cooldown and is ignored"), R.P->TryParry());
	TestFalse(TEXT("and raised nothing"), R.P->IsParryUp());
	R.Run(0.12f);
	TestFalse(TEXT("Still cooling at 0.57 s"), R.P->TryParry());
	R.Run(0.14f);
	TestEqual(TEXT("The cooldown is over at 0.71 s"), R.P->GetParryCooldownLeftSec(), 0.f);
	TestTrue(TEXT("and a press raises the shield again"), R.P->TryParry());
	TestTrue(TEXT("It is up"), R.P->IsParryUp());
	return true;
}

PARRY_TEST(FParryTunables, "Test.Parry.Shield.WindowAndCooldownAreTunables")
bool FParryTunables::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->ParryWindowSec = 0.5f;
	R.P->ParryCooldownSec = 1.f;
	TestTrue(TEXT("A press"), R.P->TryParry());
	R.Run(0.4f);
	TestTrue(TEXT("Up at 0.4 s with a 0.5 s window"), R.P->IsParryUp());
	R.Run(0.2f);
	TestFalse(TEXT("Down at 0.6 s"), R.P->IsParryUp());
	R.Run(0.7f);
	TestFalse(TEXT("Cooling at 1.3 s (a 1 s cooldown ends at 1.5 s)"), R.P->TryParry());
	R.Run(0.3f);
	TestTrue(TEXT("Ready at 1.6 s"), R.P->TryParry());
	return true;
}

PARRY_TEST(FParryEvent, "Test.Parry.Shield.TheParryRequestEventIsBroadcastByAcceptedPresses")
bool FParryEvent::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	int32 Seen = 0;
	R.P->OnParryRequested.AddLambda([&Seen]() { ++Seen; });
	R.P->TryParry();
	R.P->TryParry();   // refused: the window is up
	TestEqual(TEXT("One request"), Seen, 1);
	return true;
}

// ---------------------------------------------------------------- a perfect parry

PARRY_TEST(FParryPerfect, "Test.Parry.Perfect.ABeamThatConnectsInsideTheWindowDestroysTheCruiserAndLocksNothing")
bool FParryPerfect::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.12f);
	if (!TestNotNull(TEXT("A Cruiser with 0.12 s of charge left (set up)"), E)) { return false; }
	R.P->SetBoostFraction(0.8f);
	TestTrue(TEXT("The press"), R.P->TryParry());
	Resolve(R);
	TestTrue(TEXT("The Cruiser is destroyed"), E->IsDestroyed());
	TestFalse(TEXT("It left the Enforcer list"), R.H->GetEnforcers().Contains(E));
	TestFalse(TEXT("No lockdown"), R.H->IsLockedDown());
	TestEqual(TEXT("No lockdown was ever counted"), R.H->GetLockdownCount(), 0);
	TestFalse(TEXT("No beam on the ship"), R3::AnyTractorBeamOn(R.H));
	TestFalse(TEXT("No charge left"), R.H->IsBeamCharging());
	TestEqual(TEXT("No hull lost"), R.P->GetHull(), R.P->GetMaxHull());
	TestFalse(TEXT("The run goes on"), R.T->IsRunFailed());
	TestEqual(TEXT("One perfect parry"), R.P->GetPerfectParryCount(), 1);
	TestTrue(TEXT("It is recent"), R.P->GetSecondsSincePerfectParry() < 0.5f);
	TestTrue(TEXT("The Enforcer-down timer reset"), R.H->GetSecondsSinceEnforcerDown() < 1.f);
	return true;
}

PARRY_TEST(FParryScrap, "Test.Parry.Perfect.TheCruiserDropsItsSixtyScrap")
bool FParryScrap::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.12f);
	if (!TestNotNull(TEXT("A Cruiser (set up)"), E)) { return false; }
	TestEqual(TEXT("It is worth 60 scrap"), E->GetScrapValue(), 60);
	const int32 Before = R7A::ChunkValueLive(R.W.World) + R.P->GetScrap();
	R.P->TryParry();
	Resolve(R);
	TestTrue(TEXT("Destroyed (set up)"), E->IsDestroyed());
	TestEqual(TEXT("60 scrap appeared as chunks (or was collected)"), R7A::ChunkValueLive(R.W.World) + R.P->GetScrap() - Before, 60);
	return true;
}

PARRY_TEST(FParryStyle, "Test.Parry.Perfect.GivesThirtyStyleAndTheChainAppliesToTheSecond")
bool FParryStyle::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetBoostFraction(0.8f);
	AEnforcerShip* A = Charging(R, 2.0f);
	if (!TestNotNull(TEXT("Cruiser A with 2 s left (set up)"), A)) { return false; }
	AEnforcerShip* B = R.Station(EEnforcerKind::Cruiser, 9000.f, 2500.f, 0.f);   // its charge starts now: B fires about 1.3 s after A
	if (!TestNotNull(TEXT("Cruiser B (set up)"), B)) { return false; }
	if (!TestTrue(TEXT("A is 0.12 s from firing"), R.WaitForRemaining(0.12f))) { return false; }
	TestEqual(TEXT("No style yet"), R.S->GetStyle(), 0.f);
	R.P->TryParry();
	Resolve(R);
	TestTrue(TEXT("A is destroyed (set up)"), A->IsDestroyed());
	TestTrue(TEXT("The event is a perfect parry"), R.S->GetLastEvent() == EStyleEvent::PerfectParry);
	TestNearlyEqual(TEXT("+30"), R.S->GetLastEventCharge(), 30.f, 0.01f);
	TestNearlyEqual(TEXT("The meter is 30"), R.S->GetStyle(), 30.f, 0.01f);
	TestEqual(TEXT("A chain of one"), R.S->GetChainCount(), 1);
	// B: wait for its last 0.12 s (the shield's cooldown has passed by then) and parry it inside the 4 s chain window.
	if (!TestTrue(TEXT("B is 0.12 s from firing"), R.WaitForRemaining(0.12f, 8.f))) { return false; }
	TestTrue(TEXT("The second press is accepted"), R.P->TryParry());
	Resolve(R);
	TestTrue(TEXT("B is destroyed"), B->IsDestroyed());
	TestNearlyEqual(TEXT("The chained parry is worth 45"), R.S->GetLastEventCharge(), 45.f, 0.01f);
	TestEqual(TEXT("A chain of two"), R.S->GetChainCount(), 2);
	TestNearlyEqual(TEXT("The meter is 75"), R.S->GetStyle(), 75.f, 0.01f);
	TestEqual(TEXT("Two perfect parries"), R.P->GetPerfectParryCount(), 2);
	return true;
}

PARRY_TEST(FParryNoCost, "Test.Parry.Perfect.CostsNoBoost")
bool FParryNoCost::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.12f);
	if (!TestNotNull(TEXT("A Cruiser (set up)"), E)) { return false; }
	R.P->SetBoostFraction(0.8f);
	R.P->TryParry();
	Resolve(R);
	R.Run(0.5f);
	TestTrue(FString::Printf(TEXT("The meter is where it was (%.3f; it may only have refilled)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() >= 0.795f);
	TestTrue(TEXT("No miss was recorded"), R.P->GetSecondsSinceParryMiss() > 1.0e5f);
	return true;
}

PARRY_TEST(FParryBulletTime, "Test.Parry.Perfect.BulletTimeIsPointThreeForPointFourSecondsOfRealTime")
bool FParryBulletTime::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.12f);
	if (!TestNotNull(TEXT("A Cruiser (set up)"), E)) { return false; }
	TestEqual(TEXT("Normal time before"), R7B::Dil(R), 1.f);
	R.P->TryParry();
	for (int32 i = 0; i < 120 && R.P->GetPerfectParryCount() == 0; ++i) { R.Run(Frame); }
	if (!TestEqual(TEXT("A perfect parry (set up)"), R.P->GetPerfectParryCount(), 1)) { return false; }
	TArray<float> D;
	for (int32 k = 1; k <= 60; ++k) { R.Run(Frame); D.Add(R7B::Dil(R)); }   // each frame is 1/60 s of REAL time from the frame the parry registered
	auto At = [&D](float T) { return D[FMath::Clamp(FMath::RoundToInt(T * 60.f) - 1, 0, D.Num() - 1)]; };
	bool bFlat = true;
	for (float T = 0.1f; T <= 0.35f; T += Frame) { bFlat = bFlat && FMath::IsNearlyEqual(At(T), 0.3f, 0.03f); }
	TestTrue(FString::Printf(TEXT("0.3 from 0.1 s to 0.35 s of real time (%f %f %f)"), At(0.1f), At(0.25f), At(0.35f)), bFlat);
	TestTrue(FString::Printf(TEXT("Back to 1.0 by 0.6 s (%f)"), At(0.6f)), FMath::IsNearlyEqual(At(0.6f), 1.f, 0.001f));
	TestTrue(FString::Printf(TEXT("and still 1.0 at 1 s (%f)"), At(1.f)), FMath::IsNearlyEqual(At(1.f), 1.f, 0.001f));
	return true;
}

PARRY_TEST(FParryBulletTimeOff, "Test.Parry.Perfect.BulletTimeOffGivesTheRewardWithoutTheSlowMotion")
bool FParryBulletTimeOff::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->bSlowMoEnabled = false;
	AEnforcerShip* E = Charging(R, 0.12f);
	if (!TestNotNull(TEXT("A Cruiser (set up)"), E)) { return false; }
	R.P->TryParry();
	float Lowest = 1.f;
	for (int32 i = 0; i < 90; ++i) { R.Run(Frame); Lowest = FMath::Min(Lowest, R7B::Dil(R)); }
	TestEqual(TEXT("A perfect parry (set up)"), R.P->GetPerfectParryCount(), 1);
	TestTrue(TEXT("The Cruiser is destroyed anyway"), E->IsDestroyed());
	TestEqual(TEXT("No bullet time"), Lowest, 1.f);
	return true;
}

// ---------------------------------------------------------------- timing at the edges

PARRY_TEST(FParryTooEarly, "Test.Parry.Mistimed.AShieldThatEndedBeforeTheBeamConnectsIsAMissAndTheBeamLocksTheShip")
bool FParryTooEarly::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.28f);
	if (!TestNotNull(TEXT("A Cruiser with 0.28 s left (set up)"), E)) { return false; }
	R.P->TryParry();   // the window ends about 0.08 s before the beam connects
	Resolve(R);
	TestFalse(TEXT("The Cruiser lives"), E->IsDestroyed());
	TestTrue(TEXT("The beam locked the ship down"), R.H->IsLockedDown());
	TestEqual(TEXT("No perfect parry"), R.P->GetPerfectParryCount(), 0);
	TestEqual(TEXT("No style from it"), R.S->GetStyle(), 0.f);
	TestTrue(TEXT("The miss is recorded"), R.P->GetSecondsSinceParryMiss() < 1.f);
	return true;
}

PARRY_TEST(FParryJustInTime, "Test.Parry.Perfect.AShieldStartedJustBeforeTheConnectCoversIt")
bool FParryJustInTime::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.17f);
	if (!TestNotNull(TEXT("A Cruiser with 0.17 s left (set up)"), E)) { return false; }
	R.P->TryParry();   // the window covers up to 0.03 s after the connect
	Resolve(R);
	TestTrue(TEXT("Perfect"), E->IsDestroyed() && !R.H->IsLockedDown() && R.P->GetPerfectParryCount() == 1);
	return true;
}

PARRY_TEST(FParryReaction, "Test.Parry.Cue.PressingTwoTenthsOfASecondAfterTheCueAppearsIsAPerfectParry")
bool FParryReaction::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	AEnforcerShip* E = Charging(R, 1.0f);
	if (!TestNotNull(TEXT("A Cruiser (set up)"), E)) { return false; }
	bool bCue = false;
	for (int32 i = 0; i < 4 * 60 && !bCue && R.H->IsBeamCharging(); ++i)
	{
		Hud->UpdateHudData(R.P, nullptr);
		bCue = !Hud->GetHudData().BeamTimeParryText.IsEmpty();
		if (!bCue) { R.Run(Frame); }
	}
	if (!TestTrue(TEXT("The cue appears (set up)"), bCue)) { return false; }
	R.Run(0.2f);   // a slow human reaction
	TestTrue(TEXT("Still charging (set up)"), R.H->IsBeamCharging());
	R.P->TryParry();
	Resolve(R);
	TestTrue(TEXT("The reaction parry is perfect"), E->IsDestroyed() && R.P->GetPerfectParryCount() == 1 && !R.H->IsLockedDown());
	return true;
}

PARRY_TEST(FParryCooldownNoCover, "Test.Parry.Mistimed.APressRefusedByTheCooldownCannotCoverTheBeam")
bool FParryCooldownNoCover::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = Charging(R, 0.45f);
	if (!TestNotNull(TEXT("A Cruiser with 0.45 s left (set up)"), E)) { return false; }
	R.P->SetBoostFraction(0.8f);
	TestTrue(TEXT("The first press (too early)"), R.P->TryParry());
	R.Run(0.3f);   // the window ended 0.1 s ago: the cooldown runs for 0.3 s more
	TestTrue(TEXT("The beam is about to fire (set up)"), R.H->IsBeamCharging() && R.H->GetBeamChargeRemainingSec() < 0.2f);
	TestFalse(TEXT("The second press is refused by the cooldown"), R.P->TryParry());
	Resolve(R);
	TestTrue(TEXT("The beam locks the ship down"), R.H->IsLockedDown());
	TestFalse(TEXT("The Cruiser lives"), E->IsDestroyed());
	TestTrue(FString::Printf(TEXT("One miss was charged, not two (%.3f)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() > 0.6f && R.P->GetBoostFraction() < 0.72f);
	return true;
}

// ---------------------------------------------------------------- a mistimed parry costs boost

PARRY_TEST(FParryMiss, "Test.Parry.Mistimed.AWindowWithNoBeamCostsFifteenPercentOfTheMeter")
bool FParryMiss::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetBoostFraction(0.8f);
	TestTrue(TEXT("The press"), R.P->TryParry());
	R.Run(0.1f);
	TestTrue(FString::Printf(TEXT("Nothing is taken while the shield is up (%.3f)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() > 0.79f);
	R.Run(0.2f);
	TestTrue(FString::Printf(TEXT("0.15 is taken when the window ends (%.3f of 0.8)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() > 0.62f && R.P->GetBoostFraction() < 0.70f);
	TestTrue(TEXT("The miss is recorded"), R.P->GetSecondsSinceParryMiss() < 0.5f);
	TestEqual(TEXT("No perfect parry"), R.P->GetPerfectParryCount(), 0);
	TestEqual(TEXT("No style"), R.S->GetStyle(), 0.f);
	return true;
}

PARRY_TEST(FParryMissTunable, "Test.Parry.Mistimed.TheCostIsATunable")
bool FParryMissTunable::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->ParryMissBoostCost = 0.4f;
	R.P->SetBoostFraction(0.9f);
	R.P->TryParry();
	R.Run(0.35f);
	TestTrue(FString::Printf(TEXT("0.4 is taken (%.3f of 0.9)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() > 0.48f && R.P->GetBoostFraction() < 0.56f);
	return true;
}

PARRY_TEST(FParryMissLow, "Test.Parry.Mistimed.WithLessThanTheCostTheMeterGoesToZeroAndTheLockoutApplies")
bool FParryMissLow::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetBoostFraction(0.1f);
	TestTrue(TEXT("The parry still fires"), R.P->TryParry());
	TestTrue(TEXT("and the shield is up"), R.P->IsParryUp());
	R.Run(0.3f);
	TestTrue(FString::Printf(TEXT("The meter is 0 (%.3f)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() < 0.03f);
	TestTrue(TEXT("Locked out, refilling"), R.P->GetBoostState() == EBoostState::Recharging);
	float Peak = 0.f;
	R.bBoost = true;
	for (int32 i = 0; i < 30; ++i) { R.Run(Frame); Peak = FMath::Max(Peak, R.P->GetFlightModel().GetSpeed()); }
	TestTrue(FString::Printf(TEXT("Boost gives no speed while locked out (%.0f)"), Peak), Peak <= R.P->TopSpeed * 1.01f);
	return true;
}

PARRY_TEST(FParryCooldownCostsNothing, "Test.Parry.Mistimed.OnlyOneWindowIsChargedForTwoPresses")
bool FParryCooldownCostsNothing::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetBoostFraction(0.8f);
	R.P->TryParry();
	R.Run(0.3f);
	TestFalse(TEXT("The press in the cooldown is refused (set up)"), R.P->TryParry());
	R.Run(0.5f);
	TestTrue(FString::Printf(TEXT("Only 0.15 was taken (%.3f)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() > 0.62f && R.P->GetBoostFraction() < 0.72f);
	return true;
}

// ---------------------------------------------------------------- bolts are not parried

PARRY_TEST(FParryBolts, "Test.Parry.Scope.ABoltStillHitsWhileTheShieldIsUpAndGivesNoReward")
bool FParryBolts::RunTest(const FString&)
{
	FEnfRig R;
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const FVector Where = R.P->GetActorLocation() + R.P->GetActorForwardVector() * 1000.f;
	AEnforcerBolt* Bolt = R.W.Spawn<AEnforcerBolt>(Where);
	if (!TestNotNull(TEXT("A bolt"), Bolt)) { return false; }
	Bolt->Launch(R.P, FVector(-2000.f, 0.f, 0.f), 5.f);
	R.P->TryParry();
	R.Run(0.3f);
	TestEqual(TEXT("The bolt cost its 5 hull although the shield was up"), R.P->GetHull(), R.P->GetMaxHull() - 5.f);
	TestEqual(TEXT("No perfect parry"), R.P->GetPerfectParryCount(), 0);
	TestEqual(TEXT("No style"), R.S->GetStyle(), 0.f);
	TestTrue(TEXT("The window had no beam in it: a miss"), R.P->GetSecondsSinceParryMiss() < 1.f);
	return true;
}

// ---------------------------------------------------------------- HUD

PARRY_TEST(FParryHudCue, "Test.Hud.Parry.TheCueShowsWithThreeTenthsAndAHalfOfASecondLeftOrLess")
bool FParryHudCue::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	AEnforcerShip* E = Charging(R, 0.5f);
	if (!TestNotNull(TEXT("A Cruiser with 0.5 s left (set up)"), E)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Not with 0.5 s left"), Hud->GetHudData().BeamTimeParryText.IsEmpty());
	TestTrue(TEXT("0.37 s left (set up)"), R.WaitForRemaining(0.37f));
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Not yet with 0.37 s left (the cue is 0.35)"), Hud->GetHudData().BeamTimeParryText.IsEmpty());
	TestTrue(TEXT("0.3 s left (set up)"), R.WaitForRemaining(0.3f));
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("Still charging"), D.bBeamCharging);
	TestEqual(TEXT("The cue is UI_HUD_BEAM_TIME_PARRY"), D.BeamTimeParryText, Ui(TEXT("UI_HUD_BEAM_TIME_PARRY")));
	TestTrue(TEXT("The row exists (not the raw id)"), RowExists(D.BeamTimeParryText, TEXT("UI_HUD_BEAM_TIME_PARRY")));
	R.Run(0.6f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Gone once the beam has fired"), Hud->GetHudData().BeamTimeParryText.IsEmpty());
	return true;
}

PARRY_TEST(FParryHudCueTunable, "Test.Hud.Parry.TheCueFollowsParryCueSec")
bool FParryHudCueTunable::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	R.P->ParryCueSec = 1.f;
	AEnforcerShip* E = Charging(R, 0.8f);
	if (!TestNotNull(TEXT("A Cruiser with 0.8 s left (set up)"), E)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("With a 1 s cue the text is up at 0.8 s left"), Hud->GetHudData().BeamTimeParryText, Ui(TEXT("UI_HUD_BEAM_TIME_PARRY")));
	return true;
}

PARRY_TEST(FParryHudPops, "Test.Hud.Parry.TheShieldAndThePerfectAndMissPopsShowForAboutASecond")
bool FParryHudPops::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("No shield"), Hud->GetHudData().bParryUp);
	TestTrue(TEXT("No perfect pop"), Hud->GetHudData().PerfectParryText.IsEmpty());
	TestTrue(TEXT("No miss pop"), Hud->GetHudData().ParryMissText.IsEmpty());
	// A miss first (no beam yet: the Cruiser is spawned afterwards).
	R.P->TryParry();
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The shield shows while it is up"), Hud->GetHudData().bParryUp);
	R.Run(0.7f);
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("The shield is down"), Hud->GetHudData().bParryUp);
	TestEqual(TEXT("The miss pop is UI_HUD_PARRY_MISS"), Hud->GetHudData().ParryMissText, Ui(TEXT("UI_HUD_PARRY_MISS")));
	TestTrue(TEXT("The row exists"), RowExists(Hud->GetHudData().ParryMissText, TEXT("UI_HUD_PARRY_MISS")));
	TestTrue(TEXT("No perfect pop after a miss"), Hud->GetHudData().PerfectParryText.IsEmpty());
	R.Run(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The miss pop is gone after 3 s"), Hud->GetHudData().ParryMissText.IsEmpty());
	// A perfect parry.
	AEnforcerShip* E = Charging(R, 0.12f);
	if (!TestNotNull(TEXT("A Cruiser (set up)"), E)) { return false; }
	R.P->TryParry();
	Resolve(R);
	R.Run(0.2f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The pop is UI_HUD_PERFECT_PARRY"), Hud->GetHudData().PerfectParryText, Ui(TEXT("UI_HUD_PERFECT_PARRY")));
	TestTrue(TEXT("The row exists"), RowExists(Hud->GetHudData().PerfectParryText, TEXT("UI_HUD_PERFECT_PARRY")));
	R.Run(4.f);   // real time: the bullet time is long over
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The pop is gone after a few seconds"), Hud->GetHudData().PerfectParryText.IsEmpty());
	return true;
}

// ---------------------------------------------------------------- restart

PARRY_TEST(FParryRestart, "Test.Parry.Restart.RestartRunClearsTheShieldTheCooldownAndTheCounters")
bool FParryRestart::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->TryParry();
	R.Run(0.1f);
	TestTrue(TEXT("The shield is up (set up)"), R.P->IsParryUp());
	R.T->RestartRun();
	TestFalse(TEXT("No shield"), R.P->IsParryUp());
	TestEqual(TEXT("No cooldown"), R.P->GetParryCooldownLeftSec(), 0.f);
	TestEqual(TEXT("No perfect parries counted"), R.P->GetPerfectParryCount(), 0);
	TestTrue(TEXT("The parry timers are back to never"), R.P->GetSecondsSincePerfectParry() > 1.0e5f && R.P->GetSecondsSinceParryMiss() > 1.0e5f);
	TestEqual(TEXT("The boost meter is full"), R.P->GetBoostFraction(), 1.f);
	TestTrue(TEXT("A press works at once in the new run"), R.P->TryParry());
	return true;
}
