// T-160 (code task T-161): helpers and the CONTRACT for the M4 grey-box city block. Tests: M4CityTests.cpp. Run: python tools/ci/run_tests.py Test.M4City
// Spec: design/design_doc.md "City structure" > "The grid: avenues and alleys" (T-159 sizes), "The Understreet tunnels", "World collision" rule 5, Milestones M4;
// work/T-159/grid_spec.md (+ block_sketch.png), work/T-157/m4_plan.md track 2.
// Written before the code exists: it compiles today and the tests fail until the Programmer's build script makes the map. Static and data driven (loads the saved map, no play).
// Rules, not coordinates: nothing pins a position except the numbers in the Design Doc. Every number below is the spec number with a tolerance; tuning INSIDE a tolerance never breaks a test.
// Names are QA's: match them, or tell QA in a task note (never weaken a check). Where this file and the sketch disagree, THIS FILE WINS (see "SKETCH NOTES").
//
// ===================================================== THE MAP
//   /Game/Maps/M4_CityBlock, built by Scripts/build_m4_city_block.py (clears its old actors with destroy_actor, seeded randomness only). Units: cm. Ground is Z = 0.
//   Everything is found by ACTOR TAG (AActor::Tags). A "marker" is any actor (an empty one is fine) whose location / rotation is the point described.
//
//   TAG              ON                                                              RULE
//   M4Block          one actor whose bounds (GetActorBounds, all components) are      1 km x 1 km in XY, +-kBlockTolCm
//                    the block (a box component is enough)
//   M4Street         one marker per street, plus ONE type tag and ONE axis tag:       Location is a point on the street's centre line. The street runs the whole block (a full grid:
//                      Avenue | Alley, and AxisX (runs along X, centre line at         streets cross, none ends in a dead end). The tight alley carries the extra tag Tight.
//                      y = Location.Y) | AxisY (runs along Y, centre line at x = Location.X)
//   M4Building       every building actor, megatowers included                       Simple collision (rule 6). Blocks the WorldStatic (or WorldDynamic) object channel for queries.
//   Megatower        the 2 megatower actors (also tagged M4Building)                  top >= 300 m (Max Z of the colliding bounds)
//   M4Shaft          one marker at the middle of the shaft, on the ground. Its +X     The shaft is the 100 m gap between the two Megatower actors, measured along the marker's local Y.
//                    is the run-in direction (the way the player flies in), its +Y    Clear for its full height; the run-in (160 m) is clear on at least one end of its long axis.
//                    is across the shaft
//   SkyBridge        the bridge SPAN only (deck + rails; pylons are M4Building)       the clear gap under the deck (down to the ground or the next thing below) is >= 60 m
//   M4Plaza          one marker at the plaza centre                                   radial clear distance to the buildings about 140 m
//   M4Rooftop        one marker standing on a roof                                    a building top is within kRooftopSnapCm under it, and it is above the street layer (30 m)
//   PlorzodRamp      the launch ramp actor; its +X is the launch direction            the one PlayerStart is on it (rule 8)
//   M4Destination    3 markers, each ALSO tagged one of Balcony | RooftopPad | StreetDoor the drop-ring centre; open air above or beside (rule 9)
//   TunnelMouth      one marker at the Understreet mouth                              next to the new tunnel's start or end, inside the block
//   M4Ground         (optional) the ground / floor actors                             ignored by every clearance test, so a floor may touch a clearance volume
//   Plus: exactly one ATunnelTrack (the new grey-box Understreet tunnel; the M3 maps are NOT used), exactly one APlayerStart.
//
//   SKETCH NOTES (work/T-159/block_sketch.png): the sketch runs the shaft N-S between the towers and the 160 m run-in along avenue A. A shaft's run-in must be in line with the shaft's long axis
//   (the marker's X), so set the marker rotation that way: the test only checks the geometry round the marker. The sketch's destination positions are free. The plaza at B x C replaces that junction's chamfers (exempt).
//
// ===================================================== THE RULES (Test.M4City.<Feature>.<Behaviour>)
//   1. PIECES   every tag above is present, in the right number (3 avenues = 2 AxisX + 1 AxisY, >= kMinAlleys alleys, exactly 1 Tight, 2 Megatower, >= 1 SkyBridge, 1 of each single piece, 3 destinations of 3 types).
//   2. BLOCK    1 km square. Parallel avenues are 500 m apart (centre to centre); the N-S avenue is in the middle of the block.
//   3. WIDTHS   measured between building collision faces: a ray at kProbeZCm height, both sides of the centre line, every kStationStepCm along the street; only stations where both sides hit a building
//               within half the width + kJunctionSkipCm count (junctions and the plaza are open). Avenue 160 m, standard alley 70 m, the one tight alley 55 m: median within +-kWidthTolCm, no counted
//               station narrower than the width - kWidthTolCm (chamfers only widen), at least half the counted stations within the tolerance.
//   4. CHAMFERS at every junction (the plaza excepted): each corner whose plot has a building has a 45 degree face with legs 40 m (both streets are avenues) or 20 m (anything else), +-kChamferTolCm.
//               Measured by two rays per corner (see M4City::MeasureCorner). At least kMinAvenueCorners avenue corners and kMinOtherCorners other corners are measured, so the test can not pass by finding none.
//   5. TOWERS / SHAFT / RUN-IN   see the table. The shaft is flanked by the two towers 100 m apart at 3 heights; the box (shaft width less kShaftInsetCm each side, kShaftLengthCm long, ground to tower top)
//               is empty; the run-in box (width the shaft's, kRunInCm long, kRunInFloorCm to kRunInTopCm high) is empty on at least one end. Nothing may fill them, bridges included.
//   6. COLLISION  every M4Building has at least one colliding primitive; each is a box component or a static mesh whose body setup is NOT "use complex as simple" and holds 1 to kMaxSimpleElems
//               simple shapes (box / convex / sphere / capsule). >= kMinBuildings buildings.
//   7. TUNNEL   one ATunnelTrack: radius kTunnelRadiusCm +-kTunnelRadiusTolCm all along, length >= kMinTunnelLenCm, lowest centre-line point at least one radius below the street (Z <= -radius), the mouth marker
//               within kMouthToTrackCm of one end and inside the block (+ kMouthSlackCm). The map package depends on NO other /Game/Maps/ package (the M3 tunnels are not reused as maps).
//   8. START    exactly one PlayerStart. Straight down from it, the first thing hit is the PlorzodRamp actor, kShipRadiusCm..kStartAboveRampMaxCm below; its yaw is within kStartYawTolDeg of the ramp's +X;
//               a sphere of the ship's radius at the start overlaps nothing.
//   9. DESTINATIONS  3 markers, one per type, kMinDestSeparationCm apart, inside the block. Each can be reached: a ship-sized sphere (radius + kDestMarginCm) at the marker overlaps nothing, and a sphere
//               swept kDestApproachCm up or along one of the four horizontal axes meets nothing ("open air above or beside").
//  10. SKY-BRIDGE  clear gap under the span >= kBridgeClearCm - kBridgeTolCm.  PLAZA  radial clear distance (16 rays, kProbeZCm) minimum >= kPlazaR - kPlazaTolCm, median <= kPlazaR + kPlazaTolCm.
//  11. IDEMPOTENT  no two actors with the same label, no two tagged actors of one class stacked within kStackCm, the tag counts above exact; the build script clears the old actors and is seeded.
//               Re-run by hand: python work/T-160/rerun_check.py (QA wrote it; it runs the script twice and compares counts).
//
// NOT AUTOMATED (Director to playtest / look at the screenshots): that the streets feel right at speed, that chamfers read as graze surfaces, how the pull-up into the shaft feels, whether the destinations are fun
//   to reach, the tunnel hand-over (that is a later task), the look, and whether the 60 m gap is the "clear above the street" or "between two bridges" reading of the Design Doc (QA used: under the span, to the ground).

#pragma once

#include "M3ArtHelpers.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "GameFramework/PlayerStart.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/FileHelper.h"

#define M4CITY_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace M4City
{
	// ------------------------------------------------------------------ SPEC NUMBERS (cm) and TOLERANCES. The Programmer may tune a tolerance ONLY with a task note to QA.
	constexpr const TCHAR* kMap = TEXT("/Game/Maps/M4_CityBlock");
	constexpr const TCHAR* kScript = TEXT("build_m4_city_block.py");

	constexpr double kBlockCm = 100000.0,        kBlockTolCm = 2000.0;
	constexpr double kAvenueCm = 16000.0,        kAlleyCm = 7000.0,   kTightAlleyCm = 5500.0, kWidthTolCm = 250.0;
	constexpr double kAvenuePitchCm = 50000.0,   kPitchTolCm = 1000.0;
	constexpr int32  kMinAlleys = 5;             // 4 standard + the tight one, at the least
	constexpr double kChamferAvenueCm = 4000.0,  kChamferOtherCm = 2000.0, kChamferTolCm = 500.0;
	constexpr int32  kMinAvenueCorners = 4,      kMinOtherCorners = 8;
	constexpr double kMegatowerMinCm = 30000.0;
	constexpr double kShaftWidthCm = 10000.0,    kShaftWidthTolCm = 800.0, kShaftInsetCm = 1000.0, kShaftLengthCm = 20000.0;
	constexpr double kRunInCm = 16000.0,         kRunInFloorCm = 500.0,    kRunInTopCm = 15000.0;
	constexpr double kBridgeClearCm = 6000.0,    kBridgeTolCm = 100.0;
	constexpr double kPlazaR = 14000.0,          kPlazaTolCm = 2000.0;
	constexpr double kStreetLayerCm = 3000.0;
	constexpr double kRooftopSnapCm = 150.0;
	constexpr double kTunnelRadiusCm = 6000.0,   kTunnelRadiusTolCm = 100.0, kMinTunnelLenCm = 50000.0;
	constexpr double kMouthToTrackCm = 8000.0,   kMouthSlackCm = 3000.0;
	constexpr double kShipRadiusCm = 160.0,      kDestMarginCm = 100.0,    kDestApproachCm = 4000.0, kMinDestSeparationCm = 5000.0;
	constexpr double kStartAboveRampMaxCm = 2500.0, kStartYawTolDeg = 20.0;
	constexpr int32  kMinBuildings = 12,         kMaxSimpleElems = 16;
	constexpr double kStackCm = 50.0;

	// ------------------------------------------------------------------ MEASUREMENT SETTINGS (QA's)
	constexpr double kProbeZCm = 2000.0;         // wall probes at 20 m: below the 30 m street layer, so awnings / bridges do not count
	constexpr double kStationStepCm = 1000.0;    // along a street
	constexpr double kStationEdgeCm = 500.0;
	constexpr double kJunctionSkipCm = 4500.0;   // a ray that travels farther than half the width + this is "open" (junction, plaza)
	constexpr int32  kMinValidStations = 20;
	constexpr double kCornerDeltaCm = 100.0;     // the corner probes run 1 m inside the plot face
	constexpr double kCornerMaxCm = 9000.0;

	namespace Tag
	{
		inline FName Block()       { return FName(TEXT("M4Block")); }
		inline FName Street()      { return FName(TEXT("M4Street")); }
		inline FName Avenue()      { return FName(TEXT("Avenue")); }
		inline FName Alley()       { return FName(TEXT("Alley")); }
		inline FName Tight()       { return FName(TEXT("Tight")); }
		inline FName AxisX()       { return FName(TEXT("AxisX")); }
		inline FName AxisY()       { return FName(TEXT("AxisY")); }
		inline FName Building()    { return FName(TEXT("M4Building")); }
		inline FName Megatower()   { return FName(TEXT("Megatower")); }
		inline FName Shaft()       { return FName(TEXT("M4Shaft")); }
		inline FName SkyBridge()   { return FName(TEXT("SkyBridge")); }
		inline FName Plaza()       { return FName(TEXT("M4Plaza")); }
		inline FName Rooftop()     { return FName(TEXT("M4Rooftop")); }
		inline FName Ramp()        { return FName(TEXT("PlorzodRamp")); }
		inline FName Destination() { return FName(TEXT("M4Destination")); }
		inline FName Balcony()     { return FName(TEXT("Balcony")); }
		inline FName RooftopPad()  { return FName(TEXT("RooftopPad")); }
		inline FName StreetDoor()  { return FName(TEXT("StreetDoor")); }
		inline FName TunnelMouth() { return FName(TEXT("TunnelMouth")); }
		inline FName Ground()      { return FName(TEXT("M4Ground")); }
	}

	// ------------------------------------------------------------------ world access
	inline UWorld* Load(FAutomationTestBase& T) { return M3Art::LoadMapWorld(T, kMap); }

	inline TArray<AActor*> WithTag(UWorld* W, FName Tag)
	{
		TArray<AActor*> Out;
		for (TActorIterator<AActor> It(W); It; ++It) { if (It->ActorHasTag(Tag)) { Out.Add(*It); } }
		return Out;
	}
	inline TArray<AActor*> WithTags(UWorld* W, FName A, FName B)
	{
		TArray<AActor*> Out;
		for (TActorIterator<AActor> It(W); It; ++It) { if (It->ActorHasTag(A) && It->ActorHasTag(B)) { Out.Add(*It); } }
		return Out;
	}
	inline AActor* One(UWorld* W, FName Tag) { const TArray<AActor*> L = WithTag(W, Tag); return L.Num() == 1 ? L[0] : nullptr; }
	inline bool IsBuilding(const AActor* A) { return A && (A->ActorHasTag(Tag::Building()) || A->ActorHasTag(Tag::Megatower())); }
	inline bool IsGround(const AActor* A) { return !A || A->ActorHasTag(Tag::Ground()); }

	inline FBox BoundsOf(const AActor* A)
	{
		FVector O, E;
		A->GetActorBounds(false, O, E);
		return FBox(O - E, O + E);
	}
	/** World bounds of the actor's primitives that collide (queries on). Invalid box when it has none. */
	inline FBox CollidingBounds(const AActor* A)
	{
		FBox B(ForceInit);
		TArray<UPrimitiveComponent*> Prims;
		A->GetComponents<UPrimitiveComponent>(Prims);
		for (const UPrimitiveComponent* P : Prims)
		{
			const ECollisionEnabled::Type C = P->GetCollisionEnabled();
			if (C == ECollisionEnabled::QueryAndPhysics || C == ECollisionEnabled::QueryOnly) { B += P->Bounds.GetBox(); }
		}
		return B;
	}

	// ------------------------------------------------------------------ queries
	inline FCollisionObjectQueryParams StaticObjects()
	{
		FCollisionObjectQueryParams P;
		P.AddObjectTypesToQuery(ECC_WorldStatic);
		P.AddObjectTypesToQuery(ECC_WorldDynamic);
		return P;
	}
	inline FCollisionQueryParams QueryParams() { return FCollisionQueryParams(FName(TEXT("M4CityQA")), false); }

	/** Distance to the first hit along a ray whose actor passes the filter; -1 when none within Max. A start inside a body gives 0. */
	inline double CastFirst(UWorld* W, const FVector& Start, const FVector& Dir, double Max, TFunctionRef<bool(const AActor*)> Filter, const AActor** OutActor = nullptr)
	{
		TArray<FHitResult> Hits;
		W->LineTraceMultiByObjectType(Hits, Start, Start + Dir.GetSafeNormal() * Max, StaticObjects(), QueryParams());
		double Best = -1.0;
		for (const FHitResult& H : Hits)
		{
			if (!Filter(H.GetActor())) { continue; }
			const double D = H.bStartPenetrating ? 0.0 : FVector::Dist(Start, H.ImpactPoint);
			if (Best < 0.0 || D < Best) { Best = D; if (OutActor) { *OutActor = H.GetActor(); } }
		}
		return Best;
	}
	inline double CastBuilding(UWorld* W, const FVector& Start, const FVector& Dir, double Max)
	{
		return CastFirst(W, Start, Dir, Max, [](const AActor* A) { return IsBuilding(A); });
	}
	inline double CastAnything(UWorld* W, const FVector& Start, const FVector& Dir, double Max, const AActor** OutActor = nullptr)
	{
		return CastFirst(W, Start, Dir, Max, [](const AActor* A) { return !IsGround(A); }, OutActor);
	}
	/** Number of non-ground actors overlapping the shape. */
	inline int32 Overlaps(UWorld* W, const FVector& Pos, const FQuat& Rot, const FCollisionShape& Shape, TArray<const AActor*>* OutActors = nullptr)
	{
		TArray<FOverlapResult> Res;
		W->OverlapMultiByObjectType(Res, Pos, Rot, StaticObjects(), Shape, QueryParams());
		TSet<const AActor*> Seen;
		for (const FOverlapResult& R : Res) { if (!IsGround(R.GetActor())) { Seen.Add(R.GetActor()); } }
		if (OutActors) { *OutActors = Seen.Array(); }
		return Seen.Num();
	}
	/** True when a sphere swept Start -> End meets no non-ground actor. */
	inline bool SweepClear(UWorld* W, const FVector& Start, const FVector& End, double Radius)
	{
		TArray<FHitResult> Hits;
		W->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, StaticObjects(), FCollisionShape::MakeSphere((float)Radius), QueryParams());
		for (const FHitResult& H : Hits) { if (!IsGround(H.GetActor())) { return false; } }
		return true;
	}

	// ------------------------------------------------------------------ streets
	struct FStreet
	{
		const AActor* Actor = nullptr;
		bool bAvenue = false, bTight = false, bAxisX = false;
		double Coord = 0.0;                              // y for an AxisX street, x for an AxisY street
		double Width() const { return bAvenue ? kAvenueCm : (bTight ? kTightAlleyCm : kAlleyCm); }
		FVector Dir() const { return bAxisX ? FVector::XAxisVector : FVector::YAxisVector; }
		FVector Perp() const { return bAxisX ? FVector::YAxisVector : FVector::XAxisVector; }
		FVector At(double Along, double Z) const { return bAxisX ? FVector(Along, Coord, Z) : FVector(Coord, Along, Z); }
	};
	inline TArray<FStreet> Streets(UWorld* W)
	{
		TArray<FStreet> Out;
		for (AActor* A : WithTag(W, Tag::Street()))
		{
			FStreet S;
			S.Actor = A;
			S.bAvenue = A->ActorHasTag(Tag::Avenue());
			S.bTight = A->ActorHasTag(Tag::Tight());
			S.bAxisX = A->ActorHasTag(Tag::AxisX());
			S.Coord = S.bAxisX ? A->GetActorLocation().Y : A->GetActorLocation().X;
			Out.Add(S);
		}
		return Out;
	}

	struct FWidth { int32 Stations = 0, Valid = 0, InTol = 0; double Median = 0.0, Min = 0.0, Max = 0.0; };

	/** Street width between building collision faces along the street (rule 3). */
	inline FWidth MeasureWidth(UWorld* W, const FStreet& S, const FBox& Block)
	{
		FWidth R;
		const double Lo = S.bAxisX ? Block.Min.X : Block.Min.Y, Hi = S.bAxisX ? Block.Max.X : Block.Max.Y;
		const double Limit = S.Width() * 0.5 + kJunctionSkipCm;
		TArray<double> Widths;
		for (double A = Lo + kStationEdgeCm; A <= Hi - kStationEdgeCm; A += kStationStepCm)
		{
			++R.Stations;
			const FVector P = S.At(A, kProbeZCm);
			const double L = CastBuilding(W, P, S.Perp(), Limit), Rt = CastBuilding(W, P, -S.Perp(), Limit);
			if (L < 0.0 || Rt < 0.0) { continue; }
			Widths.Add(L + Rt);
		}
		R.Valid = Widths.Num();
		if (Widths.Num() == 0) { return R; }
		Widths.Sort();
		R.Median = Widths[Widths.Num() / 2];
		R.Min = Widths[0];
		R.Max = Widths.Last();
		for (double V : Widths) { if (FMath::Abs(V - S.Width()) <= kWidthTolCm) { ++R.InTol; } }
		return R;
	}

	/** One measured corner of a junction. */
	struct FCorner { double LegA = -1.0, LegB = -1.0; bool bMeasured = false; };

	/**
	 * The chamfer leg at the corner (Sx, Sy = +-1) of the junction of the AxisX street Ew and the AxisY street Ns. The cross-street half widths are the nominal ones.
	 * Ray A: starts on Ew's centre line, 1 m past Ns's face, runs along Sy: a square corner hits at Ew's half width, a chamfer of leg L hits (L - 1 m) later.  Ray B: the same with the streets swapped.
	 */
	inline FCorner MeasureCorner(UWorld* W, const FStreet& Ew, const FStreet& Ns, int32 Sx, int32 Sy)
	{
		FCorner C;
		const double Hs = Ew.Width() * 0.5, Ht = Ns.Width() * 0.5;
		const FVector J(Ns.Coord, Ew.Coord, kProbeZCm);
		const FVector SA = J + FVector(Sx * (Ht + kCornerDeltaCm), 0.0, 0.0);
		const FVector SB = J + FVector(0.0, Sy * (Hs + kCornerDeltaCm), 0.0);
		const double DA = CastBuilding(W, SA, FVector(0.0, Sy, 0.0), Hs + kCornerMaxCm);
		const double DB = CastBuilding(W, SB, FVector(Sx, 0.0, 0.0), Ht + kCornerMaxCm);
		if (DA < 1.0 || DB < 1.0) { return C; }   // no plot here, or a wall across the street mouth
		C.LegA = DA - Hs + kCornerDeltaCm;
		C.LegB = DB - Ht + kCornerDeltaCm;
		C.bMeasured = true;
		return C;
	}

	// ------------------------------------------------------------------ misc
	inline FString ScriptsDir() { return FPaths::Combine(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()), TEXT("Scripts")); }
	inline FTransform NoScale(const AActor* A) { return FTransform(A->GetActorQuat(), A->GetActorLocation()); }
}
