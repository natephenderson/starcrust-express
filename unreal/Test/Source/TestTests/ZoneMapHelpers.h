// Shared helpers for tests that read the M1_Greybox level straight from the map (not played).
// T-026: routes now run from the order's shop hatch to its customer, because the delivery leg is what the timer measures
// (Design Doc: Delivery timer). The first authored order (AOrderDirector::Orders[0]) is the benchmark order the Route_* waypoints describe.

#pragma once

#include "CoreMinimal.h"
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
#include "OrderFlow.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "WarpPickup.h"
#include "WarpDriveModel.h"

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

	// T-041 (code task T-042): Nate's T-039 changes make the ship fly at 5500 cm/s (was 3000) and the spec (work/T-040/spec.md, section 5) says the order timer
	// formula becomes par distance / 5500 + 10 s, while "layout unchanged for now". The map's TIMER data must follow the new formula (Test.Zone.Map.Timer...),
	// but the layout design checks (pacing seconds between drops, which tier the safe and warp routes end in, how much the warp shortcut saves) are about how
	// the layout was designed, so they keep measuring at this fixed reference speed instead of silently re-deriving the layout for a faster ship.
	// If the Director re-tunes the layout for 5500 later, change this one constant.
	constexpr double LayoutReferenceSpeed = 3000.0;
	// T-071: the M1 map's order TIMER was authored with par distance / 5500 (T-042). The M2 round 2 ship cruises at 11000, but the M1 greybox is legacy and not re-timed, so its data
	// test keeps measuring the timer against the speed it was authored for.
	constexpr double M1AuthoredCruise = 5500.0;

	struct FRouteTimes
	{
		bool bValid = false;
		double SafeSec = 0.0;
		double SafeCm = 0.0;
		double WarpSec = 0.0;
		double WarpSegmentCm = 0.0;
		double TimerSec = 0.0;
		/** The speed the LAYOUT numbers (pacing, tiers, warp saving) are measured at. Fixed at the old 3000 cm/s: see LayoutReferenceSpeed below. */
		double CruiseCmPerSec = 0.0;
		/** The speed the order timer formula uses: the pawn's TopSpeed (5500 cm/s, T-042), what a ship really flies at. */
		double TopSpeedCmPerSec = 0.0;
		/** ComputeTimer(SafeCm, CruiseCmPerSec): the timer the tier tests measure against (the layout's intended timer at the reference speed). */
		double RefTimerSec = 0.0;
	};

	// Computes both delivery-leg route times at cruise from the map's actors. The legs run from Orders[0]'s shop hatch to Orders[0]'s customer zone.
	// Adds errors to T when the map does not follow the tag contract.
	//   Route_Safe_NN  waypoints, in order: the long way round, between the hatch and the customer
	//   Route_Warp_NN  waypoints, in order: the shortcut; the one tagged WarpEntry is where the warp is fired and the NEXT one, tagged WarpExit, is where it lands
	inline FRouteTimes ComputeRoutes(FAutomationTestBase& T, UWorld* World)
	{
		FRouteTimes R;
		TArray<AOrderDirector*> Directors = All<AOrderDirector>(World);
		if (!T.TestEqual(TEXT("One AOrderDirector"), Directors.Num(), 1)) { return R; }
		if (!T.TestTrue(TEXT("The director has orders"), Directors[0]->Orders.Num() >= 1)) { return R; }
		const FOrderSpec& First = Directors[0]->Orders[0];

		AActor* ShopActor = nullptr;
		AActor* CustomerActor = nullptr;
		for (APlorzodShop* S : All<APlorzodShop>(World)) { if (S->ShopId == First.ShopId) { ShopActor = S; } }
		for (ADeliveryDropZone* Z : All<ADeliveryDropZone>(World)) { if (Z->CustomerId == First.CustomerId) { CustomerActor = Z; } }
		if (!T.TestNotNull(TEXT("Order 0's shop exists"), ShopActor) || !T.TestNotNull(TEXT("Order 0's customer exists"), CustomerActor)) { return R; }
		const FVector Start = ShopActor->GetActorLocation();
		const FVector End = CustomerActor->GetActorLocation();

		TArray<AActor*> Safe = Waypoints(World, TEXT("Route_Safe_"));
		TArray<AActor*> Warp = Waypoints(World, TEXT("Route_Warp_"));
		if (!T.TestTrue(TEXT("At least 2 Route_Safe_NN waypoints"), Safe.Num() >= 2) || !T.TestTrue(TEXT("At least 2 Route_Warp_NN waypoints"), Warp.Num() >= 2)) { return R; }

		R.CruiseCmPerSec = LayoutReferenceSpeed;
		R.TopSpeedCmPerSec = M1AuthoredCruise;   // T-071: the speed the M1 map's order timer was authored for (the ship now flies at 11000; the M1 map was not re-timed)
		R.TimerSec = First.TimerSec;

		TArray<FVector> SafePts = { Start };
		for (AActor* A : Safe) { SafePts.Add(A->GetActorLocation()); }
		SafePts.Add(End);
		R.SafeCm = PathLength(SafePts);
		R.SafeSec = R.SafeCm / R.CruiseCmPerSec;
		R.RefTimerSec = FDeliveryRules::ComputeTimer(static_cast<float>(R.SafeCm), static_cast<float>(R.CruiseCmPerSec));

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
