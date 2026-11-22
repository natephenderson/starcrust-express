// T-012: the M1 greybox map. Written before the map exists (T-013 builds it to match these tests).
//
// Map: /Game/Maps/M1_Greybox. Actors and tags the map must use (also in work/T-012/handoff.md):
//   - exactly one APlayerStart, with actor tag "Dock"
//   - exactly one ADeliveryDropZone with AutoStartFare = 100 and AutoStartTimerSec = FDeliveryRules::ComputeTimer(safe route length, 3000) within 1 s (the zone starts the order itself)
//   - at least one AWarpPickup, one within 1500 cm of the "WarpEntry" waypoint
//   - route waypoints are plain actors (ATargetPoint) tagged:
//       Route_Safe_00, Route_Safe_01, ...   the long way around the asteroid field, in flight order
//       Route_Warp_00, Route_Warp_01, ...   the shortcut route, in flight order
//     Each route runs PlayerStart -> its waypoints in tag order -> drop zone. A Route_Warp waypoint also tagged "WarpEntry" is where the
//     warp is fired and the NEXT Route_Warp waypoint, also tagged "WarpExit", is where it lands. That segment is flown by warp
//     (WarpDurationSec) instead of at cruise, and must be about WarpDistanceCm long (within 10%).
//   - the game mode is ACrustBucketGameMode (or a subclass) so the HUD class and Crust Bucket pawn are used.

#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "CrustBucketGameMode.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "DeliveryRules.h"
#include "WarpPickup.h"
#include "WarpDriveModel.h"

#define ZONE_MAP_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ZONE_MAP_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ZONE_MAP_FLAGS)

namespace ZoneMap
{
	const TCHAR* const MapPath = TEXT("/Game/Maps/M1_Greybox");

	// Loads the map into the editor world (not played: actor properties and tags are read straight from the level).
	inline UWorld* LoadM1(FAutomationTestBase& T)
	{
		if (!T.TestTrue(TEXT("Map /Game/Maps/M1_Greybox exists"), FPackageName::DoesPackageExist(MapPath)))
		{
			return nullptr;
		}
		if (!T.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(MapPath, false, false)))
		{
			return nullptr;
		}
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		T.TestNotNull(TEXT("Editor world is the loaded map"), World);
		return World;
	}

	template <class T>
	TArray<T*> All(UWorld* World)
	{
		TArray<T*> Out;
		for (TActorIterator<T> It(World); It; ++It) { Out.Add(*It); }
		return Out;
	}

	// Actors whose tag is Prefix + number, sorted by that number.
	inline TArray<AActor*> Waypoints(UWorld* World, const FString& Prefix, TArray<int32>* OutIndices = nullptr)
	{
		TArray<TPair<int32, AActor*>> Found;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			for (const FName& Tag : It->Tags)
			{
				const FString S = Tag.ToString();
				if (S.StartsWith(Prefix) && S.Mid(Prefix.Len()).IsNumeric())
				{
					Found.Emplace(FCString::Atoi(*S.Mid(Prefix.Len())), *It);
				}
			}
		}
		Found.Sort([](const TPair<int32, AActor*>& A, const TPair<int32, AActor*>& B) { return A.Key < B.Key; });
		TArray<AActor*> Out;
		for (const auto& P : Found) { Out.Add(P.Value); if (OutIndices) { OutIndices->Add(P.Key); } }
		return Out;
	}

	inline double PathLength(const TArray<FVector>& Points)
	{
		double Len = 0.0;
		for (int32 i = 1; i < Points.Num(); ++i) { Len += FVector::Dist(Points[i - 1], Points[i]); }
		return Len;
	}

	struct FRouteTimes
	{
		bool bValid = false;
		double SafeSec = 0.0;
		double SafeCm = 0.0;
		double WarpSec = 0.0;
		double WarpSegmentCm = 0.0;
		double TimerSec = 0.0;
		double CruiseCmPerSec = 0.0;
	};

	// Computes both route times at cruise from the map's actors. Adds errors to T when the map does not follow the tag contract.
	inline FRouteTimes ComputeRoutes(FAutomationTestBase& T, UWorld* World)
	{
		FRouteTimes R;
		TArray<APlayerStart*> Starts = All<APlayerStart>(World);
		TArray<ADeliveryDropZone*> Zones = All<ADeliveryDropZone>(World);
		if (!T.TestEqual(TEXT("One PlayerStart"), Starts.Num(), 1) || !T.TestEqual(TEXT("One drop zone"), Zones.Num(), 1)) { return R; }
		const FVector Start = Starts[0]->GetActorLocation();
		const FVector End = Zones[0]->GetActorLocation();

		TArray<AActor*> Safe = Waypoints(World, TEXT("Route_Safe_"));
		TArray<AActor*> Warp = Waypoints(World, TEXT("Route_Warp_"));
		if (!T.TestTrue(TEXT("At least 2 Route_Safe_NN waypoints"), Safe.Num() >= 2) || !T.TestTrue(TEXT("At least 2 Route_Warp_NN waypoints"), Warp.Num() >= 2)) { return R; }

		R.CruiseCmPerSec = GetDefault<ACrustBucketPawn>()->CruiseSpeed;
		R.TimerSec = Zones[0]->AutoStartTimerSec;

		TArray<FVector> SafePts = { Start };
		for (AActor* A : Safe) { SafePts.Add(A->GetActorLocation()); }
		SafePts.Add(End);
		R.SafeCm = PathLength(SafePts);
		R.SafeSec = R.SafeCm / R.CruiseCmPerSec;

		int32 EntryIdx = INDEX_NONE, ExitIdx = INDEX_NONE;
		for (int32 i = 0; i < Warp.Num(); ++i)
		{
			if (Warp[i]->ActorHasTag(TEXT("WarpEntry"))) { EntryIdx = i; }
			if (Warp[i]->ActorHasTag(TEXT("WarpExit"))) { ExitIdx = i; }
		}
		if (!T.TestTrue(TEXT("A Route_Warp waypoint is tagged WarpEntry"), EntryIdx != INDEX_NONE)
			|| !T.TestTrue(TEXT("The next Route_Warp waypoint is tagged WarpExit"), ExitIdx == EntryIdx + 1)) { return R; }

		TArray<FVector> Before = { Start };
		for (int32 i = 0; i <= EntryIdx; ++i) { Before.Add(Warp[i]->GetActorLocation()); }
		TArray<FVector> After = { Warp[ExitIdx]->GetActorLocation() };
		for (int32 i = ExitIdx + 1; i < Warp.Num(); ++i) { After.Add(Warp[i]->GetActorLocation()); }
		After.Add(End);

		R.WarpSegmentCm = FVector::Dist(Warp[EntryIdx]->GetActorLocation(), Warp[ExitIdx]->GetActorLocation());
		const FWarpDriveModel Warp0;
		R.WarpSec = (PathLength(Before) + PathLength(After)) / R.CruiseCmPerSec + Warp0.WarpDurationSec;
		R.bValid = true;
		return R;
	}
}
using namespace ZoneMap;

ZONE_MAP_TEST(FZoneMapActors, "Test.Zone.Map.HasDockStartDropZoneAndWarpPickup")
bool FZoneMapActors::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }

	TArray<APlayerStart*> Starts = All<APlayerStart>(World);
	if (TestEqual(TEXT("Exactly one PlayerStart"), Starts.Num(), 1))
	{
		TestTrue(TEXT("PlayerStart is tagged Dock"), Starts[0]->ActorHasTag(TEXT("Dock")));
	}
	TestEqual(TEXT("Exactly one ADeliveryDropZone"), All<ADeliveryDropZone>(World).Num(), 1);
	TestTrue(TEXT("At least one AWarpPickup"), All<AWarpPickup>(World).Num() >= 1);

	const AWorldSettings* WS = World->GetWorldSettings();
	TestTrue(TEXT("Map's game mode is ACrustBucketGameMode (or a subclass)"),
		WS && WS->DefaultGameMode && WS->DefaultGameMode->IsChildOf(ACrustBucketGameMode::StaticClass()));
	return true;
}

ZONE_MAP_TEST(FZoneMapOrder, "Test.Zone.Map.DropZoneStartsTheFare100Order")
bool FZoneMapOrder::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	TArray<ADeliveryDropZone*> Zones = All<ADeliveryDropZone>(World);
	if (!TestEqual(TEXT("One drop zone"), Zones.Num(), 1)) { return false; }
	TestEqual(TEXT("AutoStartFare is 100"), Zones[0]->AutoStartFare, 100);
	TestTrue(FString::Printf(TEXT("AutoStartTimerSec %f is a real timer"), Zones[0]->AutoStartTimerSec), Zones[0]->AutoStartTimerSec > 10.f);
	return true;
}

ZONE_MAP_TEST(FZoneMapHonestTimer, "Test.Zone.Map.TimerIsComputeTimerOfTheSafeRoute")
bool FZoneMapHonestTimer::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid) { return false; }
	const float Expected = FDeliveryRules::ComputeTimer(static_cast<float>(R.SafeCm), static_cast<float>(R.CruiseCmPerSec));
	TestTrue(FString::Printf(TEXT("AutoStartTimerSec %f ~ ComputeTimer(safe %f cm, %f) = %f (within 1 s)"), R.TimerSec, R.SafeCm, R.CruiseCmPerSec, Expected),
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

ZONE_MAP_TEST(FZoneMapExitWarpRouteHot, "Test.Zone.Map.WarpRouteReachesHotOrBetterAtCruise")
bool FZoneMapExitWarpRouteHot::RunTest(const FString&)
{
	UWorld* World = LoadM1(*this);
	if (!World) { return false; }
	const FRouteTimes R = ComputeRoutes(*this, World);
	if (!R.bValid || !TestTrue(TEXT("Timer is set"), R.TimerSec > 0.0)) { return false; }
	const float Remaining = static_cast<float>(1.0 - R.WarpSec / R.TimerSec);
	const EDeliveryTier Tier = FDeliveryRules::GetTier(Remaining);
	TestTrue(FString::Printf(TEXT("Warp route %f s of %f s timer = %f%% left (want >= 40%%: Hot or better)"), R.WarpSec, R.TimerSec, Remaining * 100.f),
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
	const float Remaining = static_cast<float>(1.0 - R.SafeSec / R.TimerSec);
	const EDeliveryTier Tier = FDeliveryRules::GetTier(Remaining);
	TestTrue(FString::Printf(TEXT("Safe route %f s of %f s timer = %f%% left: below Hot (<40%%)"), R.SafeSec, R.TimerSec, Remaining * 100.f),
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
