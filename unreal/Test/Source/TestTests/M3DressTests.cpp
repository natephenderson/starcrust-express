// T-122 (code task T-121): the T-120 art kit placed in all three tunnels. Contract and tunable constants: M3DressHelpers.h. Run: python tools/ci/run_tests.py Test.M3Dress
// Names: Test.M3Dress.<T2|Sauce|Rings>.<Behaviour>, Test.M3Dress.Kit.<Behaviour>, Test.M3Dress.Scripts.<Behaviour>.

#include "M3DressHelpers.h"

using namespace M3Dress;

namespace
{
	/** Loads the tunnel's map and its track; null (with a recorded failure) when either is missing. */
	ATunnelTrack* Open(FAutomationTestBase& T, int32 Idx, UWorld*& OutWorld)
	{
		OutWorld = LoadMapWorld(T, Tunnels()[Idx].Map);
		if (!OutWorld) { return nullptr; }
		ATunnelTrack* Track = FirstTrack(OutWorld);
		T.TestNotNull(TEXT("The map has a tunnel track"), Track);
		return Track;
	}

	bool CheckSkyAndShell(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const double Len = Track->GetLengthCm();

		const TArray<FPlacement> Sky = MeshPlacements(World, SkyMesh());
		T.TestEqual(TEXT("Exactly one SM_Sky_Dome placement"), Sky.Num(), 1);
		TSet<const AActor*> SkyActors;
		for (const FPlacement& P : Sky) { SkyActors.Add(P.Owner); }
		T.TestEqual(TEXT("Exactly one actor carries the sky dome"), SkyActors.Num(), 1);
		if (Sky.Num() == 1)
		{
			const UStaticMeshComponent* C = Sky[0].Comp;
			const FBoxSphereBounds MB = C->GetStaticMesh()->GetBounds();
			const double Radius = MB.SphereRadius * C->GetComponentTransform().GetScale3D().GetAbsMax();
			const FVector Centre = C->GetComponentTransform().TransformPosition(MB.Origin);
			int32 Outside = 0;
			for (double D = 0.0; D <= Len; D += 5000.0)
			{
				if (FVector::Dist(Centre, Track->GetTunnelFrameAt((float)D).Center) > Radius * kSkyEnclose) { ++Outside; }
			}
			T.TestEqual(TEXT("The sky dome encloses every sampled point of the tunnel"), Outside, 0);
		}

		const TArray<FPlacement> Shell = MeshPlacements(World, ShellMesh());
		T.TestTrue(TEXT("SM_Tunnel_Shell is placed"), Shell.Num() > 0);
		const double Covered = Shell.Num() * kShellSliceCm;
		T.TestTrue(*FString::Printf(TEXT("The shell placements (%d x %.0f cm) cover at least %.0f%% of the %.0f cm spline"), Shell.Num(), kShellSliceCm, kShellCoverage * 100.0, Len), Covered >= kShellCoverage * Len);
		return true;
	}

	bool CheckDensity(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const double Len = Track->GetLengthCm();
		const TArray<FPlacement> Signs = SignPlacements(World);
		const double Need = kMinSignsPer100m * Len / 10000.0;
		const double Max = kMaxSignsPer100m * Len / 10000.0;
		T.TestTrue(*FString::Printf(TEXT("%d sign-kit placements over %.0f m (need >= %.0f at %.1f per 100 m)"), Signs.Num(), Len / 100.0, Need, kMinSignsPer100m), Signs.Num() >= Need);
		T.TestTrue(*FString::Printf(TEXT("%d sign-kit placements over %.0f m (need <= %.0f at %.1f per 100 m: not too dense)"), Signs.Num(), Len / 100.0, Max, kMaxSignsPer100m), Signs.Num() <= Max);

		TSet<FString> Kinds;
		int32 Billboards = 0;
		TArray<double> Dists;
		for (const FPlacement& P : Signs)
		{
			Kinds.Add(P.Mesh);
			if (IsBillboard(P.Mesh)) { ++Billboards; }
			Dists.Add(Track->GetClosestDistanceAlongTunnel(P.Centre));
		}
		T.TestTrue(*FString::Printf(TEXT("%d distinct kit meshes (need >= %d)"), Kinds.Num(), kMinKitMeshes), Kinds.Num() >= kMinKitMeshes);
		const double NeedBill = FMath::Max(1.0, kMinBillboardsPer1000m * Len / 100000.0);
		T.TestTrue(*FString::Printf(TEXT("%d billboards (need >= %.0f)"), Billboards, NeedBill), Billboards >= NeedBill);
		// Bare gaps: stretches between neighbouring signs (the tunnel ends count as neighbours) of at least kBareGapCm.
		Dists.Sort();
		int32 Gaps = 0;
		double Prev = 0.0;
		for (const double D : Dists) { if (D - Prev >= kBareGapCm) { ++Gaps; } Prev = D; }
		if (Len - Prev >= kBareGapCm) { ++Gaps; }
		T.TestTrue(*FString::Printf(TEXT("%d bare stretches of >= %.0f cm without any sign (need >= %d)"), Gaps, kBareGapCm, kMinBareGaps), Gaps >= kMinBareGaps);
		return true;
	}

	/** Elevation round the tube, degrees: 0 = level with the lanes on the side wall, +-90 = ceiling / deck. */
	double ElevationDeg(const ATunnelTrack* Track, const FVector& P)
	{
		const FTunnelFrame F = Track->GetTunnelFrameAt(Track->GetClosestDistanceAlongTunnel(P));
		const FVector Rel = P - F.Center;
		return FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Rel, F.Up), FMath::Abs(FVector::DotProduct(Rel, F.Right))));
	}

	bool CheckSideWallsOnly(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<FPlacement> Signs = SignPlacements(World);
		T.TestTrue(TEXT("There are sign-kit placements to check"), Signs.Num() > 0);
		int32 OffBand = 0, Poking = 0, Upside = 0;
		FString FirstBand, FirstPoke, FirstUp;
		for (const FPlacement& P : Signs)
		{
			const double E = ElevationDeg(Track, P.Centre);
			if (FMath::Abs(E) > kSignBandDeg) { if (!OffBand) { FirstBand = FString::Printf(TEXT("%s at %.0f deg"), *P.Mesh, E); } ++OffBand; }
			double Worst = 0.0;
			for (const FVector& C : P.Corners) { Worst = FMath::Max(Worst, FMath::Abs(ElevationDeg(Track, C))); }
			if (Worst > kSignBandDeg + kSignBandSlackDeg) { if (!Poking) { FirstPoke = FString::Printf(TEXT("%s corner at %.0f deg"), *P.Mesh, Worst); } ++Poking; }
			const FTunnelFrame F = Track->GetTunnelFrameAt(Track->GetClosestDistanceAlongTunnel(P.Centre));
			const double Dot = FVector::DotProduct(P.Xf.TransformVectorNoScale(FVector::UpVector), F.Up);
			if (Dot < kMinUprightDot) { if (!Upside) { FirstUp = FString::Printf(TEXT("%s up dot %.2f"), *P.Mesh, Dot); } ++Upside; }
		}
		T.TestEqual(*FString::Printf(TEXT("Sign centres outside the side-wall band +-%.0f deg (first: %s)"), kSignBandDeg, *FirstBand), OffBand, 0);
		T.TestEqual(*FString::Printf(TEXT("Signs with a corner beyond +-%.0f deg, i.e. reaching up to the ceiling (first: %s)"), kSignBandDeg + kSignBandSlackDeg, *FirstPoke), Poking, 0);
		T.TestEqual(*FString::Printf(TEXT("Signs upside down or sideways (up axis dot tunnel Up < %.1f; first: %s)"), kMinUprightDot, *FirstUp), Upside, 0);
		return true;
	}

	bool CheckAlongWalls(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<FPlacement> Signs = SignPlacements(World);
		T.TestTrue(TEXT("There are sign-kit placements to check"), Signs.Num() > 0);
		int32 Floating = 0;
		FString First;
		for (const FPlacement& P : Signs)
		{
			double Radial, Radius;
			RadialAndRadius(Track, P.Centre, Radial, Radius);
			if (Radial > Radius * kSignMaxRadiusR) { if (!Floating) { First = FString::Printf(TEXT("%s at %.0f cm from the centre line, radius %.0f"), *P.Mesh, Radial, Radius); } ++Floating; }
		}
		T.TestEqual(*FString::Printf(TEXT("Signs floating more than %.1f R from the centre line (first: %s)"), kSignMaxRadiusR, *First), Floating, 0);
		return true;
	}

	bool CheckNoBlocking(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<FPlacement> Signs = SignPlacements(World);
		T.TestTrue(TEXT("There are sign-kit placements to check"), Signs.Num() > 0);
		const FCorridorMargins M = Margins();
		int32 Blocking = 0;
		FString First;
		for (const FPlacement& P : Signs)
		{
			double At = 0.0;
			if (HitsCorridor(Track, P, M, &At))
			{
				if (!Blocking) { First = FString::Printf(TEXT("%s on %s near %.0f cm"), *P.Mesh, P.Owner ? *P.Owner->GetActorLabel() : TEXT("?"), At); }
				++Blocking;
			}
		}
		T.TestEqual(*FString::Printf(TEXT("Signs in the flight corridor (lanes + ship + camera margins %.0f / up %.0f / down %.0f cm; first: %s)"), M.Lateral, M.Up, M.Down, *First), Blocking, 0);
		return true;
	}

	bool CheckLandmark(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const FTunnelDef& Mine = Tunnels()[Idx];
		for (const FTunnelDef& D : Tunnels())
		{
			TArray<AActor*> Found;
			for (TActorIterator<AActor> It(World); It; ++It) { if (HasLandmarkId(*It, D.Landmark)) { Found.Add(*It); } }
			if (FCString::Strcmp(D.Landmark, Mine.Landmark) == 0)
			{
				T.TestTrue(*FString::Printf(TEXT("%s has its landmark actor (tag or label %s)"), Mine.Name, Mine.Landmark), Found.Num() >= 1);
				for (AActor* A : Found)
				{
					double Radial, Radius;
					RadialAndRadius(Track, A->GetActorLocation(), Radial, Radius);
					T.TestTrue(*FString::Printf(TEXT("%s sits outside the shell (%.0f cm from the centre line, tube radius %.0f)"), *A->GetActorLabel(), Radial, Radius), Radial > Radius);
				}
			}
			else
			{
				T.TestEqual(*FString::Printf(TEXT("%s does not hold another tunnel's landmark (%s)"), Mine.Name, D.Landmark), Found.Num(), 0);
			}
		}
		return true;
	}

	bool CheckNoDuplicates(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		TMap<FString, int32> Labels;
		for (TActorIterator<AActor> It(World); It; ++It) { ++Labels.FindOrAdd(It->GetActorLabel()); }
		int32 DupLabels = 0;
		FString FirstLabel;
		for (const TPair<FString, int32>& L : Labels) { if (L.Value > 1) { if (!DupLabels) { FirstLabel = L.Key; } ++DupLabels; } }
		T.TestEqual(*FString::Printf(TEXT("Actor labels used more than once (first: %s)"), *FirstLabel), DupLabels, 0);

		// Stacked copies: a kit mesh twice at (nearly) the same place. Bucketed by a kDuplicateCm grid to stay fast on hundreds of signs.
		TArray<FPlacement> All = Placements(World, [](const FString& N) { return IsKitSign(N) || N == SkyMesh() || N == ShellMesh(); });
		TMap<FString, int32> Cells;
		int32 Stacked = 0;
		for (const FPlacement& P : All)
		{
			bool bDup = false;
			for (int32 dx = -1; dx <= 1 && !bDup; ++dx) for (int32 dy = -1; dy <= 1 && !bDup; ++dy) for (int32 dz = -1; dz <= 1 && !bDup; ++dz)
			{
				const FString Key = FString::Printf(TEXT("%s|%d|%d|%d"), *P.Mesh, FMath::FloorToInt(P.Centre.X / kDuplicateCm) + dx, FMath::FloorToInt(P.Centre.Y / kDuplicateCm) + dy, FMath::FloorToInt(P.Centre.Z / kDuplicateCm) + dz);
				if (const int32* Found = Cells.Find(Key)) { bDup = (*Found >= 0); }
			}
			if (bDup) { ++Stacked; }
			Cells.Add(FString::Printf(TEXT("%s|%d|%d|%d"), *P.Mesh, FMath::FloorToInt(P.Centre.X / kDuplicateCm), FMath::FloorToInt(P.Centre.Y / kDuplicateCm), FMath::FloorToInt(P.Centre.Z / kDuplicateCm)), 0);
		}
		T.TestEqual(*FString::Printf(TEXT("Kit placements stacked on another of the same mesh (within about %.0f cm)"), kDuplicateCm), Stacked, 0);
		T.TestTrue(TEXT("The map is dressed at all (a map with no kit would pass the duplicate check by default)"), All.Num() > 0);

		// One tunnel, one drop ring, one start, one sky, one outline volume: a rebuild must not double the single actors.
		int32 Tracks = 0;
		for (TActorIterator<ATunnelTrack> It(World); It; ++It) { ++Tracks; }
		T.TestEqual(TEXT("One tunnel track"), Tracks, 1);
		int32 Volumes = 0;
		for (TActorIterator<APostProcessVolume> It(World); It; ++It) { ++Volumes; }
		T.TestEqual(TEXT("One post-process (outline) volume"), Volumes, 1);
		return true;
	}

	bool CheckNoOutline(FAutomationTestBase& T, int32 Idx)
	{
		UWorld* World = nullptr;
		ATunnelTrack* Track = Open(T, Idx, World);
		if (!Track) { return false; }
		const TArray<FPlacement> All = Placements(World, [](const FString& N) { return IsKitSign(N) || N == SkyMesh() || N == ShellMesh(); });
		T.TestTrue(TEXT("There are kit placements to check"), All.Num() > 0);
		TSet<const UStaticMeshComponent*> Seen;
		for (const FPlacement& P : All)
		{
			if (Seen.Contains(P.Comp)) { continue; }
			Seen.Add(P.Comp);
			T.TestFalse(*FString::Printf(TEXT("%s (%s) does not render custom depth (no outline on the environment)"), *P.Comp->GetName(), *P.Mesh), P.Comp->bRenderCustomDepth);
		}
		// The materials the signs really carry at run time are toon too.
		TSet<FString> Done;
		for (const FPlacement& P : All)
		{
			if (!IsKitSign(P.Mesh) || Done.Contains(P.Mesh)) { continue; }
			Done.Add(P.Mesh);
			CheckToonSlots(T, FString::Printf(TEXT("Placed %s"), *P.Mesh), CompMaterials(const_cast<UStaticMeshComponent*>(P.Comp)));
		}
		return true;
	}
}

#define M3DRESS_PER_TUNNEL(Idx, Id) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressSky##Id, "Test.M3Dress." #Id ".OneSkyDomeEnclosesTheTunnelAndTheShellCoversTheSpline", M3DRESS_FLAGS) \
	bool FDressSky##Id::RunTest(const FString&) { return CheckSkyAndShell(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressDensity##Id, "Test.M3Dress." #Id ".SignsStayWithinTheDensityRangeWithBareGapsEnoughKitMeshesAndBillboards", M3DRESS_FLAGS) \
	bool FDressDensity##Id::RunTest(const FString&) { return CheckDensity(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressWalls##Id, "Test.M3Dress." #Id ".SignsSitAlongTheWallsNotFloatingInSpace", M3DRESS_FLAGS) \
	bool FDressWalls##Id::RunTest(const FString&) { return CheckAlongWalls(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressSideWalls##Id, "Test.M3Dress." #Id ".SignsHangOnTheSideWallsOnlyNeverOnTheCeilingOrUpsideDown", M3DRESS_FLAGS) \
	bool FDressSideWalls##Id::RunTest(const FString&) { return CheckSideWallsOnly(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressCorridor##Id, "Test.M3Dress." #Id ".NoSignBillboardOrKioskIntersectsTheLanesOrTheChaseCameraCorridor", M3DRESS_FLAGS) \
	bool FDressCorridor##Id::RunTest(const FString&) { return CheckNoBlocking(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressLandmark##Id, "Test.M3Dress." #Id ".HasItsOwnLandmarkOutsideTheShellAndNoneOfTheOthers", M3DRESS_FLAGS) \
	bool FDressLandmark##Id::RunTest(const FString&) { return CheckLandmark(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressDup##Id, "Test.M3Dress." #Id ".SavedMapHasNoDuplicateActorsOrStackedKitCopies", M3DRESS_FLAGS) \
	bool FDressDup##Id::RunTest(const FString&) { return CheckNoDuplicates(*this, Idx); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressOutline##Id, "Test.M3Dress." #Id ".KitPlacementsRenderNoCustomDepthAndSignsUseToonMaterials", M3DRESS_FLAGS) \
	bool FDressOutline##Id::RunTest(const FString&) { return CheckNoOutline(*this, Idx); }

M3DRESS_PER_TUNNEL(0, T2)
M3DRESS_PER_TUNNEL(1, Sauce)
M3DRESS_PER_TUNNEL(2, Rings)

// ---------------------------------------------------------------- the imported assets

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressKitMeshes, "Test.M3Dress.Kit.AllSignKitSkyAndShellMeshesAreImportedWithMaterialsInEverySlot", M3DRESS_FLAGS)
bool FDressKitMeshes::RunTest(const FString&)
{
	TArray<FString> Names = SignKit();
	Names.Add(SkyMesh());
	Names.Add(ShellMesh());
	for (const FString& N : Names)
	{
		UStaticMesh* M = LoadMesh(N);
		if (!TestNotNull(*FString::Printf(TEXT("%s is imported at %s"), *N, *MeshPath(N)), M)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s has material slots"), *N), M->GetStaticMaterials().Num() > 0);
		int32 i = 0;
		for (UMaterialInterface* Mat : AssetMaterials(M))
		{
			if (TestNotNull(*FString::Printf(TEXT("%s slot %d has a material"), *N, i), Mat))
			{
				TestTrue(*FString::Printf(TEXT("%s slot %d (%s) is a /Game material, not an engine default"), *N, i, *Mat->GetPathName()), Mat->GetPathName().StartsWith(TEXT("/Game/")));
			}
			++i;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressSignToon, "Test.M3Dress.Kit.SignBillboardAndKioskSlotsAreCelMaterialInstances", M3DRESS_FLAGS)
bool FDressSignToon::RunTest(const FString&)
{
	for (const FString& N : SignKit())
	{
		UStaticMesh* M = LoadMesh(N);
		if (!TestNotNull(*FString::Printf(TEXT("%s is imported"), *N), M)) { continue; }
		const TArray<UMaterialInterface*> Mats = AssetMaterials(M);
		CheckToonSlots(*this, N, Mats);
		for (const FStaticMaterial& S : M->GetStaticMaterials())
		{
			TestTrue(*FString::Printf(TEXT("%s slot %s keeps the artist's M_Sign_ name"), *N, *S.MaterialSlotName.ToString()), S.MaterialSlotName.ToString().StartsWith(TEXT("M_Sign_")));
			TestTrue(*FString::Printf(TEXT("%s slot %s holds a material instance (not a master)"), *N, *S.MaterialSlotName.ToString()), Cast<UMaterialInstance>(S.MaterialInterface) != nullptr);
		}
	}
	// The glass shell is the translucent member of the toon family.
	if (UStaticMesh* Shell = LoadMesh(ShellMesh()))
	{
		CheckToonSlots(*this, ShellMesh(), AssetMaterials(Shell));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressTunSlots, "Test.M3Dress.Kit.TunnelKitMeshesUseTheNewM_Tun2SlotsAndSkyUsesMaterialInstances", M3DRESS_FLAGS)
bool FDressTunSlots::RunTest(const FString&)
{
	TArray<FString> Tun = { TEXT("SM_Tunnel_Rib"), TEXT("SM_Tunnel_RibMajor"), TEXT("SM_Tunnel_Rail"), TEXT("SM_Tunnel_Deck"), TEXT("SM_Tunnel_LaneMarking"), ShellMesh() };
	for (const FString& N : Tun)
	{
		UStaticMesh* M = LoadMesh(N);
		if (!TestNotNull(*FString::Printf(TEXT("%s is imported"), *N), M)) { continue; }
		for (const FStaticMaterial& S : M->GetStaticMaterials())
		{
			TestTrue(*FString::Printf(TEXT("%s slot %s uses the new M_Tun2_ naming"), *N, *S.MaterialSlotName.ToString()), S.MaterialSlotName.ToString().StartsWith(TEXT("M_Tun2_")));
			TestTrue(*FString::Printf(TEXT("%s slot %s holds a /Game material instance"), *N, *S.MaterialSlotName.ToString()), Cast<UMaterialInstance>(S.MaterialInterface) != nullptr && S.MaterialInterface->GetPathName().StartsWith(TEXT("/Game/")));
		}
	}
	if (UStaticMesh* Sky = LoadMesh(SkyMesh()))
	{
		for (UMaterialInterface* Mat : AssetMaterials(Sky)) { TestTrue(TEXT("The sky dome slot holds a material instance"), Cast<UMaterialInstance>(Mat) != nullptr); }
	}
	else { AddError(TEXT("SM_Sky_Dome is not imported")); }
	return true;
}

// ---------------------------------------------------------------- the three landmarks are different things

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressLandmarkIds, "Test.M3Dress.Kit.EachTunnelHasADistinctLandmarkId", M3DRESS_FLAGS)
bool FDressLandmarkIds::RunTest(const FString&)
{
	TSet<FString> Ids;
	for (const FTunnelDef& D : Tunnels()) { Ids.Add(D.Landmark); }
	TestEqual(TEXT("Three distinct landmark ids"), Ids.Num(), Tunnels().Num());
	return true;
}

// ---------------------------------------------------------------- the build scripts

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressScripts, "Test.M3Dress.Scripts.BuildScriptsUseOnlySeededRandomnessSoARebuildReproducesTheSameDressing", M3DRESS_FLAGS)
bool FDressScripts::RunTest(const FString&)
{
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ScriptsDir() / TEXT("*.py")), true, false);
	int32 Checked = 0;
	for (const FString& F : Files)
	{
		if (F.StartsWith(TEXT("capture_"))) { continue; }
		FString Src;
		if (!FFileHelper::LoadFileToString(Src, *(ScriptsDir() / F))) { continue; }
		if (!Src.Contains(TEXT("random"))) { continue; }
		++Checked;
		TestTrue(*FString::Printf(TEXT("%s uses random only through a seeded generator (random.Random(seed) or random.seed(...))"), *F), Src.Contains(TEXT("Random(")) || Src.Contains(TEXT(".seed(")));
		TestFalse(*FString::Printf(TEXT("%s does not use time or uuid as a seed or name"), *F), Src.Contains(TEXT("time.time")) || Src.Contains(TEXT("uuid")));
	}
	AddInfo(FString::Printf(TEXT("%d scripts use random"), Checked));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDressScriptsDress, "Test.M3Dress.Scripts.TheBuildScriptsClearTheOldLevelAndPlaceTheKit", M3DRESS_FLAGS)
bool FDressScriptsDress::RunTest(const FString&)
{
	// A rebuild must start from an empty level (or remove its own earlier dressing) and the kit must come from the build scripts, not from hand placing.
	FString All;
	for (const TCHAR* F : { TEXT("build_t2_tunnel_greybox.py"), TEXT("build_m3_tunnels.py") })
	{
		FString Src;
		TestTrue(*FString::Printf(TEXT("%s is readable"), F), FFileHelper::LoadFileToString(Src, *(ScriptsDir() / F)));
		TestTrue(*FString::Printf(TEXT("%s clears the old actors on rebuild (destroy_actor)"), F), Src.Contains(TEXT("destroy_actor")));
		All += Src;
	}
	// The dressing may live in a shared module imported by both scripts: include every non-capture script.
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ScriptsDir() / TEXT("*.py")), true, false);
	for (const FString& F : Files)
	{
		FString Src;
		if (!F.StartsWith(TEXT("capture_")) && FFileHelper::LoadFileToString(Src, *(ScriptsDir() / F))) { All += Src; }
	}
	for (const TCHAR* Needle : { TEXT("SM_Sky_Dome"), TEXT("SM_Tunnel_Shell"), TEXT("SM_Sign_"), TEXT("SM_Billboard_"), TEXT("SM_Kiosk") })
	{
		TestTrue(*FString::Printf(TEXT("The build scripts place %s"), Needle), All.Contains(Needle));
	}
	return true;
}
