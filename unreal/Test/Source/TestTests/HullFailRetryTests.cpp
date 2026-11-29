// T-051 (code task T-052): hull, damage, fail states and instant retry. Written before the code exists, so this file does not compile until the
// Programmer adds the API below. Names are QA's; match them (or tell QA in a task note, never weaken a check).
//
// Design Doc: Hull and fail states, Traffic and obstacles (table), Tunnels (timer, retry), Rating and reviews (a fail is 1 star).
//
// NEW header unreal/Test/Source/Test/RunTypes.h (module Test, TEST_API):
//   enum class ERunFailReason : uint8 { None, BlownUp, Captured, OutOfTime };      // Captured is used by the later heat task; only the enum value is needed now
//   struct FTunnelRunOutcome {                                                      // what the rating system (T-060) reads; one per run
//       bool bFinished = false;          // the run ended, by a fail or a delivery
//       bool bFailed = false;
//       bool bDelivered = false;         // flew through the drop ring before the timer ran out
//       ERunFailReason FailReason = ERunFailReason::None;
//       int32 Stars = 0;                 // 1 when bFailed (a fail is always 1 star). Stars for a delivery come from the score (T-060), not tested here
//       int32 Payout = 0;                // 0 when bFailed (a fail pays nothing)
//       float HullLeft = 0.f;            // pawn hull when the run ended
//       float SecondsRemaining = 0.f;    // order timer when the run ended
//   };
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelRunFailed, const FTunnelRunOutcome&);
//
// ADDITIONS to ACrustBucketPawn (CrustBucketPawn.h):
//   float GetHull() const;                       // 100 at the start of a level (and at every spawn), never below 0, never above GetMaxHull(), no regeneration
//   float GetMaxHull() const;                    // 100 by default (the Hull upgrade raises it later)
//   bool  ApplyHullDamage(float Amount);         // the one entry point for every source (traffic, wall, later Enforcers). Returns true if the damage was applied.
//                                                // False (hull untouched) while invulnerable, when Amount <= 0, or when the ship is already blown up.
//                                                // An applied hit starts 1.0 s of invulnerability. Hull reaching 0 blows the ship up (fails the run, see below).
//   bool  IsInvulnerable() const;                // true for 1 s after an applied hit
//   float GetInvulnerabilitySecondsLeft() const; // 1.0 right after a hit, counts down in game time
//   bool  IsControllable() const;                // false once the ship is blown up (input is ignored: steer, roll, boost do nothing); true again after a retry
//   bool  IsBlownUp() const;
//   ERunFailReason GetFailReason() const;        // the failure of the run in the pawn's world (None while the run is going or when there is no tunnel)
//   Automatic wiring (no test sets it up by hand): a traffic collision (ATrafficObject::OnPlayerCollision, objects spawned by hand or by SpawnPlacements)
//   applies the event's HullDamage to the pawn named in the event; a counted tunnel wall hit (ATunnelTrack::OnWallHit) applies 5.
//   Retry input (restart mid-run or after a fail): R on the keyboard and Gamepad_Special_Left (Back / View) on the pad. It calls ATunnelTrack::RestartRun() on
//   the tunnel in the pawn's world. With no tunnel in the world the key does nothing (no crash, no state change).
//
// ADDITIONS to ATunnelTrack (TunnelTrack.h):
//   void FailRun(ERunFailReason Reason);         // public. Ends the run as failed, once: the first reason wins; later calls (and a later timer expiry or blow-up)
//                                                // change nothing. Ignored for None and when the run already ended. Blown up, out of time and (later) captured use it.
//   const FTunnelRunOutcome& GetRunOutcome() const;   // bFinished false while the run is going
//   bool  IsRunFailed() const;                   // GetRunOutcome().bFailed
//   FOnTunnelRunFailed OnRunFailed;              // fires exactly once per failed run, with the final outcome
//   void  RestartRun();                          // instant retry, synchronous: the state is back when the call returns (any fade or camera beat must not delay
//                                                // it); through the key it is done within 3 s of game time, tested as <= 180 ticks (and expected within a few)
//                                                //  * every ACrustBucketPawn goes back to GetStartTransform() (location and heading), hull = max hull, invulnerability cleared,
//                                                //    controllable again, boost meter full (EBoostState::Ready), Extra Crispy off
//                                                //  * a fresh delivery order with the full timer (par + grace) is running (GetActiveOrder), not complete; the drop ring can deliver again
//                                                //  * wall hit count 0, outcome cleared (bFinished false, FailReason None)
//                                                //  * traffic and gates are respawned at their placements (SpawnPlacements): moved traffic is back at its placement
//                                                //    distance, collected gates are available, nothing is duplicated
//   Out of time: while an order is running and not delivered, the order's remaining time reaching 0 calls FailRun(OutOfTime).
//   Blown up: the pawn calls FailRun(BlownUp) on the tunnel in its world when the hull reaches 0. A run is only judged when StartRun() was called; the
//   tests below call StartRun before any fail.
//
// ADDITIONS to FCrustBucketHudData (CrustBucketHUD.h), filled by UpdateHudData(Pawn, Zone):
//   float HullValue = 100.f;  float HullMax = 100.f;  float HullFraction = 1.f;   // the number on the hull bar; Fraction = Value / Max
//   bool  bFailed = false;    ERunFailReason FailReason = ERunFailReason::None;     // from Pawn->GetFailReason()
//
// Not automated (Director to playtest): the look of the hull bar, the toppings explosion and slow-motion beat, the shake on a hit, the funny review
// text and the Retry button (T-060), whether 5 hull for a wall scrape and 1 s invulnerability feel fair, retry feel and any fade, audio.

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "RunTypes.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "DeliveryOrder.h"
#include "PlayerWorldHelpers.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "EngineUtils.h"

#define HULL_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define HULL_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, HULL_FLAGS)

namespace HullTest
{
	inline ATunnelTrack* Straight(FQaTestWorld& W, float Length, float Radius = 6000.f)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (!T) { return nullptr; }
		TArray<FVector> P;
		for (int32 i = 0; i <= 10; ++i) { P.Add(FVector(Length / 10.f * i, 0, 0)); }
		T->BuildFromPoints(P, Radius);
		return T;
	}

	/** T-071: a distance written for the old 5500 cm/s cruise, scaled to the ship's cruise speed so the seconds in these tests (par, timer, arrival at traffic) are unchanged. */
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }

	/** The pawn at the tunnel start, hands off. */
	inline ACrustBucketPawn* PawnAtStart(FQaTestWorld& W, ATunnelTrack* T)
	{
		const FTransform S = T->GetStartTransform();
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(S.GetLocation(), S.Rotator());
		if (P) { FlightTest::Fly(P); }
		return P;
	}

	/** Waits 1.1 s so the hit never lands inside the previous invulnerability window, then applies it. */
	inline bool Hit(FQaTestWorld& W, ACrustBucketPawn* P, float Amount)
	{
		W.Tick(1.1f);
		return P->ApplyHullDamage(Amount);
	}

	/** Counts how often the fail event fires and what it carried. */
	struct FFailLog
	{
		int32 Count = 0;
		FTunnelRunOutcome Last;
		void Watch(ATunnelTrack* T) { T->OnRunFailed.AddLambda([this](const FTunnelRunOutcome& O) { ++Count; Last = O; }); }
	};

	template <class T>
	inline int32 CountActors(UWorld* World)
	{
		int32 N = 0;
		for (TActorIterator<T> It(World); It; ++It) { ++N; }
		return N;
	}

	// Table rows (Design Doc: Traffic and obstacles).
	struct FRow { ETrafficType Type; float Damage; const TCHAR* Name; };
	const FRow Table[7] = {
		{ ETrafficType::SmallDebris,    10.f, TEXT("Small debris") },
		{ ETrafficType::Civilian,       20.f, TEXT("Civilian ship") },
		{ ETrafficType::MediumAsteroid, 20.f, TEXT("Medium asteroid") },
		{ ETrafficType::Cargo,          20.f, TEXT("Cargo ship") },
		{ ETrafficType::LargeAsteroid,  40.f, TEXT("Large asteroid") },
		{ ETrafficType::StarCruiser,    40.f, TEXT("Star cruiser") },
		{ ETrafficType::Enforcer,       40.f, TEXT("Enforcer cruiser") },
	};
}
using namespace HullTest;

// ---------------------------------------------------------------- hull at the start

HULL_TEST(FHullStart, "Test.Hull.StartsAtOneHundredAndDoesNotRegenerate")
bool FHullStart::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	TestEqual(TEXT("Hull is 100 at the start"), P->GetHull(), 100.f);
	TestEqual(TEXT("Max hull is 100"), P->GetMaxHull(), 100.f);
	TestFalse(TEXT("Not invulnerable at the start"), P->IsInvulnerable());
	TestTrue(TEXT("Controllable"), P->IsControllable());
	TestFalse(TEXT("Not blown up"), P->IsBlownUp());
	TestTrue(TEXT("No fail reason"), P->GetFailReason() == ERunFailReason::None);

	TestTrue(TEXT("First hit applies"), P->ApplyHullDamage(30.f));
	TestEqual(TEXT("Hull 70"), P->GetHull(), 70.f);
	W.Tick(20.f);
	TestEqual(TEXT("No regeneration inside the level"), P->GetHull(), 70.f);

	TestFalse(TEXT("Zero damage is not a hit"), P->ApplyHullDamage(0.f));
	TestFalse(TEXT("Negative damage does not heal"), P->ApplyHullDamage(-50.f));
	TestEqual(TEXT("Hull still 70"), P->GetHull(), 70.f);
	TestFalse(TEXT("A refused hit starts no invulnerability"), P->IsInvulnerable());
	return true;
}

// ---------------------------------------------------------------- damage table through real collisions

HULL_TEST(FDamageTable, "Test.Hull.Damage.TrafficCollisionCostsTheDesignDocAmountForEveryType")
bool FDamageTable::RunTest(const FString&)
{
	for (const FRow& R : Table)
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = Straight(W, 120000.f);
		ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
		ATrafficObject* O = W.Spawn<ATrafficObject>();
		if (!TestTrue(TEXT("Spawned"), T && P && O)) { return false; }
		O->InitOnTrack(T, R.Type, ETunnelLane::Centre, D(16000.f), 0.f);
		W.Tick(2.f);
		TestEqual(*FString::Printf(TEXT("%s: no damage before the ship arrives"), R.Name), P->GetHull(), 100.f);
		W.Tick(2.f);
		TestEqual(*FString::Printf(TEXT("%s: hull after one collision"), R.Name), P->GetHull(), 100.f - R.Damage);
		TestTrue(*FString::Printf(TEXT("%s: the ship survived"), R.Name), !P->IsBlownUp() && P->IsControllable());
	}
	return true;
}

HULL_TEST(FDamageSource, "Test.Hull.Damage.SpawnedPlacementsHurtTheShipToo")
bool FDamageSource::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 120000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	FTunnelTrafficPlacement Pl; Pl.Type = ETrafficType::LargeAsteroid; Pl.DistanceCm = D(40000.f); Pl.Lane = ETunnelLane::Centre; Pl.SpeedCmPerSec = 0.f;
	T->TrafficPlacements.Add(Pl);
	T->SpawnPlacements();
	ACrustBucketPawn* P = PawnAtStart(W, T);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(9.f);
	TestEqual(TEXT("A large asteroid from the track costs 40"), P->GetHull(), 60.f);
	return true;
}

// ---------------------------------------------------------------- walls

HULL_TEST(FWallHit, "Test.Hull.Wall.AHardWallHitCostsFive")
bool FWallHit::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 400000.f);
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(5000, 5000, 0), FRotator(0.f, 45.f, 0.f));   // 45 degrees toward the +Y wall, hands off
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	FlightTest::Fly(P);
	TestEqual(TEXT("Hull 100 before the wall"), P->GetHull(), 100.f);
	for (int32 i = 0; i < 600 && T->GetWallHitCount() < 1; ++i) { W.Tick(1.f / 60.f); }
	if (!TestTrue(TEXT("The ship hit the wall"), T->GetWallHitCount() >= 1)) { return false; }
	TestEqual(TEXT("The counted wall hit cost 5 hull"), P->GetHull(), 95.f);
	TestTrue(TEXT("Invulnerable after the hit"), P->IsInvulnerable());
	return true;
}

HULL_TEST(FWallScrape, "Test.Hull.Wall.AScrapeInsideTheInvulnerabilityWindowCostsNothingMore")
bool FWallScrape::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 400000.f);
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(5000, 5000, 0), FRotator(0.f, 45.f, 0.f));
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	FlightTest::Fly(P);
	for (int32 i = 0; i < 600 && T->GetWallHitCount() < 1; ++i) { W.Tick(1.f / 60.f); }
	if (!TestTrue(TEXT("The ship hit the wall"), T->GetWallHitCount() >= 1)) { return false; }
	W.Tick(0.8f);   // still inside the 1 s window, even if the scrape keeps touching and counts again
	TestEqual(TEXT("Still only 5 lost"), P->GetHull(), 95.f);
	return true;
}

// ---------------------------------------------------------------- invulnerability

HULL_TEST(FInvuln, "Test.Hull.Invulnerability.OneSecondAfterAnyHitASecondHitDoesNothing")
bool FInvuln::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	TestTrue(TEXT("First hit applies"), P->ApplyHullDamage(10.f));
	TestEqual(TEXT("Hull 90"), P->GetHull(), 90.f);
	TestTrue(TEXT("Invulnerable"), P->IsInvulnerable());
	TestTrue(FString::Printf(TEXT("About 1 s left (%f)"), P->GetInvulnerabilitySecondsLeft()),
		P->GetInvulnerabilitySecondsLeft() > 0.95f && P->GetInvulnerabilitySecondsLeft() <= 1.001f);

	TestFalse(TEXT("A second hit straight away does nothing"), P->ApplyHullDamage(40.f));
	TestEqual(TEXT("Hull still 90"), P->GetHull(), 90.f);

	W.Tick(0.9f);
	TestTrue(TEXT("Still invulnerable at 0.9 s"), P->IsInvulnerable());
	TestFalse(TEXT("Hit at 0.9 s does nothing"), P->ApplyHullDamage(40.f));
	TestEqual(TEXT("Hull still 90"), P->GetHull(), 90.f);
	TestTrue(TEXT("The blocked hit did not extend the window"), P->GetInvulnerabilitySecondsLeft() < 0.2f);

	W.Tick(0.2f);   // 1.1 s after the first hit
	TestFalse(TEXT("Vulnerable again after 1 s"), P->IsInvulnerable());
	TestTrue(TEXT("The next hit applies"), P->ApplyHullDamage(20.f));
	TestEqual(TEXT("Hull 70"), P->GetHull(), 70.f);
	return true;
}

HULL_TEST(FInvulnTraffic, "Test.Hull.Invulnerability.TwoObjectsInOneSecondCostOnlyTheFirst")
bool FInvulnTraffic::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 160000.f);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	// Debris at 16000, a large asteroid behind it (its edge is reached about 0.8 s after the debris), a medium asteroid much later.
	struct { ETrafficType Type; float Dist; } Objs[3] = { { ETrafficType::SmallDebris, D(16000.f) }, { ETrafficType::LargeAsteroid, D(21500.f) }, { ETrafficType::MediumAsteroid, D(60000.f) } };
	for (const auto& O : Objs)
	{
		ATrafficObject* A = W.Spawn<ATrafficObject>();
		if (!TestNotNull(TEXT("Object"), A)) { return false; }
		A->InitOnTrack(T, O.Type, ETunnelLane::Centre, O.Dist, 0.f);
	}
	W.Tick(5.f);   // passes the debris at about 2.7 s and the asteroid's edge within a second of that
	TestEqual(TEXT("Only the debris (10) counted"), P->GetHull(), 90.f);
	W.Tick(8.f);   // the medium asteroid, much later
	TestEqual(TEXT("The later medium asteroid (20) counted"), P->GetHull(), 70.f);
	return true;
}

// ---------------------------------------------------------------- blown up

HULL_TEST(FBlownUp, "Test.Fail.BlownUp.HullReachingZeroFailsTheRunOnce")
bool FBlownUp::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 120000.f);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->StartRun(100);
	FFailLog Log; Log.Watch(T);

	TestTrue(TEXT("40"), Hit(W, P, 40.f));
	TestTrue(TEXT("40"), Hit(W, P, 40.f));
	TestEqual(TEXT("Hull 20"), P->GetHull(), 20.f);
	TestFalse(TEXT("Not failed at 20"), T->IsRunFailed() || P->IsBlownUp());
	TestEqual(TEXT("No event yet"), Log.Count, 0);
	TestTrue(TEXT("Lethal hit applies"), Hit(W, P, 20.f));
	TestEqual(TEXT("Hull 0"), P->GetHull(), 0.f);
	TestTrue(TEXT("Blown up"), P->IsBlownUp());
	TestTrue(TEXT("Fail reason on the pawn"), P->GetFailReason() == ERunFailReason::BlownUp);
	TestTrue(TEXT("Run failed"), T->IsRunFailed());
	TestTrue(TEXT("Fail reason on the track"), T->GetRunOutcome().FailReason == ERunFailReason::BlownUp);
	TestEqual(TEXT("Fail event fired once"), Log.Count, 1);
	TestTrue(TEXT("Event carries the reason"), Log.Last.FailReason == ERunFailReason::BlownUp);

	// Nothing re-fires, nothing changes.
	TestFalse(TEXT("No more damage once blown up"), Hit(W, P, 40.f));
	W.Tick(40.f);   // far past the 25 s... timer too
	TestEqual(TEXT("Still one fail event"), Log.Count, 1);
	TestTrue(TEXT("The first reason stays"), T->GetRunOutcome().FailReason == ERunFailReason::BlownUp && P->GetFailReason() == ERunFailReason::BlownUp);
	TestEqual(TEXT("Hull never below 0"), P->GetHull(), 0.f);
	return true;
}

HULL_TEST(FOverkill, "Test.Fail.BlownUp.OverkillClampsAtZeroAndOneHullLeftIsAlive")
bool FOverkill::RunTest(const FString&)
{
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = Straight(W, 120000.f);
		ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
		if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
		T->StartRun(100);
		Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 19.f);
		TestEqual(TEXT("Hull 1"), P->GetHull(), 1.f);
		TestFalse(TEXT("1 hull is alive"), P->IsBlownUp() || T->IsRunFailed());
		TestTrue(TEXT("Still controllable"), P->IsControllable());
	}
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = Straight(W, 120000.f);
		ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
		if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
		T->StartRun(100);
		Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 40.f);   // 100 - 120
		TestEqual(TEXT("Overkill clamps at 0"), P->GetHull(), 0.f);
		TestTrue(TEXT("Blown up"), P->IsBlownUp() && T->IsRunFailed());
	}
	return true;
}

HULL_TEST(FBlownUpTraffic, "Test.Fail.BlownUp.ThreeHeavyCollisionsInARowBlowTheShipUp")
bool FBlownUpTraffic::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 300000.f);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->StartRun(100);
	FFailLog Log; Log.Watch(T);
	// Three large asteroids about 3.6 s apart in the centre lane: 40 + 40 + 40.
	for (int32 i = 0; i < 3; ++i)
	{
		ATrafficObject* A = W.Spawn<ATrafficObject>();
		if (!TestNotNull(TEXT("Asteroid"), A)) { return false; }
		A->InitOnTrack(T, ETrafficType::LargeAsteroid, ETunnelLane::Centre, D(40000.f + 20000.f * i), 0.f);
	}
	W.Tick(9.f);   // first at about 7 s, second at about 10.6 s
	TestEqual(TEXT("After the first asteroid hull is 60"), P->GetHull(), 60.f);
	TestEqual(TEXT("No fail yet"), Log.Count, 0);
	W.Tick(2.5f);
	TestEqual(TEXT("After the second hull is 20"), P->GetHull(), 20.f);
	W.Tick(6.f);
	TestTrue(TEXT("Blown up by the third"), P->IsBlownUp());
	TestEqual(TEXT("One fail event"), Log.Count, 1);
	TestTrue(TEXT("Reason BlownUp"), Log.Last.FailReason == ERunFailReason::BlownUp);
	return true;
}

HULL_TEST(FNotControllable, "Test.Fail.BlownUp.TheShipStopsReactingToInput")
bool FNotControllable::RunTest(const FString&)
{
	// Baseline: the same input turns a healthy ship.
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = Straight(W, 200000.f);
		ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
		if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
		P->SetDebugInput(FlightTest::MakeInput(false, FVector2D(1.0, 0.0)));
		W.Tick(0.3f);
		const float Turn = FlightTest::AngleDeg(P->GetFlightModel().GetForward(), T->GetTunnelFrameAt(0.f).Forward);
		TestTrue(FString::Printf(TEXT("Healthy ship turns (%f degrees)"), Turn), Turn > 5.f);
	}
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 200000.f);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->StartRun(100);
	Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 20.f);
	if (!TestTrue(TEXT("Blown up"), P->IsBlownUp())) { return false; }
	TestFalse(TEXT("Not controllable"), P->IsControllable());
	const FVector Heading = P->GetFlightModel().GetForward();
	P->SetDebugInput(FlightTest::MakeInput(true, FVector2D(1.0, 0.0), 1.f));   // steer right, roll, boost
	W.Tick(0.3f);
	const float Turn = FlightTest::AngleDeg(P->GetFlightModel().GetForward(), Heading);
	TestTrue(FString::Printf(TEXT("Steering did nothing (%f degrees)"), Turn), Turn < 1.f);
	TestTrue(TEXT("Boost did nothing"), P->GetBoostState() != EBoostState::Draining);
	return true;
}

// ---------------------------------------------------------------- out of time, delivery

HULL_TEST(FOutOfTime, "Test.Fail.OutOfTime.TimerReachingZeroBeforeTheRingFailsTheRun")
bool FOutOfTime::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, D(55000.f));   // par 10 s, timer 25 s
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	P->SetDebugInput(FlightTest::MakeBrake());   // crawls: never reaches the ring in time
	UDeliveryOrder* O = T->StartRun(100);
	if (!TestNotNull(TEXT("Order"), O)) { return false; }
	TestNearlyEqual(TEXT("Timer is par + 15 s"), O->GetTimerSec(), 25.f, 0.1f);
	FFailLog Log; Log.Watch(T);

	W.Tick(24.f);
	TestFalse(TEXT("Not failed at 24 s"), T->IsRunFailed());
	TestEqual(TEXT("No event yet"), Log.Count, 0);
	TestTrue(TEXT("Pawn has no fail reason yet"), P->GetFailReason() == ERunFailReason::None);
	W.Tick(2.f);
	TestTrue(TEXT("Failed after 25 s"), T->IsRunFailed());
	TestTrue(TEXT("Reason OutOfTime"), T->GetRunOutcome().FailReason == ERunFailReason::OutOfTime);
	TestTrue(TEXT("Pawn reports OutOfTime"), P->GetFailReason() == ERunFailReason::OutOfTime);
	TestEqual(TEXT("Fail event fired once"), Log.Count, 1);
	TestTrue(TEXT("Event carries OutOfTime"), Log.Last.FailReason == ERunFailReason::OutOfTime);
	TestFalse(TEXT("The ship is not blown up"), P->IsBlownUp());
	W.Tick(10.f);
	TestEqual(TEXT("Still one event"), Log.Count, 1);
	return true;
}

HULL_TEST(FDeliveredInTime, "Test.Fail.OutOfTime.DeliveringThroughTheRingBeforeZeroIsASuccess")
bool FDeliveredInTime::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, D(55000.f));   // par 10 s, timer 25 s
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->StartRun(100);
	FFailLog Log; Log.Watch(T);
	int32 Delivered = 0;
	T->OnDelivered.AddLambda([&Delivered](float) { ++Delivered; });
	W.Tick(14.f);
	TestEqual(TEXT("Delivered once"), Delivered, 1);
	TestFalse(TEXT("No fail"), T->IsRunFailed());
	TestTrue(TEXT("Outcome finished and delivered"), T->GetRunOutcome().bFinished && T->GetRunOutcome().bDelivered && !T->GetRunOutcome().bFailed);
	TestTrue(TEXT("No fail reason"), T->GetRunOutcome().FailReason == ERunFailReason::None && P->GetFailReason() == ERunFailReason::None);
	W.Tick(40.f);   // far past where the timer would have run out
	TestFalse(TEXT("A delivered run never fails later"), T->IsRunFailed());
	TestEqual(TEXT("No fail event"), Log.Count, 0);
	TestTrue(TEXT("Still controllable"), P->IsControllable());
	return true;
}

// ---------------------------------------------------------------- captured is only an enum value for now

HULL_TEST(FCapturedReason, "Test.Fail.Captured.TheReasonExistsAndGoesThroughFailRun")
bool FCapturedReason::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 120000.f);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->StartRun(100);
	FFailLog Log; Log.Watch(T);
	T->FailRun(ERunFailReason::None);
	TestFalse(TEXT("FailRun(None) is ignored"), T->IsRunFailed());
	T->FailRun(ERunFailReason::Captured);
	TestTrue(TEXT("Captured"), T->GetRunOutcome().FailReason == ERunFailReason::Captured && P->GetFailReason() == ERunFailReason::Captured);
	TestEqual(TEXT("One event"), Log.Count, 1);
	T->FailRun(ERunFailReason::BlownUp);
	TestTrue(TEXT("The first reason wins"), T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	TestEqual(TEXT("Still one event"), Log.Count, 1);
	return true;
}

// ---------------------------------------------------------------- the 1-star outcome

HULL_TEST(FOutcomeOneStar, "Test.Fail.Outcome.EveryFailIsZeroStarsAndPaysNothing")
bool FOutcomeOneStar::RunTest(const FString&)
{
	const ERunFailReason Reasons[3] = { ERunFailReason::BlownUp, ERunFailReason::OutOfTime, ERunFailReason::Captured };
	for (ERunFailReason Reason : Reasons)
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = Straight(W, D(55000.f));
		ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
		if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
		T->StartRun(250);
		TestFalse(TEXT("Outcome not finished while the run goes on"), T->GetRunOutcome().bFinished);
		FFailLog Log; Log.Watch(T);
		if (Reason == ERunFailReason::BlownUp) { Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 20.f); }
		else if (Reason == ERunFailReason::OutOfTime) { P->SetDebugInput(FlightTest::MakeBrake()); W.Tick(26.f); }
		else { W.Tick(1.f); T->FailRun(Reason); }
		const FTunnelRunOutcome& O = T->GetRunOutcome();
		const FString N = FString::Printf(TEXT("reason %d"), (int32)Reason);
		TestTrue(*(N + TEXT(": finished and failed")), O.bFinished && O.bFailed);
		TestFalse(*(N + TEXT(": not delivered")), O.bDelivered);
		TestTrue(*(N + TEXT(": reason recorded")), O.FailReason == Reason);
		TestEqual(*(N + TEXT(": zero stars, not delivered (round 7)")), O.Stars, 0);
		TestEqual(*(N + TEXT(": a fail pays nothing")), O.Payout, 0);
		TestEqual(*(N + TEXT(": hull left recorded")), O.HullLeft, P->GetHull());
		TestEqual(*(N + TEXT(": the event carried zero stars")), Log.Last.Stars, 0);
	}
	return true;
}

// ---------------------------------------------------------------- HUD

HULL_TEST(FHudHull, "Test.Hud.Hull.ShowsTheHullValueAndFailReason")
bool FHudHull::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, D(55000.f));
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestTrue(TEXT("Spawned"), T && P && Hud)) { return false; }
	T->StartRun(100);
	Hud->UpdateHudData(P, nullptr);
	TestEqual(TEXT("Hull 100"), Hud->GetHudData().HullValue, 100.f);
	TestEqual(TEXT("Max 100"), Hud->GetHudData().HullMax, 100.f);
	TestNearlyEqual(TEXT("Fraction 1"), Hud->GetHudData().HullFraction, 1.f, 0.001f);
	TestFalse(TEXT("Not failed"), Hud->GetHudData().bFailed);
	TestTrue(TEXT("No reason"), Hud->GetHudData().FailReason == ERunFailReason::None);

	P->ApplyHullDamage(35.f);
	Hud->UpdateHudData(P, nullptr);
	TestEqual(TEXT("Hull 65"), Hud->GetHudData().HullValue, 65.f);
	TestNearlyEqual(TEXT("Fraction 0.65"), Hud->GetHudData().HullFraction, 0.65f, 0.001f);

	Hit(W, P, 40.f); Hit(W, P, 25.f);
	Hud->UpdateHudData(P, nullptr);
	TestEqual(TEXT("Hull 0"), Hud->GetHudData().HullValue, 0.f);
	TestTrue(TEXT("Failed, BlownUp"), Hud->GetHudData().bFailed && Hud->GetHudData().FailReason == ERunFailReason::BlownUp);
	return true;
}

HULL_TEST(FHudOutOfTime, "Test.Hud.Hull.ShowsOutOfTimeToo")
bool FHudOutOfTime::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, D(55000.f));
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	ACrustBucketHUD* Hud = W.Spawn<ACrustBucketHUD>();
	if (!TestTrue(TEXT("Spawned"), T && P && Hud)) { return false; }
	P->SetDebugInput(FlightTest::MakeBrake());
	T->StartRun(100);
	W.Tick(26.f);
	Hud->UpdateHudData(P, nullptr);
	TestTrue(TEXT("Failed, OutOfTime"), Hud->GetHudData().bFailed && Hud->GetHudData().FailReason == ERunFailReason::OutOfTime);
	TestEqual(TEXT("Hull untouched"), Hud->GetHudData().HullValue, 100.f);
	return true;
}

// ---------------------------------------------------------------- retry

namespace HullTest
{
	/** A tunnel with a civilian driving on the Left lane, a large asteroid on the Right lane and a gate on the centre line the ship will fly through. */
	inline ATunnelTrack* RetryTunnel(FQaTestWorld& W)
	{
		ATunnelTrack* T = Straight(W, D(120000.f));
		if (!T) { return nullptr; }
		FTunnelTrafficPlacement A; A.Type = ETrafficType::Civilian; A.DistanceCm = D(30000.f); A.Lane = ETunnelLane::Left; A.SpeedCmPerSec = 2500.f * FlightTest::CruiseScale();
		FTunnelTrafficPlacement B; B.Type = ETrafficType::LargeAsteroid; B.DistanceCm = D(40000.f); B.Lane = ETunnelLane::Right; B.SpeedCmPerSec = 0.f;
		T->TrafficPlacements.Add(A); T->TrafficPlacements.Add(B);
		FTunnelGatePlacement G; G.DistanceCm = D(12000.f); G.Lane = ETunnelLane::Centre;
		T->GatePlacements.Add(G);
		T->SpawnPlacements();
		return T;
	}

	/** Gets the run into a worn state: 4 s in, a gate collected, hull 70, meter spent, Extra Crispy running, traffic moved. */
	inline void WearOut(FQaTestWorld& W, ATunnelTrack* T, ACrustBucketPawn* P)
	{
		T->StartRun(100);
		W.Tick(3.f);   // passes the gate at about 2.2 s (the gate is at D(12000))
		P->ApplyHullDamage(30.f);
		P->NotifyPepperoniRingHit();   // ring first so its meter refill cannot mask the boost spend
		P->SetDebugInput(FlightTest::MakeInput(true));   // boost
		W.Tick(0.6f);
		P->SetDebugInput(FlightTest::MakeInput());
		W.Tick(0.4f);
	}

	inline void CheckFreshStart(FAutomationTestBase& Test, ATunnelTrack* T, ACrustBucketPawn* P, const FString& N)
	{
		const FTransform S = T->GetStartTransform();
		Test.TestTrue(*(N + TEXT(": ship at the start location")), P->GetActorLocation().Equals(S.GetLocation(), 5.f));
		Test.TestTrue(*(N + TEXT(": ship facing down the tunnel")), FlightTest::AngleDeg(P->GetFlightModel().GetForward(), T->GetTunnelFrameAt(0.f).Forward) < 1.f);
		Test.TestEqual(*(N + TEXT(": hull 100")), P->GetHull(), 100.f);
		Test.TestFalse(*(N + TEXT(": not invulnerable")), P->IsInvulnerable());
		Test.TestTrue(*(N + TEXT(": controllable and not blown up")), P->IsControllable() && !P->IsBlownUp());
		Test.TestTrue(*(N + TEXT(": no fail reason")), P->GetFailReason() == ERunFailReason::None && T->GetRunOutcome().FailReason == ERunFailReason::None);
		Test.TestFalse(*(N + TEXT(": run not failed or finished")), T->IsRunFailed() || T->GetRunOutcome().bFinished);
		Test.TestNearlyEqual(*(N + TEXT(": boost meter full")), P->GetBoostFraction(), 1.f, 0.001f);
		Test.TestTrue(*(N + TEXT(": boost ready")), P->GetBoostState() == EBoostState::Ready);
		Test.TestFalse(*(N + TEXT(": Extra Crispy off")), P->IsExtraCrispy());
		Test.TestEqual(*(N + TEXT(": wall hit count reset")), T->GetWallHitCount(), 0);
		UDeliveryOrder* O = T->GetActiveOrder();
		if (Test.TestNotNull(*(N + TEXT(": an order is running")), O))
		{
			Test.TestFalse(*(N + TEXT(": order not complete")), O->IsComplete());
			Test.TestTrue(*(N + FString::Printf(TEXT(": timer is full again (%f of %f)"), O->GetRemaining(), T->GetTimerSeconds())),
				FMath::IsNearlyEqual(O->GetRemaining(), T->GetTimerSeconds(), 0.25f));
		}
		if (T->GetDropRing()) { Test.TestFalse(*(N + TEXT(": drop ring can deliver again")), T->GetDropRing()->IsDelivered()); }
	}

	inline void CheckPlacementsRespawned(FAutomationTestBase& Test, FQaTestWorld& W, ATunnelTrack* T, const FString& N)
	{
		Test.TestEqual(*(N + TEXT(": two traffic actors, no duplicates")), CountActors<ATrafficObject>(W.World), 2);
		Test.TestEqual(*(N + TEXT(": one gate, no duplicates")), CountActors<ABoostGate>(W.World), 1);
		Test.TestEqual(*(N + TEXT(": track lists two traffic")), T->GetSpawnedTraffic().Num(), 2);
		for (ATrafficObject* O : T->GetSpawnedTraffic())
		{
			if (!O) { continue; }
			const float Want = O->GetTrafficType() == ETrafficType::Civilian ? D(30000.f) : D(40000.f);
			Test.TestNearlyEqual(*(N + TEXT(": traffic back at its placement distance")), O->GetDistanceAlongTunnel(), Want, 5.f);
		}
		for (ABoostGate* G : T->GetSpawnedGates())
		{
			if (G) { Test.TestFalse(*(N + TEXT(": gate is available again")), G->IsCollected()); }
		}
	}

	inline const FKey& RetryKey(int32 I) { return I == 0 ? EKeys::BackSpace : EKeys::Gamepad_Special_Left; }
}

HULL_TEST(FRetryResets, "Test.Retry.MidRunRestartResetsShipTimerMeterTrafficAndGates")
bool FRetryResets::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = RetryTunnel(W);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	WearOut(W, T, P);

	// Preconditions: the run really is worn.
	TestTrue(TEXT("Hull below 100"), P->GetHull() < 100.f);
	TestTrue(TEXT("Meter spent"), P->GetBoostFraction() < 0.99f);
	TestTrue(TEXT("Extra Crispy running"), P->IsExtraCrispy());
	TestTrue(TEXT("The ship moved down the tunnel"), T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) > 15000.f);
	TestTrue(TEXT("The gate was collected"), T->GetSpawnedGates().Num() == 1 && T->GetSpawnedGates()[0] && T->GetSpawnedGates()[0]->IsCollected());
	bool bMoved = false;
	for (ATrafficObject* O : T->GetSpawnedTraffic()) { if (O && O->GetTrafficType() == ETrafficType::Civilian) { bMoved = O->GetDistanceAlongTunnel() > D(33000.f); } }
	TestTrue(TEXT("The civilian drove on"), bMoved);
	TestTrue(TEXT("The timer ran down"), T->GetActiveOrder() && T->GetActiveOrder()->GetRemaining() < T->GetTimerSeconds() - 3.f);

	T->RestartRun();
	CheckFreshStart(*this, T, P, TEXT("Right after RestartRun"));
	CheckPlacementsRespawned(*this, W, T, TEXT("Right after RestartRun"));

	// And it is a working run: the first hit applies at once, the ship flies, the timer ticks.
	TestTrue(TEXT("A hit right after the restart applies (invulnerability does not carry over)"), P->ApplyHullDamage(10.f));
	W.Tick(1.f);
	TestTrue(TEXT("The ship flies again"), T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) > 3000.f);
	TestNearlyEqual(TEXT("The timer runs from the top"), T->GetActiveOrder()->GetRemaining(), T->GetTimerSeconds() - 1.f, 0.25f);
	return true;
}

HULL_TEST(FRetryAfterBlowUp, "Test.Retry.AfterBeingBlownUpTheShipFliesAndCanFailAgain")
bool FRetryAfterBlowUp::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = RetryTunnel(W);
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->StartRun(100);
	FFailLog Log; Log.Watch(T);
	W.Tick(2.f);
	Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 20.f);
	if (!TestTrue(TEXT("Blown up"), P->IsBlownUp())) { return false; }
	TestEqual(TEXT("One fail"), Log.Count, 1);

	T->RestartRun();
	CheckFreshStart(*this, T, P, TEXT("After a blow-up"));
	CheckPlacementsRespawned(*this, W, T, TEXT("After a blow-up"));
	W.Tick(1.f);
	TestTrue(TEXT("Flying again"), T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) > 3000.f);
	TestEqual(TEXT("No new fail event from the restart"), Log.Count, 1);

	// Controllable again: steering input turns the ship.
	P->SetDebugInput(FlightTest::MakeInput(false, FVector2D(1.0, 0.0)));
	W.Tick(0.3f);
	TestTrue(TEXT("Controllable again"), FlightTest::AngleDeg(P->GetFlightModel().GetForward(), T->GetTunnelFrameAt(0.f).Forward) > 5.f);
	// Steer back the same amount so the ship is flying straight again and does not scrape a wall (a wall hit would start invulnerability and refuse the next hit).
	P->SetDebugInput(FlightTest::MakeInput(false, FVector2D(-1.0, 0.0)));
	W.Tick(0.3f);
	FlightTest::Fly(P);
	TestTrue(TEXT("Not invulnerable before the second blow-up hits"), !P->IsInvulnerable());

	Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 20.f);
	TestTrue(TEXT("The second run can be blown up too"), P->IsBlownUp() && P->GetFailReason() == ERunFailReason::BlownUp);
	TestEqual(TEXT("A second fail event"), Log.Count, 2);
	return true;
}

HULL_TEST(FRetryAfterTimeout, "Test.Retry.AfterRunningOutOfTimeTheTimerIsFullAndTheRingDeliversAgain")
bool FRetryAfterTimeout::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, D(55000.f));   // par 10 s, timer 25 s
	ACrustBucketPawn* P = T ? PawnAtStart(W, T) : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	P->SetDebugInput(FlightTest::MakeBrake());
	T->StartRun(100);
	FFailLog Log; Log.Watch(T);
	int32 Delivered = 0;
	T->OnDelivered.AddLambda([&Delivered](float) { ++Delivered; });
	W.Tick(26.f);
	if (!TestTrue(TEXT("Out of time"), T->IsRunFailed())) { return false; }

	T->RestartRun();
	FlightTest::Fly(P);
	CheckFreshStart(*this, T, P, TEXT("After a timeout"));
	W.Tick(14.f);
	TestEqual(TEXT("The restarted run delivers through the ring"), Delivered, 1);
	TestFalse(TEXT("No second fail"), T->IsRunFailed());
	TestEqual(TEXT("Still the one fail event from before"), Log.Count, 1);
	TestTrue(TEXT("Outcome is a delivery now"), T->GetRunOutcome().bDelivered && !T->GetRunOutcome().bFailed);
	return true;
}

// ---------------------------------------------------------------- the retry input

HULL_TEST(FRetryInput, "Test.Retry.TheRestartKeyAndTheBackButtonRestartMidRunWithinThreeSeconds")
bool FRetryInput::RunTest(const FString&)
{
	for (int32 K = 0; K < 2; ++K)
	{
		FQaPlayerWorld W;
		if (!TestTrue(TEXT("Player world"), W.IsReady() && W.PC != nullptr)) { return false; }
		ATunnelTrack* T = RetryTunnel(W);
		ACrustBucketPawn* P = T ? W.SpawnAndPossess<ACrustBucketPawn>() : nullptr;
		if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
		P->SetActorLocationAndRotation(T->GetStartTransform().GetLocation(), T->GetStartTransform().Rotator());
		const FString N = K == 0 ? TEXT("R key") : TEXT("Back button");
		WearOut(W, T, P);
		if (!TestTrue(*(N + TEXT(": run is worn")), P->GetHull() < 100.f && T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) > 15000.f)) { return false; }

		W.Press(RetryKey(K));
		bool bRestored = false;
		int32 Frames = 0;
		for (; Frames < 180 && !bRestored; ++Frames)
		{
			W.Tick(1.f / 60.f);
			bRestored = FMath::IsNearlyEqual(P->GetHull(), 100.f) && T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) < 3000.f;
			if (Frames == 1) { W.Release(RetryKey(K)); }
		}
		W.Release(RetryKey(K));
		TestTrue(*(N + TEXT(": restart done within 3 s (180 ticks)")), bRestored);
		TestTrue(*(N + FString::Printf(TEXT(": restart did not wait (%d ticks)"), Frames)), Frames <= 10);
		TestNearlyEqual(*(N + TEXT(": boost meter full")), P->GetBoostFraction(), 1.f, 0.001f);
		TestFalse(*(N + TEXT(": Extra Crispy off")), P->IsExtraCrispy());
		TestTrue(*(N + TEXT(": timer reset")), T->GetActiveOrder() && T->GetActiveOrder()->GetRemaining() > T->GetTimerSeconds() - 0.5f);
		CheckPlacementsRespawned(*this, W, T, N);
	}
	return true;
}

HULL_TEST(FRetryInputAfterFail, "Test.Retry.TheRestartKeyWorksAfterAFail")
bool FRetryInputAfterFail::RunTest(const FString&)
{
	FQaPlayerWorld W;
	if (!TestTrue(TEXT("Player world"), W.IsReady() && W.PC != nullptr)) { return false; }
	ATunnelTrack* T = RetryTunnel(W);
	ACrustBucketPawn* P = T ? W.SpawnAndPossess<ACrustBucketPawn>() : nullptr;
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	P->SetActorLocationAndRotation(T->GetStartTransform().GetLocation(), T->GetStartTransform().Rotator());
	T->StartRun(100);
	W.Tick(1.f);
	Hit(W, P, 40.f); Hit(W, P, 40.f); Hit(W, P, 20.f);
	if (!TestTrue(TEXT("Blown up"), P->IsBlownUp())) { return false; }
	W.Press(EKeys::BackSpace);
	W.Tick(2.f / 60.f);
	W.Release(EKeys::BackSpace);
	W.Tick(2.f / 60.f);
	TestEqual(TEXT("Hull 100"), P->GetHull(), 100.f);
	TestTrue(TEXT("Controllable, not blown up"), P->IsControllable() && !P->IsBlownUp());
	TestFalse(TEXT("Run not failed"), T->IsRunFailed());
	TestTrue(TEXT("Back near the start"), T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) < 1500.f);
	return true;
}

HULL_TEST(FRetryNoTunnel, "Test.Retry.TheRestartKeyDoesNothingWithoutATunnel")
bool FRetryNoTunnel::RunTest(const FString&)
{
	FQaPlayerWorld W;
	if (!TestTrue(TEXT("Player world"), W.IsReady() && W.PC != nullptr)) { return false; }
	ACrustBucketPawn* P = W.SpawnAndPossess<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->ApplyHullDamage(20.f);
	W.Press(EKeys::BackSpace);
	W.Tick(3.f / 60.f);
	W.Release(EKeys::BackSpace);
	W.Tick(3.f / 60.f);
	TestEqual(TEXT("Hull unchanged"), P->GetHull(), 80.f);
	return true;
}
