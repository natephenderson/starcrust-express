// T-127 (code task T-126): the M3 location art placed in all three tunnels: Plorzod's junction + launch ramp at each start, the exit bay (drop ring, capsule tower, customer capsule) at each end,
// one set piece per Enforcer encounter, the roadblock barrier with its gap over the open lanes, the final landmark meshes. (The sign rules are in M3DressTests.cpp / M3DressHelpers.h.)
// Sources: work/T-123, work/T-124, work/T-125 handoffs (mesh names, pivots, sizes), the encounters in the saved maps (AEnforcerEncounter: DistanceCm, Wave.Entry, Wave.Side).
// Written before the code exists: it compiles today and the tests fail until the Programmer's build scripts place the pieces. Static and data driven (loads the saved maps), NO pixel tests.
// Rules, not coordinates: nothing here pins a position. The windows and ratios are the constants below; the Programmer may tune them ONLY with a task note to QA.
// Names: Test.M3Place.<T2|Sauce|Rings>.<Behaviour>, Test.M3Place.Kit.<Behaviour>, Test.M3Place.Scripts.<Behaviour>. Run: python tools/ci/run_tests.py Test.M3Place
//
// ===================================================== THE RULES
//   1. JUNCTION (tunnel start): exactly ONE SM_Junction_Shop and ONE SM_Junction_LaunchRamp; both within kStartRangeCm of the start of the centre line; the shop lies BEHIND the start (no corner more than
//      kBehindSlackCm ahead of it); the ramp's box (in the start frame) spans every horizontal lane (lane lateral +- ship radius).
//   2. EXIT BAY (tunnel end): exactly ONE each of SM_ExitBay_DropRing, SM_ExitBay_Tower and SM_ExitBay_CustomerCapsule, within kEndRangeCm of the end of the centre line. The ring faces along the tunnel
//      (its +Y axis within kRingAxisDot of the tunnel forward), is centred on the centre line (within kRingCentreR x tube radius) and its inner radius (kRingInnerRatio x its outer radius) clears every lane
//      plus the ship radius. The tower and the capsule share ONE transform (the artist's rule: same origin) and neither one blocks the flight corridor. The capsule is LIT: a slot with EmissiveStrength >= 1
//      and a non-black EmissiveColor.
//   3. SET PIECES: every AEnforcerEncounter has its piece(s), by entry style, within the along-tunnel window [trigger - kEncBehindCm, trigger + kEncAheadCm] (roadblock: RoadblockAheadCm after the trigger
//      +- kRoadblockSlackCm, the place its ships stand):  Stakeout -> SM_Stakeout_Alcove and SM_Stakeout_Billboard; Station -> SM_Police_Garage and SM_Police_Gantry; OnRamp -> SM_OnRamp_SideTube;
//      Roadblock -> SM_Roadblock_Barrier. The alcove, billboard, garage and side tube are on the encounter's side (the sign of their lateral offset from the centre line matches Wave.Side). No orphans: every
//      placement of these meshes belongs to an encounter, and the alcove / garage / side tube / barrier count equals the number of encounters of their style.
//   4. ROADBLOCK: the barrier leaves a gap (the largest stretch of the tube width not covered by the barrier box) of at least kMinGapRatio x the tube radius; of the three horizontal lanes (Left, Centre, Right)
//      at least kMinOpenLanes are open (the barrier box, grown by the ship radius, does not cover them) and at least one is blocked (it is a barrier). The gap holds every open lane.
//   5. NOTHING ELSE BLOCKS: the gantry, garage, alcove, billboard, tower and capsule keep out of the flight corridor (same rule as the signs, M3Dress::HitsCorridor). The barrier, its cones and the floor
//      slots are exempt (the cones must stay out of the gap); the ramp, the drop ring and the side tube are exempt because their boxes cover the lanes by design (ramp = floor, ring = the hole the ship flies
//      through, side tube = a branch of the wall): the Director looks at those in the screenshots.
//   6. LANDMARKS: the actor tagged with the tunnel's id shows the final mesh (T2 SM_Landmark_Plorzod, Sauce SM_Landmark_RedGas, Rings SM_Landmark_RingedGiant) and NO /Engine primitive; it is big (the mesh's
//      world bounds sphere is at least kLandmarkMinRadiusCm), outside the shell (M3Dress already checks the actor), has no collision and no custom depth. The other two tunnels' landmark meshes are absent.
//   7. IDEMPOTENT: no two placements of the same location mesh within kDuplicateCm, and the counts above are exact (a doubled build run fails them). Re-run by hand: work/T-122/rerun_check.py.
//
// NOT AUTOMATED (Director to look at the screenshots): that the pieces look like the concepts, the glass gap where the side tube cuts the shell, whether the merge road contrasts, the junction sign reads,
//   the capsule tower silhouette, the side tube's merge road not touching the lanes, the mirror of the left on-ramp.

#include "M3DressHelpers.h"
#include "EnforcerEncounter.h"
#include "EnforcerComponent.h"
#include "Materials/MaterialInterface.h"

using namespace M3Dress;

namespace
{
	// ------------------------------------------------------------------ constants
	/** The junction pieces sit within this of the start of the centre line (cm). The shop is 70 x 48 m and the ramp 80 m long at 60 m tunnel radius, both scale with R / 60. */
	constexpr double kStartRangeCm = 30000.0;
	/** The shop may reach this far past the start (its front is the mouth). */
	constexpr double kBehindSlackCm = 3000.0;
	/** The exit bay pieces sit within this of the end of the centre line (cm). */
	constexpr double kEndRangeCm = 40000.0;
	/** Ring facing, centring and the inner / outer radius ratio (36 / 44 m in the artist's handoff, rounded down). */
	constexpr double kRingAxisDot = 0.9;
	constexpr double kRingCentreR = 0.1;
	constexpr double kRingInnerRatio = 0.8;
	/** Along-tunnel window of a set piece around its encounter's trigger (cm). */
	constexpr double kEncBehindCm = 5000.0;
	constexpr double kEncAheadCm = 30000.0;
	constexpr double kRoadblockSlackCm = 8000.0;
	/** The roadblock gap: at least this many tube radii wide (the artist's 22 m gap at 60 m radius is 0.37). */
	constexpr double kMinGapRatio = 0.28;
	constexpr int32 kMinOpenLanes = 2;
	/** A landmark's world bounds sphere is at least this big (cm): 50 m, readable from the tunnel. */
	constexpr double kLandmarkMinRadiusCm = 5000.0;
	/** The two meshes of the tower and the capsule share a transform within these. */
	constexpr double kSameLocCm = 5.0;
	constexpr double kSameScale = 0.01;

	bool IsLocationMesh(const FString& N)
	{
		static const TArray<FString> Names = {
			TEXT("SM_Junction_Shop"), TEXT("SM_Junction_LaunchRamp"), TEXT("SM_ExitBay_DropRing"), TEXT("SM_ExitBay_Tower"), TEXT("SM_ExitBay_CustomerCapsule"),
			TEXT("SM_Police_Gantry"), TEXT("SM_Police_Garage"), TEXT("SM_Stakeout_Alcove"), TEXT("SM_Stakeout_Billboard"), TEXT("SM_OnRamp_SideTube"), TEXT("SM_Roadblock_Barrier") };
		return Names.Contains(N);
	}

	TArray<FString> NewMeshNames()
	{
		return { TEXT("SM_Junction_Shop"), TEXT("SM_Junction_LaunchRamp"), TEXT("SM_Junction_KerbLight"), TEXT("SM_ExitBay_DropRing"), TEXT("SM_ExitBay_Pad"), TEXT("SM_ExitBay_Tower"),
			TEXT("SM_ExitBay_CustomerCapsule"), TEXT("SM_Police_Gantry"), TEXT("SM_Police_Garage"), TEXT("SM_Stakeout_Alcove"), TEXT("SM_Stakeout_Billboard"), TEXT("SM_OnRamp_SideTube"),
			TEXT("SM_Roadblock_Barrier"), TEXT("SM_Roadblock_Cone"), TEXT("SM_Roadblock_Slots"), TEXT("SM_Landmark_RedGas"), TEXT("SM_Landmark_RingedGiant"), TEXT("SM_Landmark_Plorzod") };
	}

	const TCHAR* LandmarkMesh(int32 Idx)
	{
		static const TCHAR* N[3] = { TEXT("SM_Landmark_Plorzod"), TEXT("SM_Landmark_RedGas"), TEXT("SM_Landmark_RingedGiant") };
		return N[Idx];
	}

	ATunnelTrack* Open(FAutomationTestBase& T, int32 Idx, UWorld*& OutWorld)
	{
		OutWorld = LoadMapWorld(T, Tunnels()[Idx].Map);
		if (!OutWorld) { return nullptr; }
		ATunnelTrack* Track = FirstTrack(OutWorld);
		T.TestNotNull(TEXT("The map has a tunnel track"), Track);
		return Track;
	}

	double Lateral(const FTunnelFrame& F, const FVector& P) { return FVector::DotProduct(P - F.Center, F.Right); }

	FTunnelFrame FrameOf(const ATunnelTrack* Track, const FVector& P) { return Track->GetTunnelFrameAt(Track->GetClosestDistanceAlongTunnel(P)); }

	/** Lateral and up extents of a placement's box in a frame. */
	void Extents(const FPlacement& P, const FTunnelFrame& F, double& L0, double& L1, double& U0, double& U1, double& X0, double& X1)
	{
		L0 = U0 = X0 = 1e18; L1 = U1 = X1 = -1e18;
		for (const FVector& C : P.Corners)
		{
			const FVector Rel = C - F.Center;
			const double L = FVector::DotProduct(Rel, F.Right), U = FVector::DotProduct(Rel, F.Up), X = FVector::DotProduct(Rel, F.Forward);
			L0 = FMath::Min(L0, L); L1 = FMath::Max(L1, L); U0 = FMath::Min(U0, U); U1 = FMath::Max(U1, U); X0 = FMath::Min(X0, X); X1 = FMath::Max(X1, X);
		}
	}

	TArray<AEnforcerEncounter*> Encounters(UWorld* World)
	{
		TArray<AEnforcerEncounter*> Out;
		for (TActorIterator<AEnforcerEncounter> It(World); It; ++It) { Out.Add(*It); }
		return Out;
	}

	/** In-window test along the tunnel for a piece of an encounter. */
	bool InWindow(const ATunnelTrack* Track, const AEnforcerEncounter* E, const FPlacement& P)
	{
		const double D = Track->GetClosestDistanceAlongTunnel(P.Centre);
		if (E->Wave.Entry == EEncounterEntry::Roadblock)
		{
			const double Block = E->GetDistanceCm() + GetDefault<UEnforcerComponent>()->RoadblockAheadCm;
			return FMath::Abs(D - Block) <= kRoadblockSlackCm;
		}
		return D >= E->GetDistanceCm() - kEncBehindCm && D <= E->GetDistanceCm() + kEncAheadCm;
	}

	bool OnSide(const ATunnelTrack* Track, const AEnforcerEncounter* E, const FPlacement& P)
	{
		const double L = Lateral(FrameOf(Track, P.Centre), P.Centre);
		return E->Wave.Side == EEncounterSide::Right ? L > 0.0 : L < 0.0;
	}

	// ------------------------------------------------------------------ 1. junction
	bool CheckJunction(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const FTunnelFrame Start = Track->GetTunnelFrameAt(0.f);
		const TArray<FPlacement> Shop = MeshPlacements(World, TEXT("SM_Junction_Shop"));
		const TArray<FPlacement> Ramp = MeshPlacements(World, TEXT("SM_Junction_LaunchRamp"));
		T.TestEqual(TEXT("Exactly one SM_Junction_Shop (a rebuild must not double it)"), Shop.Num(), 1);
		T.TestEqual(TEXT("Exactly one SM_Junction_LaunchRamp"), Ramp.Num(), 1);
		if (Shop.Num() == 1)
		{
			const double Dist = FVector::Dist(Shop[0].Centre, Start.Center);
			T.TestTrue(*FString::Printf(TEXT("The shop is %.0f cm from the tunnel start (need <= %.0f)"), Dist, kStartRangeCm), Dist <= kStartRangeCm);
			double L0, L1, U0, U1, X0, X1;
			Extents(Shop[0], Start, L0, L1, U0, U1, X0, X1);
			T.TestTrue(*FString::Printf(TEXT("The shop lies behind the start (its furthest corner is %.0f cm ahead; allowed %.0f)"), X1, kBehindSlackCm), X1 <= kBehindSlackCm);
		}
		if (Ramp.Num() == 1)
		{
			const double Dist = FVector::Dist(Ramp[0].Centre, Start.Center);
			T.TestTrue(*FString::Printf(TEXT("The launch ramp is %.0f cm from the tunnel start (need <= %.0f)"), Dist, kStartRangeCm), Dist <= kStartRangeCm);
			double L0, L1, U0, U1, X0, X1;
			Extents(Ramp[0], Start, L0, L1, U0, U1, X0, X1);
			for (ETunnelLane Lane : { ETunnelLane::Left, ETunnelLane::Centre, ETunnelLane::Right })
			{
				const double L = Lateral(Start, Track->GetLanePosition(Lane, 0.f));
				T.TestTrue(*FString::Printf(TEXT("The ramp (lateral %.0f .. %.0f cm) spans the lane at %.0f cm plus the ship radius"), L0, L1, L), L0 <= L - kShipRadiusCm && L1 >= L + kShipRadiusCm);
			}
		}
		return true;
	}

	// ------------------------------------------------------------------ 2. exit bay
	bool CheckExitBay(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const float Len = Track->GetLengthCm();
		const FTunnelFrame End = Track->GetTunnelFrameAt(Len);
		const TArray<FPlacement> Ring = MeshPlacements(World, TEXT("SM_ExitBay_DropRing"));
		const TArray<FPlacement> Tower = MeshPlacements(World, TEXT("SM_ExitBay_Tower"));
		const TArray<FPlacement> Cap = MeshPlacements(World, TEXT("SM_ExitBay_CustomerCapsule"));
		T.TestEqual(TEXT("Exactly one SM_ExitBay_DropRing"), Ring.Num(), 1);
		T.TestEqual(TEXT("Exactly one SM_ExitBay_Tower"), Tower.Num(), 1);
		T.TestEqual(TEXT("Exactly one SM_ExitBay_CustomerCapsule"), Cap.Num(), 1);
		T.TestTrue(TEXT("At most one landing pad"), MeshPlacements(World, TEXT("SM_ExitBay_Pad")).Num() <= 1);
		for (const TArray<FPlacement>* Set : { &Ring, &Tower, &Cap })
		{
			if (Set->Num() != 1) { continue; }
			const double Dist = FVector::Dist((*Set)[0].Centre, End.Center);
			T.TestTrue(*FString::Printf(TEXT("%s is %.0f cm from the tunnel end (need <= %.0f)"), *(*Set)[0].Mesh, Dist, kEndRangeCm), Dist <= kEndRangeCm);
		}
		if (Ring.Num() == 1)
		{
			const FPlacement& R = Ring[0];
			const FTunnelFrame F = FrameOf(Track, R.Xf.GetLocation());
			const double Axis = FMath::Abs(FVector::DotProduct(R.Xf.TransformVectorNoScale(FVector::ForwardVector), F.Forward)) ;
			const double AxisY = FMath::Abs(FVector::DotProduct(R.Xf.TransformVectorNoScale(FVector::RightVector), F.Forward));
			T.TestTrue(*FString::Printf(TEXT("The drop ring faces along the tunnel (its +Y axis dot forward = %.2f, need >= %.2f; X axis %.2f)"), AxisY, kRingAxisDot, Axis), AxisY >= kRingAxisDot);
			double Radial, Radius;
			RadialAndRadius(Track, R.Xf.GetLocation(), Radial, Radius);
			T.TestTrue(*FString::Printf(TEXT("The drop ring is centred on the centre line (%.0f cm off, allowed %.0f)"), Radial, kRingCentreR * Radius), Radial <= kRingCentreR * Radius);
			const FBox B = R.Comp->GetStaticMesh()->GetBounds().GetBox();
			const double Outer = FMath::Max(B.GetExtent().X, B.GetExtent().Z) * R.Xf.GetScale3D().GetAbsMax();
			const double Inner = Outer * kRingInnerRatio;
			double NeedR = 0.0;
			for (ETunnelLane L : { ETunnelLane::Centre, ETunnelLane::Left, ETunnelLane::Right, ETunnelLane::Top, ETunnelLane::Bottom })
			{
				const FVector Rel = Track->GetLanePosition(L, Len) - End.Center;
				NeedR = FMath::Max(NeedR, FVector(0.0, FVector::DotProduct(Rel, End.Right), FVector::DotProduct(Rel, End.Up)).Size() + kShipRadiusCm);
			}
			T.TestTrue(*FString::Printf(TEXT("The drop ring opening (inner radius about %.0f cm) clears every lane plus the ship (%.0f cm)"), Inner, NeedR), Inner >= NeedR);
		}
		if (Tower.Num() == 1 && Cap.Num() == 1)
		{
			const FTransform& A = Tower[0].Xf; const FTransform& C = Cap[0].Xf;
			T.TestTrue(*FString::Printf(TEXT("The tower and the capsule share one location (%.0f cm apart)"), FVector::Dist(A.GetLocation(), C.GetLocation())), FVector::Dist(A.GetLocation(), C.GetLocation()) <= kSameLocCm);
			T.TestTrue(TEXT("The tower and the capsule share one rotation"), A.GetRotation().AngularDistance(C.GetRotation()) <= 0.02);
			T.TestTrue(TEXT("The tower and the capsule share one scale"), (A.GetScale3D() - C.GetScale3D()).GetAbsMax() <= kSameScale);
		}
		// The capsule is lit.
		for (const FPlacement& P : Cap)
		{
			bool bLit = false;
			for (UMaterialInterface* M : CompMaterials(const_cast<UStaticMeshComponent*>(P.Comp)))
			{
				float S = 0.f;
				FLinearColor Col = FLinearColor::Black;
				if (M && M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveStrength")), S) && M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveColor")), Col)
					&& S >= 1.f && (Col.R + Col.G + Col.B) > 0.05f)
				{
					bLit = true;
				}
			}
			T.TestTrue(TEXT("The customer capsule has an emissive slot (EmissiveStrength >= 1, EmissiveColor not black): it is lit"), bLit);
		}
		return true;
	}

	// ------------------------------------------------------------------ 3. set pieces per encounter
	struct FStyleRule { EEncounterEntry Entry; const TCHAR* Mesh; bool bSide; bool bExactCount; };
	const TArray<FStyleRule>& StyleRules()
	{
		static const TArray<FStyleRule> R = {
			{ EEncounterEntry::Stakeout, TEXT("SM_Stakeout_Alcove"), true, true },
			{ EEncounterEntry::Stakeout, TEXT("SM_Stakeout_Billboard"), true, false },
			{ EEncounterEntry::Station, TEXT("SM_Police_Garage"), true, true },
			{ EEncounterEntry::Station, TEXT("SM_Police_Gantry"), false, false },
			{ EEncounterEntry::OnRamp, TEXT("SM_OnRamp_SideTube"), true, true },
			{ EEncounterEntry::Roadblock, TEXT("SM_Roadblock_Barrier"), false, true } };
		return R;
	}

	bool CheckSetPieces(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<AEnforcerEncounter*> Encs = Encounters(World);
		T.TestTrue(TEXT("The map has Enforcer encounters"), Encs.Num() > 0);
		for (const FStyleRule& Rule : StyleRules())
		{
			const TArray<FPlacement> Pieces = MeshPlacements(World, Rule.Mesh);
			int32 Wanted = 0;
			TSet<int32> Used;
			for (const AEnforcerEncounter* E : Encs)
			{
				if (E->Wave.Entry != Rule.Entry) { continue; }
				++Wanted;
				bool bFound = false, bSideOk = false;
				for (int32 i = 0; i < Pieces.Num(); ++i)
				{
					if (!InWindow(Track, E, Pieces[i])) { continue; }
					bFound = true;
					if (!Rule.bSide || OnSide(Track, E, Pieces[i])) { bSideOk = true; Used.Add(i); }
				}
				T.TestTrue(*FString::Printf(TEXT("%s has a %s in its window (trigger at %.0f cm)"), *E->GetActorLabel(), Rule.Mesh, E->GetDistanceCm()), bFound);
				if (Rule.bSide && bFound) { T.TestTrue(*FString::Printf(TEXT("%s: the %s is on the encounter's side (%s)"), *E->GetActorLabel(), Rule.Mesh, E->Wave.Side == EEncounterSide::Right ? TEXT("right") : TEXT("left")), bSideOk); }
			}
			// No orphans: every placed piece belongs to an encounter of that style.
			int32 Orphans = 0;
			for (int32 i = 0; i < Pieces.Num(); ++i)
			{
				bool bBelongs = false;
				for (const AEnforcerEncounter* E : Encs) { if (E->Wave.Entry == Rule.Entry && InWindow(Track, E, Pieces[i])) { bBelongs = true; } }
				if (!bBelongs) { ++Orphans; }
			}
			T.TestEqual(*FString::Printf(TEXT("%s placements that belong to no encounter of that style"), Rule.Mesh), Orphans, 0);
			if (Rule.bExactCount) { T.TestEqual(*FString::Printf(TEXT("%s count equals the %d encounters of its style"), Rule.Mesh, Wanted), Pieces.Num(), Wanted); }
		}
		return true;
	}

	// ------------------------------------------------------------------ 4. roadblock gap
	bool CheckRoadblock(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<FPlacement> Bars = MeshPlacements(World, TEXT("SM_Roadblock_Barrier"));
		int32 Roadblocks = 0;
		for (const AEnforcerEncounter* E : Encounters(World)) { if (E->Wave.Entry == EEncounterEntry::Roadblock) { ++Roadblocks; } }
		if (Roadblocks == 0)
		{
			T.TestEqual(TEXT("A tunnel without a roadblock encounter has no barrier"), Bars.Num(), 0);
			return true;
		}
		T.TestTrue(TEXT("A roadblock encounter has a barrier"), Bars.Num() >= 1);
		for (const FPlacement& B : Bars)
		{
			const double D = Track->GetClosestDistanceAlongTunnel(B.Centre);
			const FTunnelFrame F = Track->GetTunnelFrameAt((float)D);
			const double R = Track->GetRadiusAt((float)D);
			double L0, L1, U0, U1, X0, X1;
			Extents(B, F, L0, L1, U0, U1, X0, X1);
			// Gap: largest stretch of [-R, R] not covered by the barrier box.
			const double Lo = FMath::Clamp(L0, -R, R), Hi = FMath::Clamp(L1, -R, R);
			const double Gap = FMath::Max(Lo - (-R), R - Hi);
			T.TestTrue(*FString::Printf(TEXT("The barrier (lateral %.0f .. %.0f cm) leaves a gap of %.0f cm in a %.0f cm radius tube (need >= %.2f R)"), L0, L1, Gap, R, kMinGapRatio), Gap >= kMinGapRatio * R);
			const double GapLo = (Lo - (-R) >= R - Hi) ? -R : Hi;
			const double GapHi = (Lo - (-R) >= R - Hi) ? Lo : R;
			int32 Open = 0, Blocked = 0;
			for (ETunnelLane Lane : { ETunnelLane::Left, ETunnelLane::Centre, ETunnelLane::Right })
			{
				const FVector Rel = Track->GetLanePosition(Lane, (float)D) - F.Center;
				const double L = FVector::DotProduct(Rel, F.Right), U = FVector::DotProduct(Rel, F.Up);
				const bool bCovered = L + kShipRadiusCm > L0 && L - kShipRadiusCm < L1 && U + kShipRadiusCm > U0 && U - kShipRadiusCm < U1;
				if (bCovered) { ++Blocked; }
				else
				{
					++Open;
					T.TestTrue(*FString::Printf(TEXT("The open lane at %.0f cm lies inside the gap (%.0f .. %.0f cm)"), L, GapLo, GapHi), L - kShipRadiusCm >= GapLo && L + kShipRadiusCm <= GapHi);
				}
			}
			T.TestTrue(*FString::Printf(TEXT("%d of the 3 horizontal lanes are open behind the barrier (need >= %d)"), Open, kMinOpenLanes), Open >= kMinOpenLanes);
			T.TestTrue(TEXT("The barrier blocks at least one lane (it is a barrier)"), Blocked >= 1);
			// Cones keep out of the gap.
			for (const FPlacement& C : MeshPlacements(World, TEXT("SM_Roadblock_Cone")))
			{
				if (FMath::Abs(Track->GetClosestDistanceAlongTunnel(C.Centre) - D) > 4000.0) { continue; }
				const double L = Lateral(F, C.Centre);
				T.TestFalse(*FString::Printf(TEXT("A cone at lateral %.0f cm is not in the middle of the gap (%.0f .. %.0f cm)"), L, GapLo, GapHi), L - kShipRadiusCm > GapLo + kShipRadiusCm && L + kShipRadiusCm < GapHi - kShipRadiusCm);
			}
		}
		return true;
	}

	// ------------------------------------------------------------------ 5. nothing else blocks
	bool CheckNoBlocking(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		static const TArray<FString> Checked = { TEXT("SM_Police_Gantry"), TEXT("SM_Police_Garage"), TEXT("SM_Stakeout_Alcove"), TEXT("SM_Stakeout_Billboard"), TEXT("SM_ExitBay_Tower"), TEXT("SM_ExitBay_CustomerCapsule") };
		const TArray<FPlacement> Ps = Placements(World, [](const FString& N) { return Checked.Contains(N); });
		const FCorridorMargins M = Margins();
		int32 Blocking = 0;
		FString First;
		for (const FPlacement& P : Ps)
		{
			double At = 0.0;
			if (HitsCorridor(Track, P, M, &At)) { if (!Blocking) { First = FString::Printf(TEXT("%s near %.0f cm"), *P.Mesh, At); } ++Blocking; }
		}
		T.TestEqual(*FString::Printf(TEXT("Set pieces (%d checked) in the flight corridor (first: %s)"), Ps.Num(), *First), Blocking, 0);
		return true;
	}

	// ------------------------------------------------------------------ 6. landmarks
	bool CheckLandmarkMesh(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const FTunnelDef& Mine = Tunnels()[Idx];
		int32 Shown = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (!HasLandmarkId(*It, Mine.Landmark)) { continue; }
			TArray<UStaticMeshComponent*> Comps;
			It->GetComponents<UStaticMeshComponent>(Comps);
			for (UStaticMeshComponent* C : Comps)
			{
				if (!C->GetStaticMesh()) { continue; }
				const FString Path = C->GetStaticMesh()->GetPathName();
				T.TestFalse(*FString::Printf(TEXT("%s on %s is no engine primitive (%s): the final mesh replaced the placeholder"), *C->GetName(), *It->GetActorLabel(), *Path), Path.StartsWith(TEXT("/Engine/")));
				if (C->GetStaticMesh()->GetName() != LandmarkMesh(Idx)) { continue; }
				++Shown;
				const FBoxSphereBounds B = C->Bounds;
				T.TestTrue(*FString::Printf(TEXT("%s is big: world bounds radius %.0f cm (need >= %.0f)"), *C->GetStaticMesh()->GetName(), B.SphereRadius, kLandmarkMinRadiusCm), B.SphereRadius >= kLandmarkMinRadiusCm);
				T.TestFalse(TEXT("The landmark renders no custom depth (no outline on the environment)"), C->bRenderCustomDepth);
				T.TestEqual(TEXT("The landmark has no collision"), C->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
				double Radial, Radius;
				RadialAndRadius(Track, B.Origin, Radial, Radius);
				T.TestTrue(*FString::Printf(TEXT("The landmark mesh sits outside the shell (%.0f cm from the centre line, tube radius %.0f)"), Radial, Radius), Radial > Radius);
			}
		}
		T.TestTrue(*FString::Printf(TEXT("A %s landmark actor shows %s"), Mine.Landmark, LandmarkMesh(Idx)), Shown >= 1);
		for (int32 i = 0; i < 3; ++i)
		{
			if (i != Idx) { T.TestEqual(*FString::Printf(TEXT("%s has no %s (another tunnel's landmark)"), Mine.Name, LandmarkMesh(i)), MeshPlacements(World, LandmarkMesh(i)).Num(), 0); }
		}
		return true;
	}

	// ------------------------------------------------------------------ 7. idempotent
	bool CheckNoStacking(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<FPlacement> All = Placements(World, [](const FString& N) { return IsLocationMesh(N) || N == TEXT("SM_Roadblock_Cone") || N.StartsWith(TEXT("SM_Landmark_")); });
		T.TestTrue(TEXT("The map holds location pieces at all"), All.Num() > 0);
		int32 Stacked = 0;
		for (int32 i = 0; i < All.Num(); ++i)
		{
			for (int32 j = i + 1; j < All.Num(); ++j)
			{
				if (All[i].Mesh == All[j].Mesh && FVector::Dist(All[i].Xf.GetLocation(), All[j].Xf.GetLocation()) < kDuplicateCm) { ++Stacked; }
			}
		}
		T.TestEqual(*FString::Printf(TEXT("Location pieces stacked on another of the same mesh (within %.0f cm)"), kDuplicateCm), Stacked, 0);
		return true;
	}
}

#define M3PLACE_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

#define M3PLACE_PER_TUNNEL(Idx, Id) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceJunction##Id, "Test.M3Place." #Id ".OneJunctionShopAndLaunchRampBehindTheStartSpanningTheLanes", M3PLACE_FLAGS) \
	bool FPlaceJunction##Id::RunTest(const FString&) { return CheckJunction(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceBay##Id, "Test.M3Place." #Id ".ExitBayHasOneRingTowerAndLitCustomerCapsuleAtTheEnd", M3PLACE_FLAGS) \
	bool FPlaceBay##Id::RunTest(const FString&) { return CheckExitBay(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlacePieces##Id, "Test.M3Place." #Id ".EveryEncounterHasItsSetPieceInRangeOnItsSideAndNoOrphans", M3PLACE_FLAGS) \
	bool FPlacePieces##Id::RunTest(const FString&) { return CheckSetPieces(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceRoadblock##Id, "Test.M3Place." #Id ".RoadblockBarrierGapIsWideAndAlignedWithTheOpenLanes", M3PLACE_FLAGS) \
	bool FPlaceRoadblock##Id::RunTest(const FString&) { return CheckRoadblock(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceCorridor##Id, "Test.M3Place." #Id ".NoSetPieceOrBayPieceBlocksTheFlightCorridor", M3PLACE_FLAGS) \
	bool FPlaceCorridor##Id::RunTest(const FString&) { return CheckNoBlocking(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceLandmark##Id, "Test.M3Place." #Id ".FinalLandmarkMeshReplacesThePlaceholderBigAndOutsideTheShell", M3PLACE_FLAGS) \
	bool FPlaceLandmark##Id::RunTest(const FString&) { return CheckLandmarkMesh(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceStack##Id, "Test.M3Place." #Id ".LocationPiecesAreNotStackedByARebuild", M3PLACE_FLAGS) \
	bool FPlaceStack##Id::RunTest(const FString&) { return CheckNoStacking(*this, Idx); }

M3PLACE_PER_TUNNEL(0, T2)
M3PLACE_PER_TUNNEL(1, Sauce)
M3PLACE_PER_TUNNEL(2, Rings)

// ---------------------------------------------------------------- the imported assets

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceKitMeshes, "Test.M3Place.Kit.AllLocationMeshesAreImportedWithAGameMaterialInEverySlot", M3PLACE_FLAGS)
bool FPlaceKitMeshes::RunTest(const FString&)
{
	for (const FString& N : NewMeshNames())
	{
		UStaticMesh* M = LoadMesh(N);
		if (!TestNotNull(*FString::Printf(TEXT("%s is imported at %s"), *N, *MeshPath(N)), M)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s has a size"), *N), M->GetBounds().SphereRadius > 1.0);
		TestTrue(*FString::Printf(TEXT("%s has material slots"), *N), M->GetStaticMaterials().Num() > 0);
		int32 i = 0;
		for (UMaterialInterface* Mat : AssetMaterials(M))
		{
			if (TestNotNull(*FString::Printf(TEXT("%s slot %d has a material"), *N, i), Mat))
			{
				TestTrue(*FString::Printf(TEXT("%s slot %d (%s) is a /Game material"), *N, i, *Mat->GetPathName()), Mat->GetPathName().StartsWith(TEXT("/Game/")));
			}
			++i;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceCapsuleSize, "Test.M3Place.Kit.CustomerCapsuleWholeMeshIsBetweenTenAndThirtyFiveMetresOnEveryAxis", M3PLACE_FLAGS)
bool FPlaceCapsuleSize::RunTest(const FString&)
{
	// The whole-mesh bounds include the roof sign, the marker arrow and the brackets (about 20 x 22 x 27 m); the 15 x 11 x 10 m in work/T-123 is the body only. Sane range per axis.
	UStaticMesh* M = LoadMesh(TEXT("SM_ExitBay_CustomerCapsule"));
	if (!TestNotNull(TEXT("SM_ExitBay_CustomerCapsule is imported"), M)) { return true; }
	const FVector E = M->GetBounds().GetBox().GetSize();
	const double Axes[3] = { E.X, E.Y, E.Z };
	for (int32 i = 0; i < 3; ++i)
	{
		TestTrue(*FString::Printf(TEXT("Capsule bounds axis %d is %.0f cm (want 1000 .. 3500)"), i, Axes[i]), Axes[i] >= 1000.0 && Axes[i] <= 3500.0);
	}
	return true;
}

// ---------------------------------------------------------------- the build scripts

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlaceScripts, "Test.M3Place.Scripts.TheBuildScriptsPlaceEveryLocationMeshAndStaySeeded", M3PLACE_FLAGS)
bool FPlaceScripts::RunTest(const FString&)
{
	FString All;
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ScriptsDir() / TEXT("*.py")), true, false);
	for (const FString& F : Files)
	{
		FString Src;
		if (F.StartsWith(TEXT("capture_")) || !FFileHelper::LoadFileToString(Src, *(ScriptsDir() / F))) { continue; }
		All += Src;
		if (Src.Contains(TEXT("random"))) { TestTrue(*FString::Printf(TEXT("%s uses random only through a seeded generator"), *F), Src.Contains(TEXT("Random(")) || Src.Contains(TEXT(".seed("))); }
	}
	for (const FString& N : NewMeshNames())
	{
		if (N == TEXT("SM_Junction_KerbLight") || N == TEXT("SM_ExitBay_Pad") || N == TEXT("SM_Roadblock_Slots")) { continue; }   // optional dressing
		TestTrue(*FString::Printf(TEXT("The build scripts place %s"), *N), All.Contains(N));
	}
	return true;
}
