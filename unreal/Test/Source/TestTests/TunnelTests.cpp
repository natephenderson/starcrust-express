// T-047 (code task T-048): tunnel builder and free flight in the tube. Written before the code exists, so this file does not compile until the
// Programmer adds the API below. Names are QA's; match them (or tell QA in a task note, never weaken a check).
//
// NEW header unreal/Test/Source/Test/TunnelTrack.h (module Test, TEST_API):
//
//   struct FTunnelRadiusKey { float DistanceCm = 0.f; float RadiusCm = 6000.f; };   // radius profile key (linear between keys, clamped outside)
//   struct FTunnelFrame { FVector Center; FVector Forward; FVector Up; FVector Right; };  // orthonormal (Right is perpendicular to both; sign is free)
//   struct FTunnelWallContact { bool bHit; FVector Location; FVector Velocity; float ImpactSpeed; };   // result of ResolveWall
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelWallHit, float /*ImpactSpeedCmPerSec*/);
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelDelivered, float /*SecondsRemaining*/);
//
//   UCLASS() class TEST_API ATunnelTrack : public AActor
//     // building (works in a bare transient world and in an editor world that is not played: no BeginPlay needed for queries;
//     // the map version builds itself from saved EditAnywhere control points / radius profile in OnConstruction)
//     void  BuildFromPoints(const TArray<FVector>& WorldPoints, float RadiusCm);                       // uniform radius
//     void  BuildFromPoints(const TArray<FVector>& WorldPoints, const TArray<FTunnelRadiusKey>& Profile);  // profile along the length
//     UPROPERTY(EditAnywhere) float DefaultRadiusCm = 6000.f;   // 120 m across; must stay within 5000..7500 (Design Doc 100-150 m)
//     UPROPERTY(EditAnywhere) float WallBounce = 0.3f;          // fraction of the into-wall speed returned inward; 0 < WallBounce <= 0.5 ("small bounce")
//     UPROPERTY(EditAnywhere) float SafeStartSeconds = 5.f;     // safe stretch at the junction start (no traffic: later task)
//     UPROPERTY(EditAnywhere) float TimerGraceSec = 15.f;       // timer = par + 15 s
//     float GetLengthCm() const;                                // arc length of the centre line
//     float GetClosestDistanceAlongTunnel(const FVector& Location) const;   // clamped to 0..Length
//     FTunnelFrame GetTunnelFrameAt(float DistanceCm) const;    // distance clamped to 0..Length; Up is perpendicular to Forward and stays near world up on flat tunnels
//     float GetRadiusAt(float DistanceCm) const;                // clamped
//     bool  IsInside(const FVector& Location, float MarginCm = 0.f) const;   // radial distance from the centre line < radius - margin
//     FTransform GetStartTransform() const;                     // location = frame(0).Center, rotation faces frame(0).Forward with frame(0).Up
//     float GetSafeStartLengthCm() const;                       // SafeStartSeconds * cruise speed (T-071: 11000)
//     float GetParSeconds() const;                              // Length / cruise speed (T-071: 11000)
//     float GetTimerSeconds() const;                            // par + TimerGraceSec
//     FTunnelWallContact ResolveWall(const FVector& Location, const FVector& Velocity, float ShipRadiusCm) const;
//         // PURE (no state change). Touching = radial distance + ShipRadius > radius. If touching: Location pushed back inside so radial distance
//         // <= radius - ShipRadius; Velocity: component along the wall (tangent to the tube) kept, into-wall component removed and replaced by
//         // WallBounce * (into-wall speed) pointing inward; ImpactSpeed = the into-wall speed before (0 if already moving inward).
//         // Not touching: bHit false, both unchanged.
//     // Ship response (in the track's Tick, bare world, no physics needed; the track must run AFTER the pawn each frame so that at the end of every
//     // world tick the pawn centre is inside): for every ACrustBucketPawn that is touching, the track moves it back inside and turns its flight
//     // velocity per ResolveWall (heading changes to the new velocity direction; the flight model's speed/boost/cruise logic is untouched).
//     int32 GetWallHitCount() const;                            // one per contact episode: a scrape of a few frames is ONE hit (cooldown like the pawn's HazardCooldown 0.3 s)
//     FOnTunnelWallHit OnWallHit;                               // broadcast with each counted hit
//     // exit and delivery
//     ATunnelDropRing* GetDropRing() const;                     // spawned by BuildFromPoints at frame(Length).Center, facing frame(Length).Forward
//     UDeliveryOrder* StartRun(int32 Fare);                     // starts an order with GetTimerSeconds() (existing UDeliveryOrder; it ticks while the track ticks)
//     UDeliveryOrder* GetActiveOrder() const;
//     FOnTunnelDelivered OnDelivered;                           // fired once when the ring completes the order; arg = order remaining seconds
//
//   UCLASS() class TEST_API ATunnelDropRing : public AActor    // same disc test as APepperoniRing (FHatchRing::SegmentPassesThrough), crossed either way
//     UPROPERTY(EditAnywhere) float RadiusCm = 2000.f;         // 40 m across
//     bool IsDelivered() const;
//   A ship that crosses the ring disc inside RadiusCm while an order is running completes the track's order (UDeliveryOrder::Complete) and fires
//   OnDelivered once. Outside RadiusCm it does nothing.
//
// Map /Game/Maps/T2_TunnelGreybox (see the map tests at the end): one ATunnelTrack built from saved points, one drop ring (via the track),
// one APlayerStart at the tunnel start, par time between 100 and 140 s.
//
// Not automated (Director to playtest): how the scrape and bounce feel, camera in bends, the transparent shell and skybox look, hull damage (later task).

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "CrustBucketPawn.h"
#include "DeliveryOrder.h"
#include "DeliveryRules.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "Misc/PackageName.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"

#define TUNNEL_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define TUNNEL_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, TUNNEL_FLAGS)

namespace TunnelTest
{
	constexpr float ShipR = 160.f;

	// T-071: a tunnel length written for the old 5500 cm/s cruise, scaled to the ship's cruise speed so the par and timer seconds in these tests are unchanged.
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }

	// A straight run of points from Origin along Dir: 10 segments of Length / 10 each.
	inline TArray<FVector> StraightPoints(const FVector& Origin, const FVector& Dir, int32 Segments, float SegLen)
	{
		TArray<FVector> P;
		for (int32 i = 0; i <= Segments; ++i) { P.Add(Origin + Dir.GetSafeNormal() * (SegLen * i)); }
		return P;
	}

	// Quarter circle of radius R in the XY plane, from (0,0,0) heading +X, turning right (toward +Y), sampled every 15 degrees.
	inline TArray<FVector> QuarterTurnPoints(float R)
	{
		TArray<FVector> P;
		for (int32 i = 0; i <= 6; ++i)
		{
			const float A = FMath::DegreesToRadians(15.f * i);
			P.Add(FVector(R * FMath::Sin(A), R * (1.f - FMath::Cos(A)), 0.f));
		}
		return P;
	}

	inline ATunnelTrack* SpawnStraight(FQaTestWorld& W, float Length, float Radius, const FVector& Origin = FVector::ZeroVector, const FVector& Dir = FVector::ForwardVector)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (T) { T->BuildFromPoints(StraightPoints(Origin, Dir, 10, Length / 10.f), Radius); }
		return T;
	}

	inline float RadialDist(const FVector& P, const FVector& Origin, const FVector& Dir)
	{
		const FVector D = Dir.GetSafeNormal();
		const FVector Rel = P - Origin;
		return (Rel - D * FVector::DotProduct(Rel, D)).Size();
	}
}
using namespace TunnelTest;

// ---------------------------------------------------------------- defaults

TUNNEL_TEST(FTunnelDefaults, "Test.Tunnel.Defaults.WidthBouncePar")
bool FTunnelDefaults::RunTest(const FString&)
{
	const ATunnelTrack* T = GetDefault<ATunnelTrack>();
	TestTrue(FString::Printf(TEXT("Default diameter 100..150 m (radius %f cm)"), T->DefaultRadiusCm), T->DefaultRadiusCm >= 5000.f && T->DefaultRadiusCm <= 7500.f);
	TestTrue(FString::Printf(TEXT("Small bounce 0 < b <= 0.5 (%f)"), T->WallBounce), T->WallBounce > 0.f && T->WallBounce <= 0.5f);
	TestEqual(TEXT("Safe start is 5 s"), T->SafeStartSeconds, 5.f);
	TestEqual(TEXT("Timer grace is 15 s"), T->TimerGraceSec, 15.f);
	TestEqual(TEXT("Drop ring is 40 m across"), GetDefault<ATunnelDropRing>()->RadiusCm, 2000.f);
	return true;
}

// ---------------------------------------------------------------- spline math

TUNNEL_TEST(FTunnelStraightLength, "Test.Tunnel.Spline.StraightLengthMatchesThePoints")
bool FTunnelStraightLength::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TestNearlyEqual(TEXT("Length"), T->GetLengthCm(), 90000.f, 100.f);
	return true;
}

TUNNEL_TEST(FTunnelStraightFrames, "Test.Tunnel.Spline.StraightFramesAreOrthonormalAndOnTheLine")
bool FTunnelStraightFrames::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	for (float D : { 0.f, 1000.f, 45000.f, 89000.f, 90000.f })
	{
		const FTunnelFrame F = T->GetTunnelFrameAt(D);
		const FString L = FString::Printf(TEXT("d=%.0f"), D);
		TestTrue(L + TEXT(" centre on the line"), F.Center.Equals(FVector(D, 0, 0), 100.f));
		TestTrue(L + TEXT(" forward is +X"), F.Forward.Equals(FVector::ForwardVector, 0.01f));
		TestTrue(L + TEXT(" up is +Z on a flat tunnel"), F.Up.Equals(FVector::UpVector, 0.01f));
		TestNearlyEqual(L + TEXT(" up unit"), static_cast<float>(F.Up.Size()), 1.f, 1e-3f);
		TestNearlyEqual(L + TEXT(" right unit"), static_cast<float>(F.Right.Size()), 1.f, 1e-3f);
		TestNearlyEqual(L + TEXT(" up perpendicular to forward"), static_cast<float>(FVector::DotProduct(F.Up, F.Forward)), 0.f, 1e-3f);
		TestNearlyEqual(L + TEXT(" right perpendicular to forward"), static_cast<float>(FVector::DotProduct(F.Right, F.Forward)), 0.f, 1e-3f);
		TestNearlyEqual(L + TEXT(" right perpendicular to up"), static_cast<float>(FVector::DotProduct(F.Right, F.Up)), 0.f, 1e-3f);
	}
	return true;
}

TUNNEL_TEST(FTunnelFrameClamp, "Test.Tunnel.Spline.FrameDistanceIsClampedToTheTunnel")
bool FTunnelFrameClamp::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TestTrue(TEXT("Negative distance is the start"), T->GetTunnelFrameAt(-500.f).Center.Equals(T->GetTunnelFrameAt(0.f).Center, 1.f));
	TestTrue(TEXT("Past the end is the end"), T->GetTunnelFrameAt(1.0e7f).Center.Equals(T->GetTunnelFrameAt(T->GetLengthCm()).Center, 1.f));
	TestNearlyEqual(TEXT("Radius clamps too"), T->GetRadiusAt(-1.f), T->GetRadiusAt(0.f), 0.01f);
	return true;
}

TUNNEL_TEST(FTunnelClosest, "Test.Tunnel.Spline.ClosestDistanceAlongTheTunnel")
bool FTunnelClosest::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TestNearlyEqual(TEXT("On the line"), T->GetClosestDistanceAlongTunnel(FVector(30000, 0, 0)), 30000.f, 50.f);
	TestNearlyEqual(TEXT("Off the line (sideways and up)"), T->GetClosestDistanceAlongTunnel(FVector(30000, 3000, 2000)), 30000.f, 50.f);
	TestNearlyEqual(TEXT("Behind the start clamps to 0"), T->GetClosestDistanceAlongTunnel(FVector(-5000, 100, 0)), 0.f, 1.f);
	TestNearlyEqual(TEXT("Past the end clamps to the length"), T->GetClosestDistanceAlongTunnel(FVector(95000, 0, 0)), 90000.f, 1.f);
	return true;
}

TUNNEL_TEST(FTunnelCurveLength, "Test.Tunnel.Spline.QuarterTurnLengthAndHeading")
bool FTunnelCurveLength::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const float R = 100000.f;
	T->BuildFromPoints(QuarterTurnPoints(R), 6000.f);
	const float Expected = PI * 0.5f * R;
	TestTrue(FString::Printf(TEXT("Length %f within 1%% of a quarter circle %f"), T->GetLengthCm(), Expected), FMath::Abs(T->GetLengthCm() - Expected) < Expected * 0.01f);
	const FTunnelFrame Start = T->GetTunnelFrameAt(0.f);
	const FTunnelFrame Mid = T->GetTunnelFrameAt(T->GetLengthCm() * 0.5f);
	const FTunnelFrame End = T->GetTunnelFrameAt(T->GetLengthCm());
	TestTrue(TEXT("Starts heading +X"), FlightTest::AngleDeg(Start.Forward, FVector::ForwardVector) < 2.f);
	TestTrue(TEXT("Middle heads 45 degrees right"), FlightTest::AngleDeg(Mid.Forward, FVector(1, 1, 0)) < 2.f);
	TestTrue(TEXT("Ends heading +Y"), FlightTest::AngleDeg(End.Forward, FVector::RightVector) < 2.f);
	TestTrue(TEXT("Up stays +Z in a flat bend"), Mid.Up.Equals(FVector::UpVector, 0.02f));
	return true;
}

TUNNEL_TEST(FTunnelRoundTrip, "Test.Tunnel.Spline.ClosestDistanceInvertsTheFrame")
bool FTunnelRoundTrip::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->BuildFromPoints(QuarterTurnPoints(100000.f), 6000.f);
	const float Len = T->GetLengthCm();
	for (int32 i = 0; i <= 10; ++i)
	{
		const float D = Len * i / 10.f;
		const float Back = T->GetClosestDistanceAlongTunnel(T->GetTunnelFrameAt(D).Center);
		TestNearlyEqual(FString::Printf(TEXT("Round trip at %.0f"), D), Back, D, 100.f);
	}
	return true;
}

TUNNEL_TEST(FTunnelRadiusProfile, "Test.Tunnel.Spline.RadiusProfileIsLinearAndClamped")
bool FTunnelRadiusProfile::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* U = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), U)) { return false; }
	for (float D : { 0.f, 45000.f, 90000.f }) { TestNearlyEqual(TEXT("Uniform radius"), U->GetRadiusAt(D), 6000.f, 0.5f); }

	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	T->BuildFromPoints(StraightPoints(FVector(0, 20000, 0), FVector::ForwardVector, 10, 9000.f), { FTunnelRadiusKey{0.f, 5000.f}, FTunnelRadiusKey{90000.f, 7500.f} });
	TestNearlyEqual(TEXT("Start"), T->GetRadiusAt(0.f), 5000.f, 1.f);
	TestNearlyEqual(TEXT("Middle"), T->GetRadiusAt(45000.f), 6250.f, 15.f);
	TestNearlyEqual(TEXT("End"), T->GetRadiusAt(90000.f), 7500.f, 1.f);
	TestNearlyEqual(TEXT("Past the end clamps"), T->GetRadiusAt(120000.f), 7500.f, 1.f);
	return true;
}

// ---------------------------------------------------------------- inside / outside

TUNNEL_TEST(FTunnelInside, "Test.Tunnel.Inside.RadialDistanceAgainstTheRadius")
bool FTunnelInside::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TestTrue(TEXT("Centre"), T->IsInside(FVector(40000, 0, 0)));
	TestTrue(TEXT("5900 to the side"), T->IsInside(FVector(40000, 5900, 0)));
	TestFalse(TEXT("6100 to the side"), T->IsInside(FVector(40000, 6100, 0)));
	TestFalse(TEXT("6100 above"), T->IsInside(FVector(40000, 0, 6100)));
	TestFalse(TEXT("6100 below"), T->IsInside(FVector(40000, 0, -6100)));
	TestTrue(TEXT("Diagonal 5657 is inside"), T->IsInside(FVector(40000, 4000, 4000)));
	TestFalse(TEXT("Diagonal 6020 is outside (a box would call it inside)"), T->IsInside(FVector(40000, 4000, 4500)));
	TestFalse(TEXT("Margin 200: 5900 is too close"), T->IsInside(FVector(40000, 5900, 0), 200.f));
	TestTrue(TEXT("Margin 200: 5700 is fine"), T->IsInside(FVector(40000, 5700, 0), 200.f));
	return true;
}

TUNNEL_TEST(FTunnelInsideProfile, "Test.Tunnel.Inside.UsesTheRadiusAtThatDistance")
bool FTunnelInsideProfile::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->BuildFromPoints(StraightPoints(FVector::ZeroVector, FVector::ForwardVector, 10, 9000.f), { FTunnelRadiusKey{0.f, 5000.f}, FTunnelRadiusKey{90000.f, 7500.f} });
	TestFalse(TEXT("5500 off the line is outside at the narrow start"), T->IsInside(FVector(500, 5500, 0)));
	TestTrue(TEXT("5500 off the line is inside at the wide end"), T->IsInside(FVector(89500, 5500, 0)));
	return true;
}

TUNNEL_TEST(FTunnelInsideBend, "Test.Tunnel.Inside.WorksInABend")
bool FTunnelInsideBend::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->BuildFromPoints(QuarterTurnPoints(100000.f), 6000.f);
	const FTunnelFrame F = T->GetTunnelFrameAt(T->GetLengthCm() * 0.5f);
	TestTrue(TEXT("Centre"), T->IsInside(F.Center));
	TestTrue(TEXT("5500 to the right of the centre line"), T->IsInside(F.Center + F.Right * 5500.f));
	TestFalse(TEXT("6500 to the right"), T->IsInside(F.Center + F.Right * 6500.f));
	TestFalse(TEXT("6500 to the left"), T->IsInside(F.Center - F.Right * 6500.f));
	TestFalse(TEXT("6500 up"), T->IsInside(F.Center + F.Up * 6500.f));
	return true;
}

// ---------------------------------------------------------------- wall response (pure)

TUNNEL_TEST(FWallNoContact, "Test.Tunnel.Wall.NoContactChangesNothing")
bool FWallNoContact::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FVector Loc(40000, 5000, 0), Vel(5000, 2000, 0);   // 5000 + 160 < 6000
	const FTunnelWallContact C = T->ResolveWall(Loc, Vel, ShipR);
	TestFalse(TEXT("No hit"), C.bHit);
	TestTrue(TEXT("Location unchanged"), C.Location.Equals(Loc, 0.01f));
	TestTrue(TEXT("Velocity unchanged"), C.Velocity.Equals(Vel, 0.01f));
	return true;
}

TUNNEL_TEST(FWallHeadOn, "Test.Tunnel.Wall.HeadOnRemovesIntoWallSpeedAndBouncesSmall")
bool FWallHeadOn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTunnelWallContact C = T->ResolveWall(FVector(40000, 5950, 0), FVector(0, 5500, 0), ShipR);   // flying straight at the +Y wall
	TestTrue(TEXT("Hit"), C.bHit);
	TestTrue(FString::Printf(TEXT("Pushed back inside (y=%f <= 5840)"), C.Location.Y), C.Location.Y <= 6000.f - ShipR + 0.5f);
	TestNearlyEqual(TEXT("Impact speed is the into-wall speed"), C.ImpactSpeed, 5500.f, 5.f);
	TestTrue(FString::Printf(TEXT("Now moving inward (vy=%f)"), C.Velocity.Y), C.Velocity.Y < 0.f);
	TestTrue(FString::Printf(TEXT("A small bounce: at most half the speed (vy=%f)"), C.Velocity.Y), C.Velocity.Y >= -0.5f * 5500.f - 1.f);
	TestTrue(TEXT("No sideways drift along the wall from a head-on hit"), FMath::Abs(C.Velocity.X) < 1.f && FMath::Abs(C.Velocity.Z) < 1.f);
	TestTrue(TEXT("Finite"), FlightTest::IsFiniteVec(C.Location) && FlightTest::IsFiniteVec(C.Velocity));
	return true;
}

TUNNEL_TEST(FWallGlancing, "Test.Tunnel.Wall.GlancingKeepsTheSpeedAlongTheWall")
bool FWallGlancing::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTunnelWallContact C = T->ResolveWall(FVector(40000, 5950, 0), FVector(5000, 2000, 0), ShipR);
	TestTrue(TEXT("Hit"), C.bHit);
	TestTrue(FString::Printf(TEXT("Along-wall speed kept (vx=%f of 5000)"), C.Velocity.X), C.Velocity.X >= 5000.f * 0.9f && C.Velocity.X <= 5000.f + 0.5f);
	TestTrue(FString::Printf(TEXT("Into-wall part is gone, inward bounce only (vy=%f)"), C.Velocity.Y), C.Velocity.Y <= 0.f && C.Velocity.Y >= -0.5f * 2000.f - 1.f);
	TestNearlyEqual(TEXT("Impact speed is the into-wall part"), C.ImpactSpeed, 2000.f, 5.f);
	return true;
}

TUNNEL_TEST(FWallMovingAway, "Test.Tunnel.Wall.TouchingWhileMovingAwayKeepsTheVelocity")
bool FWallMovingAway::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FVector Vel(5000, -1500, 0);   // already heading back inside
	const FTunnelWallContact C = T->ResolveWall(FVector(40000, 5950, 0), Vel, ShipR);
	TestTrue(TEXT("Location is pushed inside"), C.Location.Y <= 6000.f - ShipR + 0.5f);
	TestTrue(TEXT("Velocity untouched (no extra bounce on the way out)"), C.Velocity.Equals(Vel, 0.5f));
	TestEqual(TEXT("No impact speed"), FMath::RoundToInt(C.ImpactSpeed), 0);
	return true;
}

TUNNEL_TEST(FWallRepeated, "Test.Tunnel.Wall.ResolvingTwiceDoesNotPumpEnergy")
bool FWallRepeated::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTunnelWallContact A = T->ResolveWall(FVector(40000, 5950, 0), FVector(4000, 3000, 0), ShipR);
	const FTunnelWallContact B = T->ResolveWall(A.Location, A.Velocity, ShipR);
	TestTrue(TEXT("Second pass keeps the ship inside"), B.Location.Y <= 6000.f - ShipR + 0.5f);
	TestTrue(FString::Printf(TEXT("Second pass is not moving outward (vy=%f)"), B.Velocity.Y), B.Velocity.Y <= 0.5f);
	TestTrue(TEXT("Second pass is not faster"), B.Velocity.Size() <= A.Velocity.Size() + 1.f);
	return true;
}

TUNNEL_TEST(FWallZeroVelocity, "Test.Tunnel.Wall.ZeroVelocityOutsideIsPushedInsideWithoutNaN")
bool FWallZeroVelocity::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTunnelWallContact C = T->ResolveWall(FVector(40000, 0, 6200), FVector::ZeroVector, ShipR);   // clearly outside, floating above
	TestTrue(TEXT("Finite"), FlightTest::IsFiniteVec(C.Location) && FlightTest::IsFiniteVec(C.Velocity));
	TestTrue(TEXT("Pushed back inside"), RadialDist(C.Location, FVector::ZeroVector, FVector::ForwardVector) <= 6000.f - ShipR + 0.5f);
	TestTrue(TEXT("Stays at rest"), C.Velocity.Size() < 1.f);
	return true;
}

TUNNEL_TEST(FWallRoof, "Test.Tunnel.Wall.CeilingAndFloorWorkLikeTheSides")
bool FWallRoof::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTunnelWallContact Up = T->ResolveWall(FVector(40000, 0, 5950), FVector(5000, 0, 2500), ShipR);
	TestTrue(TEXT("Ceiling hit"), Up.bHit);
	TestTrue(TEXT("Ceiling: inside again"), Up.Location.Z <= 6000.f - ShipR + 0.5f);
	TestTrue(TEXT("Ceiling: along-wall speed kept"), Up.Velocity.X >= 4500.f);
	TestTrue(TEXT("Ceiling: heading down now"), Up.Velocity.Z <= 0.f);
	const FTunnelWallContact Down = T->ResolveWall(FVector(40000, 0, -5950), FVector(5000, 0, -2500), ShipR);
	TestTrue(TEXT("Floor hit"), Down.bHit);
	TestTrue(TEXT("Floor: inside again"), Down.Location.Z >= -6000.f + ShipR - 0.5f);
	TestTrue(TEXT("Floor: heading up now"), Down.Velocity.Z >= 0.f);
	return true;
}

TUNNEL_TEST(FWallBend, "Test.Tunnel.Wall.ContactInABendPushesBackInside")
bool FWallBend::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	T->BuildFromPoints(QuarterTurnPoints(100000.f), 6000.f);
	const FTunnelFrame F = T->GetTunnelFrameAt(T->GetLengthCm() * 0.5f);
	const FVector Out = F.Right;   // a radial direction toward the wall
	const FTunnelWallContact C = T->ResolveWall(F.Center + Out * 5950.f, F.Forward * 4000.f + Out * 3000.f, ShipR);
	TestTrue(TEXT("Hit"), C.bHit);
	TestTrue(TEXT("Inside again with the ship radius"), T->IsInside(C.Location, ShipR - 0.5f));
	TestTrue(TEXT("Into-wall velocity is gone"), FVector::DotProduct(C.Velocity, Out) <= 0.5f);
	TestTrue(TEXT("Along-wall speed mostly kept"), FVector::DotProduct(C.Velocity, F.Forward) >= 3500.f);
	return true;
}

// ---------------------------------------------------------------- timer and start

TUNNEL_TEST(FTunnelTimer, "Test.Tunnel.Timer.ParIsLengthOverCruiseAndTimerAddsFifteenSeconds")
bool FTunnelTimer::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, D(82500.f), 6000.f);   // 15 s at the cruise speed (T-071: 165000 cm at 11000; the same 825 m would be 7.5 s: Test.HighOctane.Timer)
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const float Cruise = GetDefault<ACrustBucketPawn>()->TopSpeed;
	TestNearlyEqual(TEXT("Par"), T->GetParSeconds(), 15.f, 0.05f);
	TestNearlyEqual(TEXT("Timer = par + 15"), T->GetTimerSeconds(), 30.f, 0.05f);
	TestNearlyEqual(TEXT("Matches FDeliveryRules::ComputeTimer"), T->GetTimerSeconds(), FDeliveryRules::ComputeTimer(T->GetLengthCm(), Cruise, 15.f), 0.01f);
	TestNearlyEqual(TEXT("Safe start stretch is 5 s of cruise"), T->GetSafeStartLengthCm(), 5.f * Cruise, 1.f);
	return true;
}

TUNNEL_TEST(FTunnelStartTransform, "Test.Tunnel.Start.PoseIsTheFirstFrameFacingDownTheTunnel")
bool FTunnelStartTransform::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	const FVector Dir = FVector(1, 1, 0.2f).GetSafeNormal();
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f, FVector(1000, 2000, 3000), Dir);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTunnelFrame F0 = T->GetTunnelFrameAt(0.f);
	const FTransform S = T->GetStartTransform();
	TestTrue(TEXT("Frame 0 is the first point"), F0.Center.Equals(FVector(1000, 2000, 3000), 5.f));
	TestTrue(TEXT("Start location is the frame centre"), S.GetLocation().Equals(F0.Center, 5.f));
	TestTrue(TEXT("Start faces down the tunnel"), FlightTest::AngleDeg(S.GetRotation().GetForwardVector(), Dir) < 1.f);
	TestTrue(TEXT("Start is upright against the frame"), FlightTest::AngleDeg(S.GetRotation().GetUpVector(), F0.Up) < 2.f);
	TestTrue(TEXT("Start is inside the tunnel"), T->IsInside(S.GetLocation(), ShipR));
	return true;
}

// ---------------------------------------------------------------- world: the ship in the tube

TUNNEL_TEST(FShipAtStartFliesDownTheTunnel, "Test.Tunnel.World.ShipSpawnedAtTheStartCruisesDownTheTunnel")
bool FShipAtStartFliesDownTheTunnel::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	const FVector Dir = FVector(1, 1, 0).GetSafeNormal();
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f, FVector(1000, 2000, 3000), Dir);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	const FTransform S = T->GetStartTransform();
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(S.GetLocation(), S.Rotator());
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	W.Tick(1.f);
	TestNearlyEqual(TEXT("About one cruise second of tunnel in 1 s"), T->GetClosestDistanceAlongTunnel(P->GetActorLocation()), P->TopSpeed, 800.f);
	TestTrue(TEXT("Still flying down the tunnel"), FlightTest::AngleDeg(P->GetFlightModel().GetForward(), Dir) < 2.f);
	TestTrue(TEXT("Inside"), T->IsInside(P->GetActorLocation()));
	TestEqual(TEXT("No wall hits on the start stretch"), T->GetWallHitCount(), 0);
	return true;
}

TUNNEL_TEST(FFlightUnchangedInside, "Test.Tunnel.World.FlightInsideTheTubeMatchesFreeFlightAwayFromTheWall")
bool FFlightUnchangedInside::RunTest(const FString&)
{
	// Decision A: the existing flight model is unchanged inside the tube. Steer right for 0.8 s (a 72 degree arc, 2400 cm sideways, well clear of the wall).
	const FShipInput In = FlightTest::MakeInput(false, FVector2D(1.0, 0.0));
	FVector FreeLoc; FVector FreeFwd; float FreeSpeed = 0.f;
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("Free world"), W.IsReady())) { return false; }
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(5000, 0, 0));
		if (!TestNotNull(TEXT("Free pawn"), P)) { return false; }
		P->SetDebugInput(In);
		W.Tick(0.8f);
		FreeLoc = P->GetActorLocation(); FreeFwd = P->GetFlightModel().GetForward(); FreeSpeed = P->GetFlightModel().GetSpeed();
	}
	FQaTestWorld W;
	if (!TestTrue(TEXT("Tunnel world"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 90000.f, 6000.f);
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(5000, 0, 0));
	if (!TestTrue(TEXT("Tunnel pawn"), T && P)) { return false; }
	P->SetDebugInput(In);
	W.Tick(0.8f);
	TestTrue(FString::Printf(TEXT("Same position (%s vs %s)"), *P->GetActorLocation().ToString(), *FreeLoc.ToString()), P->GetActorLocation().Equals(FreeLoc, 1.f));
	TestTrue(TEXT("Same heading"), FlightTest::AngleDeg(P->GetFlightModel().GetForward(), FreeFwd) < 0.1f);
	TestNearlyEqual(TEXT("Same speed"), P->GetFlightModel().GetSpeed(), FreeSpeed, 1.f);
	TestEqual(TEXT("No wall hits"), T->GetWallHitCount(), 0);
	return true;
}

namespace TunnelTest
{
	// Flies a ship that starts near the +Y wall and steers into it, for Seconds. Checks it never leaves the tube and the wall counted hits.
	inline bool FlyIntoWall(FAutomationTestBase& Test, bool bBoost, FVector2D Steer, float Seconds)
	{
		FQaTestWorld W;
		if (!Test.TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = SpawnStraight(W, 400000.f, 6000.f);
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(5000, 4500, 0));
		if (!Test.TestTrue(TEXT("Spawned"), T && P)) { return false; }
		int32 Events = 0;
		T->OnWallHit.AddLambda([&Events](float) { ++Events; });
		P->SetDebugInput(FlightTest::MakeInput(bBoost, Steer));
		int32 Outside = 0;
		float WorstRadial = 0.f;
		const int32 Frames = FMath::RoundToInt(Seconds * 60.f);
		for (int32 i = 0; i < Frames; ++i)
		{
			W.Tick(1.f / 60.f);
			const FVector L = P->GetActorLocation();
			if (!T->IsInside(L)) { ++Outside; }
			WorstRadial = FMath::Max(WorstRadial, RadialDist(L, FVector::ZeroVector, FVector::ForwardVector));
		}
		Test.TestEqual(FString::Printf(TEXT("Frames with the ship centre outside the tube (worst radial %f of 6000)"), WorstRadial), Outside, 0);
		Test.TestTrue(TEXT("Wall was hit at least once"), T->GetWallHitCount() >= 1);
		Test.TestEqual(TEXT("OnWallHit fires once per counted hit"), Events, T->GetWallHitCount());
		Test.TestTrue(FString::Printf(TEXT("A scrape is not counted every frame (%d hits in %.0f s)"), T->GetWallHitCount(), Seconds), T->GetWallHitCount() <= FMath::CeilToInt(Seconds / 0.3f) + 1);
		Test.TestTrue(TEXT("Ship is still flying (speed > 0, finite)"), P->GetFlightModel().GetSpeed() > 500.f && FlightTest::IsFiniteVec(P->GetActorLocation()));
		return true;
	}
}

TUNNEL_TEST(FShipCannotLeaveAtCruise, "Test.Tunnel.World.SteeringIntoTheWallAtCruiseNeverLeavesTheTube")
bool FShipCannotLeaveAtCruise::RunTest(const FString&)
{
	return FlyIntoWall(*this, false, FVector2D(1.0, 0.0), 12.f);
}

TUNNEL_TEST(FShipCannotLeaveAtBoost, "Test.Tunnel.World.SteeringIntoTheWallAtBoostSpeedNeverLeavesTheTube")
bool FShipCannotLeaveAtBoost::RunTest(const FString&)
{
	return FlyIntoWall(*this, true, FVector2D(1.0, 0.0), 8.f);
}

TUNNEL_TEST(FShipCannotLeaveClimbing, "Test.Tunnel.World.PitchingUpIntoTheRoofNeverLeavesTheTube")
bool FShipCannotLeaveClimbing::RunTest(const FString&)
{
	// Right and full up with no release: loops are allowed, leaving the tube is not.
	return FlyIntoWall(*this, false, FVector2D(0.5, 1.0), 10.f);
}

TUNNEL_TEST(FShipGlancingBlow, "Test.Tunnel.World.GlancingEntryScrapesAndKeepsMovingDownTheTunnel")
bool FShipGlancingBlow::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 400000.f, 6000.f);
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(5000, 5000, 0), FRotator(0.f, 45.f, 0.f));   // 45 degrees toward the +Y wall, hands off
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	FlightTest::Fly(P);
	int32 Outside = 0;
	for (int32 i = 0; i < 600; ++i)
	{
		W.Tick(1.f / 60.f);
		if (!T->IsInside(P->GetActorLocation())) { ++Outside; }
	}
	TestEqual(TEXT("Never outside"), Outside, 0);
	TestTrue(TEXT("Hit the wall"), T->GetWallHitCount() >= 1);
	TestTrue(FString::Printf(TEXT("Made progress down the tunnel (%f cm in 10 s)"), P->GetActorLocation().X - 5000.0), P->GetActorLocation().X - 5000.0 > 20000.0 * FlightTest::CruiseScale());
	return true;
}

// ---------------------------------------------------------------- world: exit and delivery

TUNNEL_TEST(FDropRingPlacement, "Test.Tunnel.Exit.DropRingSitsAtTheEndFacingDownTheTunnel")
bool FDropRingPlacement::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 55000.f, 6000.f, FVector(0, 1000, 500));
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	ATunnelDropRing* R = T->GetDropRing();
	if (!TestNotNull(TEXT("Drop ring exists"), R)) { return false; }
	const FTunnelFrame End = T->GetTunnelFrameAt(T->GetLengthCm());
	TestTrue(TEXT("At the end of the tunnel"), R->GetActorLocation().Equals(End.Center, 50.f));
	TestTrue(TEXT("Facing down the tunnel"), FlightTest::AngleDeg(R->GetActorForwardVector(), End.Forward) < 1.f);
	TestFalse(TEXT("Not delivered yet"), R->IsDelivered());
	return true;
}

TUNNEL_TEST(FStartRunTimer, "Test.Tunnel.Exit.StartRunUsesTheTunnelTimer")
bool FStartRunTimer::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, D(82500.f), 6000.f);
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	UDeliveryOrder* O = T->StartRun(120);
	if (!TestNotNull(TEXT("Order"), O)) { return false; }
	TestTrue(TEXT("Same order is the active one"), T->GetActiveOrder() == O);
	TestNearlyEqual(TEXT("Timer"), O->GetTimerSec(), 30.f, 0.05f);
	TestEqual(TEXT("Fare"), O->GetFare(), 120);
	W.Tick(1.f);
	TestNearlyEqual(TEXT("The order ticks with the world"), O->GetRemaining(), 29.f, 0.1f);
	return true;
}

TUNNEL_TEST(FDropRingDelivers, "Test.Tunnel.Exit.FlyingThroughTheDropRingCompletesTheDelivery")
bool FDropRingDelivers::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, D(55000.f), 6000.f);   // par 10 s, timer 25 s
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(T->GetStartTransform().GetLocation(), T->GetStartTransform().Rotator());
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	UDeliveryOrder* O = T->StartRun(100);
	int32 Fired = 0; float RemainingAtFire = -999.f;
	T->OnDelivered.AddLambda([&](float R) { ++Fired; RemainingAtFire = R; });

	W.Tick(8.f);
	TestFalse(TEXT("Not complete before the ring"), O->IsComplete());
	TestEqual(TEXT("Nothing fired yet"), Fired, 0);
	W.Tick(4.f);   // the ship passes the ring at about 10 s
	TestTrue(TEXT("Order complete after the ring"), O->IsComplete());
	TestTrue(TEXT("Ring reports delivered"), T->GetDropRing() && T->GetDropRing()->IsDelivered());
	TestEqual(TEXT("OnDelivered fired exactly once"), Fired, 1);
	TestNearlyEqual(TEXT("Remaining time at delivery is about timer - 10 s"), RemainingAtFire, 15.f, 1.5f);
	return true;
}

TUNNEL_TEST(FDropRingOnce, "Test.Tunnel.Exit.DeliveryFiresOnlyOnce")
bool FDropRingOnce::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, D(27500.f), 6000.f);   // 5 s
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(T->GetStartTransform().GetLocation(), T->GetStartTransform().Rotator());
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	FlightTest::Fly(P);
	T->StartRun(100);
	int32 Fired = 0;
	T->OnDelivered.AddLambda([&Fired](float) { ++Fired; });
	W.Tick(9.f);
	TestEqual(TEXT("Once"), Fired, 1);
	return true;
}

TUNNEL_TEST(FDropRingMiss, "Test.Tunnel.Exit.FlyingPastTheRingOutsideItsRadiusDoesNotDeliver")
bool FDropRingMiss::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = SpawnStraight(W, 55000.f, 6000.f);
	// 4500 off the centre line: inside the tube (6000) but outside the 2000 ring.
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector(0, 4500, 0));
	if (!TestTrue(TEXT("Spawned"), T && P)) { return false; }
	FlightTest::Fly(P);
	UDeliveryOrder* O = T->StartRun(100);
	W.Tick(12.f);
	TestFalse(TEXT("Not delivered"), O->IsComplete());
	TestTrue(TEXT("Ring exists"), T->GetDropRing() != nullptr);
	if (T->GetDropRing()) { TestFalse(TEXT("Ring not delivered"), T->GetDropRing()->IsDelivered()); }
	return true;
}

// ---------------------------------------------------------------- the greybox map (read straight from the level, not played)

namespace TunnelTest
{
	const TCHAR* const MapPath = TEXT("/Game/Maps/T2_TunnelGreybox");

	inline UWorld* LoadT2(FAutomationTestBase& T)
	{
		if (!T.TestTrue(TEXT("Map /Game/Maps/T2_TunnelGreybox exists"), FPackageName::DoesPackageExist(MapPath))) { return nullptr; }
		if (!T.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(MapPath, false, false))) { return nullptr; }
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		T.TestNotNull(TEXT("Editor world"), World);
		return World;
	}
}

TUNNEL_TEST(FT2MapActors, "Test.Tunnel.Map.HasOneTunnelOneDropRingAndAStartAtTheJunction")
bool FT2MapActors::RunTest(const FString&)
{
	UWorld* World = LoadT2(*this);
	if (!World) { return false; }
	TArray<ATunnelTrack*> Tracks;
	for (TActorIterator<ATunnelTrack> It(World); It; ++It) { Tracks.Add(*It); }
	if (!TestEqual(TEXT("Exactly one ATunnelTrack"), Tracks.Num(), 1)) { return false; }
	ATunnelTrack* T = Tracks[0];
	TestTrue(TEXT("The track has a drop ring"), T->GetDropRing() != nullptr);
	if (T->GetDropRing())
	{
		TestTrue(TEXT("Ring at the end"), T->GetDropRing()->GetActorLocation().Equals(T->GetTunnelFrameAt(T->GetLengthCm()).Center, 100.f));
		TestEqual(TEXT("Ring is 40 m across"), T->GetDropRing()->RadiusCm, 2000.f);
	}
	int32 Starts = 0;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		++Starts;
		const FTransform S = T->GetStartTransform();
		TestTrue(TEXT("PlayerStart is at the tunnel start"), It->GetActorLocation().Equals(S.GetLocation(), 100.f));
		TestTrue(TEXT("PlayerStart faces down the tunnel"), FlightTest::AngleDeg(It->GetActorForwardVector(), S.GetRotation().GetForwardVector()) < 3.f);
	}
	TestEqual(TEXT("Exactly one PlayerStart"), Starts, 1);
	return true;
}

TUNNEL_TEST(FT2MapLength, "Test.Tunnel.Map.IsAboutTwoMinutesAtCruiseAndWinding")
bool FT2MapLength::RunTest(const FString&)
{
	UWorld* World = LoadT2(*this);
	if (!World) { return false; }
	ATunnelTrack* T = nullptr;
	for (TActorIterator<ATunnelTrack> It(World); It; ++It) { T = *It; break; }
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	// T-071: the T2 map was authored as two minutes at the old 5500 cm/s cruise; at 11000 its par is half. T-077 re-authors it; then this reads the tunable.
	const float AuthoredPar = T->GetLengthCm() / 5500.f;
	TestTrue(FString::Printf(TEXT("Authored length is about 2 min at 5500 cm/s (%f s)"), AuthoredPar), AuthoredPar >= 100.f && AuthoredPar <= 140.f);
	TestNearlyEqual(TEXT("Timer = par + 15"), T->GetTimerSeconds(), T->GetParSeconds() + 15.f, 0.05f);

	// Width 100..150 m everywhere, smooth heading, and it actually winds.
	float MaxStepDeg = 0.f, TotalTurnDeg = 0.f, MinR = 1.0e9f, MaxR = 0.f;
	FTunnelFrame Prev = T->GetTunnelFrameAt(0.f);
	for (float D = 1000.f; D <= T->GetLengthCm(); D += 1000.f)
	{
		const FTunnelFrame F = T->GetTunnelFrameAt(D);
		const float A = FlightTest::AngleDeg(Prev.Forward, F.Forward);
		MaxStepDeg = FMath::Max(MaxStepDeg, A);
		TotalTurnDeg += A;
		Prev = F;
	}
	for (float D = 0.f; D <= T->GetLengthCm(); D += 1000.f)
	{
		MinR = FMath::Min(MinR, T->GetRadiusAt(D));
		MaxR = FMath::Max(MaxR, T->GetRadiusAt(D));
	}
	TestTrue(FString::Printf(TEXT("Width %f..%f m across is within 100..150 m"), MinR * 2.f / 100.f, MaxR * 2.f / 100.f), MinR >= 5000.f && MaxR <= 7500.f);
	TestTrue(FString::Printf(TEXT("No kinks: at most 10 degrees of heading change per 10 m (%f)"), MaxStepDeg), MaxStepDeg <= 10.f);
	TestTrue(FString::Printf(TEXT("A winding tunnel: at least 270 degrees of total heading change (%f)"), TotalTurnDeg), TotalTurnDeg >= 270.f);
	return true;
}
