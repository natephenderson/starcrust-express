// T-075 (code task T-076): Enforcers can be destroyed (6 and 12 hits), the heat of bolts and kills, lock-on, no stagger, no ramming and the traffic collision rules.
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

	/** Fires hits-1 bolts (checks nothing died), then the killing one. Returns the heat gained over the whole thing. */
	inline float ShootDown(FAutomationTestBase& Test, FEnfRig& R, ATrafficObject* O, int32 Hits, const TCHAR* Name)
	{
		const float Heat0 = R.H->GetHeat();
		Test.TestTrue(TEXT("Fired the first bolts"), R.FireBolts(Hits - 1));
		Test.TestFalse(FString::Printf(TEXT("%s survives %d bolts"), Name, Hits - 1), O->IsDestroyed());
		Test.TestEqual(FString::Printf(TEXT("%s: hits taken"), Name), O->GetLaserHitsTaken(), Hits - 1);
		Test.TestEqual(TEXT("No kill yet"), R.Kills.Num(), 0);
		Test.TestNearlyEqual(TEXT("Every bolt that hit it added EnforcerHitHeat"), R.H->GetHeat(), Heat0 + (Hits - 1) * R.H->EnforcerHitHeat, 0.001f);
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
		return R.H->GetHeat() - Heat0;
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
	TestTrue(TEXT("Raises heat"), S.LaserRule == ETrafficLaserRule::RaisesHeat);
	TestFalse(TEXT("No longer avoid-only: it can be shot and locked"), S.bAvoidOnly);
	TestFalse(TEXT("Not a civilian"), S.bCivilian);
	TestEqual(TEXT("A collision costs half the cruise speed"), S.CollisionSpeedFraction, 0.5f);
	return true;
}

// ---------------------------------------------------------------- shooting them down

ENF_TEST(FEnfKillPatrol, "Test.Enforcer.Destructible.APatrolSaucerDiesOnTheSixthBoltAndTheKillAddsAStar")
bool FEnfKillPatrol::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol);
	if (!TestNotNull(TEXT("A patrol saucer dead ahead"), E)) { return false; }
	const float Gain = ShootDown(*this, R, E, 6, TEXT("Patrol saucer"));
	TestNearlyEqual(TEXT("Heat: 6 bolts x 0.1 + the kill's 0.5 = 1.1"), Gain, 6.f * R.H->EnforcerHitHeat + R.H->EnforcerKillHeat, 0.001f);
	TestFalse(TEXT("It left the Enforcer list at once"), R.H->GetEnforcers().Contains(E));
	TestTrue(TEXT("The enforcer-down pop started"), R.H->GetSecondsSinceEnforcerDown() < 1.f);
	return true;
}

ENF_TEST(FEnfKillCruiser, "Test.Enforcer.Destructible.ACruiserDiesOnTheTwelfthBoltAndTheKillAddsAStar")
bool FEnfKillCruiser::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser);
	if (!TestNotNull(TEXT("A cruiser dead ahead"), E)) { return false; }
	const float Gain = ShootDown(*this, R, E, 12, TEXT("Cruiser"));
	TestNearlyEqual(TEXT("Heat: 12 bolts x 0.1 + the kill's 0.5 = 1.7"), Gain, 12.f * R.H->EnforcerHitHeat + R.H->EnforcerKillHeat, 0.001f);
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
	const float Gain = ShootDown(*this, R, O, 12, TEXT("Authored Enforcer"));
	TestNearlyEqual(TEXT("Heat: 12 bolts x 0.1 + 0.5 = 1.7"), Gain, 12.f * R.H->EnforcerHitHeat + R.H->EnforcerKillHeat, 0.001f);
	TestEqual(TEXT("It was never a chaser"), R.H->GetEnforcers().Num(), 0);
	return true;
}

ENF_TEST(FEnfKillTunable, "Test.Enforcer.Destructible.TheKillHeatIsATunable")
bool FEnfKillTunable::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->EnforcerKillHeat = 0.25f;
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol);
	if (!TestNotNull(TEXT("A patrol saucer"), E)) { return false; }
	const float Gain = ShootDown(*this, R, E, 6, TEXT("Patrol saucer"));
	TestNearlyEqual(TEXT("Heat: 6 x 0.1 + 0.25"), Gain, 0.85f, 0.001f);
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

ENF_TEST(FEnfReplaced, "Test.Enforcer.Destructible.AKilledChaserIsReplacedWhileHeatStaysUp")
bool FEnfReplaced::RunTest(const FString&)
{
	FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->ChaserCount = 1;
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("The chaser arrives and holds station"), R.WaitOnStation(1, 15.f))) { return false; }
	AEnforcerShip* E = R.H->GetEnforcers()[0];
	const int32 Hits = E->GetToughness();
	E->SetStationOverride(5000.f, 0.f, 0.f);   // dead ahead so the laser finds it
	for (int32 i = 0; i < 10 * 60 && !(E->IsOnStation() && FMath::Abs(R.AheadOf(E) - 5000.f) < 400.f); ++i) { R.Run(Frame); }
	if (!TestTrue(TEXT("It moved onto the pinned station (set up)"), E->IsOnStation())) { return false; }
	TestTrue(TEXT("Shot down"), R.FireBolts(Hits));
	R.Run(0.1f);
	TestTrue(TEXT("Destroyed (set up)"), E->IsDestroyed());
	TestTrue(TEXT("Heat is still up (set up)"), R.H->GetHeatStars() >= 1);
	bool bBack = false;
	for (int32 i = 0; i < 12 * 60 && !bBack; ++i) { R.Run(Frame); bBack = R.H->GetEnforcers().Num() >= 1 && !R.H->GetEnforcers().Contains(E); }
	TestTrue(TEXT("A new Enforcer arrived within 12 s"), bBack);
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
	R.H->AddHeat(3.f);
	float Closest = 1.0e9f;
	int32 MostSeen = 0;
	for (int32 i = 0; i < 40 * 60; ++i)
	{
		R.Run(Frame);
		MostSeen = FMath::Max(MostSeen, R.H->GetEnforcers().Num());
		for (const AEnforcerShip* E : R.H->GetEnforcers()) { Closest = FMath::Min(Closest, static_cast<float>(FVector::Dist(E->GetActorLocation(), R.P->GetActorLocation()))); }
	}
	TestTrue(TEXT("Enforcers were there (set up)"), MostSeen >= 1);
	TestTrue(FString::Printf(TEXT("Over 40 s at 3 stars none came closer than the station band (closest %.0f cm)"), Closest), Closest >= R.H->StationAheadMinCm - R.H->StationToleranceCm);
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
		const float Heat0 = R.H->GetHeat();
		const float Top = R.P->GetFlightModel().TopSpeed;
		R.P->SetActorLocation(E->GetActorLocation());
		for (int32 i = 0; i < 60 && Episodes == 0; ++i) { R.Run(Frame); }
		if (!Test.TestEqual(TEXT("One collision episode"), Episodes, 1)) { return false; }
		const float Speed = R.P->GetFlightModel().GetSpeed();
		Test.TestEqual(TEXT("Hull cost is the type's collision damage"), R.P->GetHull(), R.P->GetMaxHull() - Hull);
		Test.TestTrue(FString::Printf(TEXT("Speed went to half of cruise (%.0f of %.0f)"), Speed, Top), Speed >= 0.5f * Top - 5.f && Speed <= 0.5f * Top + 300.f);
		R.Run(1.f);
		Test.TestEqual(TEXT("Still one episode"), Episodes, 1);
		Test.TestEqual(TEXT("No ram heat (it is not a civilian ship)"), R.H->GetHeat(), Heat0);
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
