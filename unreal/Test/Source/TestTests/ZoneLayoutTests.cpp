// T-026: 3D layout rules for the M1_Greybox zone (Design Doc: Level design rules, Order pickup at Plorzod's). Written before the map is re-laid out.
// The map is /Game/Maps/M1_Greybox, read straight from the level (not played). Map contract (also in work/T-026/handoff.md):
//   - APlorzodShop actors (>= 3), each with a unique ShopId and a ring radius of about 20 m (1500..2500 cm). Their location is the hatch.
//   - ADeliveryDropZone actors (>= 3) are the customers, each with a unique CustomerId and AutoStartFare == 0 (orders come only from the director).
//   - Exactly one AOrderDirector whose Orders (>= 3) pair existing ShopIds with existing CustomerIds, in flight order.
//   - Power-ups: every AWarpPickup, plus any actor tagged "PowerUp" (>= 2 in total).
//   - Hazards: every actor tagged "Hazard" (>= 3). Tag the hazard actor itself (asteroid cluster, traffic lane, gas pocket...).
//   - Exactly one APlayerStart tagged "Dock" (the first order is called in from there).
// Height bands: the vertical span of all shops, customers, power-ups and hazards is split into three equal bands (low, middle, high).
// The span must be at least 300 m so the bands are real. No band may hold more than half of ANY single category, and none may be empty overall.
// Pacing uses straight-line distance at ZoneMap::LayoutReferenceSpeed, the old 3000 cm/s cruise (a lower bound on flight time; T-041: layout not re-tuned for the faster ship); the warp route test is in ZoneMapTests.cpp.

#include "Misc/AutomationTest.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "OrderFlow.h"
#include "OrderDirector.h"
#include "PlorzodShop.h"
#include "WarpPickup.h"
#include "ZoneMapHelpers.h"

#define ZONE_LAYOUT_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ZONE_LAYOUT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ZONE_LAYOUT_FLAGS)

namespace ZoneLayout
{
	constexpr double MinSpanCm = 30000.0;       // 300 m of vertical span
	constexpr double MinNextShopSec = 15.0;
	constexpr double MaxNextShopSec = 40.0;
	constexpr double MinHeightChangeCm = 3000.0; // "a different height" between the last drop and the next shop: at least 30 m

	struct FLayout
	{
		TArray<APlorzodShop*> Shops;
		TArray<ADeliveryDropZone*> Customers;
		TArray<AActor*> PowerUps;
		TArray<AActor*> Hazards;
		AOrderDirector* Director = nullptr;
		APlayerStart* Dock = nullptr;
		double CruiseCmPerSec = 3000.0;
		double MinZ = 0.0, MaxZ = 0.0;
		bool bValid = false;

		int32 Band(double Z) const
		{
			const double Span = FMath::Max(MaxZ - MinZ, 1.0);
			return FMath::Clamp(static_cast<int32>(((Z - MinZ) / Span) * 3.0), 0, 2);
		}
	};

	inline FLayout Read(FAutomationTestBase& T, UWorld* World)
	{
		FLayout L;
		L.Shops = ZoneMap::All<APlorzodShop>(World);
		L.Customers = ZoneMap::All<ADeliveryDropZone>(World);
		for (AWarpPickup* P : ZoneMap::All<AWarpPickup>(World)) { L.PowerUps.AddUnique(P); }
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("PowerUp"))) { L.PowerUps.AddUnique(*It); }
			if (It->ActorHasTag(TEXT("Hazard"))) { L.Hazards.AddUnique(*It); }
		}
		TArray<AOrderDirector*> Directors = ZoneMap::All<AOrderDirector>(World);
		TArray<APlayerStart*> Starts = ZoneMap::All<APlayerStart>(World);
		L.CruiseCmPerSec = ZoneMap::LayoutReferenceSpeed;   // T-041: layout unchanged for now, still measured at 3000 cm/s (see ZoneMapHelpers.h)
		if (!T.TestEqual(TEXT("Exactly one AOrderDirector"), Directors.Num(), 1) || !T.TestEqual(TEXT("Exactly one PlayerStart"), Starts.Num(), 1)) { return L; }
		L.Director = Directors[0];
		L.Dock = Starts[0];

		bool bAny = false;
		auto Extend = [&](const FVector& P) { if (!bAny) { L.MinZ = L.MaxZ = P.Z; bAny = true; } else { L.MinZ = FMath::Min(L.MinZ, P.Z); L.MaxZ = FMath::Max(L.MaxZ, P.Z); } };
		for (AActor* A : L.Shops) { Extend(A->GetActorLocation()); }
		for (AActor* A : L.Customers) { Extend(A->GetActorLocation()); }
		for (AActor* A : L.PowerUps) { Extend(A->GetActorLocation()); }
		for (AActor* A : L.Hazards) { Extend(A->GetActorLocation()); }
		L.bValid = bAny;
		return L;
	}

	inline APlorzodShop* FindShop(const FLayout& L, FName Id)
	{
		for (APlorzodShop* S : L.Shops) { if (S->ShopId == Id) { return S; } }
		return nullptr;
	}
	inline ADeliveryDropZone* FindCustomer(const FLayout& L, FName Id)
	{
		for (ADeliveryDropZone* Z : L.Customers) { if (Z->CustomerId == Id) { return Z; } }
		return nullptr;
	}

	template <class TActorT>
	void CheckCategory(FAutomationTestBase& T, const FLayout& L, const TArray<TActorT*>& Items, const TCHAR* Name, int32 MinCount)
	{
		if (!T.TestTrue(FString::Printf(TEXT("%s: at least %d (found %d)"), Name, MinCount, Items.Num()), Items.Num() >= MinCount)) { return; }
		int32 Count[3] = { 0, 0, 0 };
		for (TActorT* A : Items) { ++Count[L.Band(A->GetActorLocation().Z)]; }
		const int32 MaxAllowed = Items.Num() / 2;   // "no more than half"
		for (int32 B = 0; B < 3; ++B)
		{
			T.TestTrue(FString::Printf(TEXT("%s: band %d (0 = low) holds %d of %d (limit %d, half)"), Name, B, Count[B], Items.Num(), MaxAllowed), Count[B] <= MaxAllowed);
		}
	}
}
using namespace ZoneLayout;

ZONE_LAYOUT_TEST(FLayoutShopsAndCustomers, "Test.Layout.Map.HasThreeOrMoreShopsAndCustomersWithUniqueIds")
bool FLayoutShopsAndCustomers::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }

	TestTrue(FString::Printf(TEXT("At least 3 shops (%d)"), L.Shops.Num()), L.Shops.Num() >= 3);
	TestTrue(FString::Printf(TEXT("At least 3 customers (%d)"), L.Customers.Num()), L.Customers.Num() >= 3);

	TSet<FName> ShopIds, CustIds;
	for (APlorzodShop* S : L.Shops)
	{
		TestFalse(FString::Printf(TEXT("%s has a ShopId"), *S->GetName()), S->ShopId.IsNone());
		TestFalse(FString::Printf(TEXT("ShopId %s is unique"), *S->ShopId.ToString()), ShopIds.Contains(S->ShopId));
		ShopIds.Add(S->ShopId);
		TestTrue(FString::Printf(TEXT("%s ring radius %f is about 20 m"), *S->ShopId.ToString(), S->HatchRadiusCm), S->HatchRadiusCm >= 1500.f && S->HatchRadiusCm <= 2500.f);
	}
	for (ADeliveryDropZone* Z : L.Customers)
	{
		TestFalse(FString::Printf(TEXT("%s has a CustomerId"), *Z->GetName()), Z->CustomerId.IsNone());
		TestFalse(FString::Printf(TEXT("CustomerId %s is unique"), *Z->CustomerId.ToString()), CustIds.Contains(Z->CustomerId));
		CustIds.Add(Z->CustomerId);
		TestEqual(FString::Printf(TEXT("%s does not auto-start an order (the director calls orders)"), *Z->CustomerId.ToString()), Z->AutoStartFare, 0);
	}
	return true;
}

ZONE_LAYOUT_TEST(FLayoutOrders, "Test.Layout.Map.DirectorHasAuthoredOrdersThatUseRealShopsAndCustomers")
bool FLayoutOrders::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }

	const TArray<FOrderSpec>& Orders = L.Director->Orders;
	TestTrue(FString::Printf(TEXT("A shift of at least 3 authored orders (%d)"), Orders.Num()), Orders.Num() >= 3);
	TestTrue(TEXT("Dock start is tagged Dock"), L.Dock->ActorHasTag(TEXT("Dock")));

	FVector Called = L.Dock->GetActorLocation();   // where each order is called in from: the dock, then the previous drop
	for (int32 i = 0; i < Orders.Num(); ++i)
	{
		const FOrderSpec& O = Orders[i];
		APlorzodShop* Shop = FindShop(L, O.ShopId);
		ADeliveryDropZone* Cust = FindCustomer(L, O.CustomerId);
		TestNotNull(FString::Printf(TEXT("Order %d: shop %s exists"), i, *O.ShopId.ToString()), Shop);
		TestNotNull(FString::Printf(TEXT("Order %d: customer %s exists"), i, *O.CustomerId.ToString()), Cust);
		TestTrue(FString::Printf(TEXT("Order %d: fare %d is one of the Easy/Medium/Hard fares (100/200/400)"), i, O.Fare), O.Fare == 100 || O.Fare == 200 || O.Fare == 400);
		TestTrue(FString::Printf(TEXT("Order %d: delivery timer %f s is a real timer"), i, O.TimerSec), O.TimerSec > 10.f);
		if (!Shop || !Cust) { continue; }
		// The pickup par is a safe route from the call-in point; it can never be shorter than flying straight there at cruise.
		const double StraightSec = FVector::Dist(Called, Shop->GetActorLocation()) / L.CruiseCmPerSec;
		TestTrue(FString::Printf(TEXT("Order %d: pickup par %f s is reachable (straight line at cruise is %f s)"), i, O.PickupParSec, StraightSec), O.PickupParSec >= StraightSec);
		Called = Cust->GetActorLocation();
	}
	return true;
}

ZONE_LAYOUT_TEST(FLayoutSpan, "Test.Layout.Height.ZoneSpansAtLeastThreeHundredMetresAndEveryBandIsUsed")
bool FLayoutSpan::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	TestTrue(FString::Printf(TEXT("Vertical span %f cm (%f..%f) is at least 300 m"), L.MaxZ - L.MinZ, L.MinZ, L.MaxZ), (L.MaxZ - L.MinZ) >= MinSpanCm);

	int32 Total[3] = { 0, 0, 0 };
	for (AActor* A : L.Shops) { ++Total[L.Band(A->GetActorLocation().Z)]; }
	for (AActor* A : L.Customers) { ++Total[L.Band(A->GetActorLocation().Z)]; }
	for (AActor* A : L.PowerUps) { ++Total[L.Band(A->GetActorLocation().Z)]; }
	for (AActor* A : L.Hazards) { ++Total[L.Band(A->GetActorLocation().Z)]; }
	for (int32 B = 0; B < 3; ++B) { TestTrue(FString::Printf(TEXT("Band %d is not empty (%d items)"), B, Total[B]), Total[B] > 0); }
	return true;
}

ZONE_LAYOUT_TEST(FLayoutShopBands, "Test.Layout.Height.ShopsNoBandHoldsMoreThanHalf")
bool FLayoutShopBands::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	CheckCategory(*this, L, L.Shops, TEXT("Shops"), 3);
	return true;
}

ZONE_LAYOUT_TEST(FLayoutCustomerBands, "Test.Layout.Height.CustomersNoBandHoldsMoreThanHalf")
bool FLayoutCustomerBands::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	CheckCategory(*this, L, L.Customers, TEXT("Customers"), 3);
	return true;
}

ZONE_LAYOUT_TEST(FLayoutPowerUpBands, "Test.Layout.Height.PowerUpsNoBandHoldsMoreThanHalf")
bool FLayoutPowerUpBands::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	CheckCategory(*this, L, L.PowerUps, TEXT("Power-ups (AWarpPickup or tag PowerUp)"), 2);
	return true;
}

ZONE_LAYOUT_TEST(FLayoutHazardBands, "Test.Layout.Height.HazardsNoBandHoldsMoreThanHalf")
bool FLayoutHazardBands::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	CheckCategory(*this, L, L.Hazards, TEXT("Hazards (tag Hazard)"), 3);
	return true;
}

ZONE_LAYOUT_TEST(FLayoutHeightChange, "Test.Layout.Height.EveryShopToCustomerPairClimbsOrDivesAQuarterOfItsDistance")
bool FLayoutHeightChange::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	const TArray<FOrderSpec>& Orders = L.Director->Orders;
	if (!TestTrue(TEXT("Orders exist"), Orders.Num() >= 3)) { return false; }
	for (int32 i = 0; i < Orders.Num(); ++i)
	{
		APlorzodShop* Shop = FindShop(L, Orders[i].ShopId);
		ADeliveryDropZone* Cust = FindCustomer(L, Orders[i].CustomerId);
		if (!TestTrue(FString::Printf(TEXT("Order %d: shop and customer exist"), i), Shop && Cust)) { continue; }
		const FVector A = Shop->GetActorLocation(), B = Cust->GetActorLocation();
		const double Straight = FVector::Dist(A, B);
		const double Vertical = FMath::Abs(B.Z - A.Z);
		TestTrue(FString::Printf(TEXT("Order %d (%s -> %s): height change %f cm vs 1/4 of %f cm = %f"), i, *Orders[i].ShopId.ToString(), *Orders[i].CustomerId.ToString(), Vertical, Straight, Straight * 0.25),
			Vertical >= Straight * 0.25);
	}
	return true;
}

ZONE_LAYOUT_TEST(FLayoutNextShopHeight, "Test.Layout.Height.NextShopIsAtADifferentHeightFromTheLastDrop")
bool FLayoutNextShopHeight::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	const TArray<FOrderSpec>& Orders = L.Director->Orders;
	if (!TestTrue(TEXT("Orders exist"), Orders.Num() >= 3)) { return false; }
	for (int32 i = 1; i < Orders.Num(); ++i)
	{
		ADeliveryDropZone* PrevDrop = FindCustomer(L, Orders[i - 1].CustomerId);
		APlorzodShop* NextShop = FindShop(L, Orders[i].ShopId);
		if (!TestTrue(FString::Printf(TEXT("Order %d/%d: drop and shop exist"), i - 1, i), PrevDrop && NextShop)) { continue; }
		const double dZ = FMath::Abs(NextShop->GetActorLocation().Z - PrevDrop->GetActorLocation().Z);
		TestTrue(FString::Printf(TEXT("Drop %d to shop %d changes height by %f cm (want >= %f)"), i - 1, i, dZ, MinHeightChangeCm), dZ >= MinHeightChangeCm);
	}
	return true;
}

ZONE_LAYOUT_TEST(FLayoutPacing, "Test.Layout.Pacing.NextShopIsFifteenToFortySecondsAtCruiseFromTheLastDrop")
bool FLayoutPacing::RunTest(const FString&)
{
	UWorld* World = ZoneMap::LoadM1(*this);
	if (!World) { return false; }
	const FLayout L = Read(*this, World);
	if (!L.bValid) { return false; }
	const TArray<FOrderSpec>& Orders = L.Director->Orders;
	if (!TestTrue(TEXT("Orders exist"), Orders.Num() >= 3)) { return false; }
	for (int32 i = 1; i < Orders.Num(); ++i)
	{
		ADeliveryDropZone* PrevDrop = FindCustomer(L, Orders[i - 1].CustomerId);
		APlorzodShop* NextShop = FindShop(L, Orders[i].ShopId);
		if (!TestTrue(FString::Printf(TEXT("Order %d/%d: drop and shop exist"), i - 1, i), PrevDrop && NextShop)) { continue; }
		const double Sec = FVector::Dist(PrevDrop->GetActorLocation(), NextShop->GetActorLocation()) / L.CruiseCmPerSec;
		TestTrue(FString::Printf(TEXT("Drop %d to shop %d is %f s of cruise (want %f..%f)"), i - 1, i, Sec, MinNextShopSec, MaxNextShopSec), Sec >= MinNextShopSec && Sec <= MaxNextShopSec);
	}
	return true;
}
