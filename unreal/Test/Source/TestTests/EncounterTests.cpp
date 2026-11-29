// T-092 (code task T-093): the Enforcer encounters (spec work/T-069/m2_round7_spec.md section 3; Design Doc: Enforcers and encounters, Level design rules). The AEnforcerEncounter actor triggers when the ship
// passes it and spawns a wave (saucers, cruisers, an entry style, a side, spawn delays). A wave ends when all of it is destroyed or after EncounterMaxSec, then the survivors peel away; one wave at a time (a
// trigger waits up to 5 s); the speed bonus adds a saucer at 1.2x cruise; all four entry styles; the Cheddar Reach Run (T2 map) has four encounters. API and rules: Round7BHelpers.h.
// Test names: Test.Encounter.<Area>.<Behaviour>. The ships are harmless and beamless unless a test is about beams.

#include "Round7BHelpers.h"
#include "Misc/PackageName.h"
#include "Editor.h"
#include "FileHelpers.h"

using namespace EnfTest;

#define ENC_TEST(Class, Name) ENF_TEST(Class, Name)

namespace EncTest
{
	constexpr float TriggerAhead = 8000.f;

	/** The rig's ship flies into a wave of this style and side (all ships created on the trigger frame). Returns false (after reporting) if the wave did not appear. */
	inline bool Spawned(FAutomationTestBase& Test, FEnfRig& R, const FEnforcerWave& Wave, int32 Expected)
	{
		AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, Wave);
		if (!Test.TestNotNull(TEXT("The encounter"), E)) { return false; }
		if (!Test.TestTrue(TEXT("The ship passes it"), R7B::FlyIntoTrigger(R, E))) { return false; }
		R.Run(Frame);
		return Test.TestEqual(TEXT("The wave's ships exist"), R.H->GetEnforcers().Num(), Expected);
	}

	inline float SideSign(EEncounterSide Side) { return Side == EEncounterSide::Right ? 1.f : -1.f; }

	inline float TubeR(const FEnfRig& R) { return R.T->GetRadiusAt(R.Dist()); }

	inline int32 CountOf(const FEnfRig& R, EEnforcerKind Kind)
	{
		int32 N = 0;
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { if (E && E->GetKind() == Kind) { ++N; } }
		return N;
	}

	/** Kills every ship in the list (laser hits until destroyed). */
	inline void KillAll(FEnfRig& R)
	{
		TArray<AEnforcerShip*> L = R.H->GetEnforcers();
		for (AEnforcerShip* E : L) { R7A::Kill(E); }
	}
}
using namespace EncTest;

// ---------------------------------------------------------------- data

ENC_TEST(FEncDefaults, "Test.Encounter.Tunables.DefaultsMatchTheSpec")
bool FEncDefaults::RunTest(const FString&)
{
	const UEnforcerComponent* C = GetDefault<UEnforcerComponent>();
	TestEqual(TEXT("A wave lasts 25 s at most"), C->EncounterMaxSec, 25.f);
	TestEqual(TEXT("A trigger waits 5 s at most"), C->EncounterWaitMaxSec, 5.f);
	TestEqual(TEXT("One speed bonus saucer"), C->EncounterSpeedBonusSaucers, 1);
	TestEqual(TEXT("From 1.2 x cruise"), C->EncounterSpeedBonusFactor, 1.2f);
	TestEqual(TEXT("The stakeout tell is 1 s"), C->StakeoutTellSec, 1.f);
	TestEqual(TEXT("Roadblock ships are 450 m ahead"), C->RoadblockAheadCm, 45000.f);
	TestEqual(TEXT("Roadblock Cruisers charge from 350 m"), C->RoadblockChargeRangeCm, 35000.f);
	const FEnforcerWave W;
	TestTrue(TEXT("A default wave has ships"), W.Saucers + W.Cruisers >= 1);
	TestTrue(TEXT("and a spawn delay that is not negative"), W.SpawnDelaySec >= 0.f);
	return true;
}

// ---------------------------------------------------------------- the trigger

ENC_TEST(FEncNothingBefore, "Test.Encounter.Trigger.NothingSpawnsBeforeTheShipPassesIt")
bool FEncNothingBefore::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* E = R7B::Place(R, 90000.f, R7B::MakeWave(2, 1));
	if (!TestNotNull(TEXT("The encounter"), E)) { return false; }
	TestEqual(TEXT("It knows where it is"), E->GetDistanceCm(), R.Dist() + 90000.f);
	R.Run(3.f);   // the ship is at about 33000 cm of the 90000
	TestFalse(TEXT("Not triggered"), E->HasTriggered());
	TestEqual(TEXT("No Enforcers"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("No wave"), R.H->GetWavesStarted(), 0);
	TestFalse(TEXT("No wave is active"), R.H->IsWaveActive());
	return true;
}

ENC_TEST(FEncTriggers, "Test.Encounter.Trigger.PassingItSpawnsTheWaveOnceAndOnlyOnce")
bool FEncTriggers::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const FEnforcerWave W = R7B::MakeWave(2, 1);
	AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, W);
	if (!TestNotNull(TEXT("The encounter"), E)) { return false; }
	TestFalse(TEXT("Not triggered at the start"), E->HasTriggered());
	if (!TestTrue(TEXT("The ship passes it"), R7B::FlyIntoTrigger(R, E))) { return false; }
	TestTrue(TEXT("The ship is at the trigger distance"), FMath::Abs(R.Dist() - E->GetDistanceCm()) < 1500.f);
	R.Run(Frame);
	TestEqual(TEXT("Two saucers and a Cruiser"), R.H->GetEnforcers().Num(), 3);
	TestEqual(TEXT("one Cruiser"), CountOf(R, EEnforcerKind::Cruiser), 1);
	TestEqual(TEXT("two saucers"), CountOf(R, EEnforcerKind::Patrol), 2);
	TestEqual(TEXT("One wave started"), R.H->GetWavesStarted(), 1);
	TestTrue(TEXT("It is active"), R.H->IsWaveActive());
	TestEqual(TEXT("with all three ships live"), R.H->GetWaveShipsLive(), 3);
	R.Run(10.f);
	TestEqual(TEXT("Still one wave 10 s later (it triggers once)"), R.H->GetWavesStarted(), 1);
	TestEqual(TEXT("and still three ships"), R.H->GetEnforcers().Num(), 3);
	return true;
}

ENC_TEST(FEncTeleport, "Test.Encounter.Trigger.FlyingPastItInOneStepStillTriggersIt")
bool FEncTeleport::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* E = R7B::Place(R, 60000.f, R7B::MakeWave(2, 0));
	if (!TestNotNull(TEXT("The encounter"), E)) { return false; }
	R.P->SetActorLocation(R.P->GetActorLocation() + FVector(70000.f, 0.f, 0.f));   // along +X: the tunnel is straight
	R.Run(0.3f);
	TestTrue(TEXT("Triggered"), E->HasTriggered());
	TestEqual(TEXT("Two saucers"), R.H->GetEnforcers().Num(), 2);
	return true;
}

ENC_TEST(FEncRestartRearms, "Test.Encounter.Trigger.RestartRunRemovesTheWaveAndRearmsTheEncounter")
bool FEncRestartRearms::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, R7B::MakeWave(2, 0));
	if (!TestNotNull(TEXT("The encounter"), E) || !TestTrue(TEXT("Triggered (set up)"), R7B::FlyIntoTrigger(R, E))) { return false; }
	R.Run(0.5f);
	TestEqual(TEXT("Two saucers (set up)"), R.H->GetEnforcers().Num(), 2);
	R.T->RestartRun();
	TestEqual(TEXT("No Enforcers at once"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("No waves started"), R.H->GetWavesStarted(), 0);
	TestEqual(TEXT("None pending"), R.H->GetWavesPending(), 0);
	TestFalse(TEXT("No wave is active"), R.H->IsWaveActive());
	TestFalse(TEXT("The encounter is armed again"), E->HasTriggered());
	if (!TestTrue(TEXT("The ship flies into it again"), R7B::FlyIntoTrigger(R, E, 30.f))) { return false; }
	R.Run(0.5f);
	TestEqual(TEXT("and the wave comes again"), R.H->GetEnforcers().Num(), 2);
	TestEqual(TEXT("one wave"), R.H->GetWavesStarted(), 1);
	return true;
}

ENC_TEST(FEncRunEnded, "Test.Encounter.Trigger.AWaveStartedAfterTheRunEndedSpawnsNothingAndTheEndRemovesTheShips")
bool FEncRunEnded::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* A = R7B::Place(R, TriggerAhead, R7B::MakeWave(2, 0));
	if (!TestNotNull(TEXT("The first encounter"), A) || !TestTrue(TEXT("Triggered (set up)"), R7B::FlyIntoTrigger(R, A))) { return false; }
	R.Run(0.5f);
	R.T->NotifyRingCrossed();
	R.Run(1.f);
	TestEqual(TEXT("The delivery removed the ships within a second"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("and ended the wave"), R.H->IsWaveActive());
	AEnforcerEncounter* B = R7B::Place(R, 12000.f, R7B::MakeWave(3, 1));
	if (!TestNotNull(TEXT("A second encounter"), B)) { return false; }
	R.Run(4.f);
	TestEqual(TEXT("A trigger after the run ended spawns nothing"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("Still one wave started in total"), R.H->GetWavesStarted(), 1);
	return true;
}

// ---------------------------------------------------------------- spawn delays

ENC_TEST(FEncDelays, "Test.Encounter.Spawn.ShipsAppearOneSpawnDelayApartTheFirstOnTheTriggerFrame")
bool FEncDelays::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, R7B::MakeWave(3, 0, EEncounterEntry::OnRamp, EEncounterSide::Right, 1.f));
	if (!TestNotNull(TEXT("The encounter"), E) || !TestTrue(TEXT("Triggered"), R7B::FlyIntoTrigger(R, E))) { return false; }
	R.Run(0.3f);
	TestEqual(TEXT("0.3 s after the trigger: the first ship only"), R.H->GetEnforcers().Num(), 1);
	R.Run(1.0f);
	TestEqual(TEXT("1.3 s: two"), R.H->GetEnforcers().Num(), 2);
	R.Run(1.0f);
	TestEqual(TEXT("2.3 s: all three"), R.H->GetEnforcers().Num(), 3);
	R.Run(2.f);
	TestEqual(TEXT("and no more"), R.H->GetEnforcers().Num(), 3);
	return true;
}

// ---------------------------------------------------------------- the wave's life

ENC_TEST(FEncKillAll, "Test.Encounter.Wave.ItEndsAtOnceWhenEverythingInItIsDestroyed")
bool FEncKillAll::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, R7B::MakeWave(2, 1));
	if (!TestNotNull(TEXT("The encounter"), E) || !TestTrue(TEXT("Triggered"), R7B::FlyIntoTrigger(R, E))) { return false; }
	R.Run(1.f);
	TestTrue(TEXT("The wave is active (set up)"), R.H->IsWaveActive());
	TArray<AEnforcerShip*> L = R.H->GetEnforcers();
	if (!TestEqual(TEXT("Three ships (set up)"), L.Num(), 3)) { return false; }
	TestTrue(TEXT("Two killed"), R7A::Kill(L[0]) && R7A::Kill(L[1]));
	R.Run(0.5f);
	TestTrue(TEXT("Still active with one ship left"), R.H->IsWaveActive());
	TestEqual(TEXT("one live ship in the wave"), R.H->GetWaveShipsLive(), 1);
	TestTrue(TEXT("The last killed"), R7A::Kill(L[2]));
	R.Run(0.5f);
	TestFalse(TEXT("The wave ended within 0.5 s of the last kill"), R.H->IsWaveActive());
	TestEqual(TEXT("No ships"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("Still one wave in the count"), R.H->GetWavesStarted(), 1);
	return true;
}

ENC_TEST(FEncElapsed, "Test.Encounter.Wave.TheWaveClockCountsGameSecondsFromItsStart")
bool FEncElapsed::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, R7B::MakeWave(2, 0));
	if (!TestNotNull(TEXT("The encounter"), E) || !TestTrue(TEXT("Triggered"), R7B::FlyIntoTrigger(R, E))) { return false; }
	TestTrue(FString::Printf(TEXT("At the start (%.2f)"), R.H->GetWaveElapsedSec()), R.H->GetWaveElapsedSec() < 0.1f);
	R.Run(10.f);
	TestTrue(FString::Printf(TEXT("10 s later (%.2f)"), R.H->GetWaveElapsedSec()), FMath::Abs(R.H->GetWaveElapsedSec() - 10.f) < 0.3f);
	return true;
}

namespace EncTest
{
	/** A wave nobody shoots: it ends at MaxSec, the survivors peel away and are gone. */
	inline bool CheckTimeout(FAutomationTestBase& Test, float MaxSec)
	{
		FEnfRig R;
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (MaxSec != 25.f) { R.H->EncounterMaxSec = MaxSec; }
		AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, R7B::MakeWave(3, 0));
		if (!Test.TestNotNull(TEXT("The encounter"), E) || !Test.TestTrue(TEXT("Triggered"), R7B::FlyIntoTrigger(R, E))) { return false; }
		R.Run(MaxSec - 1.f);
		Test.TestTrue(FString::Printf(TEXT("Still active 1 s before the limit (%.2f s)"), R.H->GetWaveElapsedSec()), R.H->IsWaveActive());
		Test.TestEqual(TEXT("with its three ships"), R.H->GetEnforcers().Num(), 3);
		for (const AEnforcerShip* S : R.H->GetEnforcers()) { Test.TestFalse(TEXT("none is leaving yet"), S->IsLeaving()); }
		R.Run(1.5f);
		Test.TestFalse(FString::Printf(TEXT("Ended by %.1f s"), MaxSec + 0.5f), R.H->IsWaveActive());
		int32 Leaving = 0;
		for (const AEnforcerShip* S : R.H->GetEnforcers()) { if (S->IsLeaving()) { ++Leaving; } }
		Test.TestEqual(TEXT("Every survivor peels away"), Leaving, R.H->GetEnforcers().Num());
		Test.TestTrue(TEXT("There were survivors (set up)"), R.H->GetEnforcers().Num() >= 1);
		R.Run(8.f);
		Test.TestEqual(TEXT("They are gone 8 s later"), R.H->GetEnforcers().Num(), 0);
		R.Run(3.f);
		Test.TestEqual(TEXT("and none come back"), R.H->GetEnforcers().Num(), 0);
		return true;
	}
}

ENC_TEST(FEncTimeout, "Test.Encounter.Wave.AfterTwentyFiveSecondsTheSurvivorsPeelAway")
bool FEncTimeout::RunTest(const FString&)
{
	return CheckTimeout(*this, 25.f);
}

ENC_TEST(FEncTimeoutTuned, "Test.Encounter.Wave.TheTimeLimitIsATunable")
bool FEncTimeoutTuned::RunTest(const FString&)
{
	return CheckTimeout(*this, 6.f);
}

ENC_TEST(FEncPeelQuiet, "Test.Encounter.Wave.PeelingCruisersNeverChargeABeam")
bool FEncPeelQuiet::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->EncounterMaxSec = 1.f;
	R.H->BeamChargeSec = 3.f;
	AEnforcerEncounter* E = R7B::Place(R, TriggerAhead, R7B::MakeWave(0, 2, EEncounterEntry::OnRamp));
	if (!TestNotNull(TEXT("The encounter"), E) || !TestTrue(TEXT("Triggered"), R7B::FlyIntoTrigger(R, E))) { return false; }
	R.Run(1.5f);
	TestFalse(TEXT("The wave ended (set up)"), R.H->IsWaveActive());
	bool bAny = false;
	for (int32 i = 0; i < 8 * 60; ++i) { R.Run(Frame); bAny = bAny || R.H->IsBeamCharging() || R.H->IsLockedDown(); }
	TestFalse(TEXT("No charge and no lockdown from ships that are peeling away"), bAny);
	return true;
}

// ---------------------------------------------------------------- one wave at a time

namespace EncTest
{
	struct FTwoWaves
	{
		FEnfRig R;
		AEnforcerEncounter* A = nullptr;
		AEnforcerEncounter* B = nullptr;
		FTwoWaves() : R(true, true) {}
		/** A: 3 saucers, 20000 cm ahead; B: 2 saucers, 60000 cm ahead (about 3.6 s of flight later). Runs until B has triggered. */
		bool Start()
		{
			if (!R.Valid()) { return false; }
			A = R7B::Place(R, 20000.f, R7B::MakeWave(3, 0));
			B = R7B::Place(R, 60000.f, R7B::MakeWave(2, 0));
			return A && B && R7B::FlyIntoTrigger(R, A) && A->HasTriggered() && R7B::FlyIntoTrigger(R, B);
		}
	};
}

ENC_TEST(FEncWaits, "Test.Encounter.OneAtATime.ASecondTriggerWaitsFiveSecondsThenSpawnsAnyway")
bool FEncWaits::RunTest(const FString&)
{
	FTwoWaves T;
	if (!TestTrue(TEXT("Both triggered (set up)"), T.Start())) { return false; }
	T.R.Run(Frame * 2.f);
	TestEqual(TEXT("A is running with its three ships"), T.R.H->GetEnforcers().Num(), 3);
	TestEqual(TEXT("B is pending"), T.R.H->GetWavesPending(), 1);
	TestEqual(TEXT("one wave has started"), T.R.H->GetWavesStarted(), 1);
	T.R.Run(3.8f);
	TestEqual(TEXT("B still waits 3.8 s after its trigger"), T.R.H->GetWavesPending(), 1);
	TestEqual(TEXT("with no new ship"), T.R.H->GetEnforcers().Num(), 3);
	T.R.Run(1.5f);
	TestEqual(TEXT("5.3 s after its trigger B has started anyway"), T.R.H->GetWavesStarted(), 2);
	TestEqual(TEXT("nothing is pending"), T.R.H->GetWavesPending(), 0);
	TestEqual(TEXT("and its two ships joined A's three"), T.R.H->GetEnforcers().Num(), 5);
	return true;
}

ENC_TEST(FEncWaitTunable, "Test.Encounter.OneAtATime.TheWaitIsATunable")
bool FEncWaitTunable::RunTest(const FString&)
{
	FTwoWaves T;
	if (!TestTrue(TEXT("Rig"), T.R.Valid())) { return false; }
	T.R.H->EncounterWaitMaxSec = 1.f;
	if (!TestTrue(TEXT("Both triggered (set up)"), T.Start())) { return false; }
	T.R.Run(0.5f);
	TestEqual(TEXT("B waits at 0.5 s"), T.R.H->GetWavesPending(), 1);
	T.R.Run(1.f);
	TestEqual(TEXT("B started by 1.5 s"), T.R.H->GetWavesStarted(), 2);
	return true;
}

ENC_TEST(FEncWaitEnds, "Test.Encounter.OneAtATime.TheWaitingWaveStartsAsSoonAsTheRunningOneEnds")
bool FEncWaitEnds::RunTest(const FString&)
{
	FTwoWaves T;
	if (!TestTrue(TEXT("Both triggered (set up)"), T.Start())) { return false; }
	T.R.Run(1.f);
	TestEqual(TEXT("B pending after 1 s (set up)"), T.R.H->GetWavesPending(), 1);
	KillAll(T.R);   // A is wiped out
	T.R.Run(1.2f);
	TestEqual(TEXT("B started within 1.2 s of A ending"), T.R.H->GetWavesStarted(), 2);
	TestEqual(TEXT("nothing pending"), T.R.H->GetWavesPending(), 0);
	TestEqual(TEXT("only B's two ships are out"), T.R.H->GetEnforcers().Num(), 2);
	TestTrue(TEXT("and B is the active wave"), T.R.H->IsWaveActive() && T.R.H->GetWaveElapsedSec() < 1.5f);
	return true;
}

ENC_TEST(FEncNoWaitWhenFree, "Test.Encounter.OneAtATime.ATriggerThatFindsNoWaveRunningStartsAtOnce")
bool FEncNoWaitWhenFree::RunTest(const FString&)
{
	FTwoWaves T;
	if (!T.R.Valid()) { return false; }
	T.A = R7B::Place(T.R, 20000.f, R7B::MakeWave(3, 0));
	T.B = R7B::Place(T.R, 60000.f, R7B::MakeWave(2, 0));
	if (!TestTrue(TEXT("A triggered (set up)"), T.A && R7B::FlyIntoTrigger(T.R, T.A))) { return false; }
	T.R.Run(0.3f);
	KillAll(T.R);
	T.R.Run(0.5f);
	TestFalse(TEXT("A is over (set up)"), T.R.H->IsWaveActive());
	if (!TestTrue(TEXT("B triggers"), R7B::FlyIntoTrigger(T.R, T.B))) { return false; }
	T.R.Run(Frame * 2.f);
	TestEqual(TEXT("B started on its trigger"), T.R.H->GetWavesStarted(), 2);
	TestEqual(TEXT("with its two ships"), T.R.H->GetEnforcers().Num(), 2);
	TestEqual(TEXT("nothing pending"), T.R.H->GetWavesPending(), 0);
	return true;
}

// ---------------------------------------------------------------- the speed bonus

namespace EncTest
{
	/** The ship boosts for 3 s, then triggers a (2 saucers) wave; returns the saucers that came, or -1 when the set-up failed. */
	inline int32 SaucersAtSpeed(FAutomationTestBase& Test, bool bBoost, float Factor, int32 BonusSaucers)
	{
		FEnfRig R;
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return -1; }
		R.H->EncounterSpeedBonusFactor = Factor;
		R.H->EncounterSpeedBonusSaucers = BonusSaucers;
		if (bBoost) { R7B::HoldBoost(R, 3.f); }
		const float Speed = R.P->GetFlightModel().GetSpeed();
		if (bBoost) { Test.TestTrue(FString::Printf(TEXT("The ship is boosting (set up): %.0f cm/s"), Speed), Speed >= 1.3f * R.P->TopSpeed); }
		AEnforcerEncounter* E = R7B::Place(R, 6000.f, R7B::MakeWave(2, 0));
		if (!E || !R7B::FlyIntoTrigger(R, E, 5.f)) { return -1; }
		R.Run(Frame * 2.f);
		const int32 Saucers = CountOf(R, EEnforcerKind::Patrol);
		Test.TestEqual(TEXT("No Cruisers were added"), CountOf(R, EEnforcerKind::Cruiser), 0);
		return Saucers;
	}
}

ENC_TEST(FEncBonusCruise, "Test.Encounter.SpeedBonus.NoExtraSaucerAtCruise")
bool FEncBonusCruise::RunTest(const FString&)
{
	TestEqual(TEXT("At cruise the wave is its two saucers"), SaucersAtSpeed(*this, false, 1.2f, 1), 2);
	return true;
}

ENC_TEST(FEncBonusFast, "Test.Encounter.SpeedBonus.OneExtraSaucerFromOnePointTwoTimesCruise")
bool FEncBonusFast::RunTest(const FString&)
{
	TestEqual(TEXT("At boost speed (1.5 x cruise) there are three"), SaucersAtSpeed(*this, true, 1.2f, 1), 3);
	return true;
}

ENC_TEST(FEncBonusTunables, "Test.Encounter.SpeedBonus.TheCountAndTheThresholdAreTunables")
bool FEncBonusTunables::RunTest(const FString&)
{
	TestEqual(TEXT("Two bonus saucers at boost speed"), SaucersAtSpeed(*this, true, 1.2f, 2), 4);
	TestEqual(TEXT("A threshold of 2 x cruise is not reached by a boost"), SaucersAtSpeed(*this, true, 2.0f, 1), 2);
	return true;
}

// ---------------------------------------------------------------- the entry styles

ENC_TEST(FEncStakeout, "Test.Encounter.Entry.StakeoutSaucersWaitOnTheWallOnTheSideWithTheirLightsOnThenLaunchAndSlotIn")
bool FEncStakeout::RunTest(const FString&)
{
	for (const EEncounterSide Side : { EEncounterSide::Right, EEncounterSide::Left })
	{
		FEnfRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!Spawned(*this, R, R7B::MakeWave(3, 0, EEncounterEntry::Stakeout, Side), 3)) { return false; }
		const float Sign = SideSign(Side);
		const float TR = TubeR(R);
		for (const AEnforcerShip* S : R.H->GetEnforcers())
		{
			TestEqual(TEXT("A saucer"), static_cast<int32>(S->GetKind()), static_cast<int32>(EEnforcerKind::Patrol));
			TestTrue(TEXT("Parked"), S->IsParked());
			TestTrue(TEXT("Lights on (the tell)"), S->IsLightsOn());
			TestTrue(FString::Printf(TEXT("On the wall (radial %.0f of %.0f)"), R7B::RadialOf(R, S), TR), R7B::RadialOf(R, S) >= 0.6f * TR);
			TestTrue(FString::Printf(TEXT("On the %s side (Right %.0f)"), Sign > 0.f ? TEXT("right") : TEXT("left"), R7B::RightOf(R, S)), R7B::RightOf(R, S) * Sign >= 0.3f * TR);
			const float Ahead = R.AheadOf(S);
			TestTrue(FString::Printf(TEXT("Beside or just ahead of the ship (%.0f cm)"), Ahead), Ahead > -3000.f && Ahead < 15000.f);
		}
		R.Run(0.5f);
		for (const AEnforcerShip* S : R.H->GetEnforcers()) { TestTrue(TEXT("Still parked with the lights on half a second later"), S->IsParked() && S->IsLightsOn()); }
		R.Run(R.H->StakeoutTellSec + 0.3f);
		for (const AEnforcerShip* S : R.H->GetEnforcers()) { TestFalse(TEXT("Launched after the 1 s tell"), S->IsParked()); }
		TestTrue(TEXT("They slot in on station within 8 s of the launch"), R.WaitOnStation(3, 8.f));
		for (const AEnforcerShip* S : R.H->GetEnforcers())
		{
			TestTrue(TEXT("Ahead in the station band"), R.AheadOf(S) >= R.H->StationAheadMinCm - R.H->StationToleranceCm && R.AheadOf(S) <= R.H->StationAheadMaxCm + R.H->StationToleranceCm);
		}
	}
	return true;
}

ENC_TEST(FEncStakeoutTell, "Test.Encounter.Entry.TheStakeoutTellIsATunable")
bool FEncStakeoutTell::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->StakeoutTellSec = 2.5f;
	if (!Spawned(*this, R, R7B::MakeWave(2, 0, EEncounterEntry::Stakeout), 2)) { return false; }
	R.Run(2.f);
	for (const AEnforcerShip* S : R.H->GetEnforcers()) { TestTrue(TEXT("Still parked at 2 s with a 2.5 s tell"), S->IsParked()); }
	R.Run(1.f);
	for (const AEnforcerShip* S : R.H->GetEnforcers()) { TestFalse(TEXT("Launched by 3 s"), S->IsParked()); }
	return true;
}

ENC_TEST(FEncStation, "Test.Encounter.Entry.PoliceStationSquadComesOffTheWallAheadOnTheSideWithTheCruiserFirst")
bool FEncStation::RunTest(const FString&)
{
	for (const EEncounterSide Side : { EEncounterSide::Right, EEncounterSide::Left })
	{
		FEnfRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!Spawned(*this, R, R7B::MakeWave(2, 1, EEncounterEntry::Station, Side), 3)) { return false; }
		const float Sign = SideSign(Side);
		const float TR = TubeR(R);
		TestTrue(TEXT("The first ship out is the Cruiser"), R.H->GetEnforcers()[0]->GetKind() == EEnforcerKind::Cruiser);
		for (const AEnforcerShip* S : R.H->GetEnforcers())
		{
			TestTrue(FString::Printf(TEXT("On the wall (radial %.0f of %.0f)"), R7B::RadialOf(R, S), TR), R7B::RadialOf(R, S) >= 0.6f * TR);
			TestTrue(TEXT("On the side"), R7B::RightOf(R, S) * Sign > 0.f);
			TestTrue(FString::Printf(TEXT("Well ahead (%.0f cm)"), R.AheadOf(S)), R.AheadOf(S) >= 10000.f);
			TestFalse(TEXT("They pull out at once: not parked"), S->IsParked());
		}
		TestTrue(TEXT("The squad is on station within 10 s"), R.WaitOnStation(3, 10.f));
	}
	return true;
}

ENC_TEST(FEncOnRamp, "Test.Encounter.Entry.OnRampPatrolJoinsFromTheSideBesideTheShipThenMovesAhead")
bool FEncOnRamp::RunTest(const FString&)
{
	for (const EEncounterSide Side : { EEncounterSide::Right, EEncounterSide::Left })
	{
		FEnfRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!Spawned(*this, R, R7B::MakeWave(2, 0, EEncounterEntry::OnRamp, Side), 2)) { return false; }
		const float Sign = SideSign(Side);
		const float TR = TubeR(R);
		for (const AEnforcerShip* S : R.H->GetEnforcers())
		{
			TestTrue(FString::Printf(TEXT("Beside the ship (%.0f cm ahead)"), R.AheadOf(S)), FMath::Abs(R.AheadOf(S)) <= 4000.f);
			TestTrue(FString::Printf(TEXT("Near the wall, where the side tube joins (radial %.0f of %.0f)"), R7B::RadialOf(R, S), TR), R7B::RadialOf(R, S) >= 0.5f * TR);
			TestTrue(TEXT("On the side"), R7B::RightOf(R, S) * Sign > 0.f);
			TestTrue(TEXT("Not on top of the ship"), FVector::Dist(S->GetActorLocation(), R.P->GetActorLocation()) > S->GetCollisionRadius() + R.P->GetShipRadius());
		}
		TestTrue(TEXT("They merge and take station ahead within 10 s"), R.WaitOnStation(2, 10.f));
		TestEqual(TEXT("without a collision (no hull lost)"), R.P->GetHull(), R.P->GetMaxHull());
	}
	return true;
}

ENC_TEST(FEncRoadblock, "Test.Encounter.Entry.RoadblockCruisersSitAcrossTheLanesFarAheadWithAGapAndStayPut")
bool FEncRoadblock::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!Spawned(*this, R, R7B::MakeWave(2, 2, EEncounterEntry::Roadblock, EEncounterSide::Right), 4)) { return false; }
	TArray<const AEnforcerShip*> Cruisers;
	for (const AEnforcerShip* S : R.H->GetEnforcers()) { if (S->GetKind() == EEnforcerKind::Cruiser) { Cruisers.Add(S); } }
	if (!TestEqual(TEXT("Two Cruisers"), Cruisers.Num(), 2)) { return false; }
	const float TR = TubeR(R);
	TArray<float> Dist0;
	for (const AEnforcerShip* C : Cruisers)
	{
		TestTrue(FString::Printf(TEXT("Created RoadblockAheadCm ahead (%.0f)"), R.AheadOf(C)), FMath::Abs(R.AheadOf(C) - R.H->RoadblockAheadCm) <= 3500.f);
		TestTrue(TEXT("Parked"), C->IsParked());
		TestFalse(TEXT("Not on station"), C->IsOnStation());
		TestTrue(TEXT("Inside the tube"), R.T->IsInside(C->GetActorLocation(), C->GetCollisionRadius()));
		Dist0.Add(R.DistOf(C));
	}
	// A gap: the two Cruisers do not overlap and a ship can pass between them or beside them.
	const float RA = R7B::RightOf(R, Cruisers[0]), RB = R7B::RightOf(R, Cruisers[1]);
	const float Lo = FMath::Min(RA, RB), Hi = FMath::Max(RA, RB);
	const float Between = (Hi - Lo) - 2.f * AEnforcerShip::CruiserRadiusCm;
	const float Left = (Lo - AEnforcerShip::CruiserRadiusCm) - (-TR);
	const float Right = TR - (Hi + AEnforcerShip::CruiserRadiusCm);
	const float Corridor = FMath::Max3(Between, Left, Right);
	TestTrue(FString::Printf(TEXT("They sit across the lanes (%.0f cm apart)"), Hi - Lo), Hi - Lo >= 2500.f);
	TestTrue(FString::Printf(TEXT("and leave a free corridor at least 3 ship radii wide (%.0f cm)"), Corridor), Corridor >= 3.f * R.P->GetShipRadius());
	// No beam while the ship is farther than the charge range; none of them has moved with the ship.
	R.Run(0.4f);
	for (int32 i = 0; i < Cruisers.Num(); ++i)
	{
		TestTrue(FString::Printf(TEXT("Cruiser %d is stationary along the tunnel (%.0f cm drift)"), i, R.DistOf(Cruisers[i]) - Dist0[i]), FMath::Abs(R.DistOf(Cruisers[i]) - Dist0[i]) < 150.f);
		TestTrue(FString::Printf(TEXT("The ship is farther than the charge range (%.0f)"), R.AheadOf(Cruisers[i])), R.AheadOf(Cruisers[i]) > R.H->RoadblockChargeRangeCm);
	}
	TestFalse(TEXT("No charge while the ship is out of range"), R.H->IsBeamCharging());
	// ... and the charge starts as the ship approaches, with the Cruiser still parked at the block.
	if (!TestTrue(TEXT("A charge starts as the ship approaches"), R.WaitForCharge(6.f))) { return false; }
	const AEnforcerShip* Charging = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging Cruiser"), Charging)) { return false; }
	TestTrue(TEXT("It is one of the block"), Cruisers.Contains(Charging));
	TestFalse(TEXT("It is not on station: it charges from where it is parked"), Charging->IsOnStation());
	TestTrue(FString::Printf(TEXT("The ship was within the charge range (%.0f of %.0f)"), R.AheadOf(Charging), R.H->RoadblockChargeRangeCm), R.AheadOf(Charging) <= R.H->RoadblockChargeRangeCm + 1200.f && R.AheadOf(Charging) > 12000.f);
	TestTrue(FString::Printf(TEXT("A full charge (%.2f)"), R.H->GetBeamChargeRemainingSec()), R.H->GetBeamChargeRemainingSec() >= R.H->BeamChargeSec - 0.3f);
	return true;
}

// ---------------------------------------------------------------- the Cheddar Reach Run

namespace EncTest
{
	const TCHAR* const T2Path = TEXT("/Game/Maps/T2_TunnelGreybox");

	inline UWorld* LoadT2(FAutomationTestBase& T)
	{
		if (!T.TestTrue(TEXT("Map /Game/Maps/T2_TunnelGreybox exists"), FPackageName::DoesPackageExist(T2Path))) { return nullptr; }
		if (!T.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(T2Path, false, false))) { return nullptr; }
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		T.TestNotNull(TEXT("Editor world"), World);
		return World;
	}
}

ENC_TEST(FEncMap, "Test.Encounter.Map.TheCheddarReachRunHasFourEncountersAtTwentyFortySixtyAndEightyPercentWithTheSpecWaves")
bool FEncMap::RunTest(const FString&)
{
	UWorld* World = LoadT2(*this);
	if (!World) { return false; }
	ATunnelTrack* T = nullptr;
	TArray<AEnforcerEncounter*> Es;
	for (TActorIterator<ATunnelTrack> It(World); It; ++It) { T = *It; break; }
	for (TActorIterator<AEnforcerEncounter> It(World); It; ++It) { Es.Add(*It); }
	if (!TestNotNull(TEXT("The track"), T)) { return false; }
	if (!TestEqual(TEXT("Exactly four encounters"), Es.Num(), 4)) { return false; }
	Es.Sort([](const AEnforcerEncounter* A, const AEnforcerEncounter* B) { return A->DistanceCm < B->DistanceCm; });
	const float Len = T->GetLengthCm();
	struct FRow { float Frac; EEncounterEntry Entry; int32 Saucers; int32 Cruisers; const TCHAR* Name; };
	const FRow Rows[4] = {
		{ 0.20f, EEncounterEntry::Stakeout,  2, 0, TEXT("20% stakeout") },
		{ 0.40f, EEncounterEntry::Station,   3, 1, TEXT("40% police station") },
		{ 0.60f, EEncounterEntry::OnRamp,    2, 1, TEXT("60% on-ramp") },
		{ 0.80f, EEncounterEntry::Roadblock, 2, 2, TEXT("80% roadblock") } };
	const UEnforcerComponent* C = GetDefault<UEnforcerComponent>();
	for (int32 i = 0; i < 4; ++i)
	{
		const AEnforcerEncounter* E = Es[i];
		const float Frac = E->DistanceCm / Len;
		TestTrue(FString::Printf(TEXT("%s: at %.1f%% of the tunnel"), Rows[i].Name, Frac * 100.f), FMath::Abs(Frac - Rows[i].Frac) <= 0.05f);
		TestTrue(FString::Printf(TEXT("%s: the entry style"), Rows[i].Name), E->Wave.Entry == Rows[i].Entry);
		TestEqual(FString::Printf(TEXT("%s: saucers"), Rows[i].Name), E->Wave.Saucers, Rows[i].Saucers);
		TestEqual(FString::Printf(TEXT("%s: cruisers"), Rows[i].Name), E->Wave.Cruisers, Rows[i].Cruisers);
		TestTrue(FString::Printf(TEXT("%s: not in the first 10 s of flight (%.0f cm)"), Rows[i].Name, E->DistanceCm), E->DistanceCm >= 10.f * 11000.f);
		TestTrue(FString::Printf(TEXT("%s: the last 150 m stay clear"), Rows[i].Name), E->DistanceCm <= Len - 15000.f);
		if (E->Wave.Entry == EEncounterEntry::Roadblock)
		{
			TestTrue(TEXT("The roadblock's ships also lie before the last 150 m"), E->DistanceCm + C->RoadblockAheadCm <= Len - 15000.f);
		}
		if (i > 0) { TestTrue(TEXT("Spaced so one wave can end before the next"), E->DistanceCm - Es[i - 1]->DistanceCm >= 0.15f * Len); }
	}
	return true;
}
