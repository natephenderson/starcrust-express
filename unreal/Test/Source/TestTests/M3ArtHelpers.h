// T-118 (code task T-119): shared helpers and the CONTRACT for the M3 ART IMPORT (the T-107 / T-117 meshes in the game, cel shading, vehicle outlines).
// Sources: work/T-107/handoff.md, work/T-117/handoff.md (mesh list, sizes, pivots, scale notes), art/style/style_guide.md, design/design_doc.md Art Direction
// (outlines on vehicles and characters only, never the environment; flat colour bands).
// Written before the code exists: M3ArtTests.cpp does not compile until the Programmer adds the ONE new C++ function below. Everything else is read from existing API and from the assets.
// Names are QA's: match them, or tell QA in a task note (never weaken a check). Every test is headless and static / data driven. NO pixel tests.
//
// ===================================================== NEW C++ API (module Test)
//   FVector AEnforcerShip::GetBeamOriginWorld() const;   // where the tractor beam starts, in world space: the dish (a Cruiser) -- from a dish component, a mesh socket, or the dish offset (0, 10.9, 0) m in the
//                                                        // mesh's own units (T-117: the dish moved to the NOSE; it was (0, 7.0, -2.5)) transformed by the mesh component. The beam mesh's near end is drawn from it.
//                                                        // A Patrol has no dish: it returns the actor location (not tested).
//
// ===================================================== ASSETS (static)
//   tools/unreal/import_art.py (repo root; the Director commits tools/): imports EVERY art/export/*.fbx to /Game/Art/M3/<fbx base name>, RE-RUNNABLE (the source contains "replace_existing"; it names "/Game/Art/M3"),
//        and assigns a material instance to every mesh slot. The 24 meshes (all of art/export today):
//        Crust Bucket SM_CrustBucket_Hull/_Dome/_Topper, SM_Pip_Seated; SM_Civilian; SM_Cargo_Hull/_Pod/_PodLid and the debris SM_Cargo_Crate/_Duck/_Gnome/_Rug; SM_StarCruiser; SM_Enforcer_Patrol/_Cruiser;
//        SM_BoostGate; SM_Scrap_Plate/_Nut/_Gear; tunnel kit SM_Tunnel_Rib/_RibMajor/_Rail/_Deck/_LaneMarking.
//        The test lists art/export at run time, so a mesh added there later is covered too. The pawn's four meshes MOVE from /Game/Art/CrustBucket to /Game/Art/M3 (T-117 re-exported them): the pawn must use the M3 ones.
//        (Test.ShipArt.* was written for the old folder; QA changed its folder constant to /Game/Art/M3 as part of this task: same checks, new path.)
//   Sizes stay 1 unit = 1 m: a mesh's bounds are the ones in the artist's handoffs (generous tolerances, see the test).
//   Every material slot of every mesh holds a /Game material (no engine default, no empty slot). SM_StarCruiser has a slot named "M_Star_Beacon".
//   TOON MASTER: a lit-by-bands (cel) master material. EXISTING ones are reused: /Game/Art/CrustBucket/Materials/M_Cel (opaque) and M_Cel_Glass (translucent). New ones may be added under /Game/Art/ (any
//        material whose asset name starts with "M_Toon" or "M_Cel" is a toon master; QA does not pin the name). KEEP the parameter names of M_Cel on the opaque master: vector "BaseColor", vector
//        "EmissiveColor", scalar "EmissiveStrength" (the beacon check reads them).
//   Toon use: every material slot of the vehicle meshes (the Crust Bucket three, Pip, civilian, cargo hull / pod / lid, star cruiser, both Enforcers) has a BASE material that is a toon master (instances of it
//        are what is expected), and at least one slot of each of those meshes uses an OPAQUE toon master (not only glass). The same holds for the materials the actors really carry at run time (MIDs included).
//   OUTLINE: a post-process material (MaterialDomain PostProcess) that contains a UMaterialExpressionSceneTexture reading PPI_CustomDepth or PPI_CustomStencil (it may feed a Custom HLSL node, like M_PP_Outline does
//        today; HLSL-only SceneTextureLookup without the node is NOT accepted: the test cannot see into the code). The existing depth-only /Game/Art/CrustBucket/Materials/M_PP_Outline may be changed in place or a
//        new one made, e.g. /Game/Art/M3/M_PP_Outline. It is in an enabled, unbound APostProcessVolume (blendable weight > 0) of EACH tunnel map: /Game/Maps/T2_TunnelGreybox,
//        /Game/Maps/M3_SauceNebulaBypass, /Game/Maps/M3_PepperoniRingsLoop.
//   Project: r.CustomDepth (DefaultEngine.ini, Renderer settings Custom Depth-Stencil Pass) is 2 = Enabled with Stencil.
//
// ===================================================== ACTORS (the greybox shapes are replaced; every collision component and size stays)
//   All mesh components of these actors keep NoCollision as before; the actor's collision sphere (ACrustBucketPawn root, ATrafficObject::GetCollisionRadius, ABoostGate::RadiusCm) is UNCHANGED:
//   pawn 160, civilian 350, cargo 700, star cruiser 1900, Patrol 450 / Cruiser 950 (AEnforcerShip::PatrolRadiusCm / CruiserRadiusCm), gate 900. The Enforcer actor scale stays 1.7 (the meshes are authored pre-scale).
//   Pawn:      SaucerMesh = SM_CrustBucket_Hull, DomeMesh = _Dome, TopperMesh = _Topper, PilotMesh = SM_Pip_Seated (all from /Game/Art/M3).
//   Civilian:  a component with SM_Civilian.   Cargo: SM_Cargo_Hull + SM_Cargo_Pod + SM_Cargo_PodLid (pod and lid share the hull's origin: same world location as the hull component).
//   StarCruiser: SM_StarCruiser; its M_Star_Beacon slot is EMISSIVE: the material in that slot has scalar EmissiveStrength >= 1 and a non-black EmissiveColor (the hull's other slots are not all emissive).
//   Enforcers: Patrol SM_Enforcer_Patrol, Cruiser SM_Enforcer_Cruiser.
//   VISIBLE mesh components of civilians, cargo, star cruisers, Enforcers, boost gates and scrap use NO /Engine/BasicShapes mesh (the Enforcer beam cylinder is hidden until a beam shows; it is exempt while hidden).
//   Gate:      a component with SM_BoostGate (largest side 2 x RadiusCm .. 2.7 x RadiusCm: the ring is scaled by RadiusCm / 900). The old 12 cube segments are not visible on a ABoostGate.
//   Scrap:     every AScrapChunk shows SM_Scrap_Plate, _Nut or _Gear; a spill of 20 chunks shows at least 2 of the 3 kinds.
//   Cargo burst (ApplyLaserHit until destroyed): the hull, pod and lid components are hidden; a visible component for each debris mesh SM_Cargo_Crate / _Duck / _Gnome / _Rug exists (they spawn at the burst).
//        Before the burst the pod and lid are visible and no debris mesh is visible.
//   Cruiser beam: GetBeamOriginWorld() is the dish: about 10.9 m x 1.7 = 1853 cm (+-8 percent) from the SM_Enforcer_Cruiser component's location, NOT the old dish (743 cm). While the beam is on, the beam
//        cylinder's NEAR end (its end closer to the Cruiser) is within 80 cm of it.
//   Tunnel kit: each ATunnelTrack (all 3 maps, and a track built in a test world) has components that show SM_Tunnel_Rib, SM_Tunnel_RibMajor, SM_Tunnel_Rail, SM_Tunnel_Deck and SM_Tunnel_LaneMarking, each with at
//        least one instance (an ISM / HISM component counts its instances, a plain static mesh component counts 1). The rib instances are scaled by R / 6000 (the kit is built at a 60 m radius): the largest
//        instance side of SM_Tunnel_Rib is 2 R .. 2.5 R. The glass shell (UDynamicMeshComponent) stays.
//   Custom depth (outline mask): RenderCustomDepth is true, with a stencil value >= 1, on the pawn's hull, dome, topper and Pip, and on every visible M3 mesh component of the civilian, cargo, star cruiser and
//        both Enforcers. It is FALSE on every primitive component of an ATunnelTrack (tunnel kit, shell, deck, markings: never the environment).
//        Not tested either way (QA decisions): the boost gate, scrap, asteroids and the burst debris.
//   Garage / menu ship preview: there is none today (the Garage is a widget). If one is ever added it uses the M3 hull: no source file in Source/Test names /Game/Art/CrustBucket/SM_ and the title map holds no mesh from that folder.
//
// NOT AUTOMATED (Director to playtest): how the outline looks (thickness, colour, whether the dome glass and Pip read), the band feel, whether the beacon flashes, how the burst reads, how the tunnel kit reads at speed.

#pragma once

#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Engine/PostProcessVolume.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialExpressionSceneTexture.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "EngineUtils.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "EnforcerShip.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"

#define M3ART_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M3ART_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M3ART_FLAGS)

namespace M3Art
{
	inline const TCHAR* MeshDir() { return TEXT("/Game/Art/M3"); }
	inline FString MeshPath(const FString& Name) { return FString::Printf(TEXT("%s/%s.%s"), MeshDir(), *Name, *Name); }
	inline UStaticMesh* LoadMesh(const FString& Name) { return LoadObject<UStaticMesh>(nullptr, *MeshPath(Name), nullptr, LOAD_Quiet | LOAD_NoWarn); }

	inline FString RepoRoot()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
		for (int32 i = 0; i < 8; ++i)
		{
			if (IFileManager::Get().FileExists(*FPaths::Combine(Dir, TEXT("game.json")))) { return Dir; }
			Dir.RemoveFromEnd(TEXT("/"));
			Dir = FPaths::GetPath(Dir);
		}
		return FString();
	}

	/** Base names of every FBX in art/export. */
	inline TArray<FString> ExportedMeshNames()
	{
		TArray<FString> Files, Out;
		IFileManager::Get().FindFiles(Files, *(FPaths::Combine(RepoRoot(), TEXT("art/export")) / TEXT("*.fbx")), true, false);
		for (const FString& F : Files) { Out.Add(FPaths::GetBaseFilename(F)); }
		return Out;
	}

	/** The 24 meshes the T-107 / T-117 handoffs list. */
	inline const TArray<FString>& PinnedMeshNames()
	{
		static const TArray<FString> N = {
			TEXT("SM_CrustBucket_Hull"), TEXT("SM_CrustBucket_Dome"), TEXT("SM_CrustBucket_Topper"), TEXT("SM_Pip_Seated"),
			TEXT("SM_Civilian"), TEXT("SM_Cargo_Hull"), TEXT("SM_Cargo_Pod"), TEXT("SM_Cargo_PodLid"),
			TEXT("SM_Cargo_Crate"), TEXT("SM_Cargo_Duck"), TEXT("SM_Cargo_Gnome"), TEXT("SM_Cargo_Rug"),
			TEXT("SM_StarCruiser"), TEXT("SM_Enforcer_Patrol"), TEXT("SM_Enforcer_Cruiser"), TEXT("SM_BoostGate"),
			TEXT("SM_Scrap_Plate"), TEXT("SM_Scrap_Nut"), TEXT("SM_Scrap_Gear"),
			TEXT("SM_Tunnel_Rib"), TEXT("SM_Tunnel_RibMajor"), TEXT("SM_Tunnel_Rail"), TEXT("SM_Tunnel_Deck"), TEXT("SM_Tunnel_LaneMarking") };
		return N;
	}

	/** The meshes that must carry the toon look. */
	inline const TArray<FString>& VehicleMeshNames()
	{
		static const TArray<FString> N = {
			TEXT("SM_CrustBucket_Hull"), TEXT("SM_CrustBucket_Dome"), TEXT("SM_CrustBucket_Topper"), TEXT("SM_Pip_Seated"),
			TEXT("SM_Civilian"), TEXT("SM_Cargo_Hull"), TEXT("SM_Cargo_Pod"), TEXT("SM_Cargo_PodLid"),
			TEXT("SM_StarCruiser"), TEXT("SM_Enforcer_Patrol"), TEXT("SM_Enforcer_Cruiser") };
		return N;
	}

	inline const TArray<const TCHAR*>& TunnelMaps()
	{
		static const TArray<const TCHAR*> M = { TEXT("/Game/Maps/T2_TunnelGreybox"), TEXT("/Game/Maps/M3_SauceNebulaBypass"), TEXT("/Game/Maps/M3_PepperoniRingsLoop") };
		return M;
	}

	inline FString MeshName(const UStaticMeshComponent* C) { return (C && C->GetStaticMesh()) ? C->GetStaticMesh()->GetName() : FString(); }
	inline bool IsM3Mesh(const UStaticMeshComponent* C) { return C && C->GetStaticMesh() && C->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Art/M3/")); }

	inline TArray<UStaticMeshComponent*> MeshComps(const AActor* A)
	{
		TArray<UStaticMeshComponent*> Out;
		if (A) { A->GetComponents<UStaticMeshComponent>(Out); }
		return Out;
	}

	/** First component showing the named mesh (null when none). */
	inline UStaticMeshComponent* FindComp(const AActor* A, const TCHAR* Mesh)
	{
		for (UStaticMeshComponent* C : MeshComps(A)) { if (MeshName(C) == Mesh) { return C; } }
		return nullptr;
	}

	inline bool HasVisible(const AActor* A, const TCHAR* Mesh)
	{
		for (UStaticMeshComponent* C : MeshComps(A)) { if (MeshName(C) == Mesh && C->IsVisible()) { return true; } }
		return false;
	}

	/** Largest full side of a mesh asset in cm, and the three sides sorted descending. */
	inline FVector SortedSizeCm(const UStaticMesh* M)
	{
		const FVector S = M->GetBounds().BoxExtent * 2.0;
		double A[3] = { FMath::Abs(S.X), FMath::Abs(S.Y), FMath::Abs(S.Z) };
		Algo::Sort(A, TGreater<double>());
		return FVector(A[0], A[1], A[2]);
	}

	// ------------------------------------------------------------------ materials

	/** A toon master by name: the existing M_Cel family or a new M_Toon* under /Game/Art/. */
	inline bool IsToonBase(const UMaterial* Base)
	{
		if (!Base) { return false; }
		const FString Path = Base->GetPathName();
		const FString Name = Base->GetName();
		return Path.StartsWith(TEXT("/Game/Art/")) && (Name.StartsWith(TEXT("M_Toon")) || Name.StartsWith(TEXT("M_Cel")));
	}
	inline bool IsTranslucentToon(const UMaterial* Base) { return Base && Base->GetBlendMode() == BLEND_Translucent; }

	/** Checks that every slot material of a component is a toon family member; returns true when at least one is an OPAQUE toon master. */
	inline bool CheckToonSlots(FAutomationTestBase& T, const FString& Label, const TArray<UMaterialInterface*>& Mats)
	{
		bool bOpaque = false;
		int32 i = 0;
		for (UMaterialInterface* M : Mats)
		{
			const UMaterial* Base = M ? M->GetBaseMaterial() : nullptr;
			if (T.TestTrue(FString::Printf(TEXT("%s slot %d has a material"), *Label, i), M != nullptr))
			{
				T.TestTrue(FString::Printf(TEXT("%s slot %d (%s) is a toon master or an instance of one (base %s)"), *Label, i, *M->GetName(), Base ? *Base->GetPathName() : TEXT("none")), IsToonBase(Base));
				if (IsToonBase(Base) && !IsTranslucentToon(Base)) { bOpaque = true; }
			}
			++i;
		}
		return bOpaque;
	}

	inline TArray<UMaterialInterface*> CompMaterials(UStaticMeshComponent* C)
	{
		TArray<UMaterialInterface*> Out;
		const int32 N = C->GetNumMaterials();
		for (int32 i = 0; i < N; ++i) { Out.Add(C->GetMaterial(i)); }
		return Out;
	}

	/** A post-process material that reads custom depth or custom stencil through a SceneTexture node. */
	inline bool ReadsCustomDepthOrStencil(const UMaterial* M, bool* bOutStencil = nullptr)
	{
		if (bOutStencil) { *bOutStencil = false; }
		if (!M || M->MaterialDomain != MD_PostProcess) { return false; }
		bool bAny = false;
		for (const UMaterialExpression* E : M->GetExpressions())
		{
			if (const UMaterialExpressionSceneTexture* S = Cast<UMaterialExpressionSceneTexture>(E))
			{
				if (S->SceneTextureId == PPI_CustomDepth) { bAny = true; }
				if (S->SceneTextureId == PPI_CustomStencil) { bAny = true; if (bOutStencil) { *bOutStencil = true; } }
			}
		}
		return bAny;
	}

	// ------------------------------------------------------------------ worlds

	inline UWorld* LoadMapWorld(FAutomationTestBase& T, const TCHAR* MapPath)
	{
		if (!T.TestTrue(FString::Printf(TEXT("Map %s exists"), MapPath), FPackageName::DoesPackageExist(MapPath))) { return nullptr; }
		if (!T.TestTrue(TEXT("Map loads"), FEditorFileUtils::LoadMap(MapPath, false, false))) { return nullptr; }
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		T.TestNotNull(TEXT("Editor world"), World);
		return World;
	}

	inline ATunnelTrack* FirstTrack(UWorld* World)
	{
		for (TActorIterator<ATunnelTrack> It(World); It; ++It) { return *It; }
		return nullptr;
	}

	/** A straight tunnel (along +X) of the given radius in a transient game world. */
	inline ATunnelTrack* StraightTrack(FQaTestWorld& W, float Radius = 6000.f, float Length = 120000.f)
	{
		ATunnelTrack* T = W.Spawn<ATunnelTrack>();
		if (!T) { return nullptr; }
		TArray<FVector> P;
		for (int32 i = 0; i <= 40; ++i) { P.Add(FVector(Length * i / 40.f, 0.f, 0.f)); }
		T->BuildFromPoints(P, Radius);
		return T;
	}

	/** A traffic object of that type on the centre lane, 200 m in, standing still. */
	inline ATrafficObject* SpawnTraffic(FQaTestWorld& W, ATunnelTrack* T, ETrafficType Type)
	{
		ATrafficObject* O = W.Spawn<ATrafficObject>();
		if (O) { O->InitOnTrack(T, Type, ETunnelLane::Centre, 20000.f, 0.f); }
		return O;
	}

	/** Instances a component shows: ISM / HISM count their instances, a plain component counts 1. */
	inline int32 InstanceCountOf(const UStaticMeshComponent* C)
	{
		if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C)) { return I->GetInstanceCount(); }
		return 1;
	}

	/** Components of a track (any static mesh component, instanced or not) that show the mesh and have at least one instance. */
	inline int32 KitInstances(const ATunnelTrack* T, const TCHAR* Mesh)
	{
		int32 N = 0;
		for (UStaticMeshComponent* C : MeshComps(T)) { if (MeshName(C) == Mesh) { N += InstanceCountOf(C); } }
		return N;
	}
}
