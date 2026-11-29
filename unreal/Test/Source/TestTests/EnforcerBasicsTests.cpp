// T-092 (code task T-093): the Enforcer rules that SURVIVE the removal of heat, ported from the retired HeatEnforcerTests.cpp: what a bolt costs, the invulnerability window, Enforcers vanishing when a run ends,
// authored Enforcer traffic staying plain traffic. The Enforcers are spawned directly (SpawnEnforcer / FEnfRig::SpawnSquad / Station), there is no heat to switch them on. Rules: Round7BHelpers.h.

#include "Round7BHelpers.h"

using namespace EnfTest;

namespace EnfTest
{
	/** Hull drops seen while flying: how much each was and when (seconds from the start of the trace). */
	struct FHullTrace
	{
		TArray<float> Drops;
		TArray<float> Times;
		float End = 0.f;
	};

	/** Flies up to Seconds frame by frame (stops early when the hull is nearly gone) and records every hull drop. */
	inline FHullTrace TraceHull(FEnfRig& R, float Seconds)
	{
		FHullTrace Tr;
		float Prev = R.P->GetHull();
		const int32 Frames = FMath::RoundToInt(Seconds / Frame);
		for (int32 i = 0; i < Frames; ++i)
		{
			R.Run(Frame);
			const float Now = R.P->GetHull();
			if (Now < Prev - 0.001f) { Tr.Drops.Add(Prev - Now); Tr.Times.Add(i * Frame); }
			Prev = Now;
			Tr.End = i * Frame;
			if (Now <= 30.f) { break; }
		}
		return Tr;
	}

	/** One saucer on its default station, shooting (not harmless) with the given shot damage: the ship is hurt by the bolts alone. */
	inline bool CheckDamage(FAutomationTestBase& Test, float Shoot)
	{
		FEnfRig R(false, true);
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.H->ShootDamage = Shoot;
		R.SpawnSquad(1, 0);
		const FHullTrace Tr = TraceHull(R, 25.f);
		Test.TestTrue(FString::Printf(TEXT("The Enforcer hurt the ship within 25 s (%d hits, ended at %.1f s)"), Tr.Drops.Num(), Tr.End), Tr.Drops.Num() >= 1);
		for (int32 i = 0; i < Tr.Drops.Num(); ++i)
		{
			Test.TestTrue(FString::Printf(TEXT("Hit %d cost %.2f: a shot (%.0f), nothing else (no ram, no wall or table damage)"), i, Tr.Drops[i], Shoot), FMath::IsNearlyEqual(Tr.Drops[i], Shoot, 0.01f));
			if (i > 0)
			{
				Test.TestTrue(FString::Printf(TEXT("Hits are at least the invulnerability time apart (%.2f s)"), Tr.Times[i] - Tr.Times[i - 1]),
					Tr.Times[i] - Tr.Times[i - 1] >= R.P->InvulnerabilitySec - 0.05f);
			}
		}
		Test.TestEqual(TEXT("No wall hits muddy the data (set up)"), R.T->GetWallHitCount(), 0);
		return true;
	}
}

ENF_TEST(FBasicDamageDefault, "Test.Enforcer.Damage.AnEnforcerOnStationShootsFiveWithNoHeatNeeded")
bool FBasicDamageDefault::RunTest(const FString&)
{
	return CheckDamage(*this, 5.f);
}

ENF_TEST(FBasicDamageTuned, "Test.Enforcer.Damage.ShotDamageIsATunable")
bool FBasicDamageTuned::RunTest(const FString&)
{
	return CheckDamage(*this, 7.f);
}

ENF_TEST(FBasicInvuln, "Test.Enforcer.Damage.AnEnforcerHitStartsTheInvulnerabilityWindow")
bool FBasicInvuln::RunTest(const FString&)
{
	FEnfRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.SpawnSquad(1, 0);
	float Prev = R.P->GetHull();
	bool bHit = false;
	for (int32 i = 0; i < 25 * 60 && !bHit; ++i)
	{
		R.Run(Frame);
		bHit = R.P->GetHull() < Prev - 0.001f;
	}
	if (!TestTrue(TEXT("An Enforcer hit the ship (set up)"), bHit)) { return false; }
	TestTrue(TEXT("Invulnerable after the hit"), R.P->IsInvulnerable());
	TestFalse(TEXT("A second hit inside the window is refused"), R.P->ApplyHullDamage(30.f));
	return true;
}

ENF_TEST(FBasicNoShotsWhenHarmless, "Test.Enforcer.Damage.ShootDamageZeroNeverHurtsTheShip")
bool FBasicNoShotsWhenHarmless::RunTest(const FString&)
{
	FEnfRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.SpawnSquad(2, 0);
	const FHullTrace Tr = TraceHull(R, 15.f);
	TestEqual(TEXT("No hull lost in 15 s"), Tr.Drops.Num(), 0);
	TestEqual(TEXT("Hull full"), R.P->GetHull(), R.P->GetMaxHull());
	return true;
}

// ---------------------------------------------------------------- the end of a run

ENF_TEST(FBasicRunEndFail, "Test.Enforcer.Despawn.TheyVanishWhenTheRunFails")
bool FBasicRunEndFail::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.SpawnSquad(2, 0);
	if (!TestTrue(TEXT("They arrive"), R.WaitForEnforcers(2, 4.f))) { return false; }
	R.T->FailRun(ERunFailReason::OutOfTime);
	R.W.Tick(1.f);
	TestEqual(TEXT("No Enforcers a second after the fail"), R.H->GetEnforcers().Num(), 0);
	R.W.Tick(3.f);
	TestEqual(TEXT("None come back"), R.H->GetEnforcers().Num(), 0);
	return true;
}

ENF_TEST(FBasicRunEndDelivery, "Test.Enforcer.Despawn.TheyVanishWhenTheRunIsDelivered")
bool FBasicRunEndDelivery::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.SpawnSquad(2, 0);
	if (!TestTrue(TEXT("They arrive"), R.WaitForEnforcers(2, 4.f))) { return false; }
	R.T->NotifyRingCrossed();
	R.W.Tick(1.f);
	TestEqual(TEXT("No Enforcers a second after the delivery"), R.H->GetEnforcers().Num(), 0);
	R.W.Tick(3.f);
	TestEqual(TEXT("None come back"), R.H->GetEnforcers().Num(), 0);
	return true;
}

ENF_TEST(FBasicRestart, "Test.Enforcer.Restart.RestartRunRemovesEveryEnforcerAndTheNextRunStartsClean")
bool FBasicRestart::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts (set up)"), R.GoToCharge())) { return false; }
	R.SpawnSquad(2, 0);
	R.W.Tick(1.f);
	TestTrue(TEXT("Enforcers and the charge are up (set up)"), R.H->GetEnforcers().Num() >= 3 && R.H->IsBeamCharging());
	R.T->RestartRun();
	TestEqual(TEXT("No Enforcers (immediately)"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("No charge"), R.H->IsBeamCharging());
	TestFalse(TEXT("No beam"), R3::AnyTractorBeamOn(R.H));
	R.W.Tick(3.f);
	TestEqual(TEXT("Still none after 3 s: nothing spawns them"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("Not failed"), R.T->IsRunFailed());
	R.SpawnSquad(1, 0);
	TestTrue(TEXT("The system works again in the new run"), R.WaitForEnforcers(1, 2.f));
	return true;
}

// ---------------------------------------------------------------- authored Enforcer traffic

ENF_TEST(FBasicAuthoredStays, "Test.Enforcer.Authored.AnAuthoredEnforcerTrafficObjectIsPlainTrafficAndNeverBecomesAChaser")
bool FBasicAuthoredStays::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.W.Spawn<ATrafficObject>();
	if (!TestNotNull(TEXT("An authored Enforcer"), O)) { return false; }
	O->InitOnTrack(R.T, ETrafficType::Enforcer, ETunnelLane::Centre, R.Dist() + 20000.f, R.Speed);
	const float Gap0 = R.DistOf(O) - R.Dist();
	R.Run(4.f);
	TestEqual(TEXT("It is not in the Enforcer list"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("No wave"), R.H->GetWavesStarted(), 0);
	TestTrue(FString::Printf(TEXT("It keeps its gap like any lane traffic (%.0f -> %.0f)"), Gap0, R.DistOf(O) - R.Dist()), FMath::Abs((R.DistOf(O) - R.Dist()) - Gap0) < 300.f);
	return true;
}
