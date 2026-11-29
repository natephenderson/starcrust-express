// T-092 (code task T-093): the tractor beam LOCKDOWN (spec work/T-069/m2_round7_spec.md section 4; Design Doc: Enforcers and encounters, Hull and fail states, HUD). An unparried beam locks the ship: no control,
// speed eased to cruise, the Cruiser holding 60 m ahead, 5 percent of max hull per second (ignoring the post-hit invulnerability), the rest of the wave holding fire. The ship breaks free by mashing boost
// (0.12 per tap, 0.35 decay per second, break at 1.0) or by spending a Warp; then 1.5 s of beam immunity and a 6 s cooldown for that Cruiser. The hull reaching 0 is the normal wreck. API and rules: Round7BHelpers.h.
// Test names: Test.Lockdown.<Area>.<Behaviour>. Number checks follow the tunables' numbers (see the NOTE FOR THE DIRECTOR on the 1.7 s sentence in Round7BHelpers.h).

#include "Round7BHelpers.h"

using namespace EnfTest;

#define LOCK_TEST(Class, Name) ENF_TEST(Class, Name)

namespace LockTest
{
	/** Ticks Seconds with a held input (the same input every frame). */
	inline void Hold(FEnfRig& R, const FShipInput& In, float Seconds)
	{
		R.P->SetDebugInput(In);
		R.W.Tick(Seconds);
	}
}
using namespace LockTest;

// ---------------------------------------------------------------- data

LOCK_TEST(FLockDefaults, "Test.Lockdown.Tunables.DefaultsMatchTheSpec")
bool FLockDefaults::RunTest(const FString&)
{
	const UEnforcerComponent* C = GetDefault<UEnforcerComponent>();
	TestEqual(TEXT("5 percent of max hull per second"), C->LockdownDamagePerSec, 0.05f);
	TestEqual(TEXT("Speed eases to cruise over 0.5 s"), C->LockdownEaseSec, 0.5f);
	TestEqual(TEXT("The Cruiser holds 60 m ahead"), C->LockdownHoldAheadCm, 6000.f);
	TestEqual(TEXT("0.12 per tap"), C->BreakPerTap, 0.12f);
	TestEqual(TEXT("The bar decays 0.35 per second"), C->BreakDecayPerSec, 0.35f);
	TestEqual(TEXT("1.5 s of beam immunity"), C->BeamImmunitySec, 1.5f);
	TestEqual(TEXT("A 6 s beam cooldown"), C->BeamCooldownSec, 6.f);
	return true;
}

// ---------------------------------------------------------------- how it starts

LOCK_TEST(FLockStart, "Test.Lockdown.Start.AnUnparriedBeamLocksTheShipDownWithTheCruiserHoldingTheBeam")
bool FLockStart::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestFalse(TEXT("Not locked at the start"), R.H->IsLockedDown());
	TestEqual(TEXT("No lockdown yet"), R.H->GetLockdownCount(), 0);
	AEnforcerShip* E = R7B::GoToLockdown(R, 1.f);
	if (!TestNotNull(TEXT("A lockdown starts when the beam fires"), E)) { return false; }
	TestEqual(TEXT("One lockdown"), R.H->GetLockdownCount(), 1);
	TestTrue(TEXT("The locking ship is the Cruiser"), R.H->GetLockdownShip() == E);
	TestTrue(TEXT("Its beam is on"), E->IsTractorBeamOn() && R3::AnyTractorBeamOn(R.H));
	TestFalse(TEXT("It is no longer charging"), E->IsBeamCharging() || R.H->IsBeamCharging());
	TestTrue(FString::Printf(TEXT("The bar starts empty (%.2f)"), R.H->GetBreakProgress()), R.H->GetBreakProgress() < 0.05f);
	TestFalse(TEXT("Not immune"), R.H->IsBeamImmune());
	TestFalse(TEXT("The run goes on"), R.T->IsRunFailed());
	R.Run(1.f);
	TestTrue(FString::Printf(TEXT("The lockdown has run a second (%.2f)"), R.H->GetLockdownSeconds()), R.H->GetLockdownSeconds() > 0.9f && R.H->GetLockdownSeconds() < 1.2f);
	return true;
}

// ---------------------------------------------------------------- no control

LOCK_TEST(FLockNoSteer, "Test.Lockdown.NoControl.SteeringDoesNothing")
bool FLockNoSteer::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const float Right0 = static_cast<float>(R.Lateral(R.P).X);
	const FVector Fwd0 = R.P->GetFlightModel().GetForward();
	FShipInput In = FlightTest::MakeInput(false, FVector2D(1.0, 0.5));
	Hold(R, In, 1.2f);
	TestTrue(TEXT("Still locked (set up)"), R.H->IsLockedDown());
	TestTrue(FString::Printf(TEXT("No sideways movement (%.0f cm)"), R.Lateral(R.P).X - Right0), FMath::Abs(R.Lateral(R.P).X - Right0) < 80.f);
	TestTrue(FString::Printf(TEXT("The nose did not turn (%.2f degrees)"), FlightTest::AngleDeg(R.P->GetFlightModel().GetForward(), Fwd0)), FlightTest::AngleDeg(R.P->GetFlightModel().GetForward(), Fwd0) < 1.f);
	return true;
}

LOCK_TEST(FLockNoRoll, "Test.Lockdown.NoControl.ARollPressDoesNotRoll")
bool FLockNoRoll::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const float Right0 = static_cast<float>(R.Lateral(R.P).X);
	bool bRolled = false;
	FShipInput In = FlightTest::MakeInput();
	In.Steer = FVector2D(1.0, 0.0);
	R.P->SetDebugInput(In);
	R.W.Tick(0.05f);
	In.bThruster = true;
	R.P->SetDebugInput(In);
	for (int32 i = 0; i < 20; ++i) { R.W.Tick(Frame); bRolled = bRolled || R.P->GetFlightModel().IsBarrelRolling(); }
	TestFalse(TEXT("No barrel roll"), bRolled);
	TestTrue(FString::Printf(TEXT("and no slide (%.0f cm)"), R.Lateral(R.P).X - Right0), FMath::Abs(R.Lateral(R.P).X - Right0) < 80.f);
	return true;
}

LOCK_TEST(FLockNoThrust, "Test.Lockdown.NoControl.ThrustDoesNothing")
bool FLockNoThrust::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const float Up0 = static_cast<float>(R.Lateral(R.P).Y);
	FShipInput In = FlightTest::MakeInput();
	In.Steer = FVector2D(0.0, 1.0);
	In.bThruster = true;
	float MaxThrust = 0.f;
	R.P->SetDebugInput(In);
	for (int32 i = 0; i < 40; ++i) { R.W.Tick(Frame); MaxThrust = FMath::Max(MaxThrust, FMath::Abs(R.P->GetFlightModel().GetThrustSpeed())); }
	TestTrue(FString::Printf(TEXT("No thrust (max %.0f cm/s)"), MaxThrust), MaxThrust < 50.f);
	TestTrue(FString::Printf(TEXT("No climb (%.0f cm)"), R.Lateral(R.P).Y - Up0), FMath::Abs(R.Lateral(R.P).Y - Up0) < 80.f);
	return true;
}

LOCK_TEST(FLockNoLaser, "Test.Lockdown.NoControl.TheLaserDoesNotFire")
bool FLockNoLaser::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const int32 Bolts0 = R.Bolts.Num();
	FShipInput In = FlightTest::MakeInput();
	In.bLaser = true;
	Hold(R, In, 1.f);
	TestTrue(TEXT("Still locked (set up)"), R.H->IsLockedDown());
	TestEqual(TEXT("No bolt fired in a second of holding fire"), R.Bolts.Num(), Bolts0);
	return true;
}

LOCK_TEST(FLockNoBoostSpeed, "Test.Lockdown.Speed.BoostGivesNoSpeedAndTheShipEasesToCruiseInHalfASecond")
bool FLockNoBoostSpeed::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R7B::HoldBoost(R, 3.f);
	const float Top = R.P->TopSpeed;
	if (!TestTrue(FString::Printf(TEXT("The ship is boosting (set up): %.0f"), R.P->GetFlightModel().GetSpeed()), R.P->GetFlightModel().GetSpeed() > 1.3f * Top)) { return false; }
	if (!TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const float S0 = R.P->GetFlightModel().GetSpeed();   // boost is held the whole time (a held button is one tap, and gives no speed)
	float Prev = S0;
	bool bMonotonic = true;
	float At025 = 0.f;
	for (int32 i = 1; i <= 30; ++i)
	{
		R.Run(Frame);
		const float S = R.P->GetFlightModel().GetSpeed();
		bMonotonic = bMonotonic && S <= Prev + 5.f;
		Prev = S;
		if (i == 15) { At025 = S; }
	}
	TestTrue(FString::Printf(TEXT("Boosting at the start of the lockdown (%.0f)"), S0), S0 > 1.2f * Top);
	TestTrue(FString::Printf(TEXT("Halfway after 0.25 s (%.0f between %.0f and %.0f)"), At025, Top, S0), At025 < S0 - 0.15f * (S0 - Top) && At025 > Top);
	TestTrue(FString::Printf(TEXT("Cruise speed after 0.5 s (%.0f vs %.0f)"), Prev, Top), FMath::Abs(Prev - Top) <= 0.03f * Top);
	TestTrue(TEXT("It only ever falls"), bMonotonic);
	float Peak = 0.f;
	for (int32 i = 0; i < 90; ++i) { R.Run(Frame); Peak = FMath::Max(Peak, R.P->GetFlightModel().GetSpeed()); }
	TestTrue(FString::Printf(TEXT("With boost still held it never climbs back (%.0f)"), Peak), Peak <= Top * 1.01f);
	return true;
}

LOCK_TEST(FLockCruiserHolds, "Test.Lockdown.Cruiser.TheCruiserMatchesTheShipAndHoldsSixtyMetresAhead")
bool FLockCruiserHolds::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamChargeSec = 1.f;
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 8500.f, 1200.f, 0.f);
	if (!TestNotNull(TEXT("A Cruiser 85 m ahead"), E) || !TestTrue(TEXT("Locked (set up)"), R7B::WaitForLockdown(R, 8.f))) { return false; }
	R.Run(1.5f);
	TestTrue(FString::Printf(TEXT("60 m ahead within 1.5 s (%.0f cm)"), R.AheadOf(E)), FMath::Abs(R.AheadOf(E) - R.H->LockdownHoldAheadCm) <= 600.f);
	const float Gap0 = R.AheadOf(E);
	R.Run(1.f);
	TestTrue(FString::Printf(TEXT("It keeps the gap while locked (%.0f -> %.0f)"), Gap0, R.AheadOf(E)), FMath::Abs(R.AheadOf(E) - Gap0) < 250.f);
	TestTrue(TEXT("The beam is still on between them"), E->IsTractorBeamOn() && R.H->GetLockdownShip() == E);
	return true;
}

// ---------------------------------------------------------------- damage

LOCK_TEST(FLockDamage, "Test.Lockdown.Damage.FivePercentOfMaxHullPerSecondAndItCountsAsDamageTaken")
bool FLockDamage::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const float Hull0 = R.P->GetHull();
	const float Taken0 = R.P->GetHullDamageTaken();
	R.Run(2.f);
	const float Lost = Hull0 - R.P->GetHull();
	TestTrue(TEXT("Still locked (set up)"), R.H->IsLockedDown());
	TestTrue(FString::Printf(TEXT("About 10 hull in 2 s (%.2f)"), Lost), FMath::Abs(Lost - 0.05f * R.P->GetMaxHull() * 2.f) <= 1.5f);
	TestNearlyEqual(TEXT("It counts in the pizza's damage taken"), R.P->GetHullDamageTaken() - Taken0, Lost, 0.3f);
	TestTrue(TEXT("The pizza condition fell with it"), R.P->GetPizzaCondition() < 1.f);
	return true;
}

LOCK_TEST(FLockDamageTunable, "Test.Lockdown.Damage.TheRateIsATunable")
bool FLockDamageTunable::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->LockdownDamagePerSec = 0.10f;
	if (!TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	const float Hull0 = R.P->GetHull();
	R.Run(2.f);
	TestTrue(FString::Printf(TEXT("About 20 hull in 2 s at 10 percent (%.2f)"), Hull0 - R.P->GetHull()), FMath::Abs((Hull0 - R.P->GetHull()) - 20.f) <= 2.5f);
	return true;
}

LOCK_TEST(FLockIgnoresInvulnerability, "Test.Lockdown.Damage.IgnoresThePostHitInvulnerability")
bool FLockIgnoresInvulnerability::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	TestTrue(TEXT("A hit lands"), R.P->ApplyHullDamage(10.f));
	TestTrue(TEXT("The ship is invulnerable for a second (set up)"), R.P->IsInvulnerable());
	const float Hull0 = R.P->GetHull();
	R.Run(0.9f);
	TestTrue(TEXT("Still invulnerable (set up)"), R.P->IsInvulnerable());
	TestTrue(FString::Printf(TEXT("The lockdown still drained it: %.2f hull in 0.9 s (expected 4.5)"), Hull0 - R.P->GetHull()), FMath::Abs((Hull0 - R.P->GetHull()) - 4.5f) <= 1.2f);
	return true;
}

LOCK_TEST(FLockHoldsFire, "Test.Lockdown.Wave.TheRestOfTheWaveHoldsFireWhileLocked")
bool FLockHoldsFire::RunTest(const FString&)
{
	FEnfRig R(false, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->ShootDamage = 2.f;
	R.H->ShotIntervalSec = 0.5f;
	R.H->BeamChargeSec = 12.f;   // long enough for the saucers to fly in and start shooting before the beam
	R.SpawnSquad(2, 0);
	AEnforcerShip* C = R.Station(EEnforcerKind::Cruiser, 7000.f);
	if (!TestNotNull(TEXT("A Cruiser"), C)) { return false; }
	bool bSawBolts = false;
	while (R.H->IsBeamCharging() || !R.H->IsLockedDown())
	{
		R.Run(Frame);
		bSawBolts = bSawBolts || LiveBolts(R.W.World).Num() > 0;
		if (R.T->IsRunFailed() || R.W.World->GetTimeSeconds() > 60.f) { break; }
	}
	TestTrue(TEXT("The saucers were shooting before the lockdown (set up)"), bSawBolts);
	if (!TestTrue(TEXT("Locked (set up)"), R.H->IsLockedDown())) { return false; }
	R.Run(1.2f);   // bolts already in flight land
	const float Hull0 = R.P->GetHull();
	int32 MostBolts = 0;
	for (int32 i = 0; i < 3 * 60 && R.H->IsLockedDown(); ++i) { R.Run(Frame); MostBolts = FMath::Max(MostBolts, LiveBolts(R.W.World).Num()); }
	TestEqual(TEXT("No Enforcer bolt in the air for 3 s of lockdown"), MostBolts, 0);
	TestTrue(FString::Printf(TEXT("Only the lockdown cost hull: %.2f in 3 s (expected 15, no 2 per bolt on top)"), Hull0 - R.P->GetHull()), FMath::Abs((Hull0 - R.P->GetHull()) - 15.f) <= 2.f);
	return true;
}

// ---------------------------------------------------------------- mashing

LOCK_TEST(FLockBarTap, "Test.Lockdown.Mash.OneTapAddsZeroPointOneTwoAndTheBarDecays")
bool FLockBarTap::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	R.P->SetDebugInput(FlightTest::MakeInput(false));
	R.W.Tick(Frame * 2.f);
	TestTrue(FString::Printf(TEXT("An empty bar (%.3f)"), R.H->GetBreakProgress()), R.H->GetBreakProgress() < 0.01f);
	R.P->SetDebugInput(FlightTest::MakeInput(true));   // the press: a rising edge of the boost input
	R.W.Tick(Frame);
	R.P->SetDebugInput(FlightTest::MakeInput(false));
	TestNearlyEqual(TEXT("One tap: 0.12"), R.H->GetBreakProgress(), R.H->BreakPerTap, 0.01f);
	R.W.Tick(0.2f);
	TestNearlyEqual(TEXT("0.2 s later it fell by 0.07"), R.H->GetBreakProgress(), R.H->BreakPerTap - 0.07f, 0.015f);
	R.W.Tick(1.f);
	TestEqual(TEXT("After a second of nothing: empty, never negative"), R.H->GetBreakProgress(), 0.f);
	R.H->MashBoostTap();
	TestNearlyEqual(TEXT("The hook is the same one tap"), R.H->GetBreakProgress(), R.H->BreakPerTap, 0.01f);
	return true;
}

LOCK_TEST(FLockHeldBoost, "Test.Lockdown.Mash.AHeldButtonIsOneTapAndNeverBreaksFree")
bool FLockHeldBoost::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	Hold(R, FlightTest::MakeInput(true), 6.f);
	TestTrue(TEXT("Still locked after 6 s of holding boost"), R.H->IsLockedDown());
	TestTrue(FString::Printf(TEXT("The bar is nowhere near full (%.2f)"), R.H->GetBreakProgress()), R.H->GetBreakProgress() < 0.2f);
	return true;
}

LOCK_TEST(FLockTapOutside, "Test.Lockdown.Mash.TapsOutsideALockdownDoNothing")
bool FLockTapOutside::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->MashBoostTap();
	R.H->MashBoostTap();
	TestEqual(TEXT("No bar"), R.H->GetBreakProgress(), 0.f);
	TestFalse(TEXT("No lockdown"), R.H->IsLockedDown());
	return true;
}

namespace LockTest
{
	/** Locks the ship, mashes at TapsPerSec and returns the seconds until the beam snapped (-1: it did not within MaxSec). Checks the break against the reference model. */
	inline float MashUntilFree(FAutomationTestBase& Test, float TapsPerSec, float MaxSec, float PerTap = -1.f, float Decay = -1.f)
	{
		FEnfRig R(true, false);
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return -2.f; }
		if (PerTap >= 0.f) { R.H->BreakPerTap = PerTap; }
		if (Decay >= 0.f) { R.H->BreakDecayPerSec = Decay; }
		R.H->LockdownDamagePerSec = 0.f;   // the hull is not what this is about
		if (!R7B::GoToLockdown(R, 1.f)) { Test.AddError(TEXT("No lockdown (set up)")); return -2.f; }
		const int32 Frames = R7B::Mash(R, TapsPerSec, MaxSec);
		if (R.H->IsLockedDown()) { return -1.f; }
		return Frames * Frame;
	}
}

LOCK_TEST(FLockMashFast, "Test.Lockdown.Mash.TenTapsASecondBreakFreeAboutWhenTheNumbersSay")
bool FLockMashFast::RunTest(const FString&)
{
	const float Expect = R7B::ModelBreakSec(10.f, 0.12f, 0.35f);
	const float Took = MashUntilFree(*this, 10.f, 8.f);
	TestTrue(FString::Printf(TEXT("Broke free after %.2f s (model %.2f)"), Took, Expect), Took > 0.f && FMath::Abs(Took - Expect) <= 0.3f);
	return true;
}

LOCK_TEST(FLockMashSix, "Test.Lockdown.Mash.SixTapsASecondBreakFreeAboutWhenTheNumbersSay")
bool FLockMashSix::RunTest(const FString&)
{
	const float Expect = R7B::ModelBreakSec(6.f, 0.12f, 0.35f);
	const float Took = MashUntilFree(*this, 6.f, 8.f);
	TestTrue(FString::Printf(TEXT("Broke free after %.2f s (model %.2f; the spec text says about 1.7 s, the numbers say 2.5)"), Took, Expect), Took > 0.f && FMath::Abs(Took - Expect) <= 0.35f);
	return true;
}

LOCK_TEST(FLockMashSlow, "Test.Lockdown.Mash.FourTapsASecondTakeLongerAndThreeNeverBreakFree")
bool FLockMashSlow::RunTest(const FString&)
{
	const float Expect4 = R7B::ModelBreakSec(4.f, 0.12f, 0.35f);
	const float Took4 = MashUntilFree(*this, 4.f, 14.f);
	TestTrue(FString::Printf(TEXT("4 taps a second: free after %.2f s (model %.2f)"), Took4, Expect4), Took4 > 0.f && FMath::Abs(Took4 - Expect4) <= 0.6f);
	TestTrue(TEXT("3 taps a second never breaks free in 20 s"), MashUntilFree(*this, 3.f, 20.f) < 0.f);
	TestTrue(TEXT("2 taps a second never breaks free in 20 s"), MashUntilFree(*this, 2.f, 20.f) < 0.f);
	return true;
}

LOCK_TEST(FLockMashTunables, "Test.Lockdown.Mash.TheTapValueAndTheDecayAreTunables")
bool FLockMashTunables::RunTest(const FString&)
{
	// 0.25 per tap with no decay: four taps at 4 per second (frames 0, 15, 30, 45) are free at about 0.77 s.
	const float Took = MashUntilFree(*this, 4.f, 6.f, 0.25f, 0.f);
	TestTrue(FString::Printf(TEXT("0.25 per tap, no decay: free after %.2f s"), Took), Took > 0.f && FMath::Abs(Took - R7B::ModelBreakSec(4.f, 0.25f, 0.f)) <= 0.2f);
	// A fast decay: 10 taps a second cannot outrun 1.5 per second.
	TestTrue(TEXT("A decay of 1.5 per second beats 10 taps a second"), MashUntilFree(*this, 10.f, 8.f, 0.12f, 1.5f) < 0.f);
	return true;
}

// ---------------------------------------------------------------- breaking free

LOCK_TEST(FLockBreak, "Test.Lockdown.Break.BreakingFreeReturnsControlStartsImmunityAndTheCruisersCooldown")
bool FLockBreak::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R7B::GoToLockdown(R, 1.f);
	if (!TestNotNull(TEXT("Locked (set up)"), E)) { return false; }
	TestTrue(TEXT("Never broken yet"), R.H->GetSecondsSinceBeamBroken() > 1.0e5f);
	R7B::Mash(R, 12.f, 6.f);
	if (!TestFalse(TEXT("Free within 6 s of mashing 12 a second (set up)"), R.H->IsLockedDown())) { return false; }
	TestTrue(TEXT("The break is recent"), R.H->GetSecondsSinceBeamBroken() < 0.3f);
	TestFalse(TEXT("The beam is off"), E->IsTractorBeamOn() || R3::AnyTractorBeamOn(R.H));
	TestTrue(TEXT("No lockdown ship"), R.H->GetLockdownShip() == nullptr);
	TestEqual(TEXT("The lockdown is not forgotten: one this run"), R.H->GetLockdownCount(), 1);
	TestEqual(TEXT("The bar is gone"), R.H->GetBreakProgress(), 0.f);
	TestFalse(TEXT("The run goes on"), R.T->IsRunFailed());
	TestTrue(FString::Printf(TEXT("1.5 s of beam immunity (%.2f left)"), R.H->GetBeamImmunityLeftSec()), R.H->IsBeamImmune() && FMath::Abs(R.H->GetBeamImmunityLeftSec() - R.H->BeamImmunitySec) <= 0.35f);
	TestTrue(FString::Printf(TEXT("The Cruiser's cooldown is 6 s (%.2f left)"), E->GetBeamCooldownRemainingSec()), FMath::Abs(E->GetBeamCooldownRemainingSec() - R.H->BeamCooldownSec) <= 0.5f);
	// Control is back.
	const float Right0 = static_cast<float>(R.Lateral(R.P).X);
	Hold(R, FlightTest::MakeInput(false, FVector2D(1.0, 0.0)), 1.f);
	TestTrue(FString::Printf(TEXT("The stick steers again (%.0f cm sideways)"), R.Lateral(R.P).X - Right0), FMath::Abs(R.Lateral(R.P).X - Right0) > 200.f);
	return true;
}

LOCK_TEST(FLockImmunityEnds, "Test.Lockdown.Break.ImmunityLastsOneAndAHalfSecondsAndItsLengthIsATunable")
bool FLockImmunityEnds::RunTest(const FString&)
{
	for (const float Length : { 1.5f, 3.f })
	{
		FEnfRig R(true, false);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.H->BeamImmunitySec = Length;
		if (!TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
		R.H->BreakLockdown();
		TestTrue(TEXT("Immune at the break"), R.H->IsBeamImmune());
		R.Run(Length - 0.3f);
		TestTrue(FString::Printf(TEXT("%.1f s immunity: still immune 0.3 s before the end"), Length), R.H->IsBeamImmune());
		R.Run(0.6f);
		TestFalse(FString::Printf(TEXT("%.1f s immunity: over 0.3 s after the end"), Length), R.H->IsBeamImmune());
	}
	return true;
}

LOCK_TEST(FLockImmuneToABeam, "Test.Lockdown.Break.ABeamThatFiresInsideTheImmunityHasNoEffect")
bool FLockImmuneToABeam::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* A = R7B::GoToLockdown(R, 1.f);
	if (!TestNotNull(TEXT("Locked by A (set up)"), A)) { return false; }
	R.H->BeamChargeSec = 0.8f;
	AEnforcerShip* B = R.Station(EEnforcerKind::Cruiser, 9000.f, 2500.f, 0.f);
	if (!TestNotNull(TEXT("A second Cruiser"), B)) { return false; }
	TestFalse(TEXT("B does not charge while the ship is locked down (set up)"), B->IsBeamCharging());
	R.H->BreakLockdown();
	if (!TestTrue(TEXT("B charges now that the ship is free"), R.WaitForCharge(1.f))) { return false; }
	R.Run(1.0f);   // B's 0.8 s charge ends inside the 1.5 s immunity
	TestFalse(TEXT("B's charge is over"), B->IsBeamCharging());
	TestTrue(TEXT("The ship is still immune (set up)"), R.H->IsBeamImmune());
	TestFalse(TEXT("B's beam did not lock the ship down"), R.H->IsLockedDown());
	TestEqual(TEXT("one lockdown in total"), R.H->GetLockdownCount(), 1);
	TestFalse(TEXT("B's beam is not on the ship"), B->IsTractorBeamOn());
	TestTrue(FString::Printf(TEXT("B went on cooldown (%.2f s)"), B->GetBeamCooldownRemainingSec()), B->GetBeamCooldownRemainingSec() > 3.f);
	TestFalse(TEXT("The run did not fail"), R.T->IsRunFailed());
	return true;
}

LOCK_TEST(FLockCooldownThenAgain, "Test.Lockdown.Break.TheCruiserChargesAgainSixSecondsAfterTheBreakAndLocksTheShipAgain")
bool FLockCooldownThenAgain::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->LockdownDamagePerSec = 0.f;
	AEnforcerShip* E = R7B::GoToLockdown(R, 1.f);
	if (!TestNotNull(TEXT("Locked (set up)"), E)) { return false; }
	R.H->BreakLockdown();
	float Started = -1.f;
	for (int32 i = 0; i < 12 * 60 && Started < 0.f; ++i)
	{
		R.Run(Frame);
		if (R.H->IsBeamCharging()) { Started = R.H->GetSecondsSinceBeamBroken(); }
	}
	if (!TestTrue(TEXT("It charges again"), Started >= 0.f)) { return false; }
	TestTrue(FString::Printf(TEXT("Not before the 6 s cooldown was over (%.2f s after the break)"), Started), Started >= R.H->BeamCooldownSec - 0.3f && Started <= R.H->BeamCooldownSec + 1.5f);
	TestFalse(TEXT("The second beam finds the ship free: immunity was long over (set up)"), R.H->IsBeamImmune());
	TestTrue(TEXT("and the second beam locks it down again"), R7B::WaitForLockdown(R, 3.f));
	TestEqual(TEXT("two lockdowns"), R.H->GetLockdownCount(), 2);
	return true;
}

LOCK_TEST(FLockCooldownTunable, "Test.Lockdown.Break.TheCooldownIsATunable")
bool FLockCooldownTunable::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamCooldownSec = 2.f;
	R.H->LockdownDamagePerSec = 0.f;
	if (!TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	R.H->BreakLockdown();
	float Started = -1.f;
	for (int32 i = 0; i < 8 * 60 && Started < 0.f; ++i)
	{
		R.Run(Frame);
		if (R.H->IsBeamCharging()) { Started = R.H->GetSecondsSinceBeamBroken(); }
	}
	TestTrue(FString::Printf(TEXT("It charged again about 2 s after the break (%.2f)"), Started), Started >= 1.7f && Started <= 3.2f);
	return true;
}

// ---------------------------------------------------------------- Warp

LOCK_TEST(FLockWarpBreaks, "Test.Lockdown.Warp.AWarpWithABankedChargeBreaksFreeAndFiresAsNormal")
bool FLockWarpBreaks::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R7B::GoToLockdown(R, 1.f);
	if (!TestNotNull(TEXT("Locked (set up)"), E)) { return false; }
	R.S->AddStyleCharge(R.S->MaxStyle);
	if (!TestTrue(TEXT("A Warp charge is banked (set up)"), R.S->HasWarpCharge())) { return false; }
	const float Dist0 = R.Dist();
	TestTrue(TEXT("X fires the Warp"), R.S->FireWarp());
	TestFalse(TEXT("The lockdown is broken"), R.H->IsLockedDown());
	TestFalse(TEXT("The beam is off"), E->IsTractorBeamOn());
	TestTrue(TEXT("The Warp is running"), R.S->IsWarpActive());
	TestFalse(TEXT("The charge was spent"), R.S->HasWarpCharge());
	TestTrue(TEXT("Beam immunity started"), R.H->IsBeamImmune());
	TestTrue(FString::Printf(TEXT("The Cruiser's cooldown started (%.2f)"), E->GetBeamCooldownRemainingSec()), E->GetBeamCooldownRemainingSec() > 4.f);
	R.Run(3.f);
	TestTrue(FString::Printf(TEXT("The ship jumped ahead like any Warp (%.0f cm)"), R.Dist() - Dist0), R.Dist() - Dist0 > R.S->WarpDistanceCm * 0.8f);
	TestFalse(TEXT("Not failed"), R.T->IsRunFailed());
	return true;
}

LOCK_TEST(FLockWarpNoCharge, "Test.Lockdown.Warp.WithoutAChargeTheWarpDoesNothingAndTheLockdownStays")
bool FLockWarpNoCharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	TestFalse(TEXT("No charge banked (set up)"), R.S->HasWarpCharge());
	TestFalse(TEXT("FireWarp refuses"), R.S->FireWarp());
	TestTrue(TEXT("Still locked"), R.H->IsLockedDown());
	TestFalse(TEXT("No Warp"), R.S->IsWarpActive());
	return true;
}

// ---------------------------------------------------------------- no evade, no capture

LOCK_TEST(FLockRollNoDodge, "Test.Lockdown.NoEvade.ARollJustBeforeTheBeamFiresNoLongerDodgesIt")
bool FLockRollNoDodge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R7B::GoToRemaining(R, 0.25f, 2.f);
	if (!TestNotNull(TEXT("A charge at 0.25 s left (set up)"), E)) { return false; }
	TestTrue(TEXT("The ship rolls (set up)"), R.BarrelRoll());
	R.Run(0.6f);
	TestEqual(TEXT("The beam fired and locked the ship down anyway"), R.H->GetLockdownCount(), 1);
	TestFalse(TEXT("The run did not fail"), R.T->IsRunFailed());
	return true;
}

LOCK_TEST(FLockNeverCaptured, "Test.Lockdown.NoCapture.AnUnbrokenLockdownOnAHealthyShipNeverEndsTheRunBeforeTheHullIsGone")
bool FLockNeverCaptured::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	// 5 percent per second: 100 hull last 20 s. At 12 s the run is still on and the failure reason is not Captured.
	R.Run(12.f);
	TestFalse(TEXT("The run is still on after 12 s of lockdown"), R.T->IsRunFailed());
	TestTrue(FString::Printf(TEXT("Hull about 40 (%.1f)"), R.P->GetHull()), FMath::Abs(R.P->GetHull() - 40.f) <= 3.f);
	return true;
}

LOCK_TEST(FLockWreck, "Test.Lockdown.Wreck.TheHullReachingZeroInALockdownIsTheNormalWreck")
bool FLockWreck::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamChargeSec = 1.f;
	R.P->ApplyHullDamage(R.P->GetMaxHull() - 8.f);   // 8 hull left: 1.6 s of lockdown
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 7000.f);
	if (!TestNotNull(TEXT("A Cruiser"), E) || !TestTrue(TEXT("Locked (set up)"), R7B::WaitForLockdown(R, 6.f))) { return false; }
	for (int32 i = 0; i < 4 * 60 && !R.T->IsRunFailed(); ++i) { R.Run(Frame); }
	if (!TestTrue(TEXT("The run failed once the hull ran out"), R.T->IsRunFailed())) { return false; }
	TestTrue(TEXT("It is the normal wreck (BlownUp), not Captured"), R.T->GetRunOutcome().FailReason == ERunFailReason::BlownUp && R.P->GetFailReason() == ERunFailReason::BlownUp);
	TestEqual(TEXT("One fail event"), R.FailCount, 1);
	TestEqual(TEXT("The hull is 0"), R.P->GetHull(), 0.f);
	R.Run(2.f);
	TestEqual(TEXT("Still one fail event"), R.FailCount, 1);
	TestFalse(TEXT("The lockdown is over"), R.H->IsLockedDown());
	TestEqual(TEXT("The Enforcers are gone"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("No beam"), R3::AnyTractorBeamOn(R.H));
	return true;
}

LOCK_TEST(FLockRestart, "Test.Lockdown.Restart.RestartRunClearsTheLockdownTheBarAndTheImmunity")
bool FLockRestart::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid()) || !TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	R.H->MashBoostTap();
	R.H->MashBoostTap();
	TestTrue(TEXT("The bar is up (set up)"), R.H->GetBreakProgress() > 0.2f);
	R.T->RestartRun();
	TestFalse(TEXT("No lockdown"), R.H->IsLockedDown());
	TestEqual(TEXT("No bar"), R.H->GetBreakProgress(), 0.f);
	TestEqual(TEXT("No lockdown count"), R.H->GetLockdownCount(), 0);
	TestFalse(TEXT("No immunity"), R.H->IsBeamImmune());
	TestTrue(TEXT("The break timer is back to never"), R.H->GetSecondsSinceBeamBroken() > 1.0e5f);
	TestEqual(TEXT("No Enforcers"), R.H->GetEnforcers().Num(), 0);
	const float Right0 = static_cast<float>(R.Lateral(R.P).X);
	Hold(R, FlightTest::MakeInput(false, FVector2D(1.0, 0.0)), 1.f);
	TestTrue(FString::Printf(TEXT("The ship steers in the new run (%.0f cm)"), R.Lateral(R.P).X - Right0), FMath::Abs(R.Lateral(R.P).X - Right0) > 200.f);
	// And a fresh lockdown works from a clean bar.
	if (TestNotNull(TEXT("A new lockdown starts after the retry"), R7B::GoToLockdown(R, 1.f))) { TestEqual(TEXT("count 1"), R.H->GetLockdownCount(), 1); }
	return true;
}

// ---------------------------------------------------------------- HUD data

LOCK_TEST(FLockdownHud, "Test.Hud.Lockdown.ShowsTheMashBarAndTheWarpOptionOnlyWhileLocked")
bool FLockdownHud::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	{
		const FCrustBucketHudData& D = Hud->GetHudData();
		TestFalse(TEXT("Idle: not locked"), D.bLockdown);
		TestTrue(TEXT("Idle: no label"), D.LockdownLabel.IsEmpty());
		TestTrue(TEXT("Idle: no MASH BOOST"), D.MashText.IsEmpty());
		TestTrue(TEXT("Idle: no WARP option"), D.OrWarpText.IsEmpty());
		TestEqual(TEXT("Idle: the bar is 0"), D.BreakFraction, 0.f);
		TestTrue(TEXT("Idle: no snapped pop"), D.BeamSnappedText.IsEmpty());
	}
	if (!TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	R.H->MashBoostTap();
	R.H->MashBoostTap();
	R.H->MashBoostTap();
	Hud->UpdateHudData(R.P, nullptr);
	{
		const FCrustBucketHudData& D = Hud->GetHudData();
		TestTrue(TEXT("Locked"), D.bLockdown);
		TestEqual(TEXT("The label is UI_HUD_LOCKDOWN"), D.LockdownLabel, Ui(TEXT("UI_HUD_LOCKDOWN")));
		TestTrue(TEXT("The label row exists"), RowExists(D.LockdownLabel, TEXT("UI_HUD_LOCKDOWN")));
		TestEqual(TEXT("MASH BOOST! is UI_HUD_MASH_BOOST"), D.MashText, Ui(TEXT("UI_HUD_MASH_BOOST")));
		TestTrue(TEXT("The MASH row exists"), RowExists(D.MashText, TEXT("UI_HUD_MASH_BOOST")));
		TestNearlyEqual(TEXT("The bar follows the component"), D.BreakFraction, R.H->GetBreakProgress(), 0.001f);
		TestTrue(FString::Printf(TEXT("and shows three taps (%.2f)"), D.BreakFraction), D.BreakFraction > 0.25f && D.BreakFraction < 0.4f);
		TestTrue(TEXT("No Warp banked: no 'or WARP' text"), D.OrWarpText.IsEmpty());
	}
	R.S->AddStyleCharge(R.S->MaxStyle);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("With a charge banked: 'or WARP (X)' is UI_HUD_OR_WARP"), Hud->GetHudData().OrWarpText, Ui(TEXT("UI_HUD_OR_WARP")));
	TestTrue(TEXT("The row exists"), RowExists(Hud->GetHudData().OrWarpText, TEXT("UI_HUD_OR_WARP")));
	return true;
}

LOCK_TEST(FLockHudSnapped, "Test.Hud.Lockdown.BreakingFreeShowsBeamSnappedForAboutASecond")
bool FLockHudSnapped::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	if (!TestNotNull(TEXT("Locked (set up)"), R7B::GoToLockdown(R, 1.f))) { return false; }
	R.H->BreakLockdown();
	R.Run(0.2f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The pop is UI_HUD_BEAM_SNAPPED"), Hud->GetHudData().BeamSnappedText, Ui(TEXT("UI_HUD_BEAM_SNAPPED")));
	TestTrue(TEXT("The row exists"), RowExists(Hud->GetHudData().BeamSnappedText, TEXT("UI_HUD_BEAM_SNAPPED")));
	TestFalse(TEXT("The lockdown panel is gone"), Hud->GetHudData().bLockdown);
	TestTrue(TEXT("No MASH text"), Hud->GetHudData().MashText.IsEmpty());
	R.Run(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The pop is gone after 3 s"), Hud->GetHudData().BeamSnappedText.IsEmpty());
	return true;
}
