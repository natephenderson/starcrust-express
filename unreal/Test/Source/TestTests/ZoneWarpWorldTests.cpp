// T-012: world-level warp tests (deferred from T-010). Uses the pawn test API from T-011's handoff:
// UsePowerUp(), GetWarpDrive(), GetInventory(), GetFlightModel(), SetDebugInput(), IsWarping(), NotifyHazardHit().
// The pawn only flies in Tick and configures its flight model in BeginPlay, so these spawn it in a transient world and tick it.

#include "Misc/AutomationTest.h"
#include "CrustBucketPawn.h"
#include "PowerUpInventoryComponent.h"
#include "WarpDriveComponent.h"
#include "WarpDriveModel.h"
#include "ShipFlightModel.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define ZONE_WARP_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ZONE_WARP_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ZONE_WARP_FLAGS)

namespace ZoneWarp
{
	inline FShipInput Hard(bool bBoost = true)
	{
		FShipInput In;
		In.Steer = FVector2D(1.f, 0.5f);
		In.Roll = 1.f;
		In.bBoost = bBoost;
		In.bAccelerate = true;
		return In;
	}
}

ZONE_WARP_TEST(FZoneWarpIgnoresSteeringAndHazards, "Test.Zone.Warp.IgnoresSteeringAndHazardsAndKeepsSpeed")
bool FZoneWarpIgnoresSteeringAndHazards::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(); FlightTest::Fly(P);
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }

	W.Tick(0.5f);   // flying at top speed
	const float SpeedBefore = P->GetFlightModel().GetSpeed();
	const FVector Fwd0 = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Flying at top speed before the warp (%f)"), SpeedBefore), FMath::IsNearlyEqual(SpeedBefore, P->TopSpeed, 1.f));

	P->GetInventory()->AddCharge();
	TestEqual(TEXT("One charge"), P->GetInventory()->GetCharges(), 1);
	TestTrue(TEXT("UsePowerUp fires the warp"), P->UsePowerUp());
	TestTrue(TEXT("IsWarping"), P->IsWarping());
	TestEqual(TEXT("Charge consumed"), P->GetInventory()->GetCharges(), 0);
	const FVector WarpStart = P->GetActorLocation();

	// Steer, roll and boost hard while warping; hit a hazard mid-warp.
	P->SetDebugInput(ZoneWarp::Hard());
	W.Tick(0.4f);
	P->NotifyHazardHit();
	W.Tick(0.4f);

	TestTrue(TEXT("Still warping at 0.8 s"), P->IsWarping());
	const FVector Fwd1 = P->GetFlightModel().GetForward();
	TestTrue(FString::Printf(TEXT("Steering ignored: heading unchanged (%f deg off)"), FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(Fwd0 | Fwd1), -1.f, 1.f)))),
		(Fwd0 | Fwd1) > 0.9999);
	TestTrue(FString::Printf(TEXT("Hazard hit ignored and speed untouched mid-warp (%f vs %f)"), P->GetFlightModel().GetSpeed(), SpeedBefore),
		FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), SpeedBefore, 1.f));
	const FVector Moved = P->GetActorLocation() - WarpStart;
	TestTrue(TEXT("Warp moves along the pre-warp heading, not the steered one"), (Moved.GetSafeNormal() | Fwd0) > 0.999);

	// Release the stick before the warp ends so the post-warp check is not about steering.
	P->SetDebugInput(FlightTest::MakeInput());
	W.Tick(0.2f);
	TestTrue(TEXT("Still warping at 1.0 s"), P->IsWarping());
	W.Tick(0.6f);

	TestFalse(TEXT("Warp ended by 1.6 s"), P->IsWarping());
	const FWarpDriveModel Defaults;
	const FVector Total = P->GetActorLocation() - WarpStart;
	const double Along = Total | Fwd0;
	// After landing it flies on at top speed for ~0.4 s (about 2200 cm).
	TestTrue(FString::Printf(TEXT("Travelled the warp distance %f cm (+<=2500 of flying on afterwards)"), Along),
		Along >= Defaults.WarpDistanceCm - 1.0 && Along <= Defaults.WarpDistanceCm + 2500.0);
	TestTrue(TEXT("Landed on the pre-warp line"), (Total.GetSafeNormal() | Fwd0) > 0.999);
	TestTrue(FString::Printf(TEXT("Speed unchanged after the warp (%f vs %f)"), P->GetFlightModel().GetSpeed(), SpeedBefore),
		FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), SpeedBefore, 1.f));
	return true;
}

ZONE_WARP_TEST(FZoneWarpHazardsCountAgain, "Test.Zone.Warp.HazardHitsCountAgainAfterTheWarp")
bool FZoneWarpHazardsCountAgain::RunTest(const FString&)
{
	// Guards the test above against NotifyHazardHit being a no-op everywhere: it halves speed when not warping.
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(); FlightTest::Fly(P);
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }
	W.Tick(0.5f);
	const float Before = P->GetFlightModel().GetSpeed();
	P->NotifyHazardHit();
	TestTrue(FString::Printf(TEXT("Hazard hit halves speed when not warping (%f -> %f)"), Before, P->GetFlightModel().GetSpeed()),
		FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), Before * 0.5f, 1.f));

	// And after a warp too.
	FQaTestWorld W2;
	ACrustBucketPawn* Q = W2.Spawn<ACrustBucketPawn>(); FlightTest::Fly(Q);
	if (!TestNotNull(TEXT("Second pawn"), Q)) { return false; }
	W2.Tick(0.2f);
	Q->GetInventory()->AddCharge();
	Q->UsePowerUp();
	W2.Tick(1.5f);
	TestFalse(TEXT("Warp over"), Q->IsWarping());
	const float Cruise = Q->GetFlightModel().GetSpeed();
	Q->NotifyHazardHit();
	TestTrue(FString::Printf(TEXT("Hazard hit halves speed after a warp (%f -> %f)"), Cruise, Q->GetFlightModel().GetSpeed()),
		FMath::IsNearlyEqual(Q->GetFlightModel().GetSpeed(), Cruise * 0.5f, 1.f));
	return true;
}

ZONE_WARP_TEST(FZoneWarpNeedsCharge, "Test.Zone.Warp.NoChargeNoWarp")
bool FZoneWarpNeedsCharge::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(); FlightTest::Fly(P);
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }
	W.Tick(0.2f);
	const FVector Before = P->GetActorLocation();
	TestFalse(TEXT("UsePowerUp with no charge returns false"), P->UsePowerUp());
	TestFalse(TEXT("Not warping"), P->IsWarping());
	W.Tick(1.0f);
	const double Travelled = (P->GetActorLocation() - Before).Size();
	TestTrue(FString::Printf(TEXT("Only flew at top speed (%f cm in 1 s; also proves the world ticks the pawn)"), Travelled), Travelled > 4500.0 && Travelled < 6500.0);
	return true;
}

ZONE_WARP_TEST(FZoneWarpRepeatedUse, "Test.Zone.Warp.SecondUseDuringWarpIsRejected")
bool FZoneWarpRepeatedUse::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("Test world began play"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(); FlightTest::Fly(P);
	if (!TestNotNull(TEXT("Pawn spawned"), P)) { return false; }
	P->GetInventory()->Slots = 3;
	P->GetInventory()->AddCharge();
	P->GetInventory()->AddCharge();
	W.Tick(0.2f);
	TestTrue(TEXT("First use fires"), P->UsePowerUp());
	W.Tick(0.3f);
	TestFalse(TEXT("Second use mid-warp returns false"), P->UsePowerUp());
	TestEqual(TEXT("Second charge kept"), P->GetInventory()->GetCharges(), 1);
	return true;
}
