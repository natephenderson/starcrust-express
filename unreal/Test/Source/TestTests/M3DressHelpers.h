// T-122 (code task T-121): helpers and the CONTRACT for dressing the three tunnels with the T-120 art kit (signs, billboards, kiosk, sky dome, glass shell, outside landmarks).
// Sources: work/T-120/handoff.md (meshes, slots), art/reference/tunnel/tunnel_1_faceted_bend_I1.jpg (frame 1: dense signage on the walls outside the lanes, glass shell, sky beyond),
// art/style/style_guide.md and the Design Doc Art Direction (outlines on vehicles and characters ONLY: signs get no custom depth / stencil).
// Written before the code exists; it compiles today and the tests fail until the Programmer's build scripts dress the maps. Every test is static and data driven (loads the saved maps, no pixel tests).
// Rules not placements: nothing here pins a coordinate. Names are QA's: match them, or tell QA in a task note (never weaken a check).
//
// ===================================================== MAPS (all three: /Game/Maps/T2_TunnelGreybox = the M2 tunnel, M3_SauceNebulaBypass, M3_PepperoniRingsLoop)
//   Kit meshes live in /Game/Art/M3/<name> (tools/unreal/import_art.py imports everything in art/export; the Programmer re-runs it so SM_Sign_*, SM_Billboard_*, SM_Kiosk, SM_Sky_Dome, SM_Tunnel_Shell exist).
//   A "placement" is any static mesh component in the level (on any actor, the ATunnelTrack included) showing the mesh; an instanced component (ISM / HISM) counts each instance. So the Programmer is free
//   to use one StaticMeshActor per sign, or instanced components.
//   1. SKY: exactly ONE placement of SM_Sky_Dome (one actor). It encloses the tunnel: every sampled centre-line point is inside the dome's sphere (radius = mesh bounds sphere x largest scale).
//      SHELL: SM_Tunnel_Shell is placed; the placements cover >= kShellCoverage of the spline (kShellSliceCm per placement, the 30 m slice).
//   2. SIGNS (T-127 rewrite after the Director saw T-121's screenshots: too dense, some on the ceiling and upside down): placements of the 10 sign meshes, the 3 billboards and the kiosk (SignKit()):
//      between kMinSignsPer100m and kMaxSignsPer100m per 100 m of spline length, in total; BARE GAPS: at least kMinBareGaps stretches of >= kBareGapCm with no sign at all (clusters, not an even spread);
//      SIDE WALLS ONLY: the elevation of every sign centre round the tube (atan2(up, |right|) in the tunnel frame, 0 = the horizon of the wall beside the lanes) is within +-kSignBandDeg, every
//      corner of its box within +-(kSignBandDeg + kSignBandSlackDeg); never upside down: the mesh's up axis has a tunnel-Up component >= kMinUprightDot; at least kMinKitMeshes distinct kit meshes; at least kMinBillboardsPer1000m billboards per 1000 m of spline (and at least 1); every placement sits along the wall:
//      its centre is within kSignMaxRadiusR x the tube radius of the centre line.
//   3. NO BLOCKING: no sign / billboard / kiosk box (the mesh bounds box through the instance transform, 8 corners) intersects the FLIGHT CORRIDOR, sampled along the spline every kSampleStepCm.
//      Corridor cross-section at a distance = the box spanned by the five lane centres (ATunnelTrack::GetLanePosition) grown by
//         laterally:  the pawn's collision radius (kShipRadiusCm) + ACrustBucketPawn::CameraSwingOut (CDO) + kCameraClearanceCm
//         up:         kShipRadiusCm + ACrustBucketPawn::CameraHeightCm (CDO) + kCameraClearanceCm       (the chase camera sits that far above the ship)
//         down:       kShipRadiusCm + kCameraClearanceCm
//      The camera trails the ship on the same centre line (arm, lag and kick only pull it back along the path), so only the cross-section is grown.
//   4. LANDMARKS: each tunnel has an actor outside the shell that carries the actor TAG (or whose label starts with) the tunnel's id: T2 "Landmark_Plorzod" (Plorzod's sign or planet),
//      Sauce "Landmark_RedGas" (a red gas cloud), Rings "Landmark_RingedGiant" (a ringed gas giant). A map holds ITS id and NONE of the other two. Outside the shell: the actor's location is farther from the
//      centre line than the tube radius at that point. The mesh / material is not tested (final art waits on T-097).
//   5. IDEMPOTENT: the saved map holds no two actors with the same label, no two placements of the same kit mesh within kDuplicateCm of each other (a doubled run stacks copies), and the build scripts use
//      only seeded randomness. Re-run check by hand: python work/T-122/rerun_check.py (QA wrote it; it runs the build scripts twice and compares counts).
//   6. MATERIALS: each sign / billboard / kiosk mesh asset has every slot holding a toon (cel) material (an instance of M_Cel / M_Cel_Glass / M_Toon*, M3Art::IsToonBase), the mesh's actual
//      component materials too. SM_Tunnel_* kit meshes (incl. SM_Tunnel_Shell) use the new slot names M_Tun2_*, and SM_Sky_Dome has a /Game material instance in each slot. No kit placement (sign, sky, shell,
//      landmark kit) has bRenderCustomDepth set. (Existing M3Art tests keep requiring the same for the ATunnelTrack.)
//
// NOT AUTOMATED (Director to playtest / look at the screenshots): that the density reads like frame 1, that signs are readable and do not clutter the camera at speed, how the sky looks through the glass,
//   how big the landmarks look, and the final landmark art.

#pragma once

#include "M3ArtHelpers.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstance.h"
#include "Misc/FileHelper.h"

#define M3DRESS_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace M3Dress
{
	using namespace M3Art;

	// ------------------------------------------------------------------ TUNABLE CONSTANTS (the Programmer may tune these ONLY with a task note to QA)
	/** Sign-kit placements (signs + billboards + kiosk) per 100 m of spline length, in total over the tunnel. T-127: was min 5.0 (T-122) with no max; the Director found it too dense. */
	constexpr double kMinSignsPer100m = 4.0;
	constexpr double kMaxSignsPer100m = 8.0;
	/** Bare gaps (T-127; replaces kMinTenthShare = 0.5, the old "no bare stretch in any tenth" rule): at least this many stretches of kBareGapCm along the spline with no sign centre in them. */
	constexpr int32 kMinBareGaps = 2;
	constexpr double kBareGapCm = 6000.0;
	/** Side walls only (T-127): sign centres within +-this many degrees of the horizon (above or below) as seen from the centre line; the ceiling and the deck are outside the band. */
	constexpr double kSignBandDeg = 45.0;
	/** A sign's box corners may poke this much further than the band (a tall sign on the band edge). */
	constexpr double kSignBandSlackDeg = 15.0;
	/** Upright: the sign's own up axis dotted with the tunnel Up must be at least this (0.5 = within 60 degrees; upside down is negative). */
	constexpr double kMinUprightDot = 0.5;
	/** Distinct sign-kit meshes per tunnel. */
	constexpr int32 kMinKitMeshes = 3;
	/** Billboards (SM_Billboard_*) per 1000 m of spline, and never fewer than 1 in a tunnel. */
	constexpr double kMinBillboardsPer1000m = 1.0;
	/** A sign centre must be within this multiple of the tube radius from the centre line (along the wall, not floating out in space). */
	constexpr double kSignMaxRadiusR = 1.5;
	/** Spline sampling step for the corridor check (cm). */
	constexpr double kSampleStepCm = 250.0;
	/** Extra clearance around the ship + camera corridor (cm). */
	constexpr double kCameraClearanceCm = 100.0;
	/** Ship collision radius used for the lane envelope (cm): ACrustBucketPawn root sphere, see M3ArtHelpers.h. */
	constexpr double kShipRadiusCm = 160.0;
	/** One SM_Tunnel_Shell placement covers this much spline (the 30 m slice from T-120). */
	constexpr double kShellSliceCm = 3000.0;
	/** The shell placements must cover this share of the spline length. */
	constexpr double kShellCoverage = 0.9;
	/** Two placements of the same kit mesh closer than this are a duplicate (cm). */
	constexpr double kDuplicateCm = 50.0;
	/** The dome encloses every sampled centre-line point within this share of its radius. */
	constexpr double kSkyEnclose = 0.98;

	inline const TArray<FString>& SignKit()
	{
		static const TArray<FString> N = {
			TEXT("SM_Sign_Banner_A"), TEXT("SM_Sign_Banner_B"), TEXT("SM_Sign_Banner_C"),
			TEXT("SM_Sign_Shop_A"), TEXT("SM_Sign_Shop_B"), TEXT("SM_Sign_Shop_C"),
			TEXT("SM_Sign_Arrow_L"), TEXT("SM_Sign_Arrow_R"), TEXT("SM_Sign_Arrow_Bent"), TEXT("SM_Sign_Star"),
			TEXT("SM_Billboard_Plorzod_A"), TEXT("SM_Billboard_Plorzod_B"), TEXT("SM_Billboard_Plorzod_C"),
			TEXT("SM_Kiosk") };
		return N;
	}
	inline bool IsKitSign(const FString& Mesh) { return SignKit().Contains(Mesh); }
	inline bool IsBillboard(const FString& Mesh) { return Mesh.StartsWith(TEXT("SM_Billboard_")); }

	inline const TCHAR* SkyMesh() { return TEXT("SM_Sky_Dome"); }
	inline const TCHAR* ShellMesh() { return TEXT("SM_Tunnel_Shell"); }

	/** The tunnels: map path, short name and the landmark id it must carry. */
	struct FTunnelDef { const TCHAR* Map; const TCHAR* Name; const TCHAR* Landmark; };
	inline const TArray<FTunnelDef>& Tunnels()
	{
		static const TArray<FTunnelDef> T = {
			{ TEXT("/Game/Maps/T2_TunnelGreybox"), TEXT("T2"), TEXT("Landmark_Plorzod") },
			{ TEXT("/Game/Maps/M3_SauceNebulaBypass"), TEXT("Sauce"), TEXT("Landmark_RedGas") },
			{ TEXT("/Game/Maps/M3_PepperoniRingsLoop"), TEXT("Rings"), TEXT("Landmark_RingedGiant") } };
		return T;
	}

	// ------------------------------------------------------------------ placements

	struct FPlacement
	{
		FString Mesh;
		FVector Centre = FVector::ZeroVector;
		FVector Corners[8];
		const UStaticMeshComponent* Comp = nullptr;
		const AActor* Owner = nullptr;
		FTransform Xf;   // the placement's world transform (component or instance)
	};

	inline void AddPlacement(TArray<FPlacement>& Out, const UStaticMeshComponent* C, const FTransform& X)
	{
		FPlacement P;
		P.Mesh = C->GetStaticMesh()->GetName();
		P.Comp = C;
		P.Owner = C->GetOwner();
		P.Xf = X;
		const FBox B = C->GetStaticMesh()->GetBounds().GetBox();
		for (int32 i = 0; i < 8; ++i)
		{
			P.Corners[i] = X.TransformPosition(FVector((i & 1) ? B.Max.X : B.Min.X, (i & 2) ? B.Max.Y : B.Min.Y, (i & 4) ? B.Max.Z : B.Min.Z));
		}
		P.Centre = X.TransformPosition(B.GetCenter());
		Out.Add(P);
	}

	/** Every placement of the meshes the filter accepts, on every actor of the world. */
	inline TArray<FPlacement> Placements(UWorld* World, TFunction<bool(const FString&)> Filter)
	{
		TArray<FPlacement> Out;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TArray<UStaticMeshComponent*> Comps;
			It->GetComponents<UStaticMeshComponent>(Comps);
			for (UStaticMeshComponent* C : Comps)
			{
				if (!C->GetStaticMesh() || !Filter(C->GetStaticMesh()->GetName())) { continue; }
				if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C))
				{
					for (int32 n = 0; n < I->GetInstanceCount(); ++n)
					{
						FTransform X;
						if (I->GetInstanceTransform(n, X, true)) { AddPlacement(Out, C, X); }
					}
				}
				else
				{
					AddPlacement(Out, C, C->GetComponentTransform());
				}
			}
		}
		return Out;
	}
	inline TArray<FPlacement> SignPlacements(UWorld* World) { return Placements(World, [](const FString& N) { return IsKitSign(N); }); }
	inline TArray<FPlacement> MeshPlacements(UWorld* World, const TCHAR* Mesh) { const FString M = Mesh; return Placements(World, [M](const FString& N) { return N == M; }); }

	// ------------------------------------------------------------------ corridor

	struct FCorridorMargins { double Lateral; double Up; double Down; };

	/** Margins from the pawn's camera settings in code (CDO) plus the ship radius and the clearance. */
	inline FCorridorMargins Margins()
	{
		const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
		return { kShipRadiusCm + P->CameraSwingOut + kCameraClearanceCm, kShipRadiusCm + P->CameraHeightCm + kCameraClearanceCm, kShipRadiusCm + kCameraClearanceCm };
	}

	/** Cross-section of the flight corridor at a distance, in the frame's (right, up) axes. */
	inline void CorridorRect(const ATunnelTrack* T, double D, const FTunnelFrame& F, const FCorridorMargins& M, double& MinLat, double& MaxLat, double& MinUp, double& MaxUp)
	{
		MinLat = MinUp = 1e18; MaxLat = MaxUp = -1e18;
		for (ETunnelLane L : { ETunnelLane::Centre, ETunnelLane::Left, ETunnelLane::Right, ETunnelLane::Top, ETunnelLane::Bottom })
		{
			const FVector Rel = T->GetLanePosition(L, (float)D) - F.Center;
			const double Lat = FVector::DotProduct(Rel, F.Right), Up = FVector::DotProduct(Rel, F.Up);
			MinLat = FMath::Min(MinLat, Lat); MaxLat = FMath::Max(MaxLat, Lat);
			MinUp = FMath::Min(MinUp, Up);    MaxUp = FMath::Max(MaxUp, Up);
		}
		MinLat -= M.Lateral; MaxLat += M.Lateral; MinUp -= M.Down; MaxUp += M.Up;
	}

	/** True when the placement's box meets the corridor anywhere along the spline (sampled every kSampleStepCm over the box's reach). */
	inline bool HitsCorridor(const ATunnelTrack* T, const FPlacement& P, const FCorridorMargins& M, double* OutDist = nullptr)
	{
		const double Len = T->GetLengthCm();
		double Reach = 0.0;
		for (const FVector& C : P.Corners) { Reach = FMath::Max(Reach, FVector::Dist(C, P.Centre)); }
		const double Dc = T->GetClosestDistanceAlongTunnel(P.Centre);
		for (double D = FMath::Max(0.0, Dc - Reach); D <= FMath::Min(Len, Dc + Reach); D += kSampleStepCm)
		{
			const FTunnelFrame F = T->GetTunnelFrameAt((float)D);
			double MinLat, MaxLat, MinUp, MaxUp;
			CorridorRect(T, D, F, M, MinLat, MaxLat, MinUp, MaxUp);
			double X0 = 1e18, X1 = -1e18, L0 = 1e18, L1 = -1e18, U0 = 1e18, U1 = -1e18;
			for (const FVector& C : P.Corners)
			{
				const FVector Rel = C - F.Center;
				const double X = FVector::DotProduct(Rel, F.Forward), L = FVector::DotProduct(Rel, F.Right), U = FVector::DotProduct(Rel, F.Up);
				X0 = FMath::Min(X0, X); X1 = FMath::Max(X1, X); L0 = FMath::Min(L0, L); L1 = FMath::Max(L1, L); U0 = FMath::Min(U0, U); U1 = FMath::Max(U1, U);
			}
			const double Half = kSampleStepCm * 0.5;
			if (X0 <= Half && X1 >= -Half && L1 >= MinLat && L0 <= MaxLat && U1 >= MinUp && U0 <= MaxUp)
			{
				if (OutDist) { *OutDist = D; }
				return true;
			}
		}
		return false;
	}

	/** Distance of a point from the centre line (cm) and the tube radius there. */
	inline void RadialAndRadius(const ATunnelTrack* T, const FVector& P, double& Radial, double& Radius)
	{
		const float D = T->GetClosestDistanceAlongTunnel(P);
		const FTunnelFrame F = T->GetTunnelFrameAt(D);
		const FVector Rel = P - F.Center;
		Radial = (Rel - F.Forward * FVector::DotProduct(Rel, F.Forward)).Size();
		Radius = T->GetRadiusAt(D);
	}

	// ------------------------------------------------------------------ landmarks

	inline bool HasLandmarkId(const AActor* A, const FString& Id)
	{
		return A->Tags.Contains(FName(*Id)) || A->GetActorLabel().StartsWith(Id);
	}

	// ------------------------------------------------------------------ meshes and materials

	inline TArray<UMaterialInterface*> AssetMaterials(const UStaticMesh* M)
	{
		TArray<UMaterialInterface*> Out;
		for (const FStaticMaterial& S : M->GetStaticMaterials()) { Out.Add(S.MaterialInterface); }
		return Out;
	}

	inline FString ScriptsDir() { return FPaths::Combine(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()), TEXT("Scripts")); }
}
