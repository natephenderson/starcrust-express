// T-032 (code task T-033): Pepperoni Ring actor and the M1_Greybox ring layout. Written before the code exists.
// New header unreal/Test/Source/Test/PepperoniRing.h (QA's names; the Programmer matches them):
//   UCLASS() class TEST_API APepperoniRing : public AActor
//     UPROPERTY(EditAnywhere) float RadiusCm = 2000.f;   // 40 m across (Design Doc: about 40 m, TUNE)
//     UPROPERTY(EditAnywhere) float RespawnSec = 10.f;   // a collected ring dims and comes back after this (Design Doc: 10 s, TUNE)
//     bool IsCollected() const;                          // true from the moment a ship flies through until it respawns
//   The ring is the disc at the actor's location, facing its forward vector (like APlorzodShop's hatch: FHatchRing::SegmentPassesThrough),
//   crossed in either direction. It watches every ACrustBucketPawn in its world each tick (works in a bare transient world, no physics overlap)
//   and, when one flies through the disc while the ring is not collected, calls Pawn->NotifyPepperoniRingHit() once and becomes collected.
//   A pawn that passes outside RadiusCm does nothing. While collected the ring ignores every ship.
// Layout (M1_Greybox): >= 12 APepperoniRing actors; none of the three height bands holds more than half of them and none is empty
// (bands = thirds of the vertical span of the shops and customers, like Test.Layout.Height.*); every order of the director has at least one
// ring within 50 m of the straight line from its shop hatch to its customer. Rings have the 40 m radius and 10 s respawn.

#include "Misc/AutomationTest.h"
#include "PepperoniRing.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "ZoneMapHelpers.h"

#define RING_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define RING_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, RING_FLAGS)

// T-071 (M2 round 2): the ship now cruises at 11000 cm/s (was 5500), boosts at 16500, and the hold from a ring or gate is 1.5 s (was 2.5). The distances below were written
// for 5500 cm/s; D(oldCm) scales them by the cruise speed so every crossing time in these tests is unchanged (a ring at D(11000) is crossed at about 2.0 s). The hold-time
// assertions use the new 1.5 s (RingHoldSec).
namespace RingT
{
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }
}
using namespace RingT;

// ---------------------------------------------------------------- the actor in a world
// T-041: the pawn starts at the origin flying +X at top speed (TopSpeed, hands off via FlightTest::Fly); a ring 11000 cm down +X is crossed at about 2.0 s
// (the distances were 6000 cm when the ship cruised at 3000 cm/s; scaled so the timings in these tests stay the same). After a ring the ship flies at BoostSpeed.

RING_TEST(FRingDefaults, "Test.Ring.Actor.DefaultsAreFortyMetresWideAndTenSecondRespawn")
bool FRingDefaults::RunTest(const FString&)
{
	const APepperoniRing* R = GetDefault<APepperoniRing>();
	TestEqual(TEXT("RadiusCm (40 m across)"), R->RadiusCm, 2000.f);
	TestEqual(TEXT("RespawnSec"), R->RespawnSec, 10.f);
	return true;
}

RING_TEST(FRingFlyThrough, "Test.Ring.Actor.FlyingThroughGivesExtraCrispyAndTenPercentOfTheMeter")
bool FRingFlyThrough::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(16500), 0, 0));
	if (!TestTrue(TEXT("Spawned"), P && Ring)) { return false; }

	W.Tick(0.5f);
	TestFalse(TEXT("Not Extra Crispy yet"), P->IsExtraCrispy());
	TestFalse(TEXT("Ring is not collected before anyone flies through"), Ring->IsCollected());

	// Fly to just before the ring (x = 9000), then through it.
	for (int32 i = 0; i < 600 && P->GetActorLocation().X < D(16500) - 500.0; ++i) { W.Tick(1.f / 60.f); }
	const float Meter0 = P->GetBoostFraction();
	TestFalse(TEXT("Still not Extra Crispy just before the ring"), P->IsExtraCrispy());
	W.Tick(0.3f);
	TestTrue(TEXT("Extra Crispy after the ring"), P->IsExtraCrispy());
	W.Tick(0.4f);   // T-078: the speed eases up to boost speed over 0.5 s after the ring (the hold of 1.5 s is still running)
	TestTrue(FString::Printf(TEXT("Speed is boost speed (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	TestTrue(FString::Printf(TEXT("The meter did not drop (%f -> %f); the +0.10 itself is checked in Test.ExtraCrispy.Pawn.RingHitAddsTenPercentOfTheMeter"), Meter0, P->GetBoostFraction()), P->GetBoostFraction() >= Meter0 - 0.001f);
	TestTrue(TEXT("The ring is collected"), Ring->IsCollected());
	return true;
}

RING_TEST(FRingOnlyOnce, "Test.Ring.Actor.OneFlightThroughCountsOnce")
bool FRingOnlyOnce::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(11000), 0, 0));
	if (!TestTrue(TEXT("Spawned"), P && Ring)) { return false; }
	W.Tick(2.3f);   // through the ring at about 2.0 s
	TestTrue(TEXT("Extra Crispy"), P->IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("One ring: the hold was 1.5 s, not 3 (%f left)"), P->GetFlightModel().GetExtraCrispyTimeRemaining()), P->GetFlightModel().GetExtraCrispyTimeRemaining() < 1.5f);
	return true;
}

RING_TEST(FRingMiss, "Test.Ring.Actor.FlyingPastOutsideTheRadiusDoesNothing")
bool FRingMiss::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(11000), 3000, 0));   // 30 m to the side, radius 20 m
	if (!TestTrue(TEXT("Spawned"), P && Ring)) { return false; }
	W.Tick(3.f);
	TestFalse(TEXT("Missed: not Extra Crispy"), P->IsExtraCrispy());
	TestFalse(TEXT("Missed: the ring is still there"), Ring->IsCollected());
	return true;
}

RING_TEST(FRingInsideEdge, "Test.Ring.Actor.AnOffCentreFlightThroughTheOpeningStillCounts")
bool FRingInsideEdge::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(11000), 1500, 0));   // 15 m off centre, inside the 20 m radius
	if (!TestTrue(TEXT("Spawned"), P && Ring)) { return false; }
	W.Tick(2.3f);
	TestTrue(TEXT("Extra Crispy"), P->IsExtraCrispy());
	return true;
}

RING_TEST(FRingFromBehind, "Test.Ring.Actor.CountsFromEitherSide")
bool FRingFromBehind::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(11000), 0, 0), FRotator(0, 180, 0));   // faces back at the ship
	if (!TestTrue(TEXT("Spawned"), P && Ring)) { return false; }
	W.Tick(2.3f);
	TestTrue(TEXT("Extra Crispy"), P->IsExtraCrispy());
	return true;
}

RING_TEST(FRingSideOn, "Test.Ring.Actor.AShipFlyingAlongTheDiscPlaneDoesNotCount")
bool FRingSideOn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(11000), 0, 0), FRotator(0, 90, 0));   // disc plane contains the flight line
	if (!TestTrue(TEXT("Spawned"), P && Ring)) { return false; }
	W.Tick(3.f);
	TestFalse(TEXT("Not Extra Crispy"), P->IsExtraCrispy());
	return true;
}

RING_TEST(FRingRespawn, "Test.Ring.Actor.CollectedRingIgnoresShipsUntilItRespawnsAfterTenSeconds")
bool FRingRespawn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* A = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(A);
	APepperoniRing* Ring = W.Spawn<APepperoniRing>(FVector(D(11000), 0, 0));
	if (!TestTrue(TEXT("Spawned"), A && Ring)) { return false; }
	W.Tick(2.2f);   // A crosses at about 2.0 s: t = 2.2
	if (!TestTrue(TEXT("A collected the ring"), Ring->IsCollected())) { return false; }
	TestTrue(TEXT("A is Extra Crispy"), A->IsExtraCrispy());

	// B flies through at about t = 8.2: still collected (respawn at about 12), so it gets nothing.
	W.Tick(3.8f);   // t = 6.0
	ACrustBucketPawn* B = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(B);
	if (!TestNotNull(TEXT("B spawned"), B)) { return false; }
	W.Tick(2.6f);   // t = 8.6, B crossed at about 8.0
	TestTrue(TEXT("Ring still collected at about 6.6 s after pick up"), Ring->IsCollected());
	TestFalse(TEXT("B flew through a collected ring: nothing"), B->IsExtraCrispy());

	// Respawn at about t = 12.0.
	W.Tick(1.f);   // t = 9.6
	TestTrue(TEXT("Still collected at about 7.6 s"), Ring->IsCollected());
	W.Tick(2.8f);  // t = 12.4
	TestFalse(TEXT("Ring is back after 10 s"), Ring->IsCollected());

	// C flies through the respawned ring.
	ACrustBucketPawn* C = W.Spawn<ACrustBucketPawn>(FVector(0, 0, 0)); FlightTest::Fly(C);
	if (!TestNotNull(TEXT("C spawned"), C)) { return false; }
	W.Tick(2.3f);
	TestTrue(TEXT("C got the respawned ring"), C->IsExtraCrispy());
	TestTrue(TEXT("Collected again"), Ring->IsCollected());
	return true;
}

RING_TEST(FRingChain, "Test.Ring.Actor.SecondRingWhileExtraCrispyAddsTheRingExtension")
bool FRingChain::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector); FlightTest::Fly(P);
	APepperoniRing* R1 = W.Spawn<APepperoniRing>(FVector(D(11000), 0, 0));
	APepperoniRing* R2 = W.Spawn<APepperoniRing>(FVector(D(11000) + P->BoostSpeed, 0, 0));   // one second after R1 at boost speed
	if (!TestTrue(TEXT("Spawned"), P && R1 && R2)) { return false; }
	W.Tick(3.3f);   // R1 at about 2.0 s, R2 at about 3.0 s
	TestTrue(TEXT("Both collected"), R1->IsCollected() && R2->IsCollected());
	TestTrue(TEXT("Extra Crispy"), P->IsExtraCrispy());
	const float Left = P->GetFlightModel().GetExtraCrispyTimeRemaining();
	TestTrue(FString::Printf(TEXT("1.5 - 1.0 + 1.5 - 0.3 = about 1.7 s left (%f)"), Left), Left > 1.4f && Left < 2.0f);
	return true;
}

// ---------------------------------------------------------------- the greybox map

namespace RingMap
{
	struct FBands
	{
		double MinZ = 0.0, MaxZ = 0.0;
		int32 Band(double Z) const
		{
			const double Span = FMath::Max(MaxZ - MinZ, 1.0);
			return FMath::Clamp(static_cast<int32>(((Z - MinZ) / Span) * 3.0), 0, 2);
		}
	};

	inline FBands MakeBands(UWorld* World)
	{
		FBands B;
		bool bFirst = true;
		auto Add = [&](double Z) { if (bFirst) { B.MinZ = B.MaxZ = Z; bFirst = false; } else { B.MinZ = FMath::Min(B.MinZ, Z); B.MaxZ = FMath::Max(B.MaxZ, Z); } };
		for (APlorzodShop* S : ZoneMap::All<APlorzodShop>(World)) { Add(S->GetActorLocation().Z); }
		for (ADeliveryDropZone* C : ZoneMap::All<ADeliveryDropZone>(World)) { Add(C->GetActorLocation().Z); }
		return B;
	}

	inline double DistToSegment(const FVector& P, const FVector& A, const FVector& B)
	{
		return FMath::PointDistToSegment(P, A, B);
	}
}

RING_TEST(FRingMapCount, "Test.Ring.Map.GreyboxHasAtLeastTwelveRingsWithTheDesignSizeAndRespawn")
bool FRingMapCount::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const TArray<APepperoniRing*> Rings = ZoneMap::All<APepperoniRing>(World);
	TestTrue(FString::Printf(TEXT("At least 12 rings (found %d)"), Rings.Num()), Rings.Num() >= 12);
	for (const APepperoniRing* R : Rings)
	{
		TestTrue(FString::Printf(TEXT("%s: about 40 m across (radius %f cm)"), *R->GetName(), R->RadiusCm), R->RadiusCm >= 1500.f && R->RadiusCm <= 2500.f);
		TestEqual(FString::Printf(TEXT("%s: respawn"), *R->GetName()), R->RespawnSec, 10.f);
		TestFalse(FString::Printf(TEXT("%s: starts uncollected"), *R->GetName()), R->IsCollected());
	}
	return true;
}

RING_TEST(FRingMapBands, "Test.Ring.Map.AllThreeHeightBandsHaveRingsAndNoBandHoldsMoreThanHalf")
bool FRingMapBands::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const TArray<APepperoniRing*> Rings = ZoneMap::All<APepperoniRing>(World);
	if (!TestTrue(TEXT("Rings exist"), Rings.Num() >= 12)) { return false; }
	const RingMap::FBands Bands = RingMap::MakeBands(World);
	if (!TestTrue(FString::Printf(TEXT("The shops and customers span real height (%f cm)"), Bands.MaxZ - Bands.MinZ), Bands.MaxZ - Bands.MinZ >= 30000.0)) { return false; }
	int32 Count[3] = { 0, 0, 0 };
	for (const APepperoniRing* R : Rings) { ++Count[Bands.Band(R->GetActorLocation().Z)]; }
	const int32 MaxAllowed = Rings.Num() / 2;
	for (int32 B = 0; B < 3; ++B)
	{
		TestTrue(FString::Printf(TEXT("Band %d (0 = low) has rings (%d)"), B, Count[B]), Count[B] > 0);
		TestTrue(FString::Printf(TEXT("Band %d holds %d of %d (limit %d, half)"), B, Count[B], Rings.Num(), MaxAllowed), Count[B] <= MaxAllowed);
	}
	return true;
}

RING_TEST(FRingMapRoutes, "Test.Ring.Map.EveryOrderHasARingWithinFiftyMetresOfItsShopToCustomerLine")
bool FRingMapRoutes::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const TArray<APepperoniRing*> Rings = ZoneMap::All<APepperoniRing>(World);
	TArray<AOrderDirector*> Directors = ZoneMap::All<AOrderDirector>(World);
	if (!TestEqual(TEXT("One director"), Directors.Num(), 1)) { return false; }
	const TArray<FOrderSpec>& Orders = Directors[0]->Orders;
	TestTrue(TEXT("The director has orders"), Orders.Num() >= 3);
	for (const FOrderSpec& O : Orders)
	{
		const AActor* Shop = nullptr;
		const AActor* Cust = nullptr;
		for (APlorzodShop* S : ZoneMap::All<APlorzodShop>(World)) { if (S->ShopId == O.ShopId) { Shop = S; } }
		for (ADeliveryDropZone* C : ZoneMap::All<ADeliveryDropZone>(World)) { if (C->CustomerId == O.CustomerId) { Cust = C; } }
		if (!TestTrue(FString::Printf(TEXT("%s and %s exist"), *O.ShopId.ToString(), *O.CustomerId.ToString()), Shop && Cust)) { continue; }
		const FVector A = Shop->GetActorLocation(), B = Cust->GetActorLocation();
		int32 Near = 0;
		for (const APepperoniRing* R : Rings)
		{
			if (RingMap::DistToSegment(R->GetActorLocation(), A, B) <= 5000.0) { ++Near; }
		}
		TestTrue(FString::Printf(TEXT("%s -> %s: has a ring within 50 m of the line (%d)"), *O.ShopId.ToString(), *O.CustomerId.ToString(), Near), Near >= 1);
	}
	return true;
}
