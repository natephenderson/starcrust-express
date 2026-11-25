// T-071 (code task T-072): M2 round 2, section 3 "Boost gates" (work/T-069/m2_round2_spec.md). Nate: "Boost gates are too large and easy to chain together."
// Written before the code exists. Layout (offset lanes, spacing of 2 to 3 s at boost speed) is level authoring for T-077 and is NOT tested here; this file covers the gate
// actor and its tunables only.
//
//   ABoostGate::RadiusCm        900 (about 18 m across, was the ring's 2000 = 40 m). The constructor of ABoostGate sets it, so APepperoniRing (the M1 ring) keeps 2000.
//   Extra Crispy from a gate:   the hold gained drops from 2.5 s to 1.5 s: FShipFlightModel::RingHoldSec (NEW, 1.5), and a gate flown while Extra Crispy is already
//                               running adds RingHoldExtendSec (was 2.5, now 1.5; capped at ExtraCrispyMaxHoldSec 6 as before). The pawn mirrors both as UPROPERTYs
//                               copied into the model at BeginPlay. The hold you get from BOOSTING (ExtraCrispyHoldSec) stays 2.5 s.
//   Unchanged: +10 percent boost meter per gate, +15 style charge, 10 s respawn, either-direction crossing, the placement API (InitOnTrack, lanes, offsets).
//   Not tested: how the smaller opening feels, the marker look and size (the greybox ring scales with RadiusCm), whether a chain is steerable.

#include "Misc/AutomationTest.h"
#include "BoostGate.h"
#include "PepperoniRing.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define GATE_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define GATE_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, GATE_FLAGS)

namespace GateT
{
	// The ship starts at the origin at cruise (11000 cm/s, hands off), so a gate 11000 cm down +X is crossed at about 1.0 s.
	constexpr float GateX = 11000.f;

	// Flies past a gate at (GateX, Y, Z) and reports whether it was collected (and whether the pawn went Extra Crispy).
	struct FPass { bool bCollected = false; bool bExtraCrispy = false; };

	inline FPass FlyPast(float Y, float Z)
	{
		FPass R;
		FQaTestWorld W;
		if (!W.IsReady()) { return R; }
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
		ABoostGate* G = W.Spawn<ABoostGate>(FVector(GateX, Y, Z));
		if (!P || !G) { return R; }
		FlightTest::Fly(P);
		W.Tick(1.6f);
		R.bCollected = G->IsCollected();
		R.bExtraCrispy = P->IsExtraCrispy();
		return R;
	}
}
using namespace GateT;

GATE_TEST(FBoostGateDefaults, "Test.BoostGate.Defaults.TheOpeningIsAboutEighteenMetresAcrossNotForty")
bool FBoostGateDefaults::RunTest(const FString&)
{
	const ABoostGate* G = GetDefault<ABoostGate>();
	TestNearlyEqual(TEXT("Gate RadiusCm: 900 (18 m across)"), G->RadiusCm, 900.f, 100.f);
	TestTrue(FString::Printf(TEXT("Less than half the old 40 m opening (%f cm across)"), G->RadiusCm * 2.f), G->RadiusCm * 2.f < 2000.f);
	TestEqual(TEXT("The M1 Pepperoni Ring keeps its 40 m opening"), GetDefault<APepperoniRing>()->RadiusCm, 2000.f);
	TestEqual(TEXT("Respawn is still 10 s"), G->RespawnSec, 10.f);
	return true;
}

GATE_TEST(FBoostGatePlacedOnATrack, "Test.BoostGate.Defaults.AGatePlacedOnATrackAndOneSpawnedFromPlacementsKeepTheSmallOpening")
bool FBoostGatePlacedOnATrack::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TArray<FVector> Pts;
	for (int32 i = 0; i <= 10; ++i) { Pts.Add(FVector(20000.0 * i, 0, 0)); }
	T->BuildFromPoints(Pts, 6000.f);
	ABoostGate* G = W.Spawn<ABoostGate>();
	if (!TestNotNull(TEXT("Gate"), G)) { return false; }
	G->InitOnTrack(T, ETunnelLane::Top, 50000.f, FVector2D(300.f, 0.f));
	TestNearlyEqual(TEXT("Placed gate keeps RadiusCm 900"), G->RadiusCm, 900.f, 100.f);
	FTunnelGatePlacement Gp;
	Gp.DistanceCm = 80000.f;
	Gp.Lane = ETunnelLane::Left;
	T->GatePlacements = { Gp };
	T->SpawnPlacements();
	if (!TestEqual(TEXT("One gate spawned"), T->GetSpawnedGates().Num(), 1)) { return false; }
	TestNearlyEqual(TEXT("Spawned gate RadiusCm 900"), T->GetSpawnedGates()[0]->RadiusCm, 900.f, 100.f);
	return true;
}

// ---------------------------------------------------------------- which passes count

GATE_TEST(FBoostGateCentre, "Test.BoostGate.Pass.ThroughTheMiddleStillCounts")
bool FBoostGateCentre::RunTest(const FString&)
{
	const FPass R = FlyPast(0.f, 0.f);
	TestTrue(TEXT("Collected"), R.bCollected);
	TestTrue(TEXT("Extra Crispy (the hold is 1.5 s; the pass was 0.6 s ago)"), R.bExtraCrispy);
	return true;
}

GATE_TEST(FBoostGateInsideEdge, "Test.BoostGate.Pass.SixMetresOffCentreIsInsideTheOpening")
bool FBoostGateInsideEdge::RunTest(const FString&)
{
	for (const FVector2D Off : { FVector2D(600, 0), FVector2D(-600, 0), FVector2D(0, 600), FVector2D(0, -600), FVector2D(420, 420) })
	{
		const FPass R = FlyPast(Off.X, Off.Y);
		TestTrue(FString::Printf(TEXT("Offset (%g, %g) cm is collected"), Off.X, Off.Y), R.bCollected);
	}
	return true;
}

GATE_TEST(FBoostGateOutsideNewEdge, "Test.BoostGate.Pass.ThirteenMetresOffCentreMissesNowThoughItUsedToCount")
bool FBoostGateOutsideNewEdge::RunTest(const FString&)
{
	// 13 m off the middle is inside the old 20 m radius but outside the new 9 m one.
	for (const FVector2D Off : { FVector2D(1300, 0), FVector2D(-1300, 0), FVector2D(0, 1300), FVector2D(0, -1300), FVector2D(1000, 1000) })
	{
		const FPass R = FlyPast(Off.X, Off.Y);
		TestFalse(FString::Printf(TEXT("Offset (%g, %g) cm is NOT collected"), Off.X, Off.Y), R.bCollected);
		TestFalse(FString::Printf(TEXT("Offset (%g, %g) cm: no Extra Crispy"), Off.X, Off.Y), R.bExtraCrispy);
	}
	return true;
}

GATE_TEST(FBoostGateOldRingStillWide, "Test.BoostGate.Pass.TheOldPepperoniRingStillTakesA13MetreOffset")
bool FBoostGateOldRingStillWide::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	APepperoniRing* R = W.Spawn<APepperoniRing>(FVector(GateX, 1300, 0));
	if (!TestTrue(TEXT("Spawned"), P && R)) { return false; }
	FlightTest::Fly(P);
	W.Tick(1.6f);
	TestTrue(TEXT("The M1 ring (20 m radius) is collected 13 m off centre"), R->IsCollected());
	return true;
}

// ---------------------------------------------------------------- the hold

GATE_TEST(FBoostGateHold, "Test.BoostGate.Hold.AGateGivesOnePointFiveSecondsOfExtraCrispy")
bool FBoostGateHold::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	ABoostGate* G = W.Spawn<ABoostGate>(FVector(GateX, 0, 0));
	if (!TestTrue(TEXT("Spawned"), P && G)) { return false; }
	FlightTest::Fly(P);
	for (int32 i = 0; i < 120 && !G->IsCollected(); ++i) { W.Tick(1.f / 60.f); }
	if (!TestTrue(TEXT("Flew through"), G->IsCollected())) { return false; }
	TestTrue(TEXT("Extra Crispy"), P->IsExtraCrispy());
	const float Left = P->GetFlightModel().GetExtraCrispyTimeRemaining();
	TestTrue(FString::Printf(TEXT("Hold left is about 1.5 s, not 2.5 (%f)"), Left), Left > 1.3f && Left <= 1.5f + 0.001f);
	W.Tick(0.55f);   // T-078: the speed eases up to boost speed over 0.5 s after the gate
	TestTrue(FString::Printf(TEXT("At boost speed after the ramp (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	W.Tick(0.65f);
	TestTrue(TEXT("Still holding 1.2 s later"), P->IsExtraCrispy());
	W.Tick(0.4f);
	TestFalse(TEXT("Over 1.6 s after the gate: the hold ended"), P->IsExtraCrispy());
	TestTrue(TEXT("Easing down"), P->GetFlightModel().IsCoolingDown());
	return true;
}

GATE_TEST(FBoostGateMeterBonus, "Test.BoostGate.Hold.AGateStillAddsTenPercentOfTheMeter")
bool FBoostGateMeterBonus::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	for (int32 Tap = 0; Tap < 8; ++Tap)   // eight short boosts, each under the Extra Crispy threshold, spend about 0.2 net
	{
		P->SetDebugInput(FlightTest::MakeInput(true));
		W.Tick(0.4f);
		P->SetDebugInput(FlightTest::MakeInput());
		W.Tick(0.5f);
	}
	TestFalse(TEXT("Set up: not Extra Crispy"), P->IsExtraCrispy());
	// A gate 1.1 s ahead of the ship now.
	ABoostGate* G = W.Spawn<ABoostGate>(P->GetActorLocation() + FVector(12000.0, 0, 0));
	if (!TestNotNull(TEXT("Gate"), G)) { return false; }
	for (int32 i = 0; i < 240 && P->GetActorLocation().X < G->GetActorLocation().X - 300.0; ++i) { W.Tick(1.f / 60.f); }
	const float Before = P->GetBoostFraction();
	TestTrue(FString::Printf(TEXT("Set up: meter well below full (%f)"), Before), Before < 0.9f);
	for (int32 i = 0; i < 60 && !G->IsCollected(); ++i) { W.Tick(1.f / 60.f); }
	if (!TestTrue(TEXT("Flew through"), G->IsCollected())) { return false; }
	TestNearlyEqual(TEXT("+0.10 for the gate"), P->GetBoostFraction() - Before, 0.10f, 0.02f);
	return true;
}

GATE_TEST(FBoostGateChainExtends, "Test.BoostGate.Hold.AnotherGateWhileExtraCrispyAddsOnePointFiveMore")
bool FBoostGateChainExtends::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	// One second apart at boost speed (16500 cm/s).
	ABoostGate* A = W.Spawn<ABoostGate>(FVector(GateX, 0, 0));
	ABoostGate* B = W.Spawn<ABoostGate>(FVector(GateX + 16500.f, 0, 0));
	if (!TestTrue(TEXT("Spawned"), P && A && B)) { return false; }
	FlightTest::Fly(P);
	for (int32 i = 0; i < 120 && !A->IsCollected(); ++i) { W.Tick(1.f / 60.f); }
	if (!TestTrue(TEXT("First gate"), A->IsCollected())) { return false; }
	TestFalse(TEXT("The first gate did not extend anything"), P->DidLastRingExtend());
	for (int32 i = 0; i < 180 && !B->IsCollected(); ++i) { W.Tick(1.f / 60.f); }
	if (!TestTrue(TEXT("Second gate, a second later"), B->IsCollected())) { return false; }
	TestTrue(TEXT("It landed while Extra Crispy was running, so it extended"), P->DidLastRingExtend());
	const float Left = P->GetFlightModel().GetExtraCrispyTimeRemaining();
	TestTrue(FString::Printf(TEXT("About 0.5 + 1.5 = 2.0 s left (%f), not 0.5 + 2.5 = 3.0"), Left), Left > 1.75f && Left < 2.05f);
	return true;
}

GATE_TEST(FBoostGateMissedChain, "Test.BoostGate.Hold.MissingTheSecondGateLetsTheHoldRunOut")
bool FBoostGateMissedChain::RunTest(const FString&)
{
	// The point of the smaller gates: a chain that needs steering. A second gate 13 m off the line is missed, and the Extra Crispy ends 1.5 s after the first.
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	ABoostGate* A = W.Spawn<ABoostGate>(FVector(GateX, 0, 0));
	ABoostGate* B = W.Spawn<ABoostGate>(FVector(GateX + 16500.f, 1300, 0));
	if (!TestTrue(TEXT("Spawned"), P && A && B)) { return false; }
	FlightTest::Fly(P);
	W.Tick(1.f + 0.1f + 1.6f);   // through the first at 1.0 s, then 1.6 s on
	TestTrue(TEXT("First collected"), A->IsCollected());
	TestFalse(TEXT("Second missed"), B->IsCollected());
	TestFalse(TEXT("The Extra Crispy ran out"), P->IsExtraCrispy());
	return true;
}

GATE_TEST(FBoostGatePawnTunables, "Test.BoostGate.Hold.PawnAndModelTunablesAreOnePointFive")
bool FBoostGatePawnTunables::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Pawn RingHoldSec"), P->RingHoldSec, 1.5f);
	TestEqual(TEXT("Pawn RingHoldExtendSec"), P->RingHoldExtendSec, 1.5f);
	TestEqual(TEXT("Pawn ExtraCrispyHoldSec (boost entry, unchanged)"), P->ExtraCrispyHoldSec, 2.5f);
	TestEqual(TEXT("Pawn ExtraCrispyMaxHoldSec (unchanged)"), P->ExtraCrispyMaxHoldSec, 6.f);
	const FShipFlightModel M;
	TestEqual(TEXT("Model RingHoldSec"), M.RingHoldSec, 1.5f);
	TestEqual(TEXT("Model RingHoldExtendSec"), M.RingHoldExtendSec, 1.5f);
	TestEqual(TEXT("Model RingMeterBonus (unchanged)"), M.RingMeterBonus, 0.10f);
	return true;
}

GATE_TEST(FBoostGatePawnTunableReachesModel, "Test.BoostGate.Hold.ChangingThePawnRingHoldChangesTheGateHold")
bool FBoostGatePawnTunableReachesModel::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([](ACrustBucketPawn* Pawn) { Pawn->RingHoldSec = 4.f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	P->NotifyPepperoniRingHit();
	TestNearlyEqual(TEXT("The ring hold is the tunable"), P->GetFlightModel().GetExtraCrispyTimeRemaining(), 4.f, 0.01f);
	return true;
}
