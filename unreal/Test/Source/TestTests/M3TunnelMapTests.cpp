// T-101 (code task T-102): the two new greybox tunnels, read straight from their saved maps. Compiles today (existing API only); fails until the Programmer builds
// /Game/Maps/M3_SauceNebulaBypass and /Game/Maps/M3_PepperoniRingsLoop (names are QA's, see M3TunnelHelpers.h). Spec: Tunnel briefs (M3), Level design rules.
// Every number is the brief's, with a tolerance; see M3MapChecks.h for the ranges. Run:  python tools/ci/run_tests.py Test.M3Tunnel.Sauce   (or .Rings)

#include "M3MapChecks.h"

#define M3MAP_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

// One test per behaviour per tunnel. The test name is Test.M3Tunnel.<Sauce|Rings>.<Behaviour>.
#define M3MAP_PAIR(Fn, Check, Behaviour) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3Sauce##Fn, "Test.M3Tunnel.Sauce." Behaviour, M3MAP_FLAGS) \
	bool FM3Sauce##Fn::RunTest(const FString&) { return M3Map::Check(*this, M3Map::Sauce()); } \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3Rings##Fn, "Test.M3Tunnel.Rings." Behaviour, M3MAP_FLAGS) \
	bool FM3Rings##Fn::RunTest(const FString&) { return M3Map::Check(*this, M3Map::Rings()); }

M3MAP_PAIR(Actors, CheckActors, "MapLoadsWithOneTunnelOneDropRingAndOneStartAtTheJunction")
M3MAP_PAIR(Length, CheckLength, "LengthAndParAreInTheBriefsRangeAndTimerIsParPlus15")
M3MAP_PAIR(Width, CheckWidthAndKinks, "WidthIs100To150MetresWithNoKinks")
M3MAP_PAIR(Lanes, CheckLaneRules, "FiveLanesAreUsedAndOneLaneStaysClearOfAvoidOnlyObjectsAndNeverMoreThanThreeBlocked")
M3MAP_PAIR(Placement, CheckPlacementRules, "NothingDestructibleInTheFirstFiveSecondsNoAvoidOnlyInTheFirstTenAndTheLast150mIsClear")
M3MAP_PAIR(Density, CheckDensity, "TrafficDensityPer100mMatchesTheBriefOverallAndPerPacingBeat")
M3MAP_PAIR(Mix, CheckMix, "TrafficMixCountsMatchTheBrief")
M3MAP_PAIR(Chains, CheckGateChains, "GateChainsHaveTheBriefsCountsPositionsAndSizes")
M3MAP_PAIR(Spacing, CheckGateSpacing, "GateSpacingIs330To500mAndEveryGateIsOffsetByALaneOrHeight")
M3MAP_PAIR(Encounters, CheckEncounters, "EncountersMatchTheBriefTablePercentEntryStyleAndWave")
M3MAP_PAIR(Clearance, CheckEncounterClearance, "NoEncounterInTheFirst10SecondsAndTheLast150mStayClear")
M3MAP_PAIR(Stars, CheckStarThresholds, "StarThresholdsAreSetAndAscendingAndCheapskateIsTenPercentHarder")
M3MAP_PAIR(Fare, CheckFare, "DifficultyGivesTheBriefsFare")

// ---------------------------------------------------------------- per tunnel: the cadence rule differs (Sauce: a chain every 30 s; Rings: every 20 s or less)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3SauceCadence, "Test.M3Tunnel.Sauce.AGateChainAtLeastEvery30SecondsOfFlying", M3MAP_FLAGS)
bool FM3SauceCadence::RunTest(const FString&) { return M3Map::CheckChainCadence(*this, M3Map::Sauce(), 30.f); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3RingsCadence, "Test.M3Tunnel.Rings.AGateChainAtLeastEvery30SecondsAndStartingAtMostEvery22Seconds", M3MAP_FLAGS)
bool FM3RingsCadence::RunTest(const FString&) { return M3Map::CheckChainCadence(*this, M3Map::Rings(), 22.f); }

// ---------------------------------------------------------------- Sauce Nebula Bypass: shape, near-miss alleys, pacing

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3SauceShape, "Test.M3Tunnel.Sauce.WindsInFourOrMoreBendsWithAtLeastTwoDips", M3MAP_FLAGS)
bool FM3SauceShape::RunTest(const FString&)
{
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Map::Sauce().MapPath);
	if (!T) { return false; }
	float TotalDeg = 0.f, ZRange = 0.f;
	const int32 Bends = M3Map::CountBends(T, 25.f, TotalDeg);
	const int32 Dips = M3Map::CountDips(T, 800.f, ZRange);
	TestTrue(FString::Printf(TEXT("Four long S-bends: at least 4 heading runs of 25 degrees or more (%d)"), Bends), Bends >= 4);
	TestTrue(FString::Printf(TEXT("A winding tunnel: at least 270 degrees of total heading change (%.0f)"), TotalDeg), TotalDeg >= 270.f);
	TestTrue(FString::Printf(TEXT("Two gentle dips: at least 2 falling runs of 8 m or more (%d)"), Dips), Dips >= 2);
	float MaxPitch = 0.f;
	for (float D = 0.f; D <= T->GetLengthCm(); D += 1000.f) { MaxPitch = FMath::Max(MaxPitch, FMath::Abs(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(T->GetTunnelFrameAt(D).Forward.Z, -1.f, 1.f))))); }
	TestTrue(FString::Printf(TEXT("The dips are gentle: the tunnel never pitches more than 25 degrees (%.1f)"), MaxPitch), MaxPitch <= 25.f);
	TestTrue(FString::Printf(TEXT("... and the centre line height varies (%.0f cm)"), ZRange), ZRange >= 800.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3SauceAlleys, "Test.M3Tunnel.Sauce.HasThreeNearMissAlleysAtTwentyFortyFiveAndSeventyPercent", M3MAP_FLAGS)
bool FM3SauceAlleys::RunTest(const FString&)
{
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Map::Sauce().MapPath);
	if (!T) { return false; }
	const float Len = T->GetLengthCm();
	for (float Frac : { 0.20f, 0.45f, 0.70f })
	{
		int32 Cruisers = 0, Civilians = 0;
		for (const FTunnelTrafficPlacement& P : T->TrafficPlacements)
		{
			const float F = M3Map::MeetingCm(P) / Len;
			if (FMath::Abs(F - Frac) > 0.05f) { continue; }
			if (P.Type == ETrafficType::StarCruiser) { ++Cruisers; }
			if (P.Type == ETrafficType::Civilian) { ++Civilians; }
		}
		TestTrue(FString::Printf(TEXT("Alley at %.0f%%: a pair of star cruisers (%d) or a lane of crossing civilians (%d)"), Frac * 100.f, Cruisers, Civilians), Cruisers >= 2 || Civilians >= 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3SauceOpening, "Test.M3Tunnel.Sauce.OpeningHasOneStarCruiserAfterTheFirstTenSeconds", M3MAP_FLAGS)
bool FM3SauceOpening::RunTest(const FString&)
{
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Map::Sauce().MapPath);
	if (!T) { return false; }
	const float Len = T->GetLengthCm();
	int32 N = 0;
	for (const FTunnelTrafficPlacement& P : T->TrafficPlacements)
	{
		if (P.Type != ETrafficType::StarCruiser || M3Map::MeetingCm(P) / Len >= 0.20f) { continue; }
		++N;
		const float Frac = M3Map::MeetingCm(P) / Len;
		TestTrue(FString::Printf(TEXT("The opening star cruiser meets the player at %.1f%% (brief: about 17%%)"), Frac * 100.f), Frac >= 0.12f && Frac <= 0.20f);
		TestTrue(TEXT("... after the first 10 s"), M3Map::MeetingCm(P) >= 10.f * M3Map::Cruise && P.DistanceCm >= 10.f * M3Map::Cruise);
	}
	TestEqual(TEXT("A single star cruiser in the opening (0 to 20 percent)"), N, 1);
	return true;
}

// ---------------------------------------------------------------- Pepperoni Rings Loop: coil, pinches, ring crossing

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3RingsShape, "Test.M3Tunnel.Rings.CoilsForAboutTwoAndAHalfTurnsAndDivesThroughTheRingPlaneAtAbout45Percent", M3MAP_FLAGS)
bool FM3RingsShape::RunTest(const FString&)
{
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Map::Rings().MapPath);
	if (!T) { return false; }
	const float Turn = M3Map::TotalTurnDeg(T);
	TestTrue(FString::Printf(TEXT("About two and a half turns (900 degrees): total heading change %.0f is in 720..1300"), Turn), Turn >= 720.f && Turn <= 1300.f);
	const float Len = T->GetLengthCm();
	const float ZBefore = T->GetTunnelFrameAt(Len * 0.38f).Center.Z, ZAfter = T->GetTunnelFrameAt(Len * 0.52f).Center.Z;
	TestTrue(FString::Printf(TEXT("It dives through the ring plane around 45%%: the centre line drops at least 15 m between 38%% and 52%% (%.0f cm)"), ZBefore - ZAfter), ZBefore - ZAfter >= 1500.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3RingsPinches, "Test.M3Tunnel.Rings.HasRingShadowPinchesAtThirtyAndSixtyTwoPercentAtTheMinimumWidth", M3MAP_FLAGS)
bool FM3RingsPinches::RunTest(const FString&)
{
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Map::Rings().MapPath);
	if (!T) { return false; }
	const float Len = T->GetLengthCm();
	for (float Frac : { 0.30f, 0.62f })
	{
		float MinR = 1.0e9f;
		for (float F = Frac - 0.03f; F <= Frac + 0.03f; F += 0.005f) { MinR = FMath::Min(MinR, T->GetRadiusAt(Len * F)); }
		TestTrue(FString::Printf(TEXT("Pinch near %.0f%%: narrowest %.0f m across, the 100 m minimum"), Frac * 100.f, MinR * 2.f / 100.f), MinR <= 5200.f);
		const float Elsewhere = T->GetRadiusAt(Len * (Frac + 0.10f));
		TestTrue(FString::Printf(TEXT("... and the tube is wider 10%% further on (%.0f m)"), Elsewhere * 2.f / 100.f), Elsewhere > MinR + 300.f || Frac > 0.9f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FM3RingsCrossing, "Test.M3Tunnel.Rings.RingCrossingIsAFieldOfMediumRocksAcrossTheLanesWithOneClearLine", M3MAP_FLAGS)
bool FM3RingsCrossing::RunTest(const FString&)
{
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Map::Rings().MapPath);
	if (!T) { return false; }
	const float Len = T->GetLengthCm();
	int32 Rocks = 0;
	bool bRock[5] = { false, false, false, false, false };
	bool bBlocked[5] = { false, false, false, false, false };
	for (const FTunnelTrafficPlacement& P : T->TrafficPlacements)
	{
		const float F = M3Map::MeetingCm(P) / Len;
		if (F < 0.42f || F > 0.50f) { continue; }
		if (P.Type == ETrafficType::MediumAsteroid) { ++Rocks; bRock[(int32)P.Lane] = true; bBlocked[(int32)P.Lane] = true; }
		if (P.Type == ETrafficType::LargeAsteroid || P.Type == ETrafficType::StarCruiser) { bBlocked[(int32)P.Lane] = true; }
	}
	int32 LanesWithRocks = 0, ClearLanes = 0;
	for (int32 i = 0; i < 5; ++i) { if (bRock[i]) { ++LanesWithRocks; } if (!bBlocked[i]) { ++ClearLanes; } }
	TestTrue(FString::Printf(TEXT("A field of at least 15 medium rocks between 42 and 50 percent (%d)"), Rocks), Rocks >= 15);
	TestTrue(FString::Printf(TEXT("Rocks across at least 4 of the 5 lanes (%d)"), LanesWithRocks), LanesWithRocks >= 4);
	TestTrue(FString::Printf(TEXT("One lane stays clear of rocks and boulders through the whole crossing (%d)"), ClearLanes), ClearLanes >= 1);
	return true;
}
