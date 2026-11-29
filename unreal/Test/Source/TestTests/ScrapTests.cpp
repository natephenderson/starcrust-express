// T-090 (code task T-091): scrap (spec work/T-069/m2_round7_spec.md section 1). Drop values, the chunks, the magnet, the loss behind the ship, the HUD counter and pop, the review card total,
// ScrapToCheddar, restart, and "destroying anything never lowers the score" (the world-level score checks are also in RatingRunTests.cpp). API and rules: Round7AHelpers.h.
// NOT AUTOMATED: the glow, the pop and the pull look, the pickup sound, how fast the chunks fly (only "collected before the ship is 3000 cm past" is pinned), the selling and upgrades (M3).

#include "Round7AHelpers.h"

using namespace R7A;

namespace
{
	/** Every live chunk is within MaxCm of Where. */
	bool ChunksNear(UWorld* World, const FVector& Where, float MaxCm)
	{
		for (TActorIterator<AScrapChunk> It(World); It; ++It)
		{
			if (IsValid(*It) && FVector::Dist(It->GetActorLocation(), Where) > MaxCm) { return false; }
		}
		return true;
	}

	/** A static object of Type, Ahead cm in front of the ship and LateralCm to the side of the ship's line, destroyed at once. Returns the scrap collected after RunSec. */
	int32 KillBesideAndCollect(FStyleRig& R, ETrafficType Type, float AheadCm, float LateralCm, float RunSec)
	{
		ATrafficObject* O = PlaceBesideLine(R, Type, AheadCm, LateralCm);
		if (!O || !Kill(O)) { return -1; }
		R.W.Tick(RunSec);
		return R.P->GetScrap();
	}
}

// ---------------------------------------------------------------- data

STYLE_TEST(FScrapValues, "Test.Scrap.Data.EveryTypeDropsItsValue")
bool FScrapValues::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const struct { ETrafficType Type; int32 Value; const TCHAR* Name; } Rows[] = {
		{ ETrafficType::SmallDebris, 1, TEXT("debris") }, { ETrafficType::MediumAsteroid, 1, TEXT("medium asteroid") }, { ETrafficType::Civilian, 5, TEXT("civilian ship") },
		{ ETrafficType::Cargo, 15, TEXT("cargo ship") }, { ETrafficType::LargeAsteroid, 0, TEXT("large asteroid (indestructible)") }, { ETrafficType::StarCruiser, 0, TEXT("star cruiser (indestructible)") } };
	for (const auto& Row : Rows)
	{
		ATrafficObject* O = R.Obj(Row.Type, 20000.f);
		if (!TestNotNull(Row.Name, O)) { return false; }
		TestEqual(FString::Printf(TEXT("%s: scrap value"), Row.Name), O->GetScrapValue(), Row.Value);
	}
	AEnforcerShip* Saucer = SpawnSaucer(R, 20000.f);
	AEnforcerShip* Cruiser = SpawnCruiser(R, 22000.f);
	if (!TestTrue(TEXT("Enforcers spawned (set up)"), Saucer && Cruiser)) { return false; }
	TestEqual(TEXT("Enforcer saucer: 25"), Saucer->GetScrapValue(), 25);
	TestEqual(TEXT("Enforcer cruiser: 60"), Cruiser->GetScrapValue(), 60);
	return true;
}

STYLE_TEST(FScrapDefaults, "Test.Scrap.Data.MagnetRadiusMissDistanceAndTheCheddarRateAreTunablesWithTheSpecDefaults")
bool FScrapDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* Cdo = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Magnet radius 2500 cm"), Cdo->ScrapMagnetRadiusCm, 2500.f);
	TestEqual(TEXT("Lost 3000 cm behind"), Cdo->ScrapMissBehindCm, 3000.f);
	TestEqual(TEXT("1 Cheddar per scrap"), FRunScoreTuning().ScrapToCheddar, 1.f);
	return true;
}

RATING_TEST(FScrapToCheddar, "Test.Scrap.Data.ScrapToCheddarIsOneToOneAndATunable")
bool FScrapToCheddar::RunTest(const FString&)
{
	TestEqual(TEXT("15 scrap is 15 Cheddar"), FRunScoring::ScrapToCheddar(15), 15);
	TestEqual(TEXT("0 is 0"), FRunScoring::ScrapToCheddar(0), 0);
	FRunScoreTuning Tu;
	Tu.ScrapToCheddar = 2.f;
	TestEqual(TEXT("At 2 per scrap, 15 is 30"), FRunScoring::ScrapToCheddar(15, Tu), 30);
	Tu.ScrapToCheddar = 0.5f;
	TestEqual(TEXT("At 0.5 per scrap, 15 is 8 (rounded)"), FRunScoring::ScrapToCheddar(15, Tu), 8);
	return true;
}

// ---------------------------------------------------------------- drops

STYLE_TEST(FScrapDrop, "Test.Scrap.Drop.ADestroyedObjectSpillsChunksWorthItsValueAtTheWreck")
bool FScrapDrop::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::MediumAsteroid, ETrafficType::Civilian, ETrafficType::Cargo })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("No chunks to start with"), ChunkCountLive(R.W.World), 0);
		ATrafficObject* O = R.Obj(Type, 30000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		const int32 Want = O->GetScrapValue();
		const FVector Wreck = O->GetActorLocation();
		TestEqual(FString::Printf(TEXT("Type %d: the chunks of the kill sum to its value"), static_cast<int32>(Type)), DropOf(R, O), Want);
		TestTrue(FString::Printf(TEXT("Type %d: they pop out at the wreck (within 1000 cm of it)"), static_cast<int32>(Type)), ChunksNear(R.W.World, Wreck, 1000.f));
		TestTrue(FString::Printf(TEXT("Type %d: at least one chunk"), static_cast<int32>(Type)), ChunkCountLive(R.W.World) >= 1);
		// A destroyed object drops once.
		O->ApplyLaserHit();
		TestEqual(FString::Printf(TEXT("Type %d: a hit on the wreck drops nothing more"), static_cast<int32>(Type)), ChunkValueLive(R.W.World), Want);
	}
	return true;
}

STYLE_TEST(FScrapDropEnforcers, "Test.Scrap.Drop.AnEnforcerSaucerDropsTwentyFiveAndACruiserSixty")
bool FScrapDropEnforcers::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		AEnforcerShip* E = SpawnSaucer(R, 30000.f);
		if (!TestNotNull(TEXT("Saucer"), E)) { return false; }
		TestEqual(TEXT("Saucer: 25"), DropOf(R, E), 25);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		AEnforcerShip* E = SpawnCruiser(R, 30000.f);
		if (!TestNotNull(TEXT("Cruiser"), E)) { return false; }
		TestEqual(TEXT("Cruiser: 60"), DropOf(R, E), 60);
	}
	return true;
}

STYLE_TEST(FScrapDropOnlyOnKill, "Test.Scrap.Drop.OnlyADestructionDropsScrap")
bool FScrapDropOnlyOnKill::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* Tough = R.Obj(ETrafficType::Cargo, 30000.f);
	if (!TestTrue(TEXT("A cargo ship takes several hits (set up)"), Tough && Tough->GetToughness() >= 2)) { return false; }
	TestFalse(TEXT("The first hit does not destroy it (set up)"), Tough->ApplyLaserHit());
	TestEqual(TEXT("Damage alone drops nothing"), ChunkCountLive(R.W.World), 0);
	ATrafficObject* Rock = R.Obj(ETrafficType::LargeAsteroid, 32000.f);
	if (!TestNotNull(TEXT("Large asteroid"), Rock)) { return false; }
	TestFalse(TEXT("A bolt on the indestructible rock does nothing (set up)"), Rock->ApplyLaserHit());
	TestEqual(TEXT("A blocked bolt drops nothing"), ChunkCountLive(R.W.World), 0);
	// A collision with a live object is not a kill either.
	R.Obj(ETrafficType::MediumAsteroid, 3000.f);
	R.W.Tick(1.5f);
	TestTrue(TEXT("The ship rammed it (set up)"), R.P->GetHull() < R.P->GetMaxHull());
	TestEqual(TEXT("A collision drops nothing"), ChunkCountLive(R.W.World), 0);
	TestEqual(TEXT("and the ship has no scrap"), R.P->GetScrap(), 0);
	return true;
}

STYLE_TEST(FScrapCargoCloud, "Test.Scrap.Drop.ACargoKillDropsFifteenAndStillSpillsItsCloud")
bool FScrapCargoCloud::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::Cargo, 30000.f);
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	TestEqual(TEXT("15 scrap"), DropOf(R, O), 15);
	int32 Clouds = 0;
	for (TActorIterator<ACargoCloud> It(R.W.World); It; ++It) { ++Clouds; }
	TestEqual(TEXT("and the cargo cloud stays"), Clouds, 1);
	return true;
}

// ---------------------------------------------------------------- collecting

STYLE_TEST(FScrapDirectKill, "Test.Scrap.Collect.AKillRightAheadOfTheShipIsAlmostAllCollected")
bool FScrapDirectKill::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::Cargo, ETrafficType::Civilian })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		ATrafficObject* O = R.Obj(Type, 4000.f);   // 40 m ahead on the line: the ship flies through the wreck
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		const int32 Value = O->GetScrapValue();
		if (!TestTrue(TEXT("Destroyed (set up)"), Kill(O))) { return false; }
		R.W.Tick(3.f);
		const int32 Got = R.P->GetScrap();
		TestTrue(FString::Printf(TEXT("Type %d: collected %d of %d (at least 80 percent, never more)"), static_cast<int32>(Type), Got, Value), Got >= FMath::CeilToInt(Value * 0.8f) && Got <= Value);
		TestEqual(TEXT("None of it is left floating about"), ChunkValueLive(R.W.World), 0);
	}
	return true;
}

STYLE_TEST(FScrapFarKill, "Test.Scrap.Collect.AKillFarAheadIsCollectedAsYouFlyThrough")
bool FScrapFarKill::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::Cargo, 25000.f);   // 250 m ahead, about 2.3 s away
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	if (!TestTrue(TEXT("Destroyed (set up)"), Kill(O))) { return false; }
	R.W.Tick(0.5f);
	TestEqual(TEXT("Nothing collected while it is still far (set up)"), R.P->GetScrap(), 0);
	R.W.Tick(4.f);
	TestTrue(FString::Printf(TEXT("Flying through the wreck collects it (%d of 15)"), R.P->GetScrap()), R.P->GetScrap() >= 12 && R.P->GetScrap() <= 15);
	return true;
}

STYLE_TEST(FScrapMagnet, "Test.Scrap.Collect.ChunksWithinTheMagnetRadiusFlyToTheShipAndOnesOutsideAreMissed")
bool FScrapMagnet::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		const int32 Got = KillBesideAndCollect(R, ETrafficType::Cargo, 12000.f, 1500.f, 4.f);
		TestTrue(FString::Printf(TEXT("A wreck 15 m to the side of the line is inside the 25 m magnet: collected (%d of 15)"), Got), Got >= 12 && Got <= 15);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		const int32 Got = KillBesideAndCollect(R, ETrafficType::Cargo, 12000.f, 3800.f, 4.f);
		TestEqual(TEXT("A wreck 38 m to the side is outside the magnet: none collected"), Got, 0);
		R.W.Tick(3.f);
		TestEqual(TEXT("and it stays missed"), R.P->GetScrap(), 0);
	}
	return true;
}

STYLE_TEST(FScrapMagnetTunable, "Test.Scrap.Collect.TheMagnetRadiusIsReadLive")
bool FScrapMagnetTunable::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		R.P->ScrapMagnetRadiusCm = 5500.f;
		const int32 Got = KillBesideAndCollect(R, ETrafficType::Cargo, 12000.f, 3800.f, 4.f);
		TestTrue(FString::Printf(TEXT("With a 55 m magnet the 38 m wreck is collected (%d of 15)"), Got), Got >= 12 && Got <= 15);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		R.P->ScrapMagnetRadiusCm = 500.f;
		const int32 Got = KillBesideAndCollect(R, ETrafficType::Cargo, 12000.f, 1500.f, 4.f);
		TestEqual(TEXT("With a 5 m magnet the 15 m wreck is missed"), Got, 0);
	}
	return true;
}

STYLE_TEST(FScrapBehind, "Test.Scrap.Collect.ChunksMoreThanThirtyMetresBehindTheShipAreLost")
bool FScrapBehind::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		R.W.Tick(3.f);   // well into the tunnel
		ATrafficObject* O = R.Obj(ETrafficType::Cargo, -9000.f);   // 90 m behind the ship, on the line
		if (!TestNotNull(TEXT("Object behind the ship"), O)) { return false; }
		if (!TestTrue(TEXT("Destroyed (set up)"), Kill(O))) { return false; }
		R.W.Tick(StyleTest::Frame * 2.f);
		TestEqual(TEXT("A chunk that far behind is lost at once: nothing live"), ChunkValueLive(R.W.World), 0);
		R.W.Tick(3.f);
		TestEqual(TEXT("and nothing was collected"), R.P->GetScrap(), 0);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		R.P->ScrapMissBehindCm = 30000.f;
		R.W.Tick(3.f);
		ATrafficObject* O = R.Obj(ETrafficType::Cargo, -9000.f);
		if (!TestNotNull(TEXT("Object behind the ship"), O)) { return false; }
		if (!TestTrue(TEXT("Destroyed (set up)"), Kill(O))) { return false; }
		R.W.Tick(StyleTest::Frame * 2.f);
		TestEqual(TEXT("With a 300 m limit the chunks are still there (the miss distance is read live)"), ChunkValueLive(R.W.World), 15);
		R.W.Tick(5.f);
		TestEqual(TEXT("and once the ship is 300 m past them they are lost"), ChunkValueLive(R.W.World), 0);
		TestEqual(TEXT("never collected"), R.P->GetScrap(), 0);
	}
	return true;
}

// ---------------------------------------------------------------- HUD

STYLE_TEST(FScrapHud, "Test.Scrap.Hud.ShowsTheCounterAndAPopOnEachPickup")
bool FScrapHud::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The counter starts at 0"), Hud->GetHudData().ScrapCount, 0);
	TestFalse(TEXT("No pop yet"), Hud->GetHudData().bScrapPop);
	TestEqual(TEXT("The label is UI_HUD_SCRAP"), Hud->GetHudData().ScrapLabel, StyleTest::Ui(TEXT("UI_HUD_SCRAP")));
	TestTrue(TEXT("and the row exists (not the raw id; the Writer adds it, T-089)"), !Hud->GetHudData().ScrapLabel.IsEmpty() && Hud->GetHudData().ScrapLabel != TEXT("UI_HUD_SCRAP"));
	TestTrue(TEXT("No pickup yet: the timer says never"), R.P->GetSecondsSinceScrapPickup() > 1.0e5f);

	ATrafficObject* O = R.Obj(ETrafficType::Cargo, 12000.f);
	if (!TestTrue(TEXT("Destroyed (set up)"), O && Kill(O))) { return false; }
	for (int32 i = 0; i < 5 * 60 && R.P->GetScrap() == 0; ++i) { R.W.Tick(StyleTest::Frame); }
	if (!TestTrue(TEXT("A pickup happened (set up)"), R.P->GetScrap() > 0)) { return false; }
	R.W.Tick(0.2f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The counter follows the pawn"), Hud->GetHudData().ScrapCount, R.P->GetScrap());
	TestTrue(TEXT("The pop shows right after a pickup"), Hud->GetHudData().bScrapPop);
	TestTrue(FString::Printf(TEXT("The pickup timer is young (%f)"), R.P->GetSecondsSinceScrapPickup()), R.P->GetSecondsSinceScrapPickup() < 1.f);
	R.W.Tick(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("The pop is gone after 3 s"), Hud->GetHudData().bScrapPop);
	TestEqual(TEXT("The counter stays"), Hud->GetHudData().ScrapCount, R.P->GetScrap());

	Hud->UpdateHudData(nullptr, nullptr);
	TestEqual(TEXT("Null pawn: 0"), Hud->GetHudData().ScrapCount, 0);
	return true;
}

// ---------------------------------------------------------------- the review card

RATING_TEST(FScrapReview, "Test.Scrap.Review.TheCardShowsTheScrapTotalAndItsSaleValue")
bool FScrapReview::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD"), Hud)) { return false; }
	R.Start();
	ATrafficObject* O = R.PlaceAt(ETrafficType::Cargo, 20000.f);
	R.W.Tick(0.2f);
	if (!TestTrue(TEXT("Destroyed (set up)"), O && R7A::Kill(O))) { return false; }
	R.W.Tick(4.f);
	const int32 Scrap = R.P->GetScrap();
	if (!TestTrue(FString::Printf(TEXT("Scrap was collected (%d, set up)"), Scrap), Scrap >= 12)) { return false; }
	const FTunnelRunOutcome O2 = R.Deliver();
	TestTrue(TEXT("Delivered"), O2.bDelivered);
	TestEqual(TEXT("The outcome carries the scrap"), O2.ScrapCollected, Scrap);
	TestEqual(TEXT("and its sale value at 1 Cheddar per scrap"), O2.ScrapCheddar, Scrap);
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("The card is shown"), D.bReviewShown);
	TestEqual(TEXT("The card shows the scrap"), D.ReviewScrap, Scrap);
	TestEqual(TEXT("and its Cheddar value"), D.ReviewScrapCheddar, Scrap);
	TestTrue(FString::Printf(TEXT("'Scrap salvaged: N' has the number in it (got '%s')"), *D.ReviewScrapText), D.ReviewScrapText.Contains(FString::FromInt(Scrap)) && D.ReviewScrapText != TEXT("UI_REVIEW_SCRAP"));
	TestEqual(TEXT("Scrap is not paid yet: the Cheddar total is just the payout"), FDriverProfile::Get().GetCheddar(), O2.Payout);
	return true;
}

RATING_TEST(FScrapReviewRate, "Test.Scrap.Review.TheSaleValueFollowsTheTunnelsScrapToCheddarRate")
bool FScrapReviewRate::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->ScoreTuning.ScrapToCheddar = 2.f;
	R.Start();
	ATrafficObject* O = R.PlaceAt(ETrafficType::Cargo, 20000.f);
	R.W.Tick(0.2f);
	if (!TestTrue(TEXT("Destroyed (set up)"), O && R7A::Kill(O))) { return false; }
	R.W.Tick(4.f);
	const int32 Scrap = R.P->GetScrap();
	if (!TestTrue(TEXT("Scrap was collected (set up)"), Scrap >= 12)) { return false; }
	const FTunnelRunOutcome Out = R.Deliver();
	TestEqual(TEXT("Twice the Cheddar"), Out.ScrapCheddar, Scrap * 2);
	return true;
}

RATING_TEST(FScrapReviewFail, "Test.Scrap.Review.AFailedRunStillReportsItsScrap")
bool FScrapReviewFail::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	ATrafficObject* O = R.PlaceAt(ETrafficType::Civilian, 20000.f);
	R.W.Tick(0.2f);
	if (!TestTrue(TEXT("Destroyed (set up)"), O && R7A::Kill(O))) { return false; }
	R.W.Tick(4.f);
	const int32 Scrap = R.P->GetScrap();
	if (!TestTrue(TEXT("Scrap was collected (set up)"), Scrap >= 4)) { return false; }
	R.T->FailRun(ERunFailReason::OutOfTime);
	TestEqual(TEXT("The fail outcome reports the scrap"), R.T->GetRunOutcome().ScrapCollected, Scrap);
	return true;
}

RATING_TEST(FScrapNeverLowersTheScore, "Test.Scrap.Review.DestroyingAnythingNeverLowersTheScoreStarsOrReview")
bool FScrapNeverLowersTheScore::RunTest(const FString&)
{
	auto Play = [](bool bKill)
	{
		FRunRig R;
		FTunnelRunOutcome Out;
		if (!R.Valid()) { return Out; }
		R.T->StarThresholds = { 50.f, 100.f, 150.f, 200.f };
		R.Start();
		ATrafficObject* A = R.PlaceAt(ETrafficType::Civilian, 40000.f);
		ATrafficObject* B = R.PlaceAt(ETrafficType::Cargo, 50000.f, ETunnelLane::Left);
		ATrafficObject* C = R.PlaceAt(ETrafficType::MediumAsteroid, 60000.f, ETunnelLane::Right);
		R.W.Tick(1.f);
		if (bKill) { R7A::Kill(A); R7A::Kill(B); R7A::Kill(C); }
		R.W.Tick(2.f);
		return R.Deliver();
	};
	const FTunnelRunOutcome Quiet = Play(false), Busy = Play(true);
	if (!TestTrue(TEXT("Both delivered (set up)"), Quiet.bDelivered && Busy.bDelivered)) { return false; }
	TestNearlyEqual(TEXT("The same score"), Busy.Score, Quiet.Score, 0.05f);
	TestEqual(TEXT("The same stars"), Busy.Stars, Quiet.Stars);
	TestNearlyEqual(TEXT("The same condition"), Busy.PizzaCondition, Quiet.PizzaCondition, 0.0001f);
	TestTrue(TEXT("The kills paid scrap (set up)"), Busy.ScrapCollected > 0 && Quiet.ScrapCollected == 0);
	TestEqual(TEXT("and the pay is the same"), Busy.Payout, Quiet.Payout);
	return true;
}

// ---------------------------------------------------------------- restart

STYLE_TEST(FScrapRestart, "Test.Scrap.Restart.RestartRunRemovesTheChunksAndZeroesTheScrap")
bool FScrapRestart::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* A = R.Obj(ETrafficType::Cargo, 12000.f);
	if (!TestTrue(TEXT("Destroyed (set up)"), A && Kill(A))) { return false; }
	for (int32 i = 0; i < 5 * 60 && R.P->GetScrap() == 0; ++i) { R.W.Tick(StyleTest::Frame); }
	if (!TestTrue(TEXT("Some scrap collected (set up)"), R.P->GetScrap() > 0)) { return false; }
	ATrafficObject* B = R.Obj(ETrafficType::Civilian, 30000.f);
	if (!TestTrue(TEXT("A second wreck, chunks still out there (set up)"), B && Kill(B) && ChunkCountLive(R.W.World) > 0)) { return false; }
	R.T->RestartRun();
	TestEqual(TEXT("The scrap is back to 0"), R.P->GetScrap(), 0);
	TestEqual(TEXT("No chunks are left"), ChunkCountLive(R.W.World), 0);
	TestTrue(TEXT("The pickup pop timer is reset"), R.P->GetSecondsSinceScrapPickup() > 1.0e5f);
	return true;
}
