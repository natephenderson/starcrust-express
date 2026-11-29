// T-092 (code task T-093): heat is removed (spec work/T-069/m2_round7_spec.md section 3, Design Doc: Enforcers and encounters). No heat component, heat HUD, heat-driven spawns, CbHeat or heat penalties; CbHurt
// stays. Old heat tests (Test.Heat.*, the heat-driven Test.Enforcer.Chase / Damage / Tractor / Despawn tests) were retired with HeatEnforcerTests.cpp; their still-valid rules are in EnforcerBasicsTests.cpp.
// The removed API is probed at compile time (a member that is still there fails the build of this file's checks) and by reading the source files. API and rules: Round7BHelpers.h.

#include "Round7BHelpers.h"
#include "Misc/FileHelper.h"

using namespace EnfTest;

#define HEAT_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define HEAT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, HEAT_FLAGS)

HEAT_TEST(FHrFiles, "Test.Heat.Removed.TheHeatComponentFilesAreGoneAndTheEnforcerComponentExists")
bool FHrFiles::RunTest(const FString&)
{
	TestFalse(TEXT("HeatComponent.h is gone"), R7B::SourceFileExists(TEXT("HeatComponent.h")));
	TestFalse(TEXT("HeatComponent.cpp is gone"), R7B::SourceFileExists(TEXT("HeatComponent.cpp")));
	TestTrue(TEXT("EnforcerComponent.h exists"), R7B::SourceFileExists(TEXT("EnforcerComponent.h")));
	TestTrue(TEXT("EnforcerEncounter.h exists"), R7B::SourceFileExists(TEXT("EnforcerEncounter.h")));
	return true;
}

HEAT_TEST(FHrApi, "Test.Heat.Removed.NoHeatEvadeOrCaptureApiIsLeftOnThePawnTheComponentTheHudOrTheOutcome")
bool FHrApi::RunTest(const FString&)
{
	TestFalse(TEXT("Pawn: no HeatComp"), R7B::THasHeatComp<ACrustBucketPawn>::value);
	TestFalse(TEXT("Pawn: no EvadeWindowSec"), R7B::THasEvadeWindow<ACrustBucketPawn>::value);
	TestFalse(TEXT("Pawn: no IsEvading"), R7B::THasIsEvading<ACrustBucketPawn>::value);
	TestFalse(TEXT("Pawn: no OpenEvadeWindow"), R7B::THasOpenEvade<ACrustBucketPawn>::value);
	TestFalse(TEXT("Component: no MaxHeat"), R7B::THasMaxHeat<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no OffenceHeat"), R7B::THasOffenceHeat<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no EnforcerKillHeat"), R7B::THasEnforcerKillHeat<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no EnforcerHitHeat"), R7B::THasEnforcerHitHeat<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no DecayDelaySec"), R7B::THasDecayDelay<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no ChaserCount (waves come from encounters)"), R7B::THasChaserCount<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no ArrivalDelaySec"), R7B::THasArrivalDelay<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no GetHeat"), R7B::THasGetHeat<UEnforcerComponent>::value);
	TestFalse(TEXT("Component: no AddHeat"), R7B::THasAddHeat<UEnforcerComponent>::value);
	TestFalse(TEXT("Outcome: no HeatPeak"), R7B::THasHeatPeak<FTunnelRunOutcome>::value);
	TestFalse(TEXT("HUD data: no HeatValue"), R7B::THasHudHeatValue<FCrustBucketHudData>::value);
	TestFalse(TEXT("HUD data: no HeatStars"), R7B::THasHudHeatStars<FCrustBucketHudData>::value);
	TestFalse(TEXT("HUD data: no HeatLabel"), R7B::THasHudHeatLabel<FCrustBucketHudData>::value);
	TestFalse(TEXT("HUD data: no HeatStageText"), R7B::THasHudHeatStage<FCrustBucketHudData>::value);
	return true;
}

HEAT_TEST(FHrExec, "Test.Heat.Removed.CbHeatIsGoneAndCbHurtStays")
bool FHrExec::RunTest(const FString&)
{
	const UClass* C = ACrustBucketPawn::StaticClass();
	TestTrue(TEXT("CbHeat is not a function of the pawn"), C->FindFunctionByName(TEXT("CbHeat")) == nullptr);
	TestTrue(TEXT("CbHurt is still there"), C->FindFunctionByName(TEXT("CbHurt")) != nullptr);
	TestTrue(TEXT("CbAuto is still there"), C->FindFunctionByName(TEXT("CbAuto")) != nullptr);
	return true;
}

HEAT_TEST(FHrSource, "Test.Heat.Removed.TheSourceNoLongerMentionsHeatComponentsAndNothingRaisesACaptureFail")
bool FHrSource::RunTest(const FString&)
{
	for (const TCHAR* File : { TEXT("CrustBucketPawn.h"), TEXT("CrustBucketPawn.cpp"), TEXT("CrustBucketHUD.h"), TEXT("CrustBucketHUD.cpp"), TEXT("TunnelTrack.cpp"), TEXT("EnforcerShip.cpp"), TEXT("EnforcerShip.h"),
		TEXT("EnforcerComponent.h"), TEXT("EnforcerComponent.cpp"), TEXT("StyleDriveComponent.cpp"), TEXT("TrafficObject.cpp"), TEXT("RunScoring.cpp") })
	{
		FString Src;
		if (!TestTrue(FString::Printf(TEXT("%s loads"), File), R7B::LoadSource(File, Src))) { continue; }
		TestFalse(FString::Printf(TEXT("%s: no UHeatComponent"), File), Src.Contains(TEXT("UHeatComponent")));
		TestFalse(FString::Printf(TEXT("%s: no HeatComp"), File), Src.Contains(TEXT("HeatComp")));
		TestFalse(FString::Printf(TEXT("%s: no CbHeat"), File), Src.Contains(TEXT("CbHeat")));
		TestFalse(FString::Printf(TEXT("%s: nothing fails a run as Captured"), File), Src.Contains(TEXT("FailRun(ERunFailReason::Captured")));
	}
	return true;
}

HEAT_TEST(FHrNoSpawns, "Test.Heat.Removed.NothingSpawnsEnforcersByItselfNotKillsNotRamsNotTime")
bool FHrNoSpawns::RunTest(const FString&)
{
	FEnfRig R(false, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	// Civilian and cargo ships used to raise heat, and heat brought Enforcers. Shoot some, ram one: nothing comes.
	ATrafficObject* A = R.W.Spawn<ATrafficObject>();
	ATrafficObject* B = R.W.Spawn<ATrafficObject>();
	if (!TestTrue(TEXT("Two ships"), A && B)) { return false; }
	A->InitOnTrack(R.T, ETrafficType::Civilian, ETunnelLane::Centre, R.Dist() + 12000.f, R.Speed);
	B->InitOnTrack(R.T, ETrafficType::Cargo, ETunnelLane::Centre, R.Dist() + 30000.f, 0.f);
	TestTrue(TEXT("Both killed"), R7A::Kill(A) && R7A::Kill(B));
	ATrafficObject* C = R.W.Spawn<ATrafficObject>();
	if (C) { C->InitOnTrack(R.T, ETrafficType::Civilian, ETunnelLane::Centre, R.Dist() + 20000.f, 0.f); }
	R.Run(30.f);
	TestEqual(TEXT("No Enforcer in 30 s of killing and ramming civilians"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("No wave"), R.H->GetWavesStarted(), 0);
	TestFalse(TEXT("No beam, no lockdown"), R.H->IsBeamCharging() || R.H->IsLockedDown());
	return true;
}

HEAT_TEST(FHrScore, "Test.Heat.Removed.KillingAndRammingNeverChangesTheScoreInputsApartFromTheHull")
bool FHrScore::RunTest(const FString&)
{
	FEnfRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* A = R.W.Spawn<ATrafficObject>();
	if (!TestNotNull(TEXT("A civilian ship"), A)) { return false; }
	A->InitOnTrack(R.T, ETrafficType::Civilian, ETunnelLane::Centre, R.Dist() + 15000.f, 0.f);
	TestTrue(TEXT("Killed"), R7A::Kill(A));
	R.Run(2.f);
	TestEqual(TEXT("Pizza condition untouched by a kill (no penalty)"), R.P->GetPizzaCondition(), 1.f);
	TestEqual(TEXT("No hull lost"), R.P->GetHullDamageTaken(), 0.f);
	return true;
}

HEAT_TEST(FHrPawnComponent, "Test.Heat.Removed.ThePawnOwnsAnEnforcerComponentThatResetsOnRetry")
bool FHrPawnComponent::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig (the pawn has an EnforcerComp)"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol);
	if (!TestNotNull(TEXT("A saucer"), E)) { return false; }
	TestEqual(TEXT("One Enforcer"), R.H->GetEnforcers().Num(), 1);
	R.T->RestartRun();
	TestEqual(TEXT("RestartRun removes it at once"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("The kill pop timer is back to never"), R.H->GetSecondsSinceEnforcerDown() > 1.0e5f, true);
	return true;
}
