// T-092 (code task T-093): smoke tests for the balance autopilot (CbAuto, ACrustBucketPawn::CbAuto(Mode, Flags)) in a run with an encounter (spec section 7 / the Director's task: "it can get through the run with
// encounters, mashing boost in lockdown, and has a parry option"). Flag 64 = parry beams (see Round7BHelpers.h, AUTOPILOT). Smoke level only: the run is delivered and the beam was either mashed through or
// parried. How the autopilot FLIES (lines, weaving, star calibration) is the Programmer's calibration, not tested here. A 12 km tunnel at cruise is about 110 s of game time per run.

#include "Round7BHelpers.h"

using namespace EnfTest;

namespace AutoTest
{
	/** The rig with one Station-style wave (1 saucer, 1 Cruiser) 1500 m down the tunnel, harmless bolts, the autopilot on. Runs until the run ends or MaxSec passes. */
	inline void RunAuto(FEnfRig& R, int32 Flags, float MaxSec)
	{
		R.H->ShootDamage = 0.f;
		R7B::Place(R, 150000.f, R7B::MakeWave(1, 1, EEncounterEntry::Station, EEncounterSide::Right));
		R.P->CbAuto(1, Flags);
		for (int32 i = 0; i < FMath::RoundToInt(MaxSec / Frame) && !R.T->GetRunOutcome().bFinished; ++i) { R.W.Tick(Frame); }
	}
}

ENF_TEST(FAutoMash, "Test.Autopilot.Encounter.ItMashesBoostThroughALockdownAndDeliversTheRun")
bool FAutoMash::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AutoTest::RunAuto(R, 0, 200.f);
	if (!TestTrue(TEXT("The run ended within 200 s"), R.T->GetRunOutcome().bFinished)) { return false; }
	TestTrue(TEXT("It was delivered"), R.T->GetRunOutcome().bDelivered);
	TestFalse(TEXT("It was not failed"), R.T->IsRunFailed());
	TestTrue(FString::Printf(TEXT("The Cruiser's beam locked the ship down at least once (%d)"), R.H->GetLockdownCount()), R.H->GetLockdownCount() >= 1);
	TestTrue(FString::Printf(TEXT("and the autopilot broke free every time (the run was not wrecked, hull %.1f)"), R.T->GetRunOutcome().HullLeft), R.T->GetRunOutcome().HullLeft > 0.f);
	TestEqual(TEXT("No parry was used (flag 64 off)"), R.P->GetPerfectParryCount(), 0);
	return true;
}

ENF_TEST(FAutoParry, "Test.Autopilot.Encounter.WithTheParryFlagItParriesTheBeamAndNeverGetsLockedDown")
bool FAutoParry::RunTest(const FString&)
{
	FEnfRig R(true, false);
	R3::FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AutoTest::RunAuto(R, 64, 200.f);
	if (!TestTrue(TEXT("The run ended within 200 s"), R.T->GetRunOutcome().bFinished)) { return false; }
	TestTrue(TEXT("It was delivered"), R.T->GetRunOutcome().bDelivered);
	TestTrue(FString::Printf(TEXT("It perfectly parried the beam at least once (%d)"), R.P->GetPerfectParryCount()), R.P->GetPerfectParryCount() >= 1);
	TestEqual(TEXT("and was never locked down"), R.H->GetLockdownCount(), 0);
	TestEqual(TEXT("with its hull untouched (the bolts are harmless, no lockdown)"), R.T->GetRunOutcome().HullDamageTaken, 0.f);
	return true;
}
