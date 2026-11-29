// T-099 (code task T-100): the Garage (Design Doc: Currency and the Garage, Garage upgrades (M3), Starter cosmetics (M3)): upgrade prices and levels, what each level does to the ship,
// selling scrap, the 12 cosmetics, buy and equip. Profile rules are pure (no disk); the ship tests use a bare pawn or a run. API contract: M3Helpers.h.

#include "M3Helpers.h"
#include "EnforcerTestHelpers.h"
using namespace M3;

namespace
{
	UStarcrustSaveGame* NewProfile()
	{
		UStarcrustSaveGame* P = NewObject<UStarcrustSaveGame>(GetTransientPackage());
		return P;
	}

	constexpr int32 AllUpgrades[] = { 0, 1, 2, 3, 4, 5, 6 };

	TArray<int32> Levels(int32 Level)
	{
		TArray<int32> L;
		L.Init(Level, 7);
		return L;
	}

	/** Levels with one upgrade set and the others 0. */
	TArray<int32> OnlyLevel(EUpgradeId Id, int32 Level)
	{
		TArray<int32> L;
		L.Init(0, 7);
		L[static_cast<int32>(Id)] = Level;
		return L;
	}
}

// ---------------------------------------------------------------- upgrades: prices and rules

M3_TEST(FM3UpgradePrices, "Test.Garage.Upgrades.EveryLevelCosts150And300And600And1200And2400")
bool FM3UpgradePrices::RunTest(const FString&)
{
	const int32 Prices[] = { 150, 300, 600, 1200, 2400 };
	for (int32 L = 1; L <= 5; ++L) { TestEqual(*FString::Printf(TEXT("Level %d"), L), FMetaRules::UpgradePrice(L), Prices[L - 1]); }
	TestEqual(TEXT("Level 0 has no price"), FMetaRules::UpgradePrice(0), 0);
	TestEqual(TEXT("Level 6 does not exist"), FMetaRules::UpgradePrice(6), 0);
	TestEqual(TEXT("5 levels"), FMetaRules::MaxUpgradeLevel, 5);
	int32 Total = 0;
	for (int32 L = 1; L <= 5; ++L) { Total += FMetaRules::UpgradePrice(L); }
	TestEqual(TEXT("One upgrade to level 5 costs 4,650 (7 of them: 32,550)"), Total, 4650);
	return true;
}

M3_TEST(FM3UpgradesNewGame, "Test.Garage.Upgrades.ANewGameHasSevenUpgradesAtLevelZero")
bool FM3UpgradesNewGame::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	TestEqual(TEXT("7 upgrade levels stored"), P->UpgradeLevels.Num(), 7);
	for (int32 i : AllUpgrades) { TestEqual(*FString::Printf(TEXT("Upgrade %d"), i), P->GetUpgradeLevel(static_cast<EUpgradeId>(i)), 0); }
	return true;
}

M3_TEST(FM3BuyUpgrade, "Test.Garage.Upgrades.BuyingSpendsTheCheddarAndRaisesTheLevelByOne")
bool FM3BuyUpgrade::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 1000;
	P->TotalCheddarEarned = 1000;
	TestTrue(TEXT("Ok"), P->BuyUpgrade(EUpgradeId::Engine) == EGarageResult::Ok);
	TestEqual(TEXT("Engine level 1"), P->GetUpgradeLevel(EUpgradeId::Engine), 1);
	TestEqual(TEXT("1000 - 150"), P->Cheddar, 850);
	TestTrue(TEXT("Ok again"), P->BuyUpgrade(EUpgradeId::Engine) == EGarageResult::Ok);
	TestEqual(TEXT("Engine level 2"), P->GetUpgradeLevel(EUpgradeId::Engine), 2);
	TestEqual(TEXT("850 - 300"), P->Cheddar, 550);
	TestEqual(TEXT("Other upgrades untouched"), P->GetUpgradeLevel(EUpgradeId::HullPlating), 0);
	TestEqual(TEXT("Spending does not lower the total earned (rank)"), P->TotalCheddarEarned, 1000);
	return true;
}

M3_TEST(FM3BuyUpgradeNotEnough, "Test.Garage.Upgrades.NotEnoughCheddarRefusesAndChangesNothing")
bool FM3BuyUpgradeNotEnough::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 149;
	TestTrue(TEXT("149 < 150"), P->BuyUpgrade(EUpgradeId::Brakes) == EGarageResult::NotEnoughCheddar);
	TestEqual(TEXT("Level 0"), P->GetUpgradeLevel(EUpgradeId::Brakes), 0);
	TestEqual(TEXT("Cheddar unchanged"), P->Cheddar, 149);
	P->Cheddar = 150;
	TestTrue(TEXT("Exactly 150 is enough"), P->BuyUpgrade(EUpgradeId::Brakes) == EGarageResult::Ok);
	TestEqual(TEXT("Down to 0"), P->Cheddar, 0);
	P->Cheddar = 299;
	TestTrue(TEXT("Level 2 needs 300"), P->BuyUpgrade(EUpgradeId::Brakes) == EGarageResult::NotEnoughCheddar);
	TestEqual(TEXT("Still level 1"), P->GetUpgradeLevel(EUpgradeId::Brakes), 1);
	TestEqual(TEXT("Cheddar unchanged"), P->Cheddar, 299);
	return true;
}

M3_TEST(FM3BuyUpgradeMax, "Test.Garage.Upgrades.NothingCanBePastLevelFive")
bool FM3BuyUpgradeMax::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 4650 + 5000;
	for (int32 L = 1; L <= 5; ++L)
	{
		TestTrue(*FString::Printf(TEXT("Level %d bought"), L), P->BuyUpgrade(EUpgradeId::LaserCoil) == EGarageResult::Ok);
	}
	TestEqual(TEXT("Level 5"), P->GetUpgradeLevel(EUpgradeId::LaserCoil), 5);
	TestEqual(TEXT("Spent 150 + 300 + 600 + 1200 + 2400"), P->Cheddar, 5000);
	TestTrue(TEXT("A sixth is refused as Max Level"), P->BuyUpgrade(EUpgradeId::LaserCoil) == EGarageResult::MaxLevel);
	TestEqual(TEXT("Still level 5"), P->GetUpgradeLevel(EUpgradeId::LaserCoil), 5);
	TestEqual(TEXT("Nothing charged"), P->Cheddar, 5000);
	return true;
}

M3_TEST(FM3BuyEveryUpgrade, "Test.Garage.Upgrades.AllSevenUpgradesAreIndependentAndCostThirtyTwoThousandFiveHundredFiftyInTotal")
bool FM3BuyEveryUpgrade::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 32550;
	for (int32 i : AllUpgrades)
	{
		for (int32 L = 1; L <= 5; ++L) { TestTrue(TEXT("Bought"), P->BuyUpgrade(static_cast<EUpgradeId>(i)) == EGarageResult::Ok); }
	}
	TestEqual(TEXT("32,550 spent exactly"), P->Cheddar, 0);
	for (int32 i : AllUpgrades) { TestEqual(*FString::Printf(TEXT("Upgrade %d at 5"), i), P->GetUpgradeLevel(static_cast<EUpgradeId>(i)), 5); }
	return true;
}

// ---------------------------------------------------------------- upgrades: what the levels do

namespace
{
	struct FRow { int32 Level; float Value; };

	/** Checks one tunnable of a bare pawn (and its flight model copy when given) at every level against the doc table. */
	template <class TGet>
	void CheckTunable(FAutomationTestBase& T, const TCHAR* Name, EUpgradeId Id, const FRow (&Rows)[6], TGet Get)
	{
		for (const FRow& Row : Rows)
		{
			FQaPlayerWorld W;
			ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
			if (!T.TestNotNull(TEXT("Pawn"), P)) { return; }
			P->ApplyUpgradeLevels(OnlyLevel(Id, Row.Level));
			T.TestNearlyEqual(*FString::Printf(TEXT("%s at level %d"), Name, Row.Level), Get(P), Row.Value, FMath::Max(0.0001f, FMath::Abs(Row.Value) * 0.00002f));
		}
	}
}

M3_TEST(FM3EngineLevels, "Test.Garage.Effects.EngineRaisesTopSpeedAndBoostSpeedFourPercentPerLevel")
bool FM3EngineLevels::RunTest(const FString&)
{
	const FRow Top[6] = { { 0, 11000.f }, { 1, 11440.f }, { 2, 11880.f }, { 3, 12320.f }, { 4, 12760.f }, { 5, 13200.f } };
	const FRow Boost[6] = { { 0, 16500.f }, { 1, 17160.f }, { 2, 17820.f }, { 3, 18480.f }, { 4, 19140.f }, { 5, 19800.f } };
	CheckTunable(*this, TEXT("Pawn TopSpeed"), EUpgradeId::Engine, Top, [](ACrustBucketPawn* P) { return P->TopSpeed; });
	CheckTunable(*this, TEXT("Pawn BoostSpeed"), EUpgradeId::Engine, Boost, [](ACrustBucketPawn* P) { return P->BoostSpeed; });
	CheckTunable(*this, TEXT("Flight model TopSpeed"), EUpgradeId::Engine, Top, [](ACrustBucketPawn* P) { return P->GetFlightModel().TopSpeed; });
	CheckTunable(*this, TEXT("Flight model BoostSpeed"), EUpgradeId::Engine, Boost, [](ACrustBucketPawn* P) { return P->GetFlightModel().BoostSpeed; });
	for (int32 L = 0; L <= 5; ++L)
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
		if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
		P->ApplyUpgradeLevels(OnlyLevel(EUpgradeId::Engine, L));
		TestNearlyEqual(*FString::Printf(TEXT("Level %d: boost speed is 1.5 x top speed"), L), P->BoostSpeed, P->TopSpeed * 1.5f, 1.f);
	}
	return true;
}

M3_TEST(FM3BoostTankLevels, "Test.Garage.Effects.BoostTankLowersTheDrainAndRaisesTheRefill")
bool FM3BoostTankLevels::RunTest(const FString&)
{
	const FRow Drain[6] = { { 0, 0.125f }, { 1, 0.1175f }, { 2, 0.110f }, { 3, 0.1025f }, { 4, 0.095f }, { 5, 0.0875f } };
	const FRow Refill[6] = { { 0, 0.05f }, { 1, 0.055f }, { 2, 0.060f }, { 3, 0.065f }, { 4, 0.070f }, { 5, 0.075f } };
	CheckTunable(*this, TEXT("BoostDrainPerSec"), EUpgradeId::BoostTank, Drain, [](ACrustBucketPawn* P) { return P->BoostDrainPerSec; });
	CheckTunable(*this, TEXT("BoostRefillPerSec"), EUpgradeId::BoostTank, Refill, [](ACrustBucketPawn* P) { return P->BoostRefillPerSec; });
	CheckTunable(*this, TEXT("Flight model BoostDrainPerSec"), EUpgradeId::BoostTank, Drain, [](ACrustBucketPawn* P) { return P->GetFlightModel().BoostDrainPerSec; });
	CheckTunable(*this, TEXT("Flight model BoostRefillPerSec"), EUpgradeId::BoostTank, Refill, [](ACrustBucketPawn* P) { return P->GetFlightModel().BoostRefillPerSec; });
	return true;
}

M3_TEST(FM3SteeringBrakesLevels, "Test.Garage.Effects.SteeringAndBrakesFollowTheTable")
bool FM3SteeringBrakesLevels::RunTest(const FString&)
{
	const FRow Turn[6] = { { 0, 63.f }, { 1, 66.f }, { 2, 69.f }, { 3, 72.f }, { 4, 75.f }, { 5, 78.f } };
	const FRow Lag[6] = { { 0, 0.30f }, { 1, 0.28f }, { 2, 0.26f }, { 3, 0.24f }, { 4, 0.22f }, { 5, 0.20f } };
	const FRow Brake[6] = { { 0, 8000.f }, { 1, 8800.f }, { 2, 9600.f }, { 3, 10400.f }, { 4, 11200.f }, { 5, 12000.f } };
	CheckTunable(*this, TEXT("TurnRate"), EUpgradeId::Steering, Turn, [](ACrustBucketPawn* P) { return P->TurnRate; });
	CheckTunable(*this, TEXT("VelocityLagSec"), EUpgradeId::Steering, Lag, [](ACrustBucketPawn* P) { return P->VelocityLagSec; });
	CheckTunable(*this, TEXT("Flight model TurnRate"), EUpgradeId::Steering, Turn, [](ACrustBucketPawn* P) { return P->GetFlightModel().TurnRate; });
	CheckTunable(*this, TEXT("Flight model VelocityLagSec"), EUpgradeId::Steering, Lag, [](ACrustBucketPawn* P) { return P->GetFlightModel().VelocityLagSec; });
	CheckTunable(*this, TEXT("BrakeDecel"), EUpgradeId::Brakes, Brake, [](ACrustBucketPawn* P) { return P->BrakeDecel; });
	CheckTunable(*this, TEXT("Flight model BrakeDecel"), EUpgradeId::Brakes, Brake, [](ACrustBucketPawn* P) { return P->GetFlightModel().BrakeDecel; });
	return true;
}

M3_TEST(FM3HullLevels, "Test.Garage.Effects.HullPlatingAddsTenMaxHullPerLevel")
bool FM3HullLevels::RunTest(const FString&)
{
	const FRow Hull[6] = { { 0, 100.f }, { 1, 110.f }, { 2, 120.f }, { 3, 130.f }, { 4, 140.f }, { 5, 150.f } };
	CheckTunable(*this, TEXT("MaxHull"), EUpgradeId::HullPlating, Hull, [](ACrustBucketPawn* P) { return P->GetMaxHull(); });
	return true;
}

M3_TEST(FM3LaserCoilLevels, "Test.Garage.Effects.LaserCoilLengthensTheFireTimeAndSpeedsTheCooling")
bool FM3LaserCoilLevels::RunTest(const FString&)
{
	const FRow Full[6] = { { 0, 4.0f }, { 1, 4.4f }, { 2, 4.8f }, { 3, 5.2f }, { 4, 5.6f }, { 5, 6.0f } };
	const FRow Cool[6] = { { 0, 0.25f }, { 1, 0.28f }, { 2, 0.31f }, { 3, 0.34f }, { 4, 0.37f }, { 5, 0.40f } };
	CheckTunable(*this, TEXT("LaserFullSeconds"), EUpgradeId::LaserCoil, Full, [](ACrustBucketPawn* P) { return P->LaserFullSeconds; });
	CheckTunable(*this, TEXT("LaserCoolPerSec"), EUpgradeId::LaserCoil, Cool, [](ACrustBucketPawn* P) { return P->LaserCoolPerSec; });
	return true;
}

M3_TEST(FM3ScrapMagnetLevels, "Test.Garage.Effects.ScrapMagnetWidensThePullAndTheMissDistance")
bool FM3ScrapMagnetLevels::RunTest(const FString&)
{
	const FRow Radius[6] = { { 0, 2500.f }, { 1, 3000.f }, { 2, 3500.f }, { 3, 4000.f }, { 4, 4500.f }, { 5, 5000.f } };
	const FRow Miss[6] = { { 0, 3000.f }, { 1, 3300.f }, { 2, 3600.f }, { 3, 3900.f }, { 4, 4200.f }, { 5, 4500.f } };
	CheckTunable(*this, TEXT("ScrapMagnetRadiusCm"), EUpgradeId::ScrapMagnet, Radius, [](ACrustBucketPawn* P) { return P->ScrapMagnetRadiusCm; });
	CheckTunable(*this, TEXT("ScrapMissBehindCm"), EUpgradeId::ScrapMagnet, Miss, [](ACrustBucketPawn* P) { return P->ScrapMissBehindCm; });
	return true;
}

M3_TEST(FM3UpgradesAreIndependent, "Test.Garage.Effects.OneUpgradeLeavesEveryOtherTunableAlone")
bool FM3UpgradesAreIndependent::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* Base = W.Spawn<ACrustBucketPawn>();
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestTrue(TEXT("Pawns"), Base && P)) { return false; }
	P->ApplyUpgradeLevels(OnlyLevel(EUpgradeId::HullPlating, 5));
	TestNearlyEqual(TEXT("TopSpeed"), P->TopSpeed, Base->TopSpeed, 0.01f);
	TestNearlyEqual(TEXT("TurnRate"), P->TurnRate, Base->TurnRate, 0.01f);
	TestNearlyEqual(TEXT("BrakeDecel"), P->BrakeDecel, Base->BrakeDecel, 0.01f);
	TestNearlyEqual(TEXT("LaserFullSeconds"), P->LaserFullSeconds, Base->LaserFullSeconds, 0.0001f);
	TestNearlyEqual(TEXT("ScrapMagnetRadiusCm"), P->ScrapMagnetRadiusCm, Base->ScrapMagnetRadiusCm, 0.01f);
	TestNearlyEqual(TEXT("BoostDrainPerSec"), P->BoostDrainPerSec, Base->BoostDrainPerSec, 0.00001f);
	return true;
}

M3_TEST(FM3UpgradesDoNotStack, "Test.Garage.Effects.ApplyingLevelsIsAbsoluteSoFiveThenZeroIsTheBaseAgain")
bool FM3UpgradesDoNotStack::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	const float Top = P->TopSpeed, Turn = P->TurnRate, Hull = P->GetMaxHull(), Full = P->LaserFullSeconds, Mag = P->ScrapMagnetRadiusCm;
	P->ApplyUpgradeLevels(Levels(5));
	TestNearlyEqual(TEXT("All at 5: TopSpeed"), P->TopSpeed, 13200.f, 0.5f);
	P->ApplyUpgradeLevels(Levels(5));
	TestNearlyEqual(TEXT("Applied twice: still 13200"), P->TopSpeed, 13200.f, 0.5f);
	TestNearlyEqual(TEXT("Applied twice: MaxHull 150"), P->GetMaxHull(), 150.f, 0.01f);
	P->ApplyUpgradeLevels(Levels(0));
	TestNearlyEqual(TEXT("Back to level 0: TopSpeed"), P->TopSpeed, Top, 0.5f);
	TestNearlyEqual(TEXT("TurnRate"), P->TurnRate, Turn, 0.01f);
	TestNearlyEqual(TEXT("MaxHull"), P->GetMaxHull(), Hull, 0.01f);
	TestNearlyEqual(TEXT("LaserFullSeconds"), P->LaserFullSeconds, Full, 0.0001f);
	TestNearlyEqual(TEXT("ScrapMagnetRadiusCm"), P->ScrapMagnetRadiusCm, Mag, 0.01f);
	P->ApplyUpgradeLevels(TArray<int32>());
	TestNearlyEqual(TEXT("An empty array counts as all zeros"), P->TopSpeed, Top, 0.5f);
	TArray<int32> Wild = { 9, -3, 5 };
	P->ApplyUpgradeLevels(Wild);
	TestNearlyEqual(TEXT("Level 9 clamps to 5: TopSpeed"), P->TopSpeed, 13200.f, 0.5f);
	TestNearlyEqual(TEXT("Level -3 clamps to 0: BoostDrainPerSec"), P->BoostDrainPerSec, 0.125f, 0.00001f);
	TestNearlyEqual(TEXT("Third entry (Steering) 5: TurnRate"), P->TurnRate, 78.f, 0.01f);
	return true;
}

M3_TEST(FM3LaserDamageNeverChanges, "Test.Garage.Effects.TheLaserCoilNeverChangesBoltDamage")
bool FM3LaserDamageNeverChanges::RunTest(const FString&)
{
	// Director decision (T-095): a saucer takes 6 hits and a cruiser 12 at every coil level. Fired for real at level 0 and level 5, at a centred target (as EnforcerDestroyTests does),
	// so the bolts hit without needing the reticle lock.
	const struct { EEnforcerKind Kind; int32 Hits; const TCHAR* Name; } Cases[] = { { EEnforcerKind::Patrol, 6, TEXT("saucer") }, { EEnforcerKind::Cruiser, 12, TEXT("cruiser") } };
	for (int32 Level : { 0, 5 })
	{
		for (const auto& C : Cases)
		{
			const FString N = FString::Printf(TEXT("Coil %d, %s"), Level, C.Name);
			EnfTest::FEnfRig R;
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			R.P->ApplyUpgradeLevels(OnlyLevel(EUpgradeId::LaserCoil, Level));
			AEnforcerShip* E = R.Station(C.Kind);
			if (!TestNotNull(*(N + TEXT(": ship")), E)) { return false; }
			TestEqual(*(N + TEXT(": toughness")), E->GetToughness(), C.Hits);
			TestTrue(*(N + TEXT(": fired the first bolts")), R.FireBolts(C.Hits - 1));
			TestFalse(*(N + TEXT(": survives one bolt short")), E->IsDestroyed());
			TestEqual(*(N + TEXT(": each bolt is one hit")), E->GetLaserHitsTaken(), C.Hits - 1);
			R.Run(0.3f);
			TestTrue(*(N + TEXT(": fired the last bolt")), R.FireBolts(1));
			R.Run(0.1f);
			TestTrue(*(N + TEXT(": destroyed by the last bolt")), E->IsDestroyed());
		}
	}
	return true;
}

// ---------------------------------------------------------------- upgrades applied at run start

M3_TEST(FM3UpgradesAtRunStart, "Test.Garage.Run.TheSavedLevelsAreAppliedWhenARunStartsAndOnRetry")
bool FM3UpgradesAtRunStart::RunTest(const FString&)
{
	FMetaRig M;
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.Profile().UpgradeLevels = Levels(3);
	M.R.Start();
	TestNearlyEqual(TEXT("TopSpeed level 3"), M.R.P->TopSpeed, 12320.f, 0.5f);
	TestNearlyEqual(TEXT("Flight model TopSpeed level 3"), M.R.P->GetFlightModel().TopSpeed, 12320.f, 0.5f);
	TestNearlyEqual(TEXT("MaxHull 130"), M.R.P->GetMaxHull(), 130.f, 0.01f);
	TestNearlyEqual(TEXT("The run starts with a FULL upgraded hull"), M.R.P->GetHull(), 130.f, 0.01f);
	TestNearlyEqual(TEXT("LaserFullSeconds 5.2"), M.R.P->LaserFullSeconds, 5.2f, 0.0001f);
	TestNearlyEqual(TEXT("ScrapMagnetRadiusCm 4000"), M.R.P->ScrapMagnetRadiusCm, 4000.f, 0.01f);
	M.Profile().UpgradeLevels = Levels(5);
	TestNearlyEqual(TEXT("A change mid-run waits for the next start"), M.R.P->TopSpeed, 12320.f, 0.5f);
	M.R.T->RestartRun();
	TestNearlyEqual(TEXT("Retry applies the new levels: TopSpeed 13200"), M.R.P->TopSpeed, 13200.f, 0.5f);
	TestNearlyEqual(TEXT("MaxHull 150"), M.R.P->GetMaxHull(), 150.f, 0.01f);
	TestNearlyEqual(TEXT("Full hull after a retry"), M.R.P->GetHull(), 150.f, 0.01f);
	M.Profile().UpgradeLevels = Levels(0);
	M.R.T->RestartRun();
	TestNearlyEqual(TEXT("Level 0 again: TopSpeed 11000"), M.R.P->TopSpeed, 11000.f, 0.5f);
	TestNearlyEqual(TEXT("MaxHull 100"), M.R.P->GetMaxHull(), 100.f, 0.01f);
	return true;
}

M3_TEST(FM3HullPlatingPizza, "Test.Garage.Run.PizzaConditionUsesTheUpgradedMaxHull")
bool FM3HullPlatingPizza::RunTest(const FString&)
{
	{
		FMetaRig M;
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.R.Start();
		TestTrue(TEXT("A hit lands"), M.R.P->ApplyHullDamage(30.f));
		TestNearlyEqual(TEXT("Stock hull: 1 - 30 / 100"), M.R.P->GetPizzaCondition(), 0.7f, 0.0001f);
	}
	{
		FMetaRig M;
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.Profile().UpgradeLevels = OnlyLevel(EUpgradeId::HullPlating, 5);
		M.R.Start();
		TestTrue(TEXT("A hit lands"), M.R.P->ApplyHullDamage(30.f));
		TestNearlyEqual(TEXT("Level 5 hull: 1 - 30 / 150"), M.R.P->GetPizzaCondition(), 0.8f, 0.0001f);
		M.R.W.Tick(1.f);
		const FTunnelRunOutcome O = M.R.Deliver();
		TestNearlyEqual(TEXT("The outcome carries the same condition"), O.PizzaCondition, 0.8f, 0.0001f);
		TestNearlyEqual(TEXT("and the 30 lost"), O.HullDamageTaken, 30.f, 0.01f);
	}
	return true;
}

M3_TEST(FM3HullPlatingWreck, "Test.Garage.Run.AnUpgradedHullTakesMoreDamageBeforeTheShipIsWrecked")
bool FM3HullPlatingWreck::RunTest(const FString&)
{
	FMetaRig M;
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.Profile().UpgradeLevels = OnlyLevel(EUpgradeId::HullPlating, 5);
	M.R.Start();
	M.R.P->ApplyHullDamage(100.f);
	TestFalse(TEXT("100 damage does not wreck a 150 hull"), M.R.P->IsBlownUp());
	TestNearlyEqual(TEXT("50 hull left"), M.R.P->GetHull(), 50.f, 0.01f);
	M.R.W.Tick(1.1f);   // past the invulnerability window
	M.R.P->ApplyHullDamage(50.f);
	TestTrue(TEXT("The last 50 wrecks it"), M.R.P->IsBlownUp());
	return true;
}

// ---------------------------------------------------------------- scrap: the hold and selling

M3_TEST(FM3SellScrap, "Test.Garage.Scrap.SellAllPaysOneCheddarPerScrapAndEmptiesTheHold")
bool FM3SellScrap::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 10;
	P->TotalCheddarEarned = 10;
	P->ScrapInHold = 85;
	TestEqual(TEXT("Returns the Cheddar gained"), P->SellAllScrap(), 85);
	TestEqual(TEXT("Cheddar 10 + 85"), P->Cheddar, 95);
	TestEqual(TEXT("Hold empty"), P->ScrapInHold, 0);
	TestEqual(TEXT("Scrap sold counts toward the total earned (rank)"), P->TotalCheddarEarned, 95);
	TestEqual(TEXT("Selling again gains nothing"), P->SellAllScrap(), 0);
	TestEqual(TEXT("Cheddar unchanged"), P->Cheddar, 95);
	return true;
}

M3_TEST(FM3SellScrapNoMultiplier, "Test.Garage.Scrap.TheRatingMultiplierDoesNotApplyToScrap")
bool FM3SellScrapNoMultiplier::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	AddReviews(*P, 20, 5);   // rating 5.0, multiplier 1.4
	P->ScrapInHold = 100;
	TestEqual(TEXT("Still 100, not 140"), P->SellAllScrap(), 100);
	return true;
}

M3_TEST(FM3ScrapBankAccumulates, "Test.Garage.Scrap.DeliveriesAndFailsBankScrapIntoTheHold")
bool FM3ScrapBankAccumulates::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(3, 52, 40));
	TestEqual(TEXT("40 in the hold"), P->ScrapInHold, 40);
	TestEqual(TEXT("Scrap is not Cheddar: only the pay"), P->Cheddar, 52);
	P->ApplyRunOutcome(ETunnelId::SauceNebulaBypass, Failed(25));
	TestEqual(TEXT("A fail keeps its 25: 65 in the hold"), P->ScrapInHold, 65);
	TestEqual(TEXT("Cheddar still 52"), P->Cheddar, 52);
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, Delivered(2, 44, 0));
	TestEqual(TEXT("A run with no scrap changes nothing in the hold"), P->ScrapInHold, 65);
	TestEqual(TEXT("Total earned is the pay only: 52 + 44"), P->TotalCheddarEarned, 96);
	P->SellAllScrap();
	TestEqual(TEXT("After selling: 96 + 65"), P->Cheddar, 161);
	TestEqual(TEXT("Total earned 161"), P->TotalCheddarEarned, 161);
	return true;
}

M3_TEST(FM3FailPaysNothing, "Test.Garage.Scrap.AFailPaysNoFareOrTipButKeepsTheScrap")
bool FM3FailPaysNothing::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 20;
	FTunnelRunOutcome O = Failed(33, ERunFailReason::OutOfTime);
	O.Payout = 99; O.Fare = 40; O.Tip = 24;   // a stray value must not leak into the wallet
	P->ApplyRunOutcome(ETunnelId::CheddarReachRun, O);
	TestEqual(TEXT("Cheddar unchanged"), P->Cheddar, 20);
	TestEqual(TEXT("Total earned unchanged"), P->TotalCheddarEarned, 0);
	TestEqual(TEXT("33 scrap in the hold"), P->ScrapInHold, 33);
	return true;
}

// ---------------------------------------------------------------- cosmetics

M3_TEST(FM3CosmeticCatalogue, "Test.Garage.Cosmetics.TheCatalogueHasTwelveItemsWithTheDocPrices")
bool FM3CosmeticCatalogue::RunTest(const FString&)
{
	const struct { const TCHAR* Id; ECosmeticGroup Group; int32 Price; } Rows[] = {
		{ TEXT("Paint_TomatoRed"), ECosmeticGroup::Paint, 100 }, { TEXT("Paint_CheeseWedge"), ECosmeticGroup::Paint, 200 },
		{ TEXT("Paint_HotFlames"), ECosmeticGroup::Paint, 450 }, { TEXT("Paint_GoldCrust"), ECosmeticGroup::Paint, 1500 },
		{ TEXT("Decal_HowsMyDriving"), ECosmeticGroup::Decal, 120 }, { TEXT("Decal_PeppyMascot"), ECosmeticGroup::Decal, 250 },
		{ TEXT("Trail_MeltedCheese"), ECosmeticGroup::Trail, 300 }, { TEXT("Trail_Confetti"), ECosmeticGroup::Trail, 600 },
		{ TEXT("Topper_SpinningSlice"), ECosmeticGroup::Topper, 350 }, { TEXT("Topper_NeonOpen24"), ECosmeticGroup::Topper, 900 },
		{ TEXT("Laser_BasilGreen"), ECosmeticGroup::LaserColour, 150 }, { TEXT("Laser_RainbowZap"), ECosmeticGroup::LaserColour, 1000 } };
	const TArray<FCosmeticDef>& Cat = FMetaRules::GetCosmeticCatalogue();
	TestEqual(TEXT("12 items"), Cat.Num(), 12);
	int32 Total = 0;
	for (const auto& Row : Rows)
	{
		FCosmeticDef D;
		if (!TestTrue(*FString::Printf(TEXT("%s exists"), Row.Id), FMetaRules::FindCosmetic(FName(Row.Id), D))) { continue; }
		TestEqual(*FString::Printf(TEXT("%s price"), Row.Id), D.Price, Row.Price);
		TestTrue(*FString::Printf(TEXT("%s group"), Row.Id), D.Group == Row.Group);
		TestTrue(*FString::Printf(TEXT("%s is in the catalogue"), Row.Id), Cat.ContainsByPredicate([&](const FCosmeticDef& C) { return C.Id == FName(Row.Id); }));
		Total += Row.Price;
	}
	TestEqual(TEXT("All together 5,920"), Total, 5920);
	int32 CatTotal = 0;
	for (const FCosmeticDef& C : Cat) { CatTotal += C.Price; }
	TestEqual(TEXT("The catalogue sums to 5,920"), CatTotal, 5920);
	FCosmeticDef Nope;
	TestFalse(TEXT("An unknown id is not found"), FMetaRules::FindCosmetic(FName(TEXT("Paint_Nonsense")), Nope));
	return true;
}

M3_TEST(FM3CosmeticGroups, "Test.Garage.Cosmetics.FiveGroupsWithFourTwoTwoTwoAndTwoItems")
bool FM3CosmeticGroups::RunTest(const FString&)
{
	int32 Count[5] = { 0, 0, 0, 0, 0 };
	for (const FCosmeticDef& C : FMetaRules::GetCosmeticCatalogue()) { ++Count[static_cast<int32>(C.Group)]; }
	TestEqual(TEXT("Paint 4"), Count[0], 4);
	TestEqual(TEXT("Decals 2"), Count[1], 2);
	TestEqual(TEXT("Trails 2"), Count[2], 2);
	TestEqual(TEXT("Toppers 2"), Count[3], 2);
	TestEqual(TEXT("Laser colours 2"), Count[4], 2);
	return true;
}

M3_TEST(FM3CosmeticDefaults, "Test.Garage.Cosmetics.TheFiveDefaultsAreFreeOwnedAndEquippedFromTheStart")
bool FM3CosmeticDefaults::RunTest(const FString&)
{
	const struct { ECosmeticGroup Group; const TCHAR* Id; } Defaults[] = {
		{ ECosmeticGroup::Paint, TEXT("Paint_PlorzodOrange") }, { ECosmeticGroup::Decal, TEXT("Decal_None") }, { ECosmeticGroup::Trail, TEXT("Trail_Standard") },
		{ ECosmeticGroup::Topper, TEXT("Topper_Plorzod") }, { ECosmeticGroup::LaserColour, TEXT("Laser_Red") } };
	UStarcrustSaveGame* P = NewProfile();
	for (const auto& D : Defaults)
	{
		TestTrue(*FString::Printf(TEXT("%s is the default id"), D.Id), FMetaRules::GetDefaultCosmetic(D.Group) == FName(D.Id));
		TestTrue(*FString::Printf(TEXT("%s owned"), D.Id), P->IsCosmeticOwned(FName(D.Id)));
		TestTrue(*FString::Printf(TEXT("%s equipped"), D.Id), P->GetEquippedCosmetic(D.Group) == FName(D.Id));
		FCosmeticDef Def;
		TestTrue(*FString::Printf(TEXT("%s is findable"), D.Id), FMetaRules::FindCosmetic(FName(D.Id), Def));
		TestEqual(*FString::Printf(TEXT("%s is free"), D.Id), Def.Price, 0);
	}
	TestEqual(TEXT("5 groups equipped"), P->EquippedCosmetics.Num(), 5);
	TestFalse(TEXT("A priced item is not owned"), P->IsCosmeticOwned(FName(TEXT("Paint_TomatoRed"))));
	P->Cheddar = 5000;
	TestTrue(TEXT("A default is not for sale"), P->BuyCosmetic(FName(TEXT("Paint_PlorzodOrange"))) == EGarageResult::UnknownItem);
	TestEqual(TEXT("Nothing charged"), P->Cheddar, 5000);
	return true;
}

M3_TEST(FM3BuyCosmetic, "Test.Garage.Cosmetics.BuyingChargesTheCheddarOwnsTheItemAndEquipsItAtOnce")
bool FM3BuyCosmetic::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 500;
	P->TotalCheddarEarned = 500;
	TestTrue(TEXT("Ok"), P->BuyCosmetic(FName(TEXT("Paint_TomatoRed"))) == EGarageResult::Ok);
	TestEqual(TEXT("500 - 100"), P->Cheddar, 400);
	TestTrue(TEXT("Owned"), P->IsCosmeticOwned(FName(TEXT("Paint_TomatoRed"))));
	TestTrue(TEXT("Equipped on purchase"), P->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("The other groups keep their defaults"), P->GetEquippedCosmetic(ECosmeticGroup::LaserColour) == FName(TEXT("Laser_Red")));
	TestEqual(TEXT("Spending does not lower the total earned"), P->TotalCheddarEarned, 500);
	return true;
}

M3_TEST(FM3BuyCosmeticRefusals, "Test.Garage.Cosmetics.NotEnoughCheddarAlreadyOwnedAndUnknownItemsChangeNothing")
bool FM3BuyCosmeticRefusals::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 99;
	TestTrue(TEXT("99 < 100"), P->BuyCosmetic(FName(TEXT("Paint_TomatoRed"))) == EGarageResult::NotEnoughCheddar);
	TestFalse(TEXT("Not owned"), P->IsCosmeticOwned(FName(TEXT("Paint_TomatoRed"))));
	TestTrue(TEXT("Still the default paint"), P->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange")));
	TestEqual(TEXT("Cheddar unchanged"), P->Cheddar, 99);
	P->Cheddar = 1000;
	TestTrue(TEXT("Ok"), P->BuyCosmetic(FName(TEXT("Paint_TomatoRed"))) == EGarageResult::Ok);
	TestTrue(TEXT("Buying it again is refused"), P->BuyCosmetic(FName(TEXT("Paint_TomatoRed"))) == EGarageResult::AlreadyOwned);
	TestEqual(TEXT("Charged once"), P->Cheddar, 900);
	TestTrue(TEXT("Unknown id"), P->BuyCosmetic(FName(TEXT("Paint_Nonsense"))) == EGarageResult::UnknownItem);
	TestEqual(TEXT("Cheddar unchanged"), P->Cheddar, 900);
	int32 Owned = P->OwnedCosmetics.Num();
	TestEqual(TEXT("5 defaults and 1 bought"), Owned, 6);
	return true;
}

M3_TEST(FM3EquipOnePerGroup, "Test.Garage.Cosmetics.OneItemPerGroupIsEquippedAndOwnedItemsCanBeSwitched")
bool FM3EquipOnePerGroup::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 5000;
	P->BuyCosmetic(FName(TEXT("Paint_TomatoRed")));
	P->BuyCosmetic(FName(TEXT("Paint_CheeseWedge")));
	P->BuyCosmetic(FName(TEXT("Trail_Confetti")));
	TestTrue(TEXT("The newest paint is equipped"), P->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_CheeseWedge")));
	TestTrue(TEXT("The first paint is still owned"), P->IsCosmeticOwned(FName(TEXT("Paint_TomatoRed"))));
	TestTrue(TEXT("The trail is equipped in its own group"), P->GetEquippedCosmetic(ECosmeticGroup::Trail) == FName(TEXT("Trail_Confetti")));
	const int32 Cheddar = P->Cheddar;
	TestTrue(TEXT("Equip the first paint again"), P->EquipCosmetic(FName(TEXT("Paint_TomatoRed"))) == EGarageResult::Ok);
	TestTrue(TEXT("It is equipped"), P->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("The trail is untouched"), P->GetEquippedCosmetic(ECosmeticGroup::Trail) == FName(TEXT("Trail_Confetti")));
	TestEqual(TEXT("Equipping is free"), P->Cheddar, Cheddar);
	TestTrue(TEXT("The default paint can be put back"), P->EquipCosmetic(FName(TEXT("Paint_PlorzodOrange"))) == EGarageResult::Ok);
	TestTrue(TEXT("Equipped"), P->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange")));
	TestTrue(TEXT("An unowned item cannot be equipped"), P->EquipCosmetic(FName(TEXT("Paint_GoldCrust"))) == EGarageResult::NotOwned);
	TestTrue(TEXT("Still the default"), P->GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange")));
	TestTrue(TEXT("An unknown id is refused"), P->EquipCosmetic(FName(TEXT("Paint_Nonsense"))) == EGarageResult::UnknownItem);
	int32 Equipped = 0;
	for (const FName& N : P->EquippedCosmetics) { Equipped += N.IsNone() ? 0 : 1; }
	TestEqual(TEXT("Exactly five equipped, one per group"), Equipped, 5);
	return true;
}

M3_TEST(FM3BuyAllCosmetics, "Test.Garage.Cosmetics.AllTwelveCanBeBoughtForExactlyFiveThousandNineHundredTwenty")
bool FM3BuyAllCosmetics::RunTest(const FString&)
{
	UStarcrustSaveGame* P = NewProfile();
	P->Cheddar = 5920;
	for (const FCosmeticDef& C : FMetaRules::GetCosmeticCatalogue())
	{
		TestTrue(*FString::Printf(TEXT("%s bought"), *C.Id.ToString()), P->BuyCosmetic(C.Id) == EGarageResult::Ok);
	}
	TestEqual(TEXT("Cheddar 0"), P->Cheddar, 0);
	TestEqual(TEXT("17 owned (12 + 5 defaults)"), P->OwnedCosmetics.Num(), 17);
	return true;
}
