// T-012 / T-026: the M1 greybox map. Map contract (also in work/T-026/handoff.md):
//   - exactly one APlayerStart, with actor tag "Dock" (the first order is called in from there)
//   - one AOrderDirector whose Orders[0] is the benchmark order. Its TimerSec = FDeliveryRules::ComputeTimer(safe delivery route length, TopSpeed = 5500) within 1 s
//     (T-041: the timer base speed is the throttle top speed, not the old cruise 3000; the map's TimerSec must be regenerated).
//     (T-026: the timer measures the delivery leg only, from the shop's hatch to the customer, per the Design Doc. T-012 measured Dock -> drop zone.)
//   - at least one AWarpPickup, one within 1500 cm of the "WarpEntry" waypoint
//   - route waypoints are plain actors (ATargetPoint) tagged:
//       Route_Safe_00, Route_Safe_01, ...   the long way round, in flight order, between Orders[0]'s shop hatch and its customer
//       Route_Warp_00, Route_Warp_01, ...   the shortcut route, in flight order
//     A Route_Warp waypoint tagged "WarpEntry" is where the warp is fired and the NEXT Route_Warp waypoint, tagged "WarpExit", is where it lands.
//     That segment is flown by warp (WarpDurationSec) instead of at the layout reference speed (3000 cm/s, see ZoneMapHelpers.h), and must be about WarpDistanceCm long (within 10%).
//   - the game mode is ACrustBucketGameMode (or a subclass) so the HUD class and Crust Bucket pawn are used.
// The 3D layout rules are in ZoneLayoutTests.cpp.

#include "ZoneMapHelpers.h"

#define ZONE_MAP_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ZONE_MAP_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ZONE_MAP_FLAGS)

using namespace ZoneMap;

ZONE_MAP_TEST(FZoneMapActors, "Test.Zone.Map.HasDockStartDirectorAndWarpPickup")
bool FZoneMapActors::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }

	TArray<APlayerStart*> Starts = All<APlayerStart>(World);
	if (TestEqual(TEXT("Exactly one PlayerStart"), Starts.Num(), 1))
	{
		TestTrue(TEXT("PlayerStart is tagged Dock"), Starts[0]->ActorHasTag(TEXT("Dock")));
	}
	TestEqual(TEXT("Exactly one AOrderDirector"), All<AOrderDirector>(World).Num(), 1);
	TestTrue(TEXT("At least one AWarpPickup"), All<AWarpPickup>(World).Num() >= 1);

	const AWorldSettings* WS = World->GetWorldSettings();
	TestTrue(TEXT("Map's game mode is ACrustBucketGameMode (or a subclass)"),
		WS && WS->DefaultGameMode && WS->DefaultGameMode->IsChildOf(ACrustBucketGameMode::StaticClass()));
	return true;
}

ZONE_MAP_TEST(FZoneMapOrder, "Test.Zone.Map.FirstOrderHasARealTimerAndNoZoneAutoStartsAnOrder")
bool FZoneMapOrder::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	TArray<AOrderDirector*> Directors = All<AOrderDirector>(World);
	if (!TestEqual(TEXT("One director"), Directors.Num(), 1) || !TestTrue(TEXT("Director has orders"), Directors[0]->Orders.Num() >= 1)) { return false; }
	TestTrue(FString::Printf(TEXT("Order 0 timer %f is a real timer"), Directors[0]->Orders[0].TimerSec), Directors[0]->Orders[0].TimerSec > 10.f);
	for (ADeliveryDropZone* Z : All<ADeliveryDropZone>(World))
	{
		// An AutoStartFare would start a timer before pickup, which the design forbids.
		TestEqual(FString::Printf(TEXT("%s AutoStartFare is 0"), *Z->GetName()), Z->AutoStartFare, 0);
	}
	return true;
}

ZONE_MAP_TEST(FZoneMapHonestTimer, "Test.Zone.Map.TimerIsComputeTimerOfTheSafeDeliveryLeg")
bool FZoneMapHonestTimer::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid) { return false; }
	const float Expected = FDeliveryRules::ComputeTimer(static_cast<float>(R.SafeCm), static_cast<float>(R.TopSpeedCmPerSec));
	TestEqual(TEXT("The M1 map's timer was authored with a 5500 cm/s base speed (T-071: the ship now cruises at 11000; the legacy M1 map is not re-timed)"), static_cast<float>(R.TopSpeedCmPerSec), 5500.f);
	TestTrue(FString::Printf(TEXT("Order 0 TimerSec %f ~ ComputeTimer(safe %f cm, %f) = %f (within 1 s)"), R.TimerSec, R.SafeCm, R.TopSpeedCmPerSec, Expected),
		FMath::Abs(R.TimerSec - Expected) <= 1.0);
	return true;
}

ZONE_MAP_TEST(FZoneMapPickupAtEntrance, "Test.Zone.Map.WarpPickupIsAtTheShortcutEntrance")
bool FZoneMapPickupAtEntrance::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	AActor* Entry = nullptr;
	for (AActor* A : Waypoints(World, TEXT("Route_Warp_"))) { if (A->ActorHasTag(TEXT("WarpEntry"))) { Entry = A; } }
	if (!TestNotNull(TEXT("A Route_Warp waypoint is tagged WarpEntry"), Entry)) { return false; }

	double Nearest = TNumericLimits<double>::Max();
	for (AWarpPickup* P : All<AWarpPickup>(World)) { Nearest = FMath::Min(Nearest, FVector::Dist(P->GetActorLocation(), Entry->GetActorLocation())); }
	TestTrue(FString::Printf(TEXT("Nearest warp pickup is %f cm from the shortcut entrance (<= 1500)"), Nearest), Nearest <= 1500.0);
	return true;
}

ZONE_MAP_TEST(FZoneMapWarpSegment, "Test.Zone.Map.WarpSegmentMatchesWarpDistance")
bool FZoneMapWarpSegment::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid) { return false; }
	const double Want = FWarpDriveModel().WarpDistanceCm;
	TestTrue(FString::Printf(TEXT("WarpEntry -> WarpExit is %f cm; warp covers %f cm (within 10%%)"), R.WarpSegmentCm, Want), FMath::Abs(R.WarpSegmentCm - Want) <= 0.1 * Want);
	return true;
}

ZONE_MAP_TEST(FZoneMapExitWarpRouteHot, "Test.Zone.Map.WarpRouteReachesHotOrBetterAtTheLayoutReferenceSpeed")
bool FZoneMapExitWarpRouteHot::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid || !TestTrue(TEXT("Timer is set"), R.TimerSec > 0.0)) { return false; }
	const float Remaining = static_cast<float>(1.0 - R.WarpSec / R.RefTimerSec);
	const EDeliveryTier Tier = FDeliveryRules::GetTier(Remaining);
	TestTrue(FString::Printf(TEXT("Warp route %f s of %f s timer = %f%% left (want >= 40%%: Hot or better)"), R.WarpSec, R.RefTimerSec, Remaining * 100.f),
		Remaining >= 0.40f && (Tier == EDeliveryTier::Hot || Tier == EDeliveryTier::Blazing));
	return true;
}

ZONE_MAP_TEST(FZoneMapExitSafeRouteBelowHot, "Test.Zone.Map.SafeRouteEndsBelowHotButBeforeLate")
bool FZoneMapExitSafeRouteBelowHot::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid || !TestTrue(TEXT("Timer is set"), R.TimerSec > 0.0)) { return false; }
	const float Remaining = static_cast<float>(1.0 - R.SafeSec / R.RefTimerSec);
	const EDeliveryTier Tier = FDeliveryRules::GetTier(Remaining);
	TestTrue(FString::Printf(TEXT("Safe route %f s of %f s timer = %f%% left: below Hot (<40%%)"), R.SafeSec, R.RefTimerSec, Remaining * 100.f),
		Remaining < 0.40f && Tier != EDeliveryTier::Blazing && Tier != EDeliveryTier::Hot);
	TestTrue(TEXT("Safe route still beats the timer (not Late)"), Tier != EDeliveryTier::Late);
	return true;
}

ZONE_MAP_TEST(FZoneMapShortcutSaving, "Test.Zone.Map.WarpShortcutSaves30To45PercentOfTheSafeTime")
bool FZoneMapShortcutSaving::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid) { return false; }
	const double Saving = (R.SafeSec - R.WarpSec) / R.SafeSec;
	TestTrue(FString::Printf(TEXT("Warp %f s vs safe %f s saves %f%% (want 30..45)"), R.WarpSec, R.SafeSec, Saving * 100.0), Saving >= 0.30 && Saving <= 0.45);
	return true;
}
