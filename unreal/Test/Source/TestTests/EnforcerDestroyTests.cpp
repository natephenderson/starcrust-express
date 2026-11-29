// T-075 (code task T-076): Enforcers can be destroyed (6 and 12 hits), lock-on, no stagger, no ramming and the traffic collision rules.
// API and rules: see the header in EnforcerTestHelpers.h.

#include "EnforcerTestHelpers.h"

using namespace EnfTest;

namespace EnfTest
{
	/** A plain authored Enforcer (ATrafficObject of type Enforcer) AheadCm in front that moves with the ship. */
	inline ATrafficObject* PlaceAuthored(FEnfRig& R, float AheadCm)
	{
		ATrafficObject* O = R.W.Spawn<ATrafficObject>();
		if (O) { O->InitOnTrack(R.T, ETrafficType::Enforcer, ETunnelLane::Centre, R.Dist() + AheadCm, R.Speed); }
		return O;
	}

	/** Fires hits-1 bolts (checks nothing died), then the killing one. T-092: heat is gone, so nothing but the hits and the kill is checked. */
	inline void ShootDown(FAutomationTestBase& Test, FEnfRig& R, ATrafficObject* O, int32 Hits, const TCHAR* Name)
	{
		Test.TestTrue(TEXT("Fired the first bolts"), R.FireBolts(Hits - 1));
		Test.TestFalse(FString::Printf(TEXT("%s survives %d bolts"), Name, Hits - 1), O->IsDestroyed());
		Test.TestEqual(FString::Printf(TEXT("%s: hits taken"), Name), O->GetLaserHitsTaken(), Hits - 1);
		Test.TestEqual(TEXT("No kill yet"), R.Kills.Num(), 0);
		R.Run(0.3f);   // the fire rate limit passes so the last bolt is a fresh press
		Test.TestTrue(TEXT("Fired the last bolt"), R.FireBolts(1));
		R.Run(0.1f);
		Test.TestTrue(FString::Printf(TEXT("%s is destroyed by bolt %d"), Name, Hits), O->IsDestroyed());
		Test.TestTrue(TEXT("The last bolt reports the kill, not a block"), R.Bolts.Num() >= 1 && R.Bolts.Last().Target == O && R.Bolts.Last().bKilled && !R.Bolts.Last().bBlocked);
		Test.TestEqual(TEXT("One kill event"), R.Kills.Num(), 1);
		if (R.Kills.Num() == 1)
		{
			Test.TestTrue(TEXT("The kill is of an Enforcer"), R.Kills[0].Type == ETrafficType::Enforcer && R.Kills[0].Object == O);
		}
	}
}

// ---------------------------------------------------------------- the data

ENF_TEST(FEnfDestroyData, "Test.Enforcer.Destructible.PatrolSixHitsTwentyHullCruiserTwelveHitsFortyHull")
bool FEnfDestroyData::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* Patrol = R.Station(EEnforcerKind::Patrol, 5000.f, 1500.f, 0.f);
	AEnforcerShip* Cruiser = R.Station(EEnforcerKind::Cruiser, 7000.f, -2500.f, 0.f);
	if (!TestTrue(TEXT("Both spawned"), Patrol && Cruiser)) { return false; }
	TestEqual(TEXT("Patrol saucer: 6 hits"), Patrol->GetToughness(), 6);
	TestEqual(TEXT("Patrol saucer: 20 hull on a collision"), Patrol->GetHullDamage(), 20.f);
	TestEqual(TEXT("Cruiser: 12 hits"), Cruiser->GetToughness(), 12);
	TestEqual(TEXT("Cruiser: 40 hull on a collision"), Cruiser->GetHullDamage(), 40.f);
	for (const AEnforcerShip* E : { Patrol, Cruiser })
	{
		TestFalse(TEXT("Destructible"), E->IsIndestructible());
		TestTrue(TEXT("Still an Enforcer type"), E->GetTrafficType() == ETrafficType::Enforcer);
	}
	const FTrafficSpec S = FTrafficSpec::For(ETrafficType::Enforcer);
	TestEqual(TEXT("The authored Enforcer row is the cruiser: 12 hits"), S.Toughness, 12);
	TestEqual(TEXT("40 hull"), S.HullDamage, 40.f);
	TestFalse(TEXT("No longer avoid-only: it can be shot and locked"), S.bAvoidOnly);
	TestFalse(TEXT("Not a civilian"), S.bCivilian);
	TestEqual(TEXT("A collision costs half the cruise speed"), S.CollisionSpeedFraction, 0.5f);
	return true;
}

// ---------------------------------------------------------------- shooting them down

ENF_TEST(FEnfKillPatrol, "Test.Enforcer.Destructible.APatrolSaucerDiesOnTheSixthBolt")
bool FEnfKillPatrol::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol);
	if (!TestNotNull(TEXT("A patrol saucer dead ahead"), E)) { return false; }
	ShootDown(*this, R, E, 6, TEXT("Patrol saucer"));
	TestFalse(TEXT("It left the Enforcer list at once"), R.H->GetEnforcers().Contains(E));
	TestTrue(TEXT("The enforcer-down pop started"), R.H->GetSecondsSinceEnforcerDown() < 1.f);
	return true;
}

ENF_TEST(FEnfKillCruiser, "Test.Enforcer.Destructible.ACruiserDiesOnTheTwelfthBolt")
bool FEnfKillCruiser::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser);
	if (!TestNotNull(TEXT("A cruiser dead ahead"), E)) { return false; }
	ShootDown(*this, R, E, 12, TEXT("Cruiser"));
	TestFalse(TEXT("It left the Enforcer list at once"), R.H->GetEnforcers().Contains(E));
	return true;
}

ENF_TEST(FEnfKillAuthored, "Test.Enforcer.Destructible.AnAuthoredEnforcerIsDestructibleToo")
bool FEnfKillAuthored::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = PlaceAuthored(R, 9000.f);
	if (!TestNotNull(TEXT("Authored Enforcer"), O)) { return false; }
	TestEqual(TEXT("Toughness data 12"), O->GetToughness(), 12);
	TestFalse(TEXT("Not indestructible"), O->IsIndestructible());
	ShootDown(*this, R, O, 12, TEXT("Authored Enforcer"));
	TestEqual(TEXT("It was never a chaser"), R.H->GetEnforcers().Num(), 0);
	return true;
}

ENF_TEST(FEnfNoStagger, "Test.Enforcer.Destructible.ABoltDoesNotKnockAnEnforcerOffItsStation")
bool FEnfNoStagger::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 7500.f);
	if (!TestNotNull(TEXT("A cruiser"), E)) { return false; }
	TestTrue(TEXT("On station (set up)"), E->IsOnStation());
	const float Ahead0 = R.AheadOf(E);
	const FVector2D Lat0 = R.Lateral(E);
	TestTrue(TEXT("One bolt"), R.FireBolts(1));
	for (int32 i = 0; i < 30; ++i)
	{
		R.Run(Frame);
		TestTrue(TEXT("Still on station every frame"), E->IsOnStation());
	}
	TestTrue(FString::Printf(TEXT("It did not slow or jink: %.0f cm ahead vs %.0f"), R.AheadOf(E), Ahead0), FMath::Abs(R.AheadOf(E) - Ahead0) < 200.f);
	TestTrue(TEXT("Nor sideways"), (R.Lateral(E) - Lat0).Size() < 200.f);
	TestTrue(TEXT("Still chasing"), E->IsChasing());
	return true;
}

ENF_TEST(FEnfNotReplaced, "Test.Enforcer.Destructible.AKilledEnforcerIsNotReplaced")
bool FEnfNotReplaced::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol, 5000.f);
	if (!TestNotNull(TEXT("A saucer dead ahead"), E)) { return false; }
	TestTrue(TEXT("Shot down"), R.FireBolts(E->GetToughness()));
	R.Run(0.1f);
	TestTrue(TEXT("Destroyed (set up)"), E->IsDestroyed());
	R.Run(15.f);
	TestEqual(TEXT("Nothing arrives to replace it (no heat, no reinforcements: only encounters spawn Enforcers)"), R.H->GetEnforcers().Num(), 0);
	return true;
}

// ---------------------------------------------------------------- lock-on

ENF_TEST(FEnfLockChaser, "Test.Enforcer.LockOn.ADestructibleChaserCanBeLockedAndBoltsHomeOnIt")
bool FEnfLockChaser::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol, 7000.f);
	if (!TestNotNull(TEXT("A patrol saucer"), E)) { return false; }
	R.Run(0.8f);
	TestTrue(TEXT("Locked on to it"), R.P->IsLockedOn() && R.P->GetLockTarget() == E);
	TestTrue(TEXT("Three homing bolts"), R.FireBolts(3));
	int32 OnIt = 0;
	for (const FLaserBoltEvent& B : R.Bolts) { if (B.Target == E) { ++OnIt; } }
	TestEqual(TEXT("All three hit it"), OnIt, 3);
	TestEqual(TEXT("It took 3 hits"), E->GetLaserHitsTaken(), 3);
	return true;
}

ENF_TEST(FEnfLockAuthored, "Test.Enforcer.LockOn.AnAuthoredEnforcerCanBeLockedToo")
bool FEnfLockAuthored::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = PlaceAuthored(R, 9000.f);
	if (!TestNotNull(TEXT("Authored Enforcer"), O)) { return false; }
	R.Run(0.8f);
	TestTrue(TEXT("Locked on to it (it is destructible now, so it is a candidate)"), R.P->IsLockedOn() && R.P->GetLockTarget() == O);
	return true;
}

// ---------------------------------------------------------------- no ramming

ENF_TEST(FEnfNoRam, "Test.Enforcer.NoRamming.EnforcersNeverCloseOnPipOrCostHullWithoutABolt")
bool FEnfNoRam::RunTest(const FString&)
{
	FEnfRig R;   // harmless: no bolt damage, so any hull loss or speed loss is a ram
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->SpawnEnforcer(EEnforcerKind::Patrol, R.Dist() + 30000.f);
	R.H->SpawnEnforcer(EEnforcerKind::Cruiser, R.Dist() + 35000.f);
	R.H->SpawnEnforcer(EEnforcerKind::Patrol, R.Dist() + 40000.f);
	float Closest = 1.0e9f;
	int32 MostSeen = 0;
	for (int32 i = 0; i < 40 * 60; ++i)
	{
		R.Run(Frame);
		MostSeen = FMath::Max(MostSeen, R.H->GetEnforcers().Num());
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { Closest = FMath::Min(Closest, static_cast<float>(FVector::Dist(E->GetActorLocation(), R.P->GetActorLocation()))); }
	}
	TestTrue(TEXT("Enforcers were there (set up)"), MostSeen >= 1);
	TestTrue(FString::Printf(TEXT("Over 40 s none came closer than the station band (closest %.0f cm)"), Closest), Closest >= R.H->StationAheadMinCm - R.H->StationToleranceCm);
	TestEqual(TEXT("No hull lost"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(TEXT("No speed lost"), R.P->GetSecondsSinceSpeedLoss() > 1.0e5f);
	TestEqual(TEXT("Not captured or failed"), R.FailCount, 0);
	return true;
}

namespace EnfTest
{
	/** Pip is put inside the Enforcer: the traffic collision rules apply, once. */
	inline bool CheckCollision(FAutomationTestBase& Test, EEnforcerKind Kind, float Hull)
	{
		FEnfRig R;
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		AEnforcerShip* E = R.Station(Kind, 7000.f, 1500.f, 0.f);
		if (!Test.TestNotNull(TEXT("The Enforcer"), E)) { return false; }
		int32 Episodes = 0;
		E->OnPlayerCollision.AddLambda([&Episodes](const FTrafficCollisionEvent&) { ++Episodes; });
		const float Top = R.P->GetFlightModel().TopSpeed;
		R.P->SetActorLocation(E->GetActorLocation());
		for (int32 i = 0; i < 60 && Episodes == 0; ++i) { R.Run(Frame); }
		if (!Test.TestEqual(TEXT("One collision episode"), Episodes, 1)) { return false; }
		const float Speed = R.P->GetFlightModel().GetSpeed();
		Test.TestEqual(TEXT("Hull cost is the type's collision damage"), R.P->GetHull(), R.P->GetMaxHull() - Hull);
		Test.TestTrue(FString::Printf(TEXT("Speed went to half of cruise (%.0f of %.0f)"), Speed, Top), Speed >= 0.5f * Top - 5.f && Speed <= 0.5f * Top + 300.f);
		R.Run(1.f);
		Test.TestEqual(TEXT("Still one episode"), Episodes, 1);
		Test.TestEqual(TEXT("Not a civilian hit"), R.P->GetCivilianKills(), 0);
		return true;
	}
}

ENF_TEST(FEnfCollidePatrol, "Test.Enforcer.NoRamming.CollidingWithASaucerCostsTwentyHullAndHalfTheSpeed")
bool FEnfCollidePatrol::RunTest(const FString&)
{
	return CheckCollision(*this, EEnforcerKind::Patrol, 20.f);
}

ENF_TEST(FEnfCollideCruiser, "Test.Enforcer.NoRamming.CollidingWithACruiserCostsFortyHullAndHalfTheSpeed")
bool FEnfCollideCruiser::RunTest(const FString&)
{
	return CheckCollision(*this, EEnforcerKind::Cruiser, 40.f);
}
