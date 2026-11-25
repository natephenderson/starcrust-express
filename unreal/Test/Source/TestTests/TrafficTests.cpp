// T-049 (code task T-050): traffic, obstacles and boost gates in the tunnel. Written before the code exists, so this file does not compile until the
// Programmer adds the API below. Names are QA's; match them (or tell QA in a task note, never weaken a check).
//
// Scope: objects, their data, movement and collision EVENTS. Hull damage, laser, heat are later tasks (here "damage" is only data on the event).
//
// NEW header unreal/Test/Source/Test/TrafficTypes.h (module Test, TEST_API):
//   enum class ETrafficType : uint8 { SmallDebris, Civilian, MediumAsteroid, Cargo, LargeAsteroid, StarCruiser, Enforcer };   // Enforcer: data only, no map placements yet
//   enum class ETrafficLaserRule : uint8 { Free, RaisesHeat, Avoid };
//   enum class ETunnelLane : uint8 { Centre, Left, Right, Top, Bottom };
//   struct FTrafficSpec { int32 Toughness; float HullDamage; ETrafficLaserRule LaserRule; bool bAvoidOnly; bool bCivilian; float RadiusCm;
//                         bool IsIndestructible() const;                 // Toughness <= 0
//                         static FTrafficSpec For(ETrafficType Type); }; // the Design Doc table (see TrafficTests below); RadiusCm = collision sphere
//   struct FTrafficCollisionEvent { ETrafficType Type; float HullDamage; bool bCivilianHit; ATrafficObject* Object; ACrustBucketPawn* Pawn; };
//   struct FTunnelTrafficPlacement (USTRUCT, EditAnywhere fields) { ETrafficType Type; float DistanceCm; ETunnelLane Lane; float SpeedCmPerSec;
//        // signed along the tunnel: > 0 same way as the player, < 0 oncoming, 0 static
//        float DriftAmplitudeCm = 0; float DriftPeriodSec = 4; FVector2D DriftDir = (1,0); };   // drift = across the lane, (Right, Up) in the tunnel frame
//   struct FTunnelGatePlacement (USTRUCT) { float DistanceCm; ETunnelLane Lane; FVector2D OffsetCm = (0,0); };   // extra (Right, Up) offset: an off-the-line gate
//
// NEW header unreal/Test/Source/Test/TrafficObject.h:
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnTrafficCollision, const FTrafficCollisionEvent&);
//   UCLASS() class TEST_API ATrafficObject : public AActor
//     void InitOnTrack(ATunnelTrack* Track, ETrafficType Type, ETunnelLane Lane, float DistanceCm, float SpeedCmPerSec,
//                      float DriftAmplitudeCm = 0.f, float DriftPeriodSec = 4.f, FVector2D DriftDir = FVector2D(1, 0));
//        // snaps the actor to the lane at that distance (frame forward as actor forward, flipped when SpeedCmPerSec < 0), copies the FTrafficSpec
//     ETrafficType GetTrafficType() const; ETunnelLane GetLane() const; float GetDistanceAlongTunnel() const; float GetLaneSpeed() const;
//     int32 GetToughness() const; float GetHullDamage() const; ETrafficLaserRule GetLaserRule() const; bool IsIndestructible() const;
//     bool IsCivilian() const; float GetCollisionRadius() const; FVector2D GetDriftOffsetCm() const;   // current (Right, Up) drift offset
//     UPROPERTY(VisibleAnywhere) bool bAvoidOnly;               // red-and-white marking is driven by this
//     FOnTrafficCollision OnPlayerCollision;
//   Tick: DistanceCm += Speed * dt; location = lane position at DistanceCm + drift offset (sin(2 pi t / Period) * Amplitude * normalised DriftDir, t since Init);
//   so it follows bends. Collision with the player (no physics, like the ring): each tick, for each ACrustBucketPawn,
//   if distance(centres) < GetCollisionRadius() + Pawn->GetShipRadius() and the pawn was NOT overlapping last tick, broadcast OnPlayerCollision once
//   (one event per overlap episode; leaving and coming back is a new episode). bCivilianHit = spec.bCivilian (ramming a civilian or cargo ship).
//   Not destroyed by the hit.
//
// NEW header unreal/Test/Source/Test/BoostGate.h:
//   UCLASS() class TEST_API ABoostGate : public APepperoniRing   // the ring behaviour (RespawnSec 10, IsCollected, +10% meter, instant Extra Crispy); T-071: RadiusCm 900 (18 m), was 2000
//     ETunnelLane GetLane() const; float GetDistanceAlongTunnel() const;
//     void InitOnTrack(ATunnelTrack* Track, ETunnelLane Lane, float DistanceCm, FVector2D OffsetCm = FVector2D::ZeroVector);   // location = lane pos + offset, facing frame forward
//
// ADDITIONS to ATunnelTrack (TunnelTrack.h):
//   FVector2D GetLaneOffsetCm(ETunnelLane Lane, float DistanceCm) const;   // (Right, Up) offset of the lane in the tunnel frame; Centre = (0,0)
//   FVector   GetLanePosition(ETunnelLane Lane, float DistanceCm) const;   // Frame.Center + Right * x + Up * y
//   UPROPERTY(EditAnywhere) TArray<FTunnelTrafficPlacement> TrafficPlacements;
//   UPROPERTY(EditAnywhere) TArray<FTunnelGatePlacement> GatePlacements;
//   int32 SpawnPlacements();   // (CallInEditor too, and from BeginPlay when nothing is spawned yet) clears what it spawned before, then spawns an ATrafficObject per
//                              // traffic placement (InitOnTrack) and an ABoostGate per gate placement. Traffic placements with DistanceCm < GetSafeStartLengthCm()
//                              // are skipped (no traffic in the first 5 s). Returns the number of traffic actors spawned. Calling it twice never duplicates.
//   void ClearSpawnedPlacements();
//   const TArray<ATrafficObject*>& GetSpawnedTraffic() const; const TArray<ABoostGate*>& GetSpawnedGates() const;
//
// Map /Game/Maps/T2_TunnelGreybox: the track's TrafficPlacements and GatePlacements hold a first pass (counts and rules below).
//
// Not automated (Director to playtest): the red-and-white stripe and warning flash look, how traffic reads at speed, gate marker look, density feel
// (1 to 2 ships per 100 m is a design target, not tested), whether a blast is faster than a weave (laser is a later task).

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "Misc/PackageName.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "EngineUtils.h"

#define TRAFFIC_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define TRAFFIC_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, TRAFFIC_FLAGS)

namespace TrafficTest
{
	// T-071: the T2 greybox map was authored for the old 5500 cm/s cruise. Tests of the AUTHORED DATA (Test.Traffic.Map.*) measure it against that speed, so T-072 does not
	// have to touch the map; T-077 re-authors it for 11000 cm/s and then sets this to FShipFlightModel().TopSpeed. Tests of the CODE read the tunables instead.
	constexpr float AuthoredCruise = 5500.f;   // pins the safe start and the first-10-s avoid-only rule only; lane SPEEDS are checked against the live cruise speed
	constexpr float TubeR = 6000.f;
	const ETunnelLane AllLanes[5] = { ETunnelLane::Centre, ETunnelLane::Left, ETunnelLane::Right, ETunnelLane::Top, ETunnelLane::Bottom };
	const ETrafficType AllTypes[7] = { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::Cargo,
		ETrafficType::LargeAsteroid, ETrafficType::StarCruiser, ETrafficType::Enforcer };

	// T-071: distances written for the old 5500 cm/s cruise, scaled to the ship's cruise speed so the crossing times in the world tests are unchanged.
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }

	inline ATunnelTrack* Straight(FQaTestWorld& W, float Length = 120000.f, float Radius = TubeR)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (!T) { return nullptr; }
		TArray<FVector> P;
		for (int32 i = 0; i <= 10; ++i) { P.Add(FVector(Length / 10.f * i, 0, 0)); }
		T->BuildFromPoints(P, Radius);
		return T;
	}

	// Quarter circle of radius R in the XY plane, from the origin heading +X, turning toward +Y (about 15 degrees per control point).
	inline ATunnelTrack* Bend(FQaTestWorld& W, float R = 40000.f)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (!T) { return nullptr; }
		TArray<FVector> P;
		for (int32 i = 0; i <= 6; ++i)
		{
			const float A = FMath::DegreesToRadians(15.f * i);
			P.Add(FVector(R * FMath::Sin(A), R * (1.f - FMath::Cos(A)), 0.f));
		}
		T->BuildFromPoints(P, TubeR);
		return T;
	}

	inline ATrafficObject* Put(FQaTestWorld& W, ATunnelTrack* T, ETrafficType Type, ETunnelLane Lane, float Dist, float Speed,
		float Amp = 0.f, float Period = 4.f, FVector2D Dir = FVector2D(1, 0))
	{
		ATrafficObject* O = W.Spawn<ATrafficObject>();
		if (O) { O->InitOnTrack(T, Type, Lane, Dist, Speed, Amp, Period, Dir); }
		return O;
	}

	struct FCollisionLog
	{
		TArray<FTrafficCollisionEvent> Events;
		void Watch(ATrafficObject* O) { O->OnPlayerCollision.AddLambda([this](const FTrafficCollisionEvent& E) { Events.Add(E); }); }
	};

	inline FVector2D Project(const FTunnelFrame& F, const FVector& P)
	{
		const FVector D = P - F.Center;
		return FVector2D(FVector::DotProduct(D, F.Right), FVector::DotProduct(D, F.Up));
	}
}
using namespace TrafficTest;

// ---------------------------------------------------------------- lanes

TRAFFIC_TEST(FLaneFive, "Test.Traffic.Lanes.FiveLanesAroundTheCentreLineInsideTheTube")
bool FLaneFive::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const float D = 40000.f;
	const FTunnelFrame F = T->GetTunnelFrameAt(D);

	TestTrue(TEXT("Centre lane is on the centre line"), T->GetLanePosition(ETunnelLane::Centre, D).Equals(F.Center, 1.f));
	const FVector2D C = T->GetLaneOffsetCm(ETunnelLane::Centre, D);
	TestTrue(TEXT("Centre lane offset is (0,0)"), C.IsNearlyZero(1.f));

	const FVector2D L = T->GetLaneOffsetCm(ETunnelLane::Left, D), R = T->GetLaneOffsetCm(ETunnelLane::Right, D);
	const FVector2D Tp = T->GetLaneOffsetCm(ETunnelLane::Top, D), B = T->GetLaneOffsetCm(ETunnelLane::Bottom, D);
	TestTrue(FString::Printf(TEXT("Right lane is to the right (%f,%f)"), R.X, R.Y), R.X > 500.f && FMath::Abs(R.Y) < 1.f);
	TestTrue(FString::Printf(TEXT("Left lane is to the left (%f,%f)"), L.X, L.Y), L.X < -500.f && FMath::Abs(L.Y) < 1.f);
	TestTrue(FString::Printf(TEXT("Top lane is above (%f,%f)"), Tp.X, Tp.Y), Tp.Y > 500.f && FMath::Abs(Tp.X) < 1.f);
	TestTrue(FString::Printf(TEXT("Bottom lane is below (%f,%f)"), B.X, B.Y), B.Y < -500.f && FMath::Abs(B.X) < 1.f);
	TestNearlyEqual(TEXT("Left and right are the same distance out"), -L.X, R.X, 1.0);
	TestNearlyEqual(TEXT("Top and bottom are the same distance out"), -B.Y, Tp.Y, 1.0);
	TestNearlyEqual(TEXT("Side and vertical lanes are the same distance out"), R.X, Tp.Y, 1.0);

	// GetLanePosition agrees with the offset in the frame.
	for (ETunnelLane Lane : AllLanes)
	{
		const FVector P = T->GetLanePosition(Lane, D);
		const FVector2D O = T->GetLaneOffsetCm(Lane, D);
		TestTrue(TEXT("GetLanePosition = Center + Right*x + Up*y"), P.Equals(F.Center + F.Right * O.X + F.Up * O.Y, 1.f));
		TestTrue(TEXT("Lane position is on the tunnel cross section at that distance"), FMath::Abs(FVector::DotProduct(P - F.Center, F.Forward)) < 1.f);
		TestTrue(FString::Printf(TEXT("Lane %d keeps 1000 cm to the wall"), (int32)Lane), T->IsInside(P, 1000.f));
	}
	return true;
}

TRAFFIC_TEST(FLaneBend, "Test.Traffic.Lanes.FollowTheBendAndTheRadiusProfile")
bool FLaneBend::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Bend(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	for (float D = 500.f; D < T->GetLengthCm(); D += 4000.f)
	{
		const FTunnelFrame F = T->GetTunnelFrameAt(D);
		for (ETunnelLane Lane : AllLanes)
		{
			const FVector P = T->GetLanePosition(Lane, D);
			TestTrue(TEXT("Lane position lies in the cross section plane at its distance"), FMath::Abs(FVector::DotProduct(P - F.Center, F.Forward)) < 1.f);
			TestTrue(TEXT("Lane position inside the tube"), T->IsInside(P, 500.f));
		}
	}

	// Narrowing tunnel: lanes stay inside at every distance.
	ATunnelTrack* N = W.Spawn<ATunnelTrack>();
	TArray<FVector> Pts;
	for (int32 i = 0; i <= 10; ++i) { Pts.Add(FVector(10000.f * i, 0, 500000.f)); }
	TArray<FTunnelRadiusKey> Profile;
	FTunnelRadiusKey A; A.DistanceCm = 0.f; A.RadiusCm = 7500.f;
	FTunnelRadiusKey Z; Z.DistanceCm = 100000.f; Z.RadiusCm = 5000.f;
	Profile.Add(A); Profile.Add(Z);
	N->BuildFromPoints(Pts, Profile);
	for (float D = 0.f; D <= 100000.f; D += 5000.f)
	{
		for (ETunnelLane Lane : AllLanes) { TestTrue(FString::Printf(TEXT("Lane %d inside the narrowing tube at %f"), (int32)Lane, D), N->IsInside(N->GetLanePosition(Lane, D), 500.f)); }
	}
	return true;
}

// ---------------------------------------------------------------- the data table (Design Doc: Traffic and obstacles)

namespace TrafficTest
{
	struct FRow { ETrafficType Type; int32 Toughness; float Damage; ETrafficLaserRule Rule; bool bAvoid; bool bCivilian; const TCHAR* Name; };
	const FRow Table[7] = {
		{ ETrafficType::SmallDebris,   1, 10.f, ETrafficLaserRule::Free,       false, false, TEXT("Small debris") },
		{ ETrafficType::Civilian,      2, 20.f, ETrafficLaserRule::RaisesHeat, false, true,  TEXT("Civilian ship") },
		{ ETrafficType::MediumAsteroid,4, 20.f, ETrafficLaserRule::Free,       false, false, TEXT("Medium asteroid") },
		{ ETrafficType::Cargo,         4, 20.f, ETrafficLaserRule::RaisesHeat, false, true,  TEXT("Cargo ship") },
		{ ETrafficType::LargeAsteroid, 0, 40.f, ETrafficLaserRule::Avoid,      true,  false, TEXT("Large asteroid") },
		{ ETrafficType::StarCruiser,   0, 40.f, ETrafficLaserRule::Avoid,      true,  false, TEXT("Star cruiser") },
		{ ETrafficType::Enforcer,     12, 40.f, ETrafficLaserRule::RaisesHeat, false, false, TEXT("Enforcer cruiser") },   // T-076: destructible and shootable now (was 0 hits, avoid-only)
	};
}

TRAFFIC_TEST(FSpecTable, "Test.Traffic.Spec.MatchesTheDesignDocTable")
bool FSpecTable::RunTest(const FString&)
{
	for (const FRow& R : Table)
	{
		const FTrafficSpec S = FTrafficSpec::For(R.Type);
		TestEqual(*FString::Printf(TEXT("%s toughness (0 = cannot be destroyed)"), R.Name), S.Toughness, R.Toughness);
		TestEqual(*FString::Printf(TEXT("%s indestructible"), R.Name), S.IsIndestructible(), R.Toughness == 0);
		TestEqual(*FString::Printf(TEXT("%s collision hull damage"), R.Name), S.HullDamage, R.Damage);
		TestTrue(*FString::Printf(TEXT("%s laser rule"), R.Name), S.LaserRule == R.Rule);
		TestEqual(*FString::Printf(TEXT("%s avoid-only (large asteroid, star cruiser; the Enforcer is shootable since T-076)"), R.Name), S.bAvoidOnly, R.bAvoid);
		TestEqual(*FString::Printf(TEXT("%s counts as civilian (civilian and cargo)"), R.Name), S.bCivilian, R.bCivilian);
		TestTrue(*FString::Printf(TEXT("%s has a collision radius up to 25 m (%f)"), R.Name, S.RadiusCm), S.RadiusCm > 50.f && S.RadiusCm <= 2500.f);
	}
	TestTrue(TEXT("Small debris is smaller than a medium asteroid"), FTrafficSpec::For(ETrafficType::SmallDebris).RadiusCm < FTrafficSpec::For(ETrafficType::MediumAsteroid).RadiusCm);
	TestTrue(TEXT("A medium asteroid is not bigger than a large one"), FTrafficSpec::For(ETrafficType::MediumAsteroid).RadiusCm <= FTrafficSpec::For(ETrafficType::LargeAsteroid).RadiusCm);
	return true;
}

TRAFFIC_TEST(FActorData, "Test.Traffic.Actor.CarriesTheTypeDataAndExposesAvoidOnly")
bool FActorData::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	for (const FRow& R : Table)
	{
		ATrafficObject* O = Put(W, T, R.Type, ETunnelLane::Left, 30000.f, 0.f);
		if (!TestNotNull(R.Name, O)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s type"), R.Name), O->GetTrafficType() == R.Type);
		TestEqual(*FString::Printf(TEXT("%s toughness"), R.Name), O->GetToughness(), R.Toughness);
		TestEqual(*FString::Printf(TEXT("%s indestructible"), R.Name), O->IsIndestructible(), R.Toughness == 0);
		TestEqual(*FString::Printf(TEXT("%s damage"), R.Name), O->GetHullDamage(), R.Damage);
		TestTrue(*FString::Printf(TEXT("%s laser rule"), R.Name), O->GetLaserRule() == R.Rule);
		TestEqual(*FString::Printf(TEXT("%s bAvoidOnly (red-and-white marking)"), R.Name), O->bAvoidOnly, R.bAvoid);
		TestEqual(*FString::Printf(TEXT("%s civilian"), R.Name), O->IsCivilian(), R.bCivilian);
		TestTrue(*FString::Printf(TEXT("%s lane"), R.Name), O->GetLane() == ETunnelLane::Left);
		TestNearlyEqual(*FString::Printf(TEXT("%s radius"), R.Name), O->GetCollisionRadius(), FTrafficSpec::For(R.Type).RadiusCm, 0.5f);
	}
	return true;
}

// ---------------------------------------------------------------- movement along the lane

TRAFFIC_TEST(FMoveStraight, "Test.Traffic.Move.ShipDrivesAlongItsLaneSlowerThanCruise")
bool FMoveStraight::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const ETrafficType Ships[3] = { ETrafficType::Civilian, ETrafficType::Cargo, ETrafficType::StarCruiser };
	for (ETrafficType Type : Ships)
	{
		ATrafficObject* O = Put(W, T, Type, ETunnelLane::Top, 20000.f, 2500.f);
		if (!TestNotNull(TEXT("Ship"), O)) { continue; }
		TestTrue(TEXT("Starts on the lane"), O->GetActorLocation().Equals(T->GetLanePosition(ETunnelLane::Top, 20000.f), 2.f));
		TestNearlyEqual(TEXT("Lane speed reads back"), O->GetLaneSpeed(), 2500.f, 0.01f);
		TestTrue(TEXT("Slower than cruise"), O->GetLaneSpeed() < FShipFlightModel().TopSpeed);
		TestTrue(TEXT("Faces down the tunnel"), FlightTest::AngleDeg(O->GetActorForwardVector(), T->GetTunnelFrameAt(20000.f).Forward) < 3.f);
	}
	W.Tick(4.f);
	for (TActorIterator<ATrafficObject> It(W.World); It; ++It)
	{
		TestNearlyEqual(TEXT("Moved 4 s * 2500 cm/s along the tunnel"), It->GetDistanceAlongTunnel(), 30000.f, 20.f);
		TestTrue(TEXT("Still on its lane"), It->GetActorLocation().Equals(T->GetLanePosition(ETunnelLane::Top, It->GetDistanceAlongTunnel()), 5.f));
	}
	return true;
}

TRAFFIC_TEST(FMoveBend, "Test.Traffic.Move.FollowsABendAndKeepsItsLaneAndHeading")
bool FMoveBend::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Bend(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	ATrafficObject* O = Put(W, T, ETrafficType::Cargo, ETunnelLane::Top, 1000.f, 3000.f);
	if (!TestNotNull(TEXT("Cargo"), O)) { return false; }
	for (int32 Step = 1; Step <= 20; ++Step)
	{
		W.Tick(0.5f);
		const float D = O->GetDistanceAlongTunnel();
		TestNearlyEqual(TEXT("Distance advances by speed * time (arc length)"), D, 1000.f + 1500.f * Step, 20.f);
		TestTrue(TEXT("On the Top lane through the bend"), O->GetActorLocation().Equals(T->GetLanePosition(ETunnelLane::Top, D), 5.f));
		TestTrue(TEXT("Inside the tube"), T->IsInside(O->GetActorLocation(), O->GetCollisionRadius()));
		TestTrue(TEXT("Heading follows the tunnel"), FlightTest::AngleDeg(O->GetActorForwardVector(), T->GetTunnelFrameAt(D).Forward) < 3.f);
	}
	return true;
}

TRAFFIC_TEST(FMoveStatic, "Test.Traffic.Move.StaticObjectsStayPut")
bool FMoveStatic::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	ATrafficObject* A = Put(W, T, ETrafficType::LargeAsteroid, ETunnelLane::Right, 30000.f, 0.f);
	ATrafficObject* D = Put(W, T, ETrafficType::SmallDebris, ETunnelLane::Bottom, 35000.f, 0.f);
	if (!TestTrue(TEXT("Spawned"), A && D)) { return false; }
	const FVector A0 = A->GetActorLocation(), D0 = D->GetActorLocation();
	W.Tick(5.f);
	TestTrue(TEXT("Large asteroid did not move"), A->GetActorLocation().Equals(A0, 0.5f));
	TestTrue(TEXT("Debris did not move"), D->GetActorLocation().Equals(D0, 0.5f));
	TestTrue(TEXT("No drift offset"), A->GetDriftOffsetCm().IsNearlyZero(0.5f));
	return true;
}

TRAFFIC_TEST(FMoveOncoming, "Test.Traffic.Move.OncomingLaneTravelsTowardThePlayerAndFacesIt")
bool FMoveOncoming::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	ATrafficObject* O = Put(W, T, ETrafficType::Civilian, ETunnelLane::Left, 80000.f, -2000.f);
	if (!TestNotNull(TEXT("Oncoming civilian"), O)) { return false; }
	TestTrue(TEXT("Faces back up the tunnel"), FVector::DotProduct(O->GetActorForwardVector(), T->GetTunnelFrameAt(80000.f).Forward) < -0.99f);
	W.Tick(5.f);
	TestNearlyEqual(TEXT("Distance fell by 5 s * 2000"), O->GetDistanceAlongTunnel(), 70000.f, 20.f);
	TestTrue(TEXT("Still on its lane"), O->GetActorLocation().Equals(T->GetLanePosition(ETunnelLane::Left, O->GetDistanceAlongTunnel()), 5.f));
	return true;
}

TRAFFIC_TEST(FMoveDrift, "Test.Traffic.Move.DriftingObjectSwingsAcrossItsLaneAndBack")
bool FMoveDrift::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	// Drifts 1000 cm along Right with a 4 s period; stays at its distance (speed 0).
	ATrafficObject* O = Put(W, T, ETrafficType::MediumAsteroid, ETunnelLane::Top, 40000.f, 0.f, 1000.f, 4.f, FVector2D(1, 0));
	if (!TestNotNull(TEXT("Drifting asteroid"), O)) { return false; }
	const FTunnelFrame F = T->GetTunnelFrameAt(40000.f);
	const FVector2D Lane = T->GetLaneOffsetCm(ETunnelLane::Top, 40000.f);
	TestTrue(TEXT("Starts on the lane"), O->GetDriftOffsetCm().IsNearlyZero(5.f));
	W.Tick(1.f);
	TestTrue(FString::Printf(TEXT("A quarter period: 1000 to the right (%f,%f)"), O->GetDriftOffsetCm().X, O->GetDriftOffsetCm().Y), O->GetDriftOffsetCm().Equals(FVector2D(1000, 0), 15.f));
	TestTrue(TEXT("Location = lane + drift"), O->GetActorLocation().Equals(F.Center + F.Right * (Lane.X + 1000.f) + F.Up * Lane.Y, 15.f));
	W.Tick(1.f);
	TestTrue(TEXT("Half period: back on the lane"), O->GetDriftOffsetCm().IsNearlyZero(15.f));
	W.Tick(1.f);
	TestTrue(TEXT("Three quarters: 1000 to the left"), O->GetDriftOffsetCm().Equals(FVector2D(-1000, 0), 15.f));
	TestNearlyEqual(TEXT("Drift does not change the distance along the tunnel"), O->GetDistanceAlongTunnel(), 40000.f, 1.f);
	return true;
}

// ---------------------------------------------------------------- collision events with the player

namespace TrafficTest
{
	// Pawn at the tunnel start flying +X at cruise (tunnel runs along +X from the origin).
	inline ACrustBucketPawn* Player(FQaTestWorld& W, ETunnelLane Lane = ETunnelLane::Centre, ATunnelTrack* T = nullptr)
	{
		const FVector At = T ? T->GetLanePosition(Lane, 0.f) : FVector::ZeroVector;
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(At);
		if (P) { FlightTest::Fly(P); }
		return P;
	}
}

TRAFFIC_TEST(FHitEvent, "Test.Traffic.Collision.EventCarriesTypeAndDamageForEveryType")
bool FHitEvent::RunTest(const FString&)
{
	for (const FRow& R : Table)
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = Straight(W);
		ACrustBucketPawn* P = Player(W);
		ATrafficObject* O = Put(W, T, R.Type, ETunnelLane::Centre, D(16000.f), 0.f);
		if (!TestTrue(TEXT("Spawned"), T && P && O)) { return false; }
		FCollisionLog Log; Log.Watch(O);
		W.Tick(2.0f);
		TestEqual(*FString::Printf(TEXT("%s: no event before the ship arrives"), R.Name), Log.Events.Num(), 0);
		W.Tick(2.0f);
		if (!TestEqual(*FString::Printf(TEXT("%s: exactly one event for one pass"), R.Name), Log.Events.Num(), 1)) { continue; }
		const FTrafficCollisionEvent& E = Log.Events[0];
		TestTrue(*FString::Printf(TEXT("%s: type"), R.Name), E.Type == R.Type);
		TestEqual(*FString::Printf(TEXT("%s: damage"), R.Name), E.HullDamage, R.Damage);
		TestEqual(*FString::Printf(TEXT("%s: civilian hit flag"), R.Name), E.bCivilianHit, R.bCivilian);
		TestTrue(*FString::Printf(TEXT("%s: names the object"), R.Name), E.Object == O);
		TestTrue(*FString::Printf(TEXT("%s: names the pawn"), R.Name), E.Pawn == P);
	}
	return true;
}

TRAFFIC_TEST(FHitMoving, "Test.Traffic.Collision.OvertakingAMovingCivilianIsACivilianHit")
bool FHitMoving::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	ACrustBucketPawn* P = Player(W);
	ATrafficObject* O = Put(W, T, ETrafficType::Civilian, ETunnelLane::Centre, 9000.f, 2500.f);   // ship closes at about 3000 cm/s
	if (!TestTrue(TEXT("Spawned"), T && P && O)) { return false; }
	FCollisionLog Log; Log.Watch(O);
	W.Tick(6.f);
	if (!TestEqual(TEXT("One event"), Log.Events.Num(), 1)) { return false; }
	TestTrue(TEXT("Civilian hit"), Log.Events[0].bCivilianHit);
	TestEqual(TEXT("Damage 20"), Log.Events[0].HullDamage, 20.f);
	return true;
}

TRAFFIC_TEST(FHitMiss, "Test.Traffic.Collision.ShipInAnotherLaneIsNotHit")
bool FHitMiss::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	ACrustBucketPawn* P = Player(W);
	ATrafficObject* A = Put(W, T, ETrafficType::Civilian, ETunnelLane::Top, 12000.f, 0.f);
	ATrafficObject* B = Put(W, T, ETrafficType::SmallDebris, ETunnelLane::Left, 12000.f, 0.f);
	if (!TestTrue(TEXT("Spawned"), T && P && A && B)) { return false; }
	FCollisionLog LA, LB; LA.Watch(A); LB.Watch(B);
	W.Tick(4.f);
	TestEqual(TEXT("Top lane object: no event"), LA.Events.Num(), 0);
	TestEqual(TEXT("Left lane object: no event"), LB.Events.Num(), 0);
	return true;
}

TRAFFIC_TEST(FHitPlayerInLane, "Test.Traffic.Collision.ShipFlyingInTheObjectsLaneIsHit")
bool FHitPlayerInLane::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	ACrustBucketPawn* P = Player(W, ETunnelLane::Top, T);
	ATrafficObject* O = Put(W, T, ETrafficType::StarCruiser, ETunnelLane::Top, 16000.f, 0.f);
	if (!TestTrue(TEXT("Spawned"), T && P && O)) { return false; }
	FCollisionLog Log; Log.Watch(O);
	W.Tick(4.f);
	if (!TestEqual(TEXT("One event"), Log.Events.Num(), 1)) { return false; }
	TestEqual(TEXT("Star cruiser damage 40"), Log.Events[0].HullDamage, 40.f);
	TestFalse(TEXT("Not a civilian hit"), Log.Events[0].bCivilianHit);
	return true;
}

TRAFFIC_TEST(FHitAgain, "Test.Traffic.Collision.LeavingAndComingBackIsANewEvent")
bool FHitAgain::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	ACrustBucketPawn* P = Player(W);
	ATrafficObject* O = Put(W, T, ETrafficType::LargeAsteroid, ETunnelLane::Centre, 16000.f, 0.f);
	if (!TestTrue(TEXT("Spawned"), T && P && O)) { return false; }
	FCollisionLog Log; Log.Watch(O);
	W.Tick(4.f);
	if (!TestEqual(TEXT("First pass: one event"), Log.Events.Num(), 1)) { return false; }
	P->SetActorLocation(FVector(0, 0, 0));   // fly it again
	W.Tick(4.f);
	TestEqual(TEXT("Second pass: a second event"), Log.Events.Num(), 2);
	return true;
}

// ---------------------------------------------------------------- boost gates (the old Pepperoni Ring, in the tunnel)

TRAFFIC_TEST(FGateDefaults, "Test.Traffic.Gate.DefaultsAreEighteenMetresAcrossAndTenSeconds")
bool FGateDefaults::RunTest(const FString&)
{
	const ABoostGate* G = GetDefault<ABoostGate>();
	TestNearlyEqual(TEXT("T-071: about 18 m across (was the ring's 40 m); the full check is Test.BoostGate.Defaults"), G->RadiusCm, 900.f, 100.f);
	TestEqual(TEXT("Respawn after 10 s"), G->RespawnSec, 10.f);
	return true;
}

TRAFFIC_TEST(FGatePlaced, "Test.Traffic.Gate.PlacedByDistanceAndLaneFacingDownTheTunnel")
bool FGatePlaced::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Bend(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	for (float D : { 10000.f, 30000.f, 50000.f })
	{
		for (ETunnelLane Lane : AllLanes)
		{
			ABoostGate* G = W.Spawn<ABoostGate>();
			if (!TestNotNull(TEXT("Gate"), G)) { return false; }
			G->InitOnTrack(T, Lane, D);
			TestTrue(TEXT("At the lane position"), G->GetActorLocation().Equals(T->GetLanePosition(Lane, D), 2.f));
			TestTrue(TEXT("Lane reads back"), G->GetLane() == Lane);
			TestNearlyEqual(TEXT("Distance reads back"), G->GetDistanceAlongTunnel(), D, 1.f);
			TestTrue(TEXT("The hoop faces along the tunnel (either way)"), FMath::Abs(FVector::DotProduct(G->GetActorForwardVector(), T->GetTunnelFrameAt(D).Forward)) > 0.998f);
			TestTrue(TEXT("Not collected"), !G->IsCollected());
		}
	}
	ABoostGate* Off = W.Spawn<ABoostGate>();
	Off->InitOnTrack(T, ETunnelLane::Centre, 20000.f, FVector2D(1200.f, -800.f));
	const FTunnelFrame F = T->GetTunnelFrameAt(20000.f);
	TestTrue(TEXT("Off-the-line offset applies in (Right, Up)"), Off->GetActorLocation().Equals(F.Center + F.Right * 1200.f - F.Up * 800.f, 2.f));
	return true;
}

namespace TrafficTest
{
	// Pawn in the Top lane flying +X; a gate in the same lane at 40000 of a straight tunnel; boost meter brought below full with six short taps.
	inline ACrustBucketPawn* Setup(FQaTestWorld& W, ATunnelTrack*& T, ABoostGate*& G, bool bDrainMeter)
	{
		T = Straight(W, 160000.f);
		ACrustBucketPawn* P = Player(W, ETunnelLane::Top, T);
		G = W.Spawn<ABoostGate>();
		if (!T || !P || !G) { return nullptr; }
		G->InitOnTrack(T, ETunnelLane::Top, 70000.f);
		if (bDrainMeter)
		{
			W.Tick(0.2f);
			for (int32 Tap = 0; Tap < 6; ++Tap)
			{
				P->SetDebugInput(FlightTest::MakeInput(true));
				W.Tick(0.4f);
				P->SetDebugInput(FlightTest::MakeInput());
				W.Tick(0.5f);
			}
			P->SetDebugInput(FlightTest::MakeInput());
			// The meter refills at 0.05/s, so move the gate to just ahead of the ship (about 1 s of cruise) now that the meter is down.
			G->InitOnTrack(T, ETunnelLane::Top, T->GetClosestDistanceAlongTunnel(P->GetActorLocation()) + 6000.f);
		}
		return P;
	}
}

TRAFFIC_TEST(FGateFly, "Test.Traffic.Gate.FlyingThroughAddsTenPercentOfTheMeterAndGivesExtraCrispy")
bool FGateFly::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = nullptr; ABoostGate* G = nullptr;
	ACrustBucketPawn* P = Setup(W, T, G, true);
	if (!TestNotNull(TEXT("Setup"), P)) { return false; }
	TestFalse(TEXT("Not Extra Crispy from the taps"), P->IsExtraCrispy());
	const float GateX = G->GetDistanceAlongTunnel();
	TestTrue(FString::Printf(TEXT("The pawn has not reached the gate yet (x=%f, gate %f)"), P->GetActorLocation().X, GateX), P->GetActorLocation().X < GateX - 1500.f);
	for (int32 i = 0; i < 1200 && P->GetActorLocation().X < GateX - 500.f; ++i) { W.Tick(1.f / 60.f); }
	const float Before = P->GetBoostFraction();
	TestTrue(FString::Printf(TEXT("Meter is below 0.9 (%f)"), Before), Before < 0.9f);
	TestFalse(TEXT("Not Extra Crispy before the gate"), P->IsExtraCrispy());
	W.Tick(0.3f);
	TestTrue(TEXT("Extra Crispy after the gate"), P->IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("Meter rose by about 0.10 (%f -> %f)"), Before, P->GetBoostFraction()),
		P->GetBoostFraction() >= Before + 0.09f && P->GetBoostFraction() <= Before + 0.13f);
	TestTrue(TEXT("The gate is collected"), G->IsCollected());
	return true;
}

TRAFFIC_TEST(FGateCap, "Test.Traffic.Gate.MeterIsCappedAtFull")
bool FGateCap::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = nullptr; ABoostGate* G = nullptr;
	ACrustBucketPawn* P = Setup(W, T, G, false);
	if (!TestNotNull(TEXT("Setup"), P)) { return false; }
	TestNearlyEqual(TEXT("Meter starts full"), P->GetBoostFraction(), 1.f, 0.001f);
	W.Tick(14.f);   // reaches the gate at about 12.7 s
	TestTrue(TEXT("Collected"), G->IsCollected());
	TestTrue(TEXT("Extra Crispy even with a full meter"), P->IsExtraCrispy() || P->GetFlightModel().GetSpeed() > 5600.f);
	TestTrue(FString::Printf(TEXT("Meter not above 1 (%f)"), P->GetBoostFraction()), P->GetBoostFraction() <= 1.f + KINDA_SMALL_NUMBER);
	return true;
}

TRAFFIC_TEST(FGateMiss, "Test.Traffic.Gate.AGateInAnotherLaneIsNotCollected")
bool FGateMiss::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 160000.f);
	ACrustBucketPawn* P = Player(W, ETunnelLane::Centre, T);
	ABoostGate* G = W.Spawn<ABoostGate>();
	if (!TestTrue(TEXT("Spawned"), T && P && G)) { return false; }
	G->InitOnTrack(T, ETunnelLane::Bottom, 30000.f);   // 30 m below the centre lane, hoop radius 20 m
	W.Tick(9.f);
	TestFalse(TEXT("Gate not collected"), G->IsCollected());
	TestFalse(TEXT("Not Extra Crispy"), P->IsExtraCrispy());
	return true;
}

TRAFFIC_TEST(FGateRespawn, "Test.Traffic.Gate.RespawnsTenSecondsAfterBeingCollected")
bool FGateRespawn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W, 160000.f);
	ACrustBucketPawn* P = Player(W, ETunnelLane::Right, T);
	ABoostGate* G = W.Spawn<ABoostGate>();
	if (!TestTrue(TEXT("Spawned"), T && P && G)) { return false; }
	G->InitOnTrack(T, ETunnelLane::Right, 11000.f);   // crossed at about 2.0 s
	W.Tick(2.5f);
	if (!TestTrue(TEXT("Collected"), G->IsCollected())) { return false; }
	W.Tick(7.0f);   // about 7.5 s after the pickup
	TestTrue(TEXT("Still dim before ten seconds"), G->IsCollected());
	W.Tick(4.0f);   // about 11.5 s after
	TestFalse(TEXT("Back after ten seconds"), G->IsCollected());
	return true;
}

// ---------------------------------------------------------------- spawner / authoring path

namespace TrafficTest
{
	inline FTunnelTrafficPlacement Tp(ETrafficType Type, float Dist, ETunnelLane Lane, float Speed, float Amp = 0.f)
	{
		FTunnelTrafficPlacement P;
		P.Type = Type; P.DistanceCm = Dist; P.Lane = Lane; P.SpeedCmPerSec = Speed; P.DriftAmplitudeCm = Amp;
		return P;
	}
	inline FTunnelGatePlacement Gp(float Dist, ETunnelLane Lane, FVector2D Off = FVector2D::ZeroVector)
	{
		FTunnelGatePlacement G;
		G.DistanceCm = Dist; G.Lane = Lane; G.OffsetCm = Off;
		return G;
	}
}

TRAFFIC_TEST(FSpawnBuilds, "Test.Traffic.Spawner.BuildsActorsFromThePlacements")
bool FSpawnBuilds::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Bend(W, D(40000.f));   // T-071: a longer bend so the placements (scaled past the doubled safe start) fit
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->TrafficPlacements = {
		Tp(ETrafficType::Civilian, D(30000.f), ETunnelLane::Left, 2500.f),
		Tp(ETrafficType::Cargo, D(34000.f), ETunnelLane::Right, -2000.f),
		Tp(ETrafficType::LargeAsteroid, D(40000.f), ETunnelLane::Top, 0.f),
		Tp(ETrafficType::MediumAsteroid, D(46000.f), ETunnelLane::Bottom, 0.f, 800.f),
	};
	T->GatePlacements = { Gp(D(15000.f), ETunnelLane::Centre), Gp(D(26000.f), ETunnelLane::Top, FVector2D(500.f, 0.f)) };
	TestEqual(TEXT("Four traffic actors spawned"), T->SpawnPlacements(), 4);
	TestEqual(TEXT("GetSpawnedTraffic"), T->GetSpawnedTraffic().Num(), 4);
	TestEqual(TEXT("GetSpawnedGates"), T->GetSpawnedGates().Num(), 2);
	if (T->GetSpawnedTraffic().Num() != 4 || T->GetSpawnedGates().Num() != 2) { return false; }

	for (int32 i = 0; i < 4; ++i)
	{
		const FTunnelTrafficPlacement& Src = T->TrafficPlacements[i];
		const ATrafficObject* O = T->GetSpawnedTraffic()[i];
		TestTrue(TEXT("Type"), O->GetTrafficType() == Src.Type);
		TestTrue(TEXT("Lane"), O->GetLane() == Src.Lane);
		TestNearlyEqual(TEXT("Distance"), O->GetDistanceAlongTunnel(), Src.DistanceCm, 1.f);
		TestNearlyEqual(TEXT("Speed"), O->GetLaneSpeed(), Src.SpeedCmPerSec, 0.01f);
		TestTrue(TEXT("At the lane position"), O->GetActorLocation().Equals(T->GetLanePosition(Src.Lane, Src.DistanceCm), 2.f));
	}
	W.Tick(1.f);   // quarter of the 4 s default period: the drifting asteroid is off its lane, the static one is not
	TestTrue(TEXT("Drifting asteroid drifts"), T->GetSpawnedTraffic()[3]->GetDriftOffsetCm().Size() > 700.f);
	TestTrue(TEXT("Large asteroid does not"), T->GetSpawnedTraffic()[2]->GetDriftOffsetCm().IsNearlyZero(0.5f));

	const ABoostGate* G1 = T->GetSpawnedGates()[1];
	const FTunnelFrame F = T->GetTunnelFrameAt(D(26000.f));
	TestTrue(TEXT("Gate placed in its lane with the offset"), G1->GetActorLocation().Equals(T->GetLanePosition(ETunnelLane::Top, D(26000.f)) + F.Right * 500.f, 2.f));
	return true;
}

TRAFFIC_TEST(FSpawnSafeStart, "Test.Traffic.Spawner.NoTrafficInTheSafeStart")
bool FSpawnSafeStart::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const float Safe = T->GetSafeStartLengthCm();
	TestNearlyEqual(TEXT("Safe start is 5 s of cruise"), Safe, 5.f * FShipFlightModel().TopSpeed, 1.f);
	T->TrafficPlacements = {
		Tp(ETrafficType::Civilian, 1000.f, ETunnelLane::Centre, 2500.f),
		Tp(ETrafficType::SmallDebris, Safe - 100.f, ETunnelLane::Left, 0.f),
		Tp(ETrafficType::Cargo, Safe + 100.f, ETunnelLane::Right, 2500.f),
		Tp(ETrafficType::MediumAsteroid, D(60000.f), ETunnelLane::Top, 0.f),
	};
	TestEqual(TEXT("Only the two placements past the safe start are spawned"), T->SpawnPlacements(), 2);
	for (const ATrafficObject* O : T->GetSpawnedTraffic())
	{
		TestTrue(TEXT("Spawned traffic is past the safe start"), O->GetDistanceAlongTunnel() >= Safe);
	}
	return true;
}

TRAFFIC_TEST(FSpawnTwice, "Test.Traffic.Spawner.SpawningTwiceDoesNotDuplicateAndClearRemoves")
bool FSpawnTwice::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->TrafficPlacements = { Tp(ETrafficType::Civilian, D(40000.f), ETunnelLane::Left, 2500.f), Tp(ETrafficType::Cargo, D(50000.f), ETunnelLane::Right, 2500.f) };
	T->GatePlacements = { Gp(D(45000.f), ETunnelLane::Centre) };
	T->SpawnPlacements();
	T->SpawnPlacements();
	int32 Traffic = 0, Gates = 0;
	for (TActorIterator<ATrafficObject> It(W.World); It; ++It) { ++Traffic; }
	for (TActorIterator<ABoostGate> It(W.World); It; ++It) { ++Gates; }
	TestEqual(TEXT("Two traffic actors in the world"), Traffic, 2);
	TestEqual(TEXT("One gate in the world"), Gates, 1);
	T->ClearSpawnedPlacements();
	TestEqual(TEXT("Cleared list"), T->GetSpawnedTraffic().Num() + T->GetSpawnedGates().Num(), 0);
	return true;
}

TRAFFIC_TEST(FSpawnPlays, "Test.Traffic.Spawner.SpawnedTrafficMovesAndHitsThePlayer")
bool FSpawnPlays::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = Straight(W);
	ACrustBucketPawn* P = Player(W);
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	T->TrafficPlacements = { Tp(ETrafficType::Civilian, D(30000.f), ETunnelLane::Centre, 2500.f) };
	T->SpawnPlacements();
	if (!TestEqual(TEXT("One traffic actor"), T->GetSpawnedTraffic().Num(), 1)) { return false; }
	FCollisionLog Log; Log.Watch(T->GetSpawnedTraffic()[0]);
	W.Tick(10.f);
	TestEqual(TEXT("The player overtook it: one civilian hit"), Log.Events.Num(), 1);
	return true;
}

// ---------------------------------------------------------------- the T2 map: first pass of traffic, obstacles and gate chains

namespace TrafficTest
{
	inline ATunnelTrack* LoadT2Track(FAutomationTestBase& Test, UWorld*& OutWorld)
	{
		const TCHAR* const MapPath = TEXT("/Game/Maps/T2_TunnelGreybox");
		OutWorld = nullptr;
		if (!Test.TestTrue(TEXT("Map exists"), FPackageName::DoesPackageExist(MapPath))) { return nullptr; }
		if (!Test.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(MapPath, false, false))) { return nullptr; }
		OutWorld = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (!Test.TestNotNull(TEXT("Editor world"), OutWorld)) { return nullptr; }
		for (TActorIterator<ATunnelTrack> It(OutWorld); It; ++It) { return *It; }
		Test.AddError(TEXT("No ATunnelTrack in the map"));
		return nullptr;
	}

	inline int32 CountOf(const ATunnelTrack* T, ETrafficType Type)
	{
		int32 N = 0;
		for (const FTunnelTrafficPlacement& P : T->TrafficPlacements) { if (P.Type == Type) { ++N; } }
		return N;
	}
}

TRAFFIC_TEST(FMapCounts, "Test.Traffic.Map.HasAFirstPassOfEveryObjectType")
bool FMapCounts::RunTest(const FString&)
{
	UWorld* World = nullptr;
	ATunnelTrack* T = LoadT2Track(*this, World);
	if (!T) { return false; }
	TestTrue(FString::Printf(TEXT("At least 40 traffic and obstacle placements (%d)"), T->TrafficPlacements.Num()), T->TrafficPlacements.Num() >= 40);
	TestTrue(FString::Printf(TEXT("Small debris >= 8 (%d)"), CountOf(T, ETrafficType::SmallDebris)), CountOf(T, ETrafficType::SmallDebris) >= 8);
	TestTrue(FString::Printf(TEXT("Civilian ships >= 8 (%d)"), CountOf(T, ETrafficType::Civilian)), CountOf(T, ETrafficType::Civilian) >= 8);
	TestTrue(FString::Printf(TEXT("Cargo ships >= 5 (%d)"), CountOf(T, ETrafficType::Cargo)), CountOf(T, ETrafficType::Cargo) >= 5);
	TestTrue(FString::Printf(TEXT("Medium asteroids >= 5 (%d)"), CountOf(T, ETrafficType::MediumAsteroid)), CountOf(T, ETrafficType::MediumAsteroid) >= 5);
	TestTrue(FString::Printf(TEXT("Large asteroids >= 3 (%d)"), CountOf(T, ETrafficType::LargeAsteroid)), CountOf(T, ETrafficType::LargeAsteroid) >= 3);
	TestTrue(FString::Printf(TEXT("Star cruisers >= 2 (%d)"), CountOf(T, ETrafficType::StarCruiser)), CountOf(T, ETrafficType::StarCruiser) >= 2);
	TestEqual(TEXT("No Enforcers yet (heat is a later task)"), CountOf(T, ETrafficType::Enforcer), 0);

	int32 Drifting = 0, StaticObstacles = 0;
	for (const FTunnelTrafficPlacement& P : T->TrafficPlacements)
	{
		const bool bObstacle = P.Type == ETrafficType::SmallDebris || P.Type == ETrafficType::MediumAsteroid || P.Type == ETrafficType::LargeAsteroid;
		if (bObstacle) { TestEqual(TEXT("Debris and asteroids hold their distance (they drift across the lane, not along it)"), P.SpeedCmPerSec, 0.f); }
		if (bObstacle && P.DriftAmplitudeCm > 0.f) { ++Drifting; }
		if (bObstacle && P.DriftAmplitudeCm <= 0.f) { ++StaticObstacles; }
		if (P.Type == ETrafficType::LargeAsteroid) { TestEqual(TEXT("Large asteroids are static"), P.DriftAmplitudeCm, 0.f); }
	}
	TestTrue(FString::Printf(TEXT("At least 3 drifting obstacles (%d)"), Drifting), Drifting >= 3);
	TestTrue(FString::Printf(TEXT("At least 3 static obstacles (%d)"), StaticObstacles), StaticObstacles >= 3);
	return true;
}

TRAFFIC_TEST(FMapRules, "Test.Traffic.Map.PlacementsFollowTheLevelDesignRules")
bool FMapRules::RunTest(const FString&)
{
	UWorld* World = nullptr;
	ATunnelTrack* T = LoadT2Track(*this, World);
	if (!T) { return false; }
	const float LiveCruise = GetDefault<ACrustBucketPawn>()->TopSpeed;   // lane speeds doubled with the cruise speed (11000)
	const float Safe = T->SafeStartSeconds * AuthoredCruise, Len = T->GetLengthCm();   // the safe start the data was authored against (5 s of the old cruise)
	bool bLaneUsedByAvoid[5] = { false, false, false, false, false };
	int32 Bad = 0;
	for (const FTunnelTrafficPlacement& P : T->TrafficPlacements)
	{
		const FTrafficSpec S = FTrafficSpec::For(P.Type);
		if (P.DistanceCm < Safe) { AddError(FString::Printf(TEXT("Placement at %f cm is inside the safe start (< %f)"), P.DistanceCm, Safe)); ++Bad; }
		if (P.DistanceCm > Len - 15000.f) { AddError(FString::Printf(TEXT("Placement at %f cm is inside the last 150 m (tunnel %f)"), P.DistanceCm, Len)); ++Bad; }
		// Inside the tube at its lane, including the full drift swing.
		const FTunnelFrame F = T->GetTunnelFrameAt(P.DistanceCm);
		const FVector2D Dir = P.DriftDir.GetSafeNormal();
		for (float Sign : { -1.f, 0.f, 1.f })
		{
			const FVector At = T->GetLanePosition(P.Lane, P.DistanceCm) + (F.Right * Dir.X + F.Up * Dir.Y) * (Sign * P.DriftAmplitudeCm);
			if (!T->IsInside(At, S.RadiusCm)) { AddError(FString::Printf(TEXT("Placement at %f cm lane %d type %d leaves the tube (drift %f)"), P.DistanceCm, (int32)P.Lane, (int32)P.Type, Sign * P.DriftAmplitudeCm)); ++Bad; break; }
		}
		// Speeds: ships slower than cruise (oncoming allowed), star cruisers slow; not stopped.
		const bool bShip = P.Type == ETrafficType::Civilian || P.Type == ETrafficType::Cargo || P.Type == ETrafficType::StarCruiser;
		if (bShip && (P.SpeedCmPerSec == 0.f || FMath::Abs(P.SpeedCmPerSec) >= LiveCruise)) { AddError(FString::Printf(TEXT("Ship at %f cm has speed %f: must move, slower than cruise"), P.DistanceCm, P.SpeedCmPerSec)); ++Bad; }
		if (P.Type == ETrafficType::StarCruiser && FMath::Abs(P.SpeedCmPerSec) > 0.5f * LiveCruise) { AddError(TEXT("Star cruiser should be slow (at most half of cruise)")); ++Bad; }
		if (S.bAvoidOnly)
		{
			bLaneUsedByAvoid[(int32)P.Lane] = true;
			if (P.DistanceCm < 10.f * AuthoredCruise) { AddError(FString::Printf(TEXT("Avoid-only object at %f cm is inside the first 10 s (55000 cm)"), P.DistanceCm)); ++Bad; }
		}
		if (Bad > 10) { break; }
	}
	int32 FreeLanes = 0;
	for (bool b : bLaneUsedByAvoid) { if (!b) { ++FreeLanes; } }
	TestTrue(TEXT("At least one lane is free of avoid-only objects for the whole tunnel (a pure weave is always possible)"), FreeLanes >= 1);
	TestEqual(TEXT("No placement rule broken"), Bad, 0);

	// Never block more than 3 of the 5 lanes at once: avoid-only objects within 100 m of each other cover at most 3 distinct lanes.
	TArray<FTunnelTrafficPlacement> Avoid;
	for (const FTunnelTrafficPlacement& P : T->TrafficPlacements) { if (FTrafficSpec::For(P.Type).bAvoidOnly) { Avoid.Add(P); } }
	for (const FTunnelTrafficPlacement& A : Avoid)
	{
		TSet<int32> Lanes;
		for (const FTunnelTrafficPlacement& B : Avoid) { if (FMath::Abs(A.DistanceCm - B.DistanceCm) <= 10000.f) { Lanes.Add((int32)B.Lane); } }
		TestTrue(FString::Printf(TEXT("At %f cm: avoid-only objects within 100 m cover %d lanes (max 3)"), A.DistanceCm, Lanes.Num()), Lanes.Num() <= 3);
	}
	return true;
}

TRAFFIC_TEST(FMapGates, "Test.Traffic.Map.HasGateChainsInSeveralLanes")
bool FMapGates::RunTest(const FString&)
{
	UWorld* World = nullptr;
	ATunnelTrack* T = LoadT2Track(*this, World);
	if (!T) { return false; }
	TArray<FTunnelGatePlacement> G = T->GatePlacements;
	G.Sort([](const FTunnelGatePlacement& A, const FTunnelGatePlacement& B) { return A.DistanceCm < B.DistanceCm; });
	TestTrue(FString::Printf(TEXT("At least 10 gates (%d)"), G.Num()), G.Num() >= 10);

	TSet<int32> Lanes;
	int32 OffLine = 0;
	for (const FTunnelGatePlacement& P : G)
	{
		Lanes.Add((int32)P.Lane);
		if (!P.OffsetCm.IsNearlyZero(100.f)) { ++OffLine; }
		TestTrue(FString::Printf(TEXT("Gate at %f cm inside the tube (hoop radius 2000)"), P.DistanceCm),
			T->IsInside(T->GetLanePosition(P.Lane, P.DistanceCm) + T->GetTunnelFrameAt(P.DistanceCm).Right * P.OffsetCm.X + T->GetTunnelFrameAt(P.DistanceCm).Up * P.OffsetCm.Y, 0.f));
		TestTrue(TEXT("Gate inside the tunnel length"), P.DistanceCm > 0.f && P.DistanceCm < T->GetLengthCm());
	}
	TestTrue(FString::Printf(TEXT("Gates sit in at least 3 lanes (%d)"), Lanes.Num()), Lanes.Num() >= 3);
	TestTrue(FString::Printf(TEXT("At least 2 gates are off the line (%d)"), OffLine), OffLine >= 2);

	// A chain: at least 4 consecutive gates with 90 to 130 m between neighbours. Want at least 2 chains.
	int32 Chains = 0, Run = 1;
	for (int32 i = 1; i <= G.Num(); ++i)
	{
		const bool bLink = i < G.Num() && G[i].DistanceCm - G[i - 1].DistanceCm >= 9000.f && G[i].DistanceCm - G[i - 1].DistanceCm <= 13000.f;
		if (bLink) { ++Run; }
		else { if (Run >= 4) { ++Chains; } Run = 1; }
	}
	TestTrue(FString::Printf(TEXT("At least 2 chains of 4 or more gates, 90 to 130 m apart (%d)"), Chains), Chains >= 2);
	return true;
}

TRAFFIC_TEST(FMapSpawn, "Test.Traffic.Map.PlacementsBuildIntoActorsInsideTheTube")
bool FMapSpawn::RunTest(const FString&)
{
	UWorld* World = nullptr;
	ATunnelTrack* T = LoadT2Track(*this, World);
	if (!T) { return false; }
	// T-071: SpawnPlacements skips traffic inside the code's safe start (5 s of the new, doubled cruise = 550 m). The authored data (made for 5500 cm/s) has placements from
	// 275 m, so the expected count is the placements at or past the new safe start; T-077's re-authored map has none inside it, and then this is every placement.
	int32 Expected = 0;
	for (const FTunnelTrafficPlacement& P : T->TrafficPlacements) { if (P.DistanceCm >= T->GetSafeStartLengthCm()) { ++Expected; } }
	TestEqual(TEXT("Every map placement past the safe start builds"), T->SpawnPlacements(), Expected);
	TestEqual(TEXT("Gates built"), T->GetSpawnedGates().Num(), T->GatePlacements.Num());
	for (const ATrafficObject* O : T->GetSpawnedTraffic())
	{
		TestTrue(TEXT("Spawned object is inside the tube"), T->IsInside(O->GetActorLocation(), O->GetCollisionRadius()));
		TestTrue(TEXT("Past the safe start"), O->GetDistanceAlongTunnel() >= T->GetSafeStartLengthCm());
	}
	T->ClearSpawnedPlacements();
	return true;
}
