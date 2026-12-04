// T-160 (code task T-161): rule tests for the M4 grey-box city block. Contract, constants and measurement helpers: M4CityHelpers.h. Run: python tools/ci/run_tests.py Test.M4City
// Names: Test.M4City.<Harness|Map|Pieces|Block|Streets|Chamfers|Towers|Shaft|SkyBridge|Plaza|Rooftop|Collision|Tunnel|Start|Destinations|Idempotent|Scripts>.<Behaviour>

#include "M4CityHelpers.h"
#include "Engine/StaticMeshActor.h"
#include "Modules/ModuleManager.h"

using namespace M4City;

namespace
{
	/** Loads the city map and its block box; null (with a recorded failure) when either is missing. */
	bool Open(FAutomationTestBase& T, UWorld*& OutWorld, FBox& OutBlock)
	{
		OutWorld = Load(T);
		if (!OutWorld) { return false; }
		AActor* B = One(OutWorld, Tag::Block());
		if (!T.TestNotNull(TEXT("Exactly one actor is tagged M4Block"), B)) { return false; }
		OutBlock = BoundsOf(B);
		return true;
	}

	bool CheckWidth(FAutomationTestBase& T, UWorld* W, const FStreet& S, const FBox& Block, const FString& Label)
	{
		const FWidth R = MeasureWidth(W, S, Block);
		T.AddInfo(FString::Printf(TEXT("%s: %d of %d stations counted, median %.0f, min %.0f, max %.0f cm"), *Label, R.Valid, R.Stations, R.Median, R.Min, R.Max));
		if (!T.TestTrue(*FString::Printf(TEXT("%s: at least %d stations have a building on both sides (found %d)"), *Label, kMinValidStations, R.Valid), R.Valid >= kMinValidStations)) { return false; }
		T.TestTrue(*FString::Printf(TEXT("%s: median width %.0f cm is %.0f +- %.0f"), *Label, R.Median, S.Width(), kWidthTolCm), FMath::Abs(R.Median - S.Width()) <= kWidthTolCm);
		T.TestTrue(*FString::Printf(TEXT("%s: no counted station narrower than %.0f cm (narrowest %.0f)"), *Label, S.Width() - kWidthTolCm, R.Min), R.Min >= S.Width() - kWidthTolCm);
		T.TestTrue(*FString::Printf(TEXT("%s: at least half the counted stations are within the tolerance (%d of %d)"), *Label, R.InTol, R.Valid), R.InTol * 2 >= R.Valid);
		return true;
	}

	/** Clear gap straight down from a point to the first non-ground thing (or the ground plane Z = 0). */
	double ClearDown(UWorld* W, const FVector& From)
	{
		const double D = CastAnything(W, From, FVector(0, 0, -1), 200000.0);
		return D >= 0.0 ? D : From.Z;
	}
}

// ---------------------------------------------------------------- the trace harness itself (so a failing map test is the map's fault, not the method's)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Harness, "Test.M4City.Harness.RayAndOverlapQueriesHitCollisionInALoadedEditorMap", M4CITY_FLAGS)
bool FM4Harness::RunTest(const FString&)
{
	UWorld* W = M3Art::LoadMapWorld(*this, TEXT("/Game/Maps/M1_Greybox"));
	if (!W) { return false; }
	int32 Tried = 0, Hit = 0, Found = 0;
	for (TActorIterator<AStaticMeshActor> It(W); It && Tried < 5; ++It)
	{
		const FBox B = CollidingBounds(*It);
		if (!B.IsValid || B.GetExtent().GetMin() < 50.0) { continue; }
		++Tried;
		const FVector C = B.GetCenter();
		const double D = CastFirst(W, C + FVector(B.GetExtent().X + 5000.0, 0, 0), FVector(-1, 0, 0), B.GetExtent().X + 6000.0, [](const AActor*) { return true; });
		if (D >= 0.0) { ++Hit; }
		TArray<FOverlapResult> Res;
		W->OverlapMultiByObjectType(Res, C, FQuat::Identity, StaticObjects(), FCollisionShape::MakeBox(B.GetExtent() * 0.5), QueryParams());
		if (Res.Num() > 0) { ++Found; }
	}
	TestTrue(TEXT("The greybox map has colliding static meshes to probe"), Tried > 0);
	TestEqual(TEXT("A ray from outside hits every colliding mesh it is aimed at"), Hit, Tried);
	TestEqual(TEXT("A box overlap query finds every colliding mesh it is put inside"), Found, Tried);
	return true;
}

// ---------------------------------------------------------------- the map and the pieces

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Map, "Test.M4City.Map.TheMapExistsAndHoldsActors", M4CITY_FLAGS)
bool FM4Map::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	int32 N = 0;
	for (TActorIterator<AActor> It(W); It; ++It) { ++N; }
	TestTrue(*FString::Printf(TEXT("The map holds a block's worth of actors (%d)"), N), N >= 30);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Pieces, "Test.M4City.Pieces.EveryRequiredPieceIsPlacedAndTagged", M4CITY_FLAGS)
bool FM4Pieces::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	TestEqual(TEXT("M4Block"), WithTag(W, Tag::Block()).Num(), 1);
	const TArray<FStreet> S = Streets(W);
	int32 Av = 0, AvX = 0, AvY = 0, Al = 0, Tight = 0, Bad = 0;
	for (const FStreet& St : S)
	{
		const bool bAlley = St.Actor->ActorHasTag(Tag::Alley());
		if (St.bAvenue == bAlley) { ++Bad; }                                                    // exactly one type tag
		if (St.Actor->ActorHasTag(Tag::AxisX()) == St.Actor->ActorHasTag(Tag::AxisY())) { ++Bad; } // exactly one axis tag
		if (St.bAvenue) { ++Av; (St.bAxisX ? AvX : AvY)++; } else { ++Al; }
		if (St.bTight) { ++Tight; }
	}
	TestEqual(TEXT("Every M4Street has exactly one type tag (Avenue | Alley) and one axis tag (AxisX | AxisY)"), Bad, 0);
	TestEqual(TEXT("3 avenues"), Av, 3);
	TestEqual(TEXT("2 east-west avenues"), AvX, 2);
	TestEqual(TEXT("1 north-south avenue"), AvY, 1);
	TestTrue(*FString::Printf(TEXT("An alley grid of at least %d alleys (found %d)"), kMinAlleys, Al), Al >= kMinAlleys);
	TestEqual(TEXT("Exactly one Tight street"), Tight, 1);
	TestEqual(TEXT("2 Megatower actors"), WithTag(W, Tag::Megatower()).Num(), 2);
	TestEqual(TEXT("1 M4Shaft marker"), WithTag(W, Tag::Shaft()).Num(), 1);
	TestTrue(TEXT("At least 1 SkyBridge"), WithTag(W, Tag::SkyBridge()).Num() >= 1);
	TestEqual(TEXT("1 M4Plaza marker"), WithTag(W, Tag::Plaza()).Num(), 1);
	TestEqual(TEXT("1 M4Rooftop marker"), WithTag(W, Tag::Rooftop()).Num(), 1);
	TestEqual(TEXT("1 PlorzodRamp"), WithTag(W, Tag::Ramp()).Num(), 1);
	TestEqual(TEXT("1 TunnelMouth"), WithTag(W, Tag::TunnelMouth()).Num(), 1);
	TestEqual(TEXT("3 M4Destination markers"), WithTag(W, Tag::Destination()).Num(), 3);
	TestEqual(TEXT("1 Balcony destination"), WithTags(W, Tag::Destination(), Tag::Balcony()).Num(), 1);
	TestEqual(TEXT("1 RooftopPad destination"), WithTags(W, Tag::Destination(), Tag::RooftopPad()).Num(), 1);
	TestEqual(TEXT("1 StreetDoor destination"), WithTags(W, Tag::Destination(), Tag::StreetDoor()).Num(), 1);
	TestTrue(*FString::Printf(TEXT("At least %d M4Building actors"), kMinBuildings), WithTag(W, Tag::Building()).Num() >= kMinBuildings);
	int32 Tracks = 0, Starts = 0;
	for (TActorIterator<ATunnelTrack> It(W); It; ++It) { ++Tracks; }
	for (TActorIterator<APlayerStart> It(W); It; ++It) { ++Starts; }
	TestEqual(TEXT("1 ATunnelTrack (the new Understreet tunnel)"), Tracks, 1);
	TestEqual(TEXT("1 PlayerStart"), Starts, 1);
	return true;
}

// ---------------------------------------------------------------- the block and the street widths

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Block, "Test.M4City.Block.IsOneKilometreSquareWithAvenues500mApart", M4CITY_FLAGS)
bool FM4Block::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	TestTrue(*FString::Printf(TEXT("The block is 1 km wide in X (%.0f cm +- %.0f)"), Block.GetSize().X, kBlockTolCm), FMath::Abs(Block.GetSize().X - kBlockCm) <= kBlockTolCm);
	TestTrue(*FString::Printf(TEXT("The block is 1 km wide in Y (%.0f cm +- %.0f)"), Block.GetSize().Y, kBlockTolCm), FMath::Abs(Block.GetSize().Y - kBlockCm) <= kBlockTolCm);
	TArray<double> EW, NS;
	for (const FStreet& S : Streets(W)) { if (S.bAvenue) { (S.bAxisX ? EW : NS).Add(S.Coord); } }
	if (TestEqual(TEXT("Two east-west avenues"), EW.Num(), 2))
	{
		TestTrue(*FString::Printf(TEXT("The east-west avenues are 500 m apart centre to centre (%.0f cm +- %.0f)"), FMath::Abs(EW[0] - EW[1]), kPitchTolCm), FMath::Abs(FMath::Abs(EW[0] - EW[1]) - kAvenuePitchCm) <= kPitchTolCm);
		for (double Y : EW) { TestTrue(TEXT("An east-west avenue lies inside the block"), Y > Block.Min.Y && Y < Block.Max.Y); }
	}
	if (TestEqual(TEXT("One north-south avenue"), NS.Num(), 1))
	{
		TestTrue(TEXT("The north-south avenue is in the middle of the block (500 m from both edges)"),
			FMath::Abs(NS[0] - Block.Min.X - kAvenuePitchCm) <= kPitchTolCm && FMath::Abs(Block.Max.X - NS[0] - kAvenuePitchCm) <= kPitchTolCm);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Avenues, "Test.M4City.Streets.EveryAvenueIs160mBetweenBuildingFaces", M4CITY_FLAGS)
bool FM4Avenues::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	int32 N = 0;
	for (const FStreet& S : Streets(W))
	{
		if (!S.bAvenue) { continue; }
		++N;
		CheckWidth(*this, W, S, Block, FString::Printf(TEXT("Avenue %s at %.0f"), S.bAxisX ? TEXT("E-W") : TEXT("N-S"), S.Coord));
	}
	TestEqual(TEXT("Three avenues were measured"), N, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Alleys, "Test.M4City.Streets.EveryStandardAlleyIs70m", M4CITY_FLAGS)
bool FM4Alleys::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	int32 N = 0, X = 0, Y = 0;
	for (const FStreet& S : Streets(W))
	{
		if (S.bAvenue || S.bTight) { continue; }
		++N; (S.bAxisX ? X : Y)++;
		CheckWidth(*this, W, S, Block, FString::Printf(TEXT("Alley %s at %.0f"), S.bAxisX ? TEXT("E-W") : TEXT("N-S"), S.Coord));
	}
	TestTrue(*FString::Printf(TEXT("At least 4 standard alleys were measured (%d)"), N), N >= 4);
	TestTrue(TEXT("The alley grid has alleys on both axes"), X >= 1 && Y >= 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Tight, "Test.M4City.Streets.ExactlyOneAlleyIsTightAt55m", M4CITY_FLAGS)
bool FM4Tight::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	int32 Tagged = 0, Measured55 = 0;
	for (const FStreet& S : Streets(W))
	{
		if (S.bAvenue) { continue; }
		if (S.bTight) { ++Tagged; CheckWidth(*this, W, S, Block, FString::Printf(TEXT("Tight alley at %.0f"), S.Coord)); }
		// Independent of the tag: count the alleys that actually measure 55 m.
		FStreet Probe = S; Probe.bTight = false; Probe.bAvenue = false;
		const FWidth R = MeasureWidth(W, Probe, Block);
		if (R.Valid >= kMinValidStations && FMath::Abs(R.Median - kTightAlleyCm) <= kWidthTolCm) { ++Measured55; }
	}
	TestEqual(TEXT("Exactly one alley is tagged Tight"), Tagged, 1);
	TestEqual(TEXT("Exactly one alley actually measures 55 m"), Measured55, 1);
	return true;
}

// ---------------------------------------------------------------- chamfers

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Chamfers, "Test.M4City.Chamfers.AvenueCornersAre40mAndTheRestAre20m", M4CITY_FLAGS)
bool FM4Chamfers::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	const TArray<FStreet> All = Streets(W);
	const AActor* Plaza = One(W, Tag::Plaza());
	int32 AvMeasured = 0, OtherMeasured = 0, Wrong = 0;
	for (const FStreet& Ew : All)
	{
		if (!Ew.bAxisX) { continue; }
		for (const FStreet& Ns : All)
		{
			if (Ns.bAxisX) { continue; }
			const FVector J(Ns.Coord, Ew.Coord, 0.0);
			if (Plaza && FVector::Dist2D(J, Plaza->GetActorLocation()) < kPlazaR) { continue; }   // the plaza replaces this junction's corners
			const bool bAv = Ew.bAvenue && Ns.bAvenue;
			const double Want = bAv ? kChamferAvenueCm : kChamferOtherCm;
			for (int32 Sx : { -1, 1 })
			{
				for (int32 Sy : { -1, 1 })
				{
					const FCorner C = MeasureCorner(W, Ew, Ns, Sx, Sy);
					if (!C.bMeasured) { continue; }
					(bAv ? AvMeasured : OtherMeasured)++;
					if (FMath::Abs(C.LegA - Want) > kChamferTolCm || FMath::Abs(C.LegB - Want) > kChamferTolCm)
					{
						++Wrong;
						AddError(FString::Printf(TEXT("Corner (%d,%d) of the %s x %s junction at (%.0f, %.0f): chamfer legs %.0f / %.0f cm, want %.0f +- %.0f"),
							Sx, Sy, Ew.bAvenue ? TEXT("avenue") : TEXT("alley"), Ns.bAvenue ? TEXT("avenue") : TEXT("alley"), J.X, J.Y, C.LegA, C.LegB, Want, kChamferTolCm));
					}
				}
			}
		}
	}
	AddInfo(FString::Printf(TEXT("Measured %d avenue corners and %d other corners"), AvMeasured, OtherMeasured));
	TestTrue(*FString::Printf(TEXT("At least %d avenue-avenue corners have a plot to measure (%d)"), kMinAvenueCorners, AvMeasured), AvMeasured >= kMinAvenueCorners);
	TestTrue(*FString::Printf(TEXT("At least %d other corners have a plot to measure (%d)"), kMinOtherCorners, OtherMeasured), OtherMeasured >= kMinOtherCorners);
	TestEqual(TEXT("Corners with the wrong chamfer"), Wrong, 0);
	return true;
}

// ---------------------------------------------------------------- megatowers, the shaft, the run-in

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Towers, "Test.M4City.Towers.TwoMegatowersAreAtLeast300mTall", M4CITY_FLAGS)
bool FM4Towers::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const TArray<AActor*> T = WithTag(W, Tag::Megatower());
	TestEqual(TEXT("Two megatowers"), T.Num(), 2);
	for (const AActor* A : T)
	{
		TestTrue(TEXT("A megatower is also an M4Building"), A->ActorHasTag(Tag::Building()));
		const FBox B = CollidingBounds(A);
		if (!TestTrue(TEXT("A megatower has collision"), B.IsValid != 0)) { continue; }
		TestTrue(*FString::Printf(TEXT("A megatower's collision top is at %.0f cm, at least %.0f"), B.Max.Z, kMegatowerMinCm), B.Max.Z >= kMegatowerMinCm);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Shaft, "Test.M4City.Shaft.IsOpenForItsFullHeightBetweenTheTowers100mApart", M4CITY_FLAGS)
bool FM4Shaft::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const AActor* M = One(W, Tag::Shaft());
	if (!TestNotNull(TEXT("One M4Shaft marker"), M)) { return false; }
	const TArray<AActor*> Towers = WithTag(W, Tag::Megatower());
	double Top = 0.0;
	for (const AActor* T : Towers) { const FBox B = CollidingBounds(T); if (B.IsValid) { Top = FMath::Max(Top, B.Max.Z); } }
	if (!TestTrue(TEXT("The megatowers have collision to take the shaft height from"), Top > 0.0)) { return false; }

	const FTransform Xf = NoScale(M);
	const FVector Loc = M->GetActorLocation();
	const FVector Y = Xf.GetUnitAxis(EAxis::Y);

	// Flanked by two different towers, 100 m apart, at three heights.
	for (double Z : { 5000.0, 15000.0, 25000.0 })
	{
		if (Z >= Top) { continue; }
		const FVector P(Loc.X, Loc.Y, Z);
		const AActor* L = nullptr; const AActor* R = nullptr;
		const double DL = CastAnything(W, P, Y, 30000.0, &L), DR = CastAnything(W, P, -Y, 30000.0, &R);
		if (!TestTrue(*FString::Printf(TEXT("At %.0f m the shaft has a wall on both sides"), Z / 100.0), DL >= 0.0 && DR >= 0.0)) { continue; }
		TestTrue(*FString::Printf(TEXT("At %.0f m the walls are the two megatowers"), Z / 100.0), L && R && L != R && L->ActorHasTag(Tag::Megatower()) && R->ActorHasTag(Tag::Megatower()));
		TestTrue(*FString::Printf(TEXT("At %.0f m the shaft is %.0f cm wide, want %.0f +- %.0f"), Z / 100.0, DL + DR, kShaftWidthCm, kShaftWidthTolCm), FMath::Abs(DL + DR - kShaftWidthCm) <= kShaftWidthTolCm);
	}

	// Clear for its full height: nothing inside the shaft box.
	const double HalfW = kShaftWidthCm * 0.5 - kShaftInsetCm;
	const double H = Top - kRunInFloorCm;
	TArray<const AActor*> In;
	const int32 N = Overlaps(W, FVector(Loc.X, Loc.Y, kRunInFloorCm + H * 0.5), Xf.GetRotation(), FCollisionShape::MakeBox(FVector(kShaftLengthCm * 0.5, HalfW, H * 0.5)), &In);
	for (const AActor* A : In) { AddError(FString::Printf(TEXT("%s blocks the shaft"), *A->GetName())); }
	TestEqual(TEXT("Actors inside the shaft volume (full height, 100 m wide)"), N, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4RunIn, "Test.M4City.Shaft.RunInIs160mClearWithNoBridgeOverIt", M4CITY_FLAGS)
bool FM4RunIn::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const AActor* M = One(W, Tag::Shaft());
	if (!TestNotNull(TEXT("One M4Shaft marker"), M)) { return false; }
	const FTransform Xf = NoScale(M);
	const FVector X = Xf.GetUnitAxis(EAxis::X);
	const double HalfW = kShaftWidthCm * 0.5 - kShaftInsetCm;
	const double H = kRunInTopCm - kRunInFloorCm;
	int32 ClearEnds = 0;
	for (double Sign : { -1.0, 1.0 })
	{
		const FVector C = M->GetActorLocation() + X * Sign * (kShaftLengthCm * 0.5 + kRunInCm * 0.5) + FVector(0, 0, kRunInFloorCm + H * 0.5);
		TArray<const AActor*> In;
		const int32 N = Overlaps(W, C, Xf.GetRotation(), FCollisionShape::MakeBox(FVector(kRunInCm * 0.5, HalfW, H * 0.5)), &In);
		if (N == 0) { ++ClearEnds; }
		else { AddInfo(FString::Printf(TEXT("The %s end of the shaft is blocked by %d actor(s), e.g. %s"), Sign < 0 ? TEXT("-X") : TEXT("+X"), N, *In[0]->GetName())); }
	}
	TestTrue(TEXT("At least one end of the shaft has a 160 m run-in, 5 to 150 m high, with nothing in it (no bridge over it)"), ClearEnds >= 1);
	return true;
}

// ---------------------------------------------------------------- sky-bridge, plaza, rooftop

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Bridge, "Test.M4City.SkyBridge.LeavesAtLeast60mClearUnderTheSpan", M4CITY_FLAGS)
bool FM4Bridge::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const TArray<AActor*> Bridges = WithTag(W, Tag::SkyBridge());
	if (!TestTrue(TEXT("At least one SkyBridge"), Bridges.Num() >= 1)) { return false; }
	for (const AActor* B : Bridges)
	{
		const FBox C = CollidingBounds(B);
		if (!TestTrue(*FString::Printf(TEXT("%s has collision"), *B->GetName()), C.IsValid != 0)) { continue; }
		TestTrue(*FString::Printf(TEXT("%s spans at least 40 m (it crosses a street)"), *B->GetName()), FMath::Max(C.GetSize().X, C.GetSize().Y) >= 4000.0);
		// Three points along the span's centre line, straight down from the underside.
		const FVector Ctr = C.GetCenter();
		const bool bAlongX = C.GetSize().X >= C.GetSize().Y;
		for (double F : { -0.3, 0.0, 0.3 })
		{
			const FVector P = Ctr + (bAlongX ? FVector(C.GetSize().X * F, 0, 0) : FVector(0, C.GetSize().Y * F, 0));
			const double Gap = ClearDown(W, FVector(P.X, P.Y, C.Min.Z - 1.0));
			TestTrue(*FString::Printf(TEXT("%s: clear gap under the span at %.0f%% is %.0f cm, want at least %.0f"), *B->GetName(), F * 100.0, Gap, kBridgeClearCm - kBridgeTolCm), Gap >= kBridgeClearCm - kBridgeTolCm);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Plaza, "Test.M4City.Plaza.IsAbout140mInRadius", M4CITY_FLAGS)
bool FM4Plaza::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const AActor* P = One(W, Tag::Plaza());
	if (!TestNotNull(TEXT("One M4Plaza marker"), P)) { return false; }
	TArray<double> R;
	for (int32 i = 0; i < 16; ++i)
	{
		const double A = i * (2.0 * PI / 16.0);
		const double D = CastBuilding(W, FVector(P->GetActorLocation().X, P->GetActorLocation().Y, kProbeZCm), FVector(FMath::Cos(A), FMath::Sin(A), 0), 60000.0);
		R.Add(D < 0.0 ? 60000.0 : D);
	}
	R.Sort();
	TestTrue(*FString::Printf(TEXT("The smallest clear radius is %.0f cm, want at least %.0f"), R[0], kPlazaR - kPlazaTolCm), R[0] >= kPlazaR - kPlazaTolCm);
	TestTrue(*FString::Printf(TEXT("The median clear radius is %.0f cm, want at most %.0f (a plaza, not an open field)"), R[8], kPlazaR + kPlazaTolCm), R[8] <= kPlazaR + kPlazaTolCm);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Rooftop, "Test.M4City.Rooftop.StandsOnABuildingAboveTheStreetLayer", M4CITY_FLAGS)
bool FM4Rooftop::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const AActor* R = One(W, Tag::Rooftop());
	if (!TestNotNull(TEXT("One M4Rooftop marker"), R)) { return false; }
	const FVector L = R->GetActorLocation();
	TestTrue(*FString::Printf(TEXT("The rooftop is above the 30 m street layer (%.0f cm)"), L.Z), L.Z >= kStreetLayerCm);
	const AActor* Under = nullptr;
	const double D = CastFirst(W, L + FVector(0, 0, 500.0), FVector(0, 0, -1), 500.0 + kRooftopSnapCm, [](const AActor* A) { return IsBuilding(A); }, &Under);
	TestTrue(*FString::Printf(TEXT("A building's top is within %.0f cm under the marker (found %.0f cm below the start)"), kRooftopSnapCm, D), D >= 0.0 && FMath::Abs(D - 500.0) <= kRooftopSnapCm);
	return true;
}

// ---------------------------------------------------------------- simple collision

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Collision, "Test.M4City.Collision.BuildingsUseSimpleBoxOrConvexCollision", M4CITY_FLAGS)
bool FM4Collision::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const TArray<AActor*> Bs = WithTag(W, Tag::Building());
	TestTrue(*FString::Printf(TEXT("At least %d buildings (found %d)"), kMinBuildings, Bs.Num()), Bs.Num() >= kMinBuildings);
	for (const AActor* A : Bs)
	{
		TArray<UPrimitiveComponent*> Prims;
		A->GetComponents<UPrimitiveComponent>(Prims);
		int32 Colliding = 0;
		for (const UPrimitiveComponent* P : Prims)
		{
			const ECollisionEnabled::Type C = P->GetCollisionEnabled();
			if (C == ECollisionEnabled::NoCollision) { continue; }
			++Colliding;
			TestTrue(*FString::Printf(TEXT("%s / %s answers queries (the ship's sweep)"), *A->GetName(), *P->GetName()), C == ECollisionEnabled::QueryAndPhysics || C == ECollisionEnabled::QueryOnly);
			TestTrue(*FString::Printf(TEXT("%s / %s is a static or dynamic world object"), *A->GetName(), *P->GetName()), P->GetCollisionObjectType() == ECC_WorldStatic || P->GetCollisionObjectType() == ECC_WorldDynamic);
			if (Cast<UBoxComponent>(P)) { continue; }
			const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(P);
			if (!TestNotNull(*FString::Printf(TEXT("%s / %s is a box component or a static mesh"), *A->GetName(), *P->GetName()), SM)) { continue; }
			const UBodySetup* Body = SM->GetStaticMesh() ? SM->GetStaticMesh()->GetBodySetup() : nullptr;
			if (!TestNotNull(*FString::Printf(TEXT("%s / %s has a body setup"), *A->GetName(), *P->GetName()), Body)) { continue; }
			TestTrue(*FString::Printf(TEXT("%s / %s does not use per-polygon collision (not UseComplexAsSimple)"), *A->GetName(), *P->GetName()), Body->CollisionTraceFlag != CTF_UseComplexAsSimple);
			const int32 Elems = Body->AggGeom.BoxElems.Num() + Body->AggGeom.ConvexElems.Num() + Body->AggGeom.SphereElems.Num() + Body->AggGeom.SphylElems.Num();
			TestTrue(*FString::Printf(TEXT("%s / %s has 1 to %d simple shapes (found %d)"), *A->GetName(), *P->GetName(), kMaxSimpleElems, Elems), Elems >= 1 && Elems <= kMaxSimpleElems);
		}
		TestTrue(*FString::Printf(TEXT("%s has at least one colliding component"), *A->GetName()), Colliding >= 1);
	}
	return true;
}

// ---------------------------------------------------------------- the Understreet tunnel and its mouth

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Tunnel, "Test.M4City.Tunnel.OneNewTrackOf60mRadiusBelowTheStreetWithAMouthAtItsEnd", M4CITY_FLAGS)
bool FM4Tunnel::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	const ATunnelTrack* Track = nullptr; int32 N = 0;
	for (TActorIterator<ATunnelTrack> It(W); It; ++It) { Track = *It; ++N; }
	if (!TestEqual(TEXT("Exactly one ATunnelTrack"), N, 1)) { return false; }
	const double Len = Track->GetLengthCm();
	TestTrue(*FString::Printf(TEXT("The tunnel is at least %.0f m long (%.0f)"), kMinTunnelLenCm / 100.0, Len / 100.0), Len >= kMinTunnelLenCm);
	double Lowest = 1e18, WorstDev = 0.0;
	for (double D = 0.0; D <= Len; D += 2000.0)
	{
		Lowest = FMath::Min(Lowest, (double)Track->GetTunnelFrameAt((float)D).Center.Z);
		WorstDev = FMath::Max(WorstDev, FMath::Abs((double)Track->GetRadiusAt((float)D) - kTunnelRadiusCm));
	}
	TestTrue(*FString::Printf(TEXT("The tube radius is %.0f cm everywhere +- %.0f (worst deviation %.0f)"), kTunnelRadiusCm, kTunnelRadiusTolCm, WorstDev), WorstDev <= kTunnelRadiusTolCm);
	TestTrue(*FString::Printf(TEXT("The tunnel is underground: its lowest centre-line point (Z %.0f) is at least one radius below the street"), Lowest), Lowest <= -kTunnelRadiusCm);

	const AActor* Mouth = One(W, Tag::TunnelMouth());
	if (TestNotNull(TEXT("One TunnelMouth marker"), Mouth))
	{
		const FVector M = Mouth->GetActorLocation();
		const double ToStart = FVector::Dist(M, Track->GetTunnelFrameAt(0.f).Center), ToEnd = FVector::Dist(M, Track->GetTunnelFrameAt((float)Len).Center);
		TestTrue(*FString::Printf(TEXT("The mouth is within %.0f m of an end of the tunnel (%.0f m)"), kMouthToTrackCm / 100.0, FMath::Min(ToStart, ToEnd) / 100.0), FMath::Min(ToStart, ToEnd) <= kMouthToTrackCm);
		const FBox Grown = Block.ExpandBy(kMouthSlackCm);
		TestTrue(TEXT("The mouth is at the block"), M.X >= Grown.Min.X && M.X <= Grown.Max.X && M.Y >= Grown.Min.Y && M.Y <= Grown.Max.Y);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4TunnelNew, "Test.M4City.Tunnel.TheMapDoesNotReuseAnM3TunnelMap", M4CITY_FLAGS)
bool FM4TunnelNew::RunTest(const FString&)
{
	if (!TestTrue(TEXT("The city map exists"), FPackageName::DoesPackageExist(kMap))) { return false; }
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	TArray<FName> Deps;
	AR.GetDependencies(FName(kMap), Deps, UE::AssetRegistry::EDependencyCategory::Package);
	int32 Maps = 0;
	for (const FName& D : Deps)
	{
		if (D.ToString().StartsWith(TEXT("/Game/Maps/"))) { ++Maps; AddError(FString::Printf(TEXT("The city map depends on %s"), *D.ToString())); }
	}
	TestEqual(TEXT("Other maps the city map depends on"), Maps, 0);
	return true;
}

// ---------------------------------------------------------------- start and destinations

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Start, "Test.M4City.Start.ThePlayerStartIsOnThePlorzodRamp", M4CITY_FLAGS)
bool FM4Start::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	const APlayerStart* Start = nullptr; int32 N = 0;
	for (TActorIterator<APlayerStart> It(W); It; ++It) { Start = *It; ++N; }
	if (!TestEqual(TEXT("Exactly one PlayerStart"), N, 1)) { return false; }
	const AActor* Ramp = One(W, Tag::Ramp());
	if (!TestNotNull(TEXT("One PlorzodRamp"), Ramp)) { return false; }
	TestTrue(TEXT("The ramp has collision"), CollidingBounds(Ramp).IsValid != 0);

	const FVector S = Start->GetActorLocation();
	const AActor* Hit = nullptr;
	const double D = CastAnything(W, S, FVector(0, 0, -1), kStartAboveRampMaxCm + 5000.0, &Hit);
	TestTrue(TEXT("Straight down from the start there is a surface"), D >= 0.0);
	TestTrue(*FString::Printf(TEXT("That surface is the Plorzod's ramp (it is %s)"), Hit ? *Hit->GetName() : TEXT("nothing")), Hit == Ramp);
	TestTrue(*FString::Printf(TEXT("The start is %.0f cm above the ramp, between the ship's radius %.0f and %.0f"), D, kShipRadiusCm, kStartAboveRampMaxCm), D >= kShipRadiusCm && D <= kStartAboveRampMaxCm);
	TestEqual(TEXT("The ship's sphere at the start overlaps nothing"), Overlaps(W, S, FQuat::Identity, FCollisionShape::MakeSphere((float)kShipRadiusCm)), 0);

	const FVector Launch = Ramp->GetActorForwardVector().GetSafeNormal2D(), Face = Start->GetActorForwardVector().GetSafeNormal2D();
	const double Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Launch, Face), -1.0, 1.0)));
	TestTrue(*FString::Printf(TEXT("The start faces the ramp's launch direction (%.1f degrees off, at most %.0f)"), Deg, kStartYawTolDeg), Deg <= kStartYawTolDeg);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Dest, "Test.M4City.Destinations.ThreeTypesAreReachableThroughOpenAir", M4CITY_FLAGS)
bool FM4Dest::RunTest(const FString&)
{
	UWorld* W = nullptr; FBox Block;
	if (!Open(*this, W, Block)) { return false; }
	const TArray<AActor*> D = WithTag(W, Tag::Destination());
	if (!TestEqual(TEXT("Three destinations"), D.Num(), 3)) { return false; }
	const double R = kShipRadiusCm + kDestMarginCm;
	for (int32 i = 0; i < D.Num(); ++i)
	{
		const AActor* A = D[i];
		const FVector P = A->GetActorLocation();
		const FString Name = A->ActorHasTag(Tag::Balcony()) ? TEXT("Balcony") : A->ActorHasTag(Tag::RooftopPad()) ? TEXT("RooftopPad") : A->ActorHasTag(Tag::StreetDoor()) ? TEXT("StreetDoor") : TEXT("?");
		TestTrue(*FString::Printf(TEXT("%s is inside the block"), *Name), P.X >= Block.Min.X && P.X <= Block.Max.X && P.Y >= Block.Min.Y && P.Y <= Block.Max.Y);
		TestEqual(*FString::Printf(TEXT("%s: nothing overlaps a %.0f cm sphere (ship %.0f + margin %.0f) at the drop ring"), *Name, R, kShipRadiusCm, kDestMarginCm), Overlaps(W, P, FQuat::Identity, FCollisionShape::MakeSphere((float)R)), 0);
		int32 Open = 0;
		for (const FVector& Dir : { FVector(0, 0, 1), FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0) })
		{
			if (SweepClear(W, P, P + Dir * kDestApproachCm, R)) { ++Open; }
		}
		TestTrue(*FString::Printf(TEXT("%s has open air above or beside it for %.0f m (%d of 5 directions clear)"), *Name, kDestApproachCm / 100.0, Open), Open >= 1);
		for (int32 j = i + 1; j < D.Num(); ++j)
		{
			TestTrue(TEXT("Destinations are apart"), FVector::Dist(P, D[j]->GetActorLocation()) >= kMinDestSeparationCm);
		}
	}
	return true;
}

// ---------------------------------------------------------------- idempotent rebuild

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Idem, "Test.M4City.Idempotent.TheSavedMapHoldsNoDuplicates", M4CITY_FLAGS)
bool FM4Idem::RunTest(const FString&)
{
	UWorld* W = Load(*this);
	if (!W) { return false; }
	TSet<FString> Labels;
	int32 DupLabels = 0, Stacked = 0;
	TArray<const AActor*> Tagged;
	const FName Pieces[] = { Tag::Building(), Tag::Megatower(), Tag::Street(), Tag::SkyBridge(), Tag::Ramp(), Tag::Destination(), Tag::TunnelMouth(), Tag::Shaft(), Tag::Plaza(), Tag::Rooftop() };
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		const FString L = It->GetActorLabel();
		if (!L.IsEmpty() && Labels.Contains(L)) { ++DupLabels; AddError(FString::Printf(TEXT("Two actors are labelled %s"), *L)); }
		Labels.Add(L);
		for (const FName& P : Pieces) { if (It->ActorHasTag(P)) { Tagged.Add(*It); break; } }
	}
	TestTrue(TEXT("The map holds tagged pieces at all"), Tagged.Num() > 10);
	for (int32 i = 0; i < Tagged.Num(); ++i)
	{
		for (int32 j = i + 1; j < Tagged.Num(); ++j)
		{
			if (Tagged[i]->GetClass() == Tagged[j]->GetClass() && FVector::Dist(Tagged[i]->GetActorLocation(), Tagged[j]->GetActorLocation()) < kStackCm && Tagged[i]->Tags == Tagged[j]->Tags) { ++Stacked; }
		}
	}
	TestEqual(TEXT("Duplicate actor labels (a doubled build run makes them)"), DupLabels, 0);
	TestEqual(*FString::Printf(TEXT("Tagged pieces of one class stacked within %.0f cm"), kStackCm), Stacked, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM4Script, "Test.M4City.Scripts.TheBuildScriptClearsTheOldBlockAndIsSeeded", M4CITY_FLAGS)
bool FM4Script::RunTest(const FString&)
{
	FString Src;
	if (!TestTrue(*FString::Printf(TEXT("%s is readable"), kScript), FFileHelper::LoadFileToString(Src, *(ScriptsDir() / kScript)))) { return false; }
	TestTrue(TEXT("The script builds /Game/Maps/M4_CityBlock"), Src.Contains(TEXT("M4_CityBlock")));
	TestTrue(TEXT("The script clears the old actors on rebuild (destroy_actor)"), Src.Contains(TEXT("destroy_actor")));
	TestFalse(TEXT("The script does not use time or uuid as a seed or name"), Src.Contains(TEXT("time.time")) || Src.Contains(TEXT("uuid")));
	if (Src.Contains(TEXT("random")))
	{
		TestTrue(TEXT("Randomness goes through a seeded generator (random.Random(seed) or random.seed(...))"), Src.Contains(TEXT("Random(")) || Src.Contains(TEXT(".seed(")));
	}
	for (const TCHAR* T : { TEXT("M4Block"), TEXT("M4Street"), TEXT("M4Building"), TEXT("Megatower"), TEXT("M4Shaft"), TEXT("SkyBridge"), TEXT("M4Plaza"), TEXT("M4Rooftop"), TEXT("PlorzodRamp"), TEXT("M4Destination"), TEXT("TunnelMouth") })
	{
		TestTrue(*FString::Printf(TEXT("The script sets the tag %s"), T), Src.Contains(T));
	}
	return true;
}
