// T-118 (code task T-119): the M3 art import: meshes under /Game/Art/M3, the actors using them, toon materials, the outline, custom depth. Contract: M3ArtHelpers.h.
// Test names: Test.M3Art.<Area>.<Behaviour>. Static / data driven; no pixels.

#include "M3ArtHelpers.h"
#include "EnforcerTestHelpers.h"
#include "ScrapChunk.h"
#include "BoostGate.h"
#include "Components/SphereComponent.h"
#include "Misc/FileHelper.h"

using namespace M3Art;

namespace
{
	/** Component's world-space largest side of its mesh (asset bounds x component world scale). */
	double WorldLargestSide(const UStaticMeshComponent* C)
	{
		const FVector Sz = SortedSizeCm(C->GetStaticMesh());
		return Sz.X * C->GetComponentTransform().GetScale3D().GetAbsMax();
	}

	void CheckCustomDepth(FAutomationTestBase& T, const FString& Label, const UPrimitiveComponent* C)
	{
		if (!T.TestNotNull(*FString::Printf(TEXT("%s component exists"), *Label), C)) { return; }
		T.TestTrue(*FString::Printf(TEXT("%s renders custom depth"), *Label), C->bRenderCustomDepth);
		T.TestTrue(*FString::Printf(TEXT("%s has a stencil value >= 1 (%d)"), *Label, C->CustomDepthStencilValue), C->CustomDepthStencilValue >= 1);
	}

	/** Every visible M3 mesh component of the actor renders custom depth; every visible mesh uses a toon material; no visible engine shape. */
	void CheckVehicleActor(FAutomationTestBase& T, const FString& Label, AActor* A)
	{
		int32 M3Parts = 0;
		bool bOpaque = false;
		for (UStaticMeshComponent* C : MeshComps(A))
		{
			if (!C->IsVisible() || !C->GetStaticMesh()) { continue; }
			const FString Path = C->GetStaticMesh()->GetPathName();
			T.TestFalse(*FString::Printf(TEXT("%s: visible component %s is not an engine greybox shape"), *Label, *Path), Path.StartsWith(TEXT("/Engine/BasicShapes")));
			if (!IsM3Mesh(C)) { continue; }
			++M3Parts;
			CheckCustomDepth(T, FString::Printf(TEXT("%s / %s"), *Label, *C->GetStaticMesh()->GetName()), C);
			bOpaque = CheckToonSlots(T, FString::Printf(TEXT("%s / %s"), *Label, *C->GetStaticMesh()->GetName()), CompMaterials(C)) || bOpaque;
		}
		T.TestTrue(*FString::Printf(TEXT("%s shows at least one /Game/Art/M3 mesh"), *Label), M3Parts > 0);
		T.TestTrue(*FString::Printf(TEXT("%s has an opaque toon material somewhere"), *Label), bOpaque);
	}

	void CheckNoCollisionComps(FAutomationTestBase& T, const FString& Label, AActor* A)
	{
		for (UStaticMeshComponent* C : MeshComps(A))
		{
			if (IsM3Mesh(C)) { T.TestEqual(*FString::Printf(TEXT("%s / %s keeps NoCollision"), *Label, *MeshName(C)), C->GetCollisionEnabled(), ECollisionEnabled::NoCollision); }
		}
	}

	/** An unbound, enabled volume carrying a material that passes the outline check. Returns that material. */
	const UMaterial* OutlineOfVolumes(UWorld* World, bool* bOutStencil)
	{
		for (TActorIterator<APostProcessVolume> It(World); It; ++It)
		{
			const APostProcessVolume* V = *It;
			if (!V->bEnabled || !V->bUnbound || V->BlendWeight <= 0.f) { continue; }
			for (const FWeightedBlendable& B : V->Settings.WeightedBlendables.Array)
			{
				UMaterialInterface* MI = Cast<UMaterialInterface>(B.Object);
				if (MI && B.Weight > 0.f && ReadsCustomDepthOrStencil(MI->GetBaseMaterial(), bOutStencil)) { return MI->GetBaseMaterial(); }
			}
		}
		return nullptr;
	}
}

// ================================================================ assets

M3ART_TEST(FArtAssetsExported, "Test.M3Art.Assets.TheExportFolderHoldsAllTwentyFourMeshes")
bool FArtAssetsExported::RunTest(const FString&)
{
	const TArray<FString> Names = ExportedMeshNames();
	TestTrue(*FString::Printf(TEXT("art/export holds at least 24 FBX files (%d, repo root %s)"), Names.Num(), *RepoRoot()), Names.Num() >= 24);
	TestEqual(TEXT("The pinned list has 24 names"), PinnedMeshNames().Num(), 24);
	for (const FString& N : PinnedMeshNames()) { TestTrue(*FString::Printf(TEXT("art/export/%s.fbx exists"), *N), Names.Contains(N)); }
	return true;
}

M3ART_TEST(FArtAssetsImported, "Test.M3Art.Assets.EveryExportedMeshIsImportedUnderGameArtM3")
bool FArtAssetsImported::RunTest(const FString&)
{
	TSet<FString> All(ExportedMeshNames());
	for (const FString& N : PinnedMeshNames()) { All.Add(N); }
	for (const FString& N : All)
	{
		TestTrue(*FString::Printf(TEXT("%s exists"), *MeshPath(N)), FPackageName::DoesPackageExist(FString(MeshDir()) / N));
		TestNotNull(*FString::Printf(TEXT("%s loads as a static mesh"), *MeshPath(N)), LoadMesh(N));
	}
	return true;
}

M3ART_TEST(FArtAssetsMaterials, "Test.M3Art.Assets.EveryMeshSlotHoldsAGameMaterial")
bool FArtAssetsMaterials::RunTest(const FString&)
{
	for (const FString& N : PinnedMeshNames())
	{
		UStaticMesh* M = LoadMesh(N);
		if (!M) { AddError(FString::Printf(TEXT("%s missing"), *N)); continue; }
		const TArray<FStaticMaterial>& Slots = M->GetStaticMaterials();
		TestTrue(*FString::Printf(TEXT("%s has material slots"), *N), Slots.Num() > 0);
		for (const FStaticMaterial& S : Slots)
		{
			const FString Mat = S.MaterialInterface ? S.MaterialInterface->GetPathName() : FString(TEXT("none"));
			TestTrue(*FString::Printf(TEXT("%s slot %s holds a /Game material (%s)"), *N, *S.MaterialSlotName.ToString(), *Mat), Mat.StartsWith(TEXT("/Game/")));
		}
	}
	return true;
}

M3ART_TEST(FArtAssetsSizes, "Test.M3Art.Assets.ImportedSizesKeepOneUnitOneMetre")
bool FArtAssetsSizes::RunTest(const FString&)
{
	struct FRow { const TCHAR* Name; double MinLargestCm, MaxLargestCm; };
	// Largest side of each mesh in cm (handoff numbers, generous: the T-117 restyle moved some by a few percent).
	static const FRow Rows[] = {
		{ TEXT("SM_CrustBucket_Hull"), 256, 420 },
		{ TEXT("SM_Civilian"), 560, 800 },
		{ TEXT("SM_Cargo_Hull"), 1150, 1600 },
		{ TEXT("SM_StarCruiser"), 3100, 4300 },
		{ TEXT("SM_Enforcer_Patrol"), 700, 1000 },
		{ TEXT("SM_Enforcer_Cruiser"), 1950, 2700 },
		{ TEXT("SM_BoostGate"), 1750, 2500 },
		{ TEXT("SM_Scrap_Plate"), 50, 170 },
		{ TEXT("SM_Scrap_Nut"), 50, 170 },
		{ TEXT("SM_Scrap_Gear"), 50, 170 },
		{ TEXT("SM_Tunnel_Rib"), 11800, 15000 },
		{ TEXT("SM_Tunnel_RibMajor"), 11800, 15500 },
		{ TEXT("SM_Tunnel_Rail"), 2500, 3600 },
	};
	for (const FRow& R : Rows)
	{
		UStaticMesh* M = LoadMesh(R.Name);
		if (!TestNotNull(*FString::Printf(TEXT("%s loads"), R.Name), M)) { continue; }
		const double L = SortedSizeCm(M).X;
		TestTrue(*FString::Printf(TEXT("%s largest side %.0f cm within %.0f..%.0f"), R.Name, L, R.MinLargestCm, R.MaxLargestCm), L >= R.MinLargestCm && L <= R.MaxLargestCm);
	}
	return true;
}

M3ART_TEST(FArtAssetsBeaconSlot, "Test.M3Art.Assets.TheStarCruiserHasABeaconMaterialSlot")
bool FArtAssetsBeaconSlot::RunTest(const FString&)
{
	UStaticMesh* M = LoadMesh(TEXT("SM_StarCruiser"));
	if (!TestNotNull(TEXT("SM_StarCruiser loads"), M)) { return false; }
	TestTrue(TEXT("It has a slot named M_Star_Beacon"), M->GetMaterialIndex(FName(TEXT("M_Star_Beacon"))) != INDEX_NONE);
	return true;
}

M3ART_TEST(FArtAssetsScript, "Test.M3Art.Assets.TheImportScriptExistsAndIsRerunnable")
bool FArtAssetsScript::RunTest(const FString&)
{
	const FString Path = FPaths::Combine(RepoRoot(), TEXT("tools/unreal/import_art.py"));
	if (!TestTrue(*FString::Printf(TEXT("%s exists"), *Path), IFileManager::Get().FileExists(*Path))) { return false; }
	FString Src;
	FFileHelper::LoadFileToString(Src, *Path);
	TestTrue(TEXT("It replaces existing assets (replace_existing), so a second run needs no clean project"), Src.Contains(TEXT("replace_existing")));
	TestTrue(TEXT("It imports to /Game/Art/M3"), Src.Contains(TEXT("/Game/Art/M3")));
	TestTrue(TEXT("It reads art/export"), Src.Contains(TEXT("export")));
	return true;
}

// ================================================================ toon and outline materials

M3ART_TEST(FArtToonMaster, "Test.M3Art.Toon.AToonMasterMaterialExistsWithTheCelParameters")
bool FArtToonMaster::RunTest(const FString&)
{
	const TCHAR* Candidates[] = { TEXT("/Game/Art/M3/M_Toon.M_Toon"), TEXT("/Game/Art/CrustBucket/Materials/M_Cel.M_Cel") };
	UMaterial* Found = nullptr;
	for (const TCHAR* P : Candidates)
	{
		UMaterial* M = LoadObject<UMaterial>(nullptr, P, nullptr, LOAD_Quiet | LOAD_NoWarn);
		if (M && IsToonBase(M) && !IsTranslucentToon(M)) { Found = M; break; }
	}
	if (!TestNotNull(TEXT("An opaque toon master exists (/Game/Art/M3/M_Toon or the existing M_Cel)"), Found)) { return false; }
	FLinearColor V; float S;
	TestTrue(TEXT("It has the vector parameter BaseColor"), Found->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor")), V));
	TestTrue(TEXT("It has the vector parameter EmissiveColor"), Found->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveColor")), V));
	TestTrue(TEXT("It has the scalar parameter EmissiveStrength"), Found->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveStrength")), S));
	return true;
}

M3ART_TEST(FArtToonMeshes, "Test.M3Art.Toon.EveryVehicleMeshSlotUsesAToonMasterOrAnInstanceOfOne")
bool FArtToonMeshes::RunTest(const FString&)
{
	for (const FString& N : VehicleMeshNames())
	{
		UStaticMesh* M = LoadMesh(N);
		if (!TestNotNull(*FString::Printf(TEXT("%s loads"), *N), M)) { continue; }
		TArray<UMaterialInterface*> Mats;
		for (const FStaticMaterial& S : M->GetStaticMaterials()) { Mats.Add(S.MaterialInterface); }
		const bool bOpaque = CheckToonSlots(*this, N, Mats);
		TestTrue(*FString::Printf(TEXT("%s has an opaque toon slot"), *N), bOpaque);
	}
	return true;
}

M3ART_TEST(FArtOutlineSettings, "Test.M3Art.Outline.CustomDepthIsEnabledInTheProject")
bool FArtOutlineSettings::RunTest(const FString&)
{
	const IConsoleVariable* CV = IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepth"));
	if (!TestNotNull(TEXT("r.CustomDepth exists"), CV)) { return false; }
	const int32 V = CV->GetInt();
	TestTrue(*FString::Printf(TEXT("Custom depth is not disabled (r.CustomDepth %d)"), V), V != 0);
	TestEqual(TEXT("Custom depth is 'Enabled with Stencil' (r.CustomDepth 2)"), V, 2);
	return true;
}

// One test per tunnel map: the same checks, a different level.
#define M3ART_MAP_TESTS(Id, MapPath) \
M3ART_TEST(FArtOutline##Id, "Test.M3Art.Outline." #Id ".TheMapHasAnUnboundVolumeWithTheCustomDepthOutline") \
bool FArtOutline##Id::RunTest(const FString&) \
{ \
	UWorld* World = LoadMapWorld(*this, MapPath); \
	if (!World) { return false; } \
	bool bStencil = false; \
	const UMaterial* Outline = OutlineOfVolumes(World, &bStencil); \
	TestNotNull(TEXT("An enabled unbound post-process volume carries a post-process material reading custom depth or stencil"), Outline); \
	return true; \
} \
M3ART_TEST(FArtKit##Id, "Test.M3Art.Tunnel." #Id ".TheKitMeshesAreOnTheTrackAndTheEnvironmentDoesNotRenderCustomDepth") \
bool FArtKit##Id::RunTest(const FString&) \
{ \
	UWorld* World = nullptr; \
	World = LoadMapWorld(*this, MapPath); \
	if (!World) { return false; } \
	ATunnelTrack* T = FirstTrack(World); \
	if (!TestNotNull(TEXT("The map has a tunnel track"), T)) { return false; } \
	for (const TCHAR* Mesh : { TEXT("SM_Tunnel_Rib"), TEXT("SM_Tunnel_RibMajor"), TEXT("SM_Tunnel_Rail"), TEXT("SM_Tunnel_Deck"), TEXT("SM_Tunnel_LaneMarking") }) \
	{ \
		TestTrue(*FString::Printf(TEXT("The track shows %s (%d instances)"), Mesh, KitInstances(T, Mesh)), KitInstances(T, Mesh) > 0); \
	} \
	TArray<UPrimitiveComponent*> Prims; \
	T->GetComponents<UPrimitiveComponent>(Prims); \
	TestTrue(TEXT("The track has primitive components"), Prims.Num() > 0); \
	for (UPrimitiveComponent* P : Prims) { TestFalse(*FString::Printf(TEXT("%s does not render custom depth (the environment gets no outline)"), *P->GetName()), P->bRenderCustomDepth); } \
	/* the kit is scaled to the tube: R / 6000 */ \
	for (UStaticMeshComponent* C : MeshComps(T)) \
	{ \
		UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C); \
		if (!I || MeshName(C) != TEXT("SM_Tunnel_Rib") || I->GetInstanceCount() == 0) { continue; } \
		FTransform X; \
		const int32 Idx = I->GetInstanceCount() / 2; \
		I->GetInstanceTransform(Idx, X, true); \
		const float R = T->GetRadiusAt(T->GetClosestDistanceAlongTunnel(X.GetLocation())); \
		const double Side = SortedSizeCm(C->GetStaticMesh()).X * X.GetScale3D().GetAbsMax(); \
		TestTrue(*FString::Printf(TEXT("A rib instance is %.0f cm across in a tube of radius %.0f (2R..2.5R)"), Side, R), Side >= 2.0 * R * 0.98 && Side <= 2.5 * R); \
	} \
	return true; \
}

M3ART_MAP_TESTS(T2, TEXT("/Game/Maps/T2_TunnelGreybox"))
M3ART_MAP_TESTS(Sauce, TEXT("/Game/Maps/M3_SauceNebulaBypass"))
M3ART_MAP_TESTS(Rings, TEXT("/Game/Maps/M3_PepperoniRingsLoop"))

M3ART_TEST(FArtOutlineMaterial, "Test.M3Art.Outline.TheOutlineMaterialIsAPostProcessMaterialDrivenByCustomDepthOrStencil")
bool FArtOutlineMaterial::RunTest(const FString&)
{
	// The material in the tunnel maps' volumes is checked per map; this one checks the asset candidates (a new M3 one or the reworked M_PP_Outline).
	const TCHAR* Candidates[] = { TEXT("/Game/Art/M3/M_PP_Outline.M_PP_Outline"), TEXT("/Game/Art/CrustBucket/Materials/M_PP_Outline.M_PP_Outline") };
	bool bAny = false;
	for (const TCHAR* P : Candidates)
	{
		bAny = bAny || ReadsCustomDepthOrStencil(LoadObject<UMaterial>(nullptr, P, nullptr, LOAD_Quiet | LOAD_NoWarn));
	}
	TestTrue(TEXT("An outline material (/Game/Art/M3/M_PP_Outline or the reworked CrustBucket/Materials/M_PP_Outline) is post-process and reads custom depth or stencil"), bAny);
	return true;
}

// ================================================================ pawn

M3ART_TEST(FArtPawn, "Test.M3Art.Pawn.HullDomeTopperAndPipUseTheM3MeshesWithToonAndCustomDepth")
bool FArtPawn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	struct FRow { const TCHAR* Label; UStaticMeshComponent* Comp; const TCHAR* Mesh; };
	const FRow Rows[] = { { TEXT("Hull"), P->SaucerMesh, TEXT("SM_CrustBucket_Hull") }, { TEXT("Dome"), P->DomeMesh, TEXT("SM_CrustBucket_Dome") },
		{ TEXT("Topper"), P->TopperMesh, TEXT("SM_CrustBucket_Topper") }, { TEXT("Pip"), P->PilotMesh, TEXT("SM_Pip_Seated") } };
	bool bOpaque = false;
	for (const FRow& R : Rows)
	{
		if (!TestNotNull(R.Label, R.Comp)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s mesh is %s"), R.Label, *MeshPath(R.Mesh)), R.Comp->GetStaticMesh() && R.Comp->GetStaticMesh()->GetPathName() == MeshPath(R.Mesh));
		CheckCustomDepth(*this, R.Label, R.Comp);
		bOpaque = CheckToonSlots(*this, R.Label, CompMaterials(R.Comp)) || bOpaque;
		TestEqual(*FString::Printf(TEXT("%s keeps NoCollision"), R.Label), R.Comp->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	}
	TestTrue(TEXT("An opaque toon material is in use"), bOpaque);
	USphereComponent* Sphere = Cast<USphereComponent>(P->GetRootComponent());
	if (TestNotNull(TEXT("The root is still the collision sphere"), Sphere)) { TestEqual(TEXT("Collision radius unchanged"), Sphere->GetUnscaledSphereRadius(), 160.f); }
	return true;
}

// ================================================================ traffic

M3ART_TEST(FArtCivilian, "Test.M3Art.Traffic.TheCivilianUsesTheNewMeshWithToonAndCustomDepth")
bool FArtCivilian::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StraightTrack(W);
	ATrafficObject* O = T ? SpawnTraffic(W, T, ETrafficType::Civilian) : nullptr;
	if (!TestNotNull(TEXT("Civilian"), O)) { return false; }
	TestTrue(TEXT("It shows SM_Civilian"), HasVisible(O, TEXT("SM_Civilian")));
	TestEqual(TEXT("Collision radius unchanged"), O->GetCollisionRadius(), 350.f);
	CheckVehicleActor(*this, TEXT("Civilian"), O);
	CheckNoCollisionComps(*this, TEXT("Civilian"), O);
	if (UStaticMeshComponent* C = FindComp(O, TEXT("SM_Civilian")))
	{
		const double L = WorldLargestSide(C);
		TestTrue(*FString::Printf(TEXT("The mesh fits the collision sphere (%.0f cm across, radius 350)"), L), L <= 2.0 * 350.0 * 1.3 && L >= 2.0 * 350.0 * 0.6);
	}
	return true;
}

M3ART_TEST(FArtCargo, "Test.M3Art.Traffic.TheCargoShipShowsHullPodAndLid")
bool FArtCargo::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StraightTrack(W);
	ATrafficObject* O = T ? SpawnTraffic(W, T, ETrafficType::Cargo) : nullptr;
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	for (const TCHAR* Mesh : { TEXT("SM_Cargo_Hull"), TEXT("SM_Cargo_Pod"), TEXT("SM_Cargo_PodLid") }) { TestTrue(*FString::Printf(TEXT("%s is visible"), Mesh), HasVisible(O, Mesh)); }
	for (const TCHAR* Mesh : { TEXT("SM_Cargo_Crate"), TEXT("SM_Cargo_Duck"), TEXT("SM_Cargo_Gnome"), TEXT("SM_Cargo_Rug") }) { TestFalse(*FString::Printf(TEXT("Debris %s is not visible before the burst"), Mesh), HasVisible(O, Mesh)); }
	TestEqual(TEXT("Collision radius unchanged"), O->GetCollisionRadius(), 700.f);
	UStaticMeshComponent* Hull = FindComp(O, TEXT("SM_Cargo_Hull"));
	UStaticMeshComponent* Pod = FindComp(O, TEXT("SM_Cargo_Pod"));
	UStaticMeshComponent* Lid = FindComp(O, TEXT("SM_Cargo_PodLid"));
	if (Hull && Pod && Lid)
	{
		TestTrue(TEXT("The pod shares the hull's origin"), Pod->GetComponentLocation().Equals(Hull->GetComponentLocation(), 1.0));
		TestTrue(TEXT("The lid shares the hull's origin (so it can fly off first)"), Lid->GetComponentLocation().Equals(Hull->GetComponentLocation(), 1.0));
	}
	CheckVehicleActor(*this, TEXT("Cargo"), O);
	CheckNoCollisionComps(*this, TEXT("Cargo"), O);
	return true;
}

M3ART_TEST(FArtCargoBurst, "Test.M3Art.Traffic.TheCargoBurstHidesPodAndLidAndSpawnsTheDebrisPieces")
bool FArtCargoBurst::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StraightTrack(W);
	ATrafficObject* O = T ? SpawnTraffic(W, T, ETrafficType::Cargo) : nullptr;
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	for (int32 i = 0; i < 12 && !O->IsDestroyed(); ++i) { O->ApplyLaserHit(); }
	if (!TestTrue(TEXT("It is destroyed (set up)"), O->IsDestroyed())) { return false; }
	for (const TCHAR* Mesh : { TEXT("SM_Cargo_Hull"), TEXT("SM_Cargo_Pod"), TEXT("SM_Cargo_PodLid") })
	{
		TestFalse(*FString::Printf(TEXT("%s is hidden by the burst"), Mesh), HasVisible(O, Mesh));
	}
	for (const TCHAR* Mesh : { TEXT("SM_Cargo_Crate"), TEXT("SM_Cargo_Duck"), TEXT("SM_Cargo_Gnome"), TEXT("SM_Cargo_Rug") })
	{
		TestTrue(*FString::Printf(TEXT("A debris piece %s flies out"), Mesh), HasVisible(O, Mesh));
	}
	return true;
}

M3ART_TEST(FArtStarCruiser, "Test.M3Art.Traffic.TheStarCruiserUsesTheNewMeshAndItsBeaconIsEmissive")
bool FArtStarCruiser::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StraightTrack(W);
	ATrafficObject* O = T ? SpawnTraffic(W, T, ETrafficType::StarCruiser) : nullptr;
	if (!TestNotNull(TEXT("Star cruiser"), O)) { return false; }
	TestEqual(TEXT("Collision radius unchanged"), O->GetCollisionRadius(), 1900.f);
	CheckVehicleActor(*this, TEXT("StarCruiser"), O);
	CheckNoCollisionComps(*this, TEXT("StarCruiser"), O);
	UStaticMeshComponent* C = FindComp(O, TEXT("SM_StarCruiser"));
	if (!TestNotNull(TEXT("It shows SM_StarCruiser"), C)) { return false; }
	const int32 Slot = C->GetMaterialIndex(FName(TEXT("M_Star_Beacon")));
	if (!TestTrue(TEXT("The M_Star_Beacon slot exists"), Slot != INDEX_NONE)) { return false; }
	UMaterialInterface* Beacon = C->GetMaterial(Slot);
	if (!TestNotNull(TEXT("The beacon slot has a material"), Beacon)) { return false; }
	float Strength = 0.f;
	FLinearColor Col = FLinearColor::Black;
	TestTrue(TEXT("The beacon material has EmissiveStrength"), Beacon->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveStrength")), Strength));
	TestTrue(TEXT("The beacon material has EmissiveColor"), Beacon->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveColor")), Col));
	TestTrue(*FString::Printf(TEXT("The beacon glows (strength %.2f >= 1)"), Strength), Strength >= 1.f);
	TestTrue(TEXT("The beacon emissive colour is not black"), Col.R + Col.G + Col.B > 0.05f);
	// The ship is not glowing all over: at least one other slot is dimmer.
	bool bDimmer = false;
	for (int32 i = 0; i < C->GetNumMaterials(); ++i)
	{
		float S = 0.f;
		UMaterialInterface* M = C->GetMaterial(i);
		if (i != Slot && M && M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveStrength")), S) && S < Strength) { bDimmer = true; }
	}
	TestTrue(TEXT("Some other slot glows less than the beacon"), bDimmer);
	return true;
}

// ================================================================ Enforcers

M3ART_TEST(FArtEnforcerPatrol, "Test.M3Art.Enforcer.ThePatrolUsesTheNewMeshAtScaleOnePointSeven")
bool FArtEnforcerPatrol::RunTest(const FString&)
{
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol);
	if (!TestNotNull(TEXT("Patrol"), E)) { return false; }
	TestTrue(TEXT("It shows SM_Enforcer_Patrol"), HasVisible(E, TEXT("SM_Enforcer_Patrol")));
	TestTrue(TEXT("Actor scale is still 1.7"), E->GetActorScale3D().Equals(FVector(1.7), 0.01));
	TestEqual(TEXT("Collision radius unchanged"), E->GetCollisionRadius(), AEnforcerShip::PatrolRadiusCm);
	TestEqual(TEXT("Collision radius is 450"), AEnforcerShip::PatrolRadiusCm, 450.f);
	CheckVehicleActor(*this, TEXT("Patrol"), E);
	CheckNoCollisionComps(*this, TEXT("Patrol"), E);
	return true;
}

M3ART_TEST(FArtEnforcerCruiser, "Test.M3Art.Enforcer.TheCruiserUsesTheNewMeshAtScaleOnePointSeven")
bool FArtEnforcerCruiser::RunTest(const FString&)
{
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser);
	if (!TestNotNull(TEXT("Cruiser"), E)) { return false; }
	TestTrue(TEXT("It shows SM_Enforcer_Cruiser"), HasVisible(E, TEXT("SM_Enforcer_Cruiser")));
	TestTrue(TEXT("Actor scale is still 1.7"), E->GetActorScale3D().Equals(FVector(1.7), 0.01));
	TestEqual(TEXT("Collision radius unchanged"), E->GetCollisionRadius(), 950.f);
	CheckVehicleActor(*this, TEXT("Cruiser"), E);
	CheckNoCollisionComps(*this, TEXT("Cruiser"), E);
	return true;
}

M3ART_TEST(FArtBeamOrigin, "Test.M3Art.Enforcer.TheCruiserBeamStartsAtTheDishOnTheNose")
bool FArtBeamOrigin::RunTest(const FString&)
{
	EnfTest::FEnfRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser);
	if (!TestNotNull(TEXT("Cruiser"), E)) { return false; }
	UStaticMeshComponent* Body = FindComp(E, TEXT("SM_Enforcer_Cruiser"));
	if (!TestNotNull(TEXT("The cruiser mesh"), Body)) { return false; }
	const FVector Origin = E->GetBeamOriginWorld();
	const double Dist = FVector::Dist(Origin, Body->GetComponentLocation());
	const double Expected = 10.9 * 100.0 * 1.7;
	TestTrue(*FString::Printf(TEXT("The beam origin is %.0f cm from the mesh origin (dish at 10.9 m x 1.7 = %.0f, +-8 percent; the old dish was 743)"), Dist, Expected), FMath::Abs(Dist - Expected) <= Expected * 0.08);

	E->SetTractorBeam(true);
	R.Run(0.1f);
	UStaticMeshComponent* Beam = nullptr;
	for (UStaticMeshComponent* C : MeshComps(E))
	{
		if (C->IsVisible() && C->GetStaticMesh() && C->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine/BasicShapes/Cylinder"))) { Beam = C; }
	}
	if (!TestNotNull(TEXT("The beam cylinder shows while the beam is on"), Beam)) { return false; }
	const FVector Axis = Beam->GetUpVector();
	const double HalfLen = 50.0 * Beam->GetComponentScale().Z;
	const FVector EndA = Beam->GetComponentLocation() + Axis * HalfLen;
	const FVector EndB = Beam->GetComponentLocation() - Axis * HalfLen;
	const FVector Near = FVector::Dist(EndA, E->GetActorLocation()) < FVector::Dist(EndB, E->GetActorLocation()) ? EndA : EndB;
	const FVector NowOrigin = E->GetBeamOriginWorld();
	TestTrue(*FString::Printf(TEXT("The beam's near end is %.0f cm from the origin (<= 80)"), FVector::Dist(Near, NowOrigin)), FVector::Dist(Near, NowOrigin) <= 80.0);
	return true;
}

// ================================================================ gate and scrap

M3ART_TEST(FArtGate, "Test.M3Art.Gate.TheBoostGateUsesTheNewRingAndKeepsItsSize")
bool FArtGate::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = StraightTrack(W);
	ABoostGate* G = W.Spawn<ABoostGate>();
	if (!TestNotNull(TEXT("Gate"), G) || !T) { return false; }
	G->InitOnTrack(T, ETunnelLane::Centre, 20000.f);
	TestEqual(TEXT("RadiusCm unchanged"), G->RadiusCm, 900.f);
	UStaticMeshComponent* C = FindComp(G, TEXT("SM_BoostGate"));
	if (!TestNotNull(TEXT("It shows SM_BoostGate"), C)) { return false; }
	TestTrue(TEXT("It is visible"), C->IsVisible());
	const double L = WorldLargestSide(C);
	TestTrue(*FString::Printf(TEXT("The ring is %.0f cm across for RadiusCm 900 (1800..2430)"), L), L >= 1800.0 * 0.97 && L <= 2430.0);
	for (UStaticMeshComponent* S : MeshComps(G))
	{
		if (S->IsVisible() && S->GetStaticMesh()) { TestFalse(*FString::Printf(TEXT("No visible greybox shape %s"), *S->GetStaticMesh()->GetPathName()), S->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine/BasicShapes"))); }
	}
	return true;
}

M3ART_TEST(FArtScrap, "Test.M3Art.Scrap.ChunksUseThePlateNutAndGearMeshes")
bool FArtScrap::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	for (int32 i = 0; i < 4; ++i) { AScrapChunk::Spill(W.World, FVector(1000.0 * i, 77.0 * i, 0.0), 25); }
	TSet<FString> Kinds;
	int32 N = 0;
	for (TActorIterator<AScrapChunk> It(W.World); It; ++It)
	{
		++N;
		UStaticMeshComponent* C = nullptr;
		for (UStaticMeshComponent* M : MeshComps(*It)) { if (M->IsVisible()) { C = M; } }
		if (!TestNotNull(TEXT("A chunk shows a mesh"), C)) { continue; }
		const FString Name = MeshName(C);
		TestTrue(*FString::Printf(TEXT("A chunk uses a scrap mesh (%s)"), *Name), IsM3Mesh(C) && (Name == TEXT("SM_Scrap_Plate") || Name == TEXT("SM_Scrap_Nut") || Name == TEXT("SM_Scrap_Gear")));
		TestEqual(TEXT("The chunk keeps NoCollision"), C->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		Kinds.Add(Name);
	}
	TestTrue(*FString::Printf(TEXT("20 chunks spilled (%d)"), N), N >= 20);
	TestTrue(*FString::Printf(TEXT("At least 2 of the 3 scrap kinds appear (%d)"), Kinds.Num()), Kinds.Num() >= 2);
	return true;
}

// ================================================================ the tunnel kit in a built track

M3ART_TEST(FArtKitBuilt, "Test.M3Art.Tunnel.ATrackBuiltInCodeShowsTheKitScaledToItsRadius")
bool FArtKitBuilt::RunTest(const FString&)
{
	for (const float Radius : { 6000.f, 3000.f })
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ATunnelTrack* T = StraightTrack(W, Radius);
		if (!TestNotNull(TEXT("Track"), T)) { return false; }
		for (const TCHAR* Mesh : { TEXT("SM_Tunnel_Rib"), TEXT("SM_Tunnel_RibMajor"), TEXT("SM_Tunnel_Rail"), TEXT("SM_Tunnel_Deck"), TEXT("SM_Tunnel_LaneMarking") })
		{
			TestTrue(*FString::Printf(TEXT("R=%.0f: the track shows %s (%d instances)"), Radius, Mesh, KitInstances(T, Mesh)), KitInstances(T, Mesh) > 0);
		}
		bool bRib = false;
		for (UStaticMeshComponent* C : MeshComps(T))
		{
			UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C);
			if (!I || I->GetInstanceCount() == 0 || (MeshName(C) != TEXT("SM_Tunnel_Rib") && MeshName(C) != TEXT("SM_Tunnel_RibMajor"))) { continue; }
			bRib = true;
			FTransform X;
			I->GetInstanceTransform(0, X, true);
			const double Side = SortedSizeCm(C->GetStaticMesh()).X * X.GetScale3D().GetAbsMax();
			TestTrue(*FString::Printf(TEXT("%s instance is %.0f cm across in a tube of radius %.0f (2R..2.6R)"), *MeshName(C), Side, Radius), Side >= 2.0 * Radius * 0.98 && Side <= 2.6 * Radius);
		}
		TestTrue(TEXT("The ribs are instanced (ISM / HISM) so the scale can be read"), bRib);
		bool bShell = false;
		TArray<UPrimitiveComponent*> All;
		T->GetComponents<UPrimitiveComponent>(All);
		for (UPrimitiveComponent* P : All) { bShell = bShell || P->GetClass()->GetName() == TEXT("DynamicMeshComponent"); }
		TestTrue(TEXT("The glass shell (a dynamic mesh component) stays"), bShell);
		TArray<UPrimitiveComponent*> Prims;
		T->GetComponents<UPrimitiveComponent>(Prims);
		for (UPrimitiveComponent* P : Prims) { TestFalse(*FString::Printf(TEXT("%s does not render custom depth"), *P->GetName()), P->bRenderCustomDepth); }
	}
	return true;
}

// ================================================================ the old meshes are gone from the game

M3ART_TEST(FArtNoOldFolder, "Test.M3Art.Preview.NoCodeOrTitleMapStillUsesTheOldCrustBucketMeshes")
bool FArtNoOldFolder::RunTest(const FString&)
{
	// There is no Garage ship preview today (the Garage is a widget); this makes sure none uses the pre-T-117 hull if one is added, and that the pawn code moved.
	const FString Src = FPaths::Combine(RepoRoot(), TEXT("unreal/Test/Source/Test"));
	TArray<FString> Files;
	IFileManager::Get().FindFilesRecursive(Files, *Src, TEXT("*.cpp"), true, false);
	IFileManager::Get().FindFilesRecursive(Files, *Src, TEXT("*.h"), true, false, false);
	TestTrue(TEXT("Source files found"), Files.Num() > 20);
	for (const FString& F : Files)
	{
		FString Text;
		FFileHelper::LoadFileToString(Text, *F);
		TestFalse(*FString::Printf(TEXT("%s does not load from /Game/Art/CrustBucket/SM_"), *FPaths::GetCleanFilename(F)), Text.Contains(TEXT("/Game/Art/CrustBucket/SM_")));
	}
	if (UWorld* World = LoadMapWorld(*this, TEXT("/Game/Maps/M3_Title")))
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			for (UStaticMeshComponent* C : MeshComps(*It))
			{
				if (C->GetStaticMesh()) { TestFalse(*FString::Printf(TEXT("%s on %s is not an old CrustBucket mesh"), *C->GetStaticMesh()->GetPathName(), *It->GetName()), C->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Art/CrustBucket/"))); }
			}
		}
	}
	return true;
}
