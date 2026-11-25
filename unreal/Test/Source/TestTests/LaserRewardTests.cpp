// T-073 (code task T-074): laser risk and reward (spec work/T-069/m2_round2_spec.md section 4; Design Doc: Traffic and obstacles, Laser, Style drive and abilities, HUD).
//   Risk: a collision drops the ship to a fraction of cruise speed (ships and asteroids 50 percent, debris 75), Extra Crispy ends, the ship accelerates back as usual.
//         No speed loss while Crust Shield is active. Hull damage, civilian-hit count and heat are unchanged.
//   Reward: each laser kill refills the boost meter (debris 4 percent, medium asteroid 6, civilian 8, cargo 12), clamped at full. A cargo kill also spills a pickup cloud: flying
//           through it gives +5 style once, not flying through it gives nothing. Other kills still charge no style. Kills of civilian and cargo ships still raise heat.
// The API and the rules these tests define where the Design Doc is silent are listed in AimTestHelpers.h. Rules defined here:
//   - The speed loss only ever LOWERS speed: a ship already slower than the target (braking to the drift) keeps its speed.
//   - It applies once per collision episode (not every frame of the overlap).
//   - A kill refill during the Recharging lockout is added to the meter like a boost gate: crossing 25 percent unlocks the boost at once.

#include "AimTestHelpers.h"
#include "CargoCloud.h"

using namespace AimTest;

namespace RewardTest
{
	struct FTypeRow { ETrafficType Type; float SpeedFraction; float Refill; int32 Hits; const TCHAR* Name; };
	const FTypeRow Rows[7] = {
		{ ETrafficType::SmallDebris,    0.75f, 0.04f, 1, TEXT("Small debris") },
		{ ETrafficType::Civilian,       0.5f,  0.08f, 2, TEXT("Civilian ship") },
		{ ETrafficType::MediumAsteroid, 0.5f,  0.06f, 4, TEXT("Medium asteroid") },
		{ ETrafficType::Cargo,          0.5f,  0.12f, 4, TEXT("Cargo ship") },
		{ ETrafficType::LargeAsteroid,  0.5f,  0.f,   0, TEXT("Large asteroid") },
		{ ETrafficType::StarCruiser,    0.5f,  0.f,   0, TEXT("Star cruiser") },
		{ ETrafficType::Enforcer,       0.5f,  0.f,   0, TEXT("Enforcer") },   // T-076: Enforcers are destructible (6 / 12 hits, EnforcerDestroyTests.cpp); the Enforcer kill refill is not pinned, so the refill and toughness loops skip this row
	};

	/** Counts collision events on an object. */
	struct FHitLog
	{
		int32 Count = 0;
		void Watch(ATrafficObject* O) { O->OnPlayerCollision.AddLambda([this](const FTrafficCollisionEvent&) { ++Count; }); }
	};

	/** Ticks frame by frame until the log shows a collision (or MaxSec passes). True if it did. The speed is read at the end of the frame the collision happened in. */
	inline bool FlyToCollision(FAimRig& R, const FHitLog& Log, float MaxSec = 8.f)
	{
		for (int32 i = 0; i < FMath::RoundToInt(MaxSec / Frame) && Log.Count == 0; ++i) { R.W.Tick(Frame); }
		return Log.Count > 0;
	}

	inline int32 CountClouds(UWorld* World)
	{
		int32 N = 0;
		for (TActorIterator<ACargoCloud> It(World); It; ++It) { ++N; }
		return N;
	}

	inline ACargoCloud* FirstCloud(UWorld* World)
	{
		for (TActorIterator<ACargoCloud> It(World); It; ++It) { return *It; }
		return nullptr;
	}

	/** True when the cloud was flown through (flagged, or it removed itself on collection). */
	inline bool CloudTaken(const TWeakObjectPtr<ACargoCloud>& C) { return !C.IsValid() || C->IsCollected(); }
}
using namespace RewardTest;

// ================================================================ data

AIM_TEST(FRewData, "Test.LaserReward.Data.SpeedFractionsAndKillRefillsMatchTheDesignDoc")
bool FRewData::RunTest(const FString&)
{
	for (const FTypeRow& R : Rows)
	{
		const FTrafficSpec S = FTrafficSpec::For(R.Type);
		TestEqual(FString::Printf(TEXT("%s: the collision drops the ship to this fraction of cruise"), R.Name), S.CollisionSpeedFraction, R.SpeedFraction);
		if (R.Type != ETrafficType::Enforcer) { TestEqual(FString::Printf(TEXT("%s: kill refill"), R.Name), S.KillBoostRefill, R.Refill); }
	}
	TestEqual(TEXT("Cargo cloud: +5 style"), GetDefault<UStyleDriveComponent>()->CargoCloudCharge, 5.f);
	return true;
}

// ================================================================ the flight model (pure math)

AIM_TEST(FRewModelLoss, "Test.LaserReward.Model.ACollisionDropsSpeedToAFractionOfCruiseNeverAboveWhatItWas")
bool FRewModelLoss::RunTest(const FString&)
{
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);
		FlightTest::Settle(M);
		M.OnCollisionSpeedLoss(0.5f);
		TestNearlyEqual(TEXT("From cruise: half of cruise"), M.GetSpeed(), 0.5f * M.TopSpeed, 0.5f);
	}
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);
		M.OnCollisionSpeedLoss(0.75f);
		TestNearlyEqual(TEXT("Debris: 75 percent of cruise"), M.GetSpeed(), 0.75f * M.TopSpeed, 0.5f);
	}
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);
		FlightTest::Settle(M);
		FlightTest::BoostToMax(M);
		TestTrue(TEXT("Set up: at boost speed"), M.GetSpeed() > M.TopSpeed * 1.4f);
		M.OnCollisionSpeedLoss(0.5f);
		TestNearlyEqual(TEXT("From boost speed it is half of CRUISE, not half of the current speed"), M.GetSpeed(), 0.5f * M.TopSpeed, 0.5f);
	}
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);
		FlightTest::SlowToDrift(M);
		const float Drift = M.GetSpeed();
		M.OnCollisionSpeedLoss(0.5f);
		TestNearlyEqual(TEXT("A ship already slower than the target keeps its speed (never raised)"), M.GetSpeed(), Drift, 0.01f);
	}
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);
		FlightTest::Settle(M);
		M.OnCollisionSpeedLoss(0.f);
		TestTrue(FString::Printf(TEXT("A fraction of 0 still never stops the ship (%f)"), M.GetSpeed()), M.GetSpeed() >= M.MinSpeedAfterHazard - 0.01f && M.GetSpeed() > 0.f);
	}
	{
		FShipFlightModel M;
		FlightTest::Snappy(M);
		M.TopSpeed = 8000.f;
		FlightTest::Settle(M);
		M.OnCollisionSpeedLoss(0.5f);
		TestNearlyEqual(TEXT("The fraction is of the model's cruise tunable"), M.GetSpeed(), 4000.f, 0.5f);
	}
	{
		// The wall response (OnHazardHit, halves the current speed) is not the traffic rule and is unchanged.
		FShipFlightModel M;
		FlightTest::Snappy(M);
		FlightTest::Settle(M);
		FlightTest::BoostToMax(M);
		const float Before = M.GetSpeed();
		M.OnHazardHit();
		TestNearlyEqual(TEXT("A wall still halves the current speed"), M.GetSpeed(), Before * 0.5f, 0.5f);
	}
	return true;
}

AIM_TEST(FRewModelRecovery, "Test.LaserReward.Model.TheShipAcceleratesBackToCruiseAtTheNormalRate")
bool FRewModelRecovery::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);
	FlightTest::Settle(M);
	M.OnCollisionSpeedLoss(0.5f);
	const float Low = M.GetSpeed();
	FlightTest::Run(M, 0.5f, FlightTest::MakeInput());
	TestNearlyEqual(TEXT("0.5 s later: back by Accel * 0.5"), M.GetSpeed(), Low + M.Accel * 0.5f, 5.f);
	float Peak = M.GetSpeed();
	for (int32 i = 0; i < 180; ++i)
	{
		M.Step(FlightTest::Dt, FlightTest::MakeInput());
		Peak = FMath::Max(Peak, M.GetSpeed());
	}
	TestNearlyEqual(TEXT("Cruise again"), M.GetSpeed(), M.TopSpeed, 0.5f);
	TestTrue(FString::Printf(TEXT("And never beyond it (%f)"), Peak), Peak <= M.TopSpeed + 0.5f);
	return true;
}

AIM_TEST(FRewModelCrispy, "Test.LaserReward.Model.ACollisionEndsExtraCrispyAndLeavesTheMeterAlone")
bool FRewModelCrispy::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);
	FlightTest::Settle(M);
	FlightTest::BoostToMax(M);
	FlightTest::Run(M, 0.3f, FlightTest::MakeInput(true));
	if (!TestTrue(TEXT("Set up: Extra Crispy is running"), M.IsExtraCrispy())) { return false; }
	const float Meter = M.GetBoostMeter();
	M.OnCollisionSpeedLoss(0.5f);
	TestFalse(TEXT("Extra Crispy ended"), M.IsExtraCrispy());
	TestFalse(TEXT("No ease-down either"), M.IsCoolingDown());
	TestEqual(TEXT("The boost meter is untouched"), M.GetBoostMeter(), Meter);
	float Peak = 0.f;
	for (int32 i = 0; i < 180; ++i)
	{
		M.Step(FlightTest::Dt, FlightTest::MakeInput());
		Peak = FMath::Max(Peak, M.GetSpeed());
	}
	TestTrue(FString::Printf(TEXT("The ship never goes back up to boost speed on its own (peak %f)"), Peak), Peak <= M.TopSpeed + 0.5f);
	return true;
}

AIM_TEST(FRewModelMeter, "Test.LaserReward.Model.AddBoostMeterAddsClampsAndIgnoresNonPositiveAmounts")
bool FRewModelMeter::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);
	FlightTest::Settle(M);
	FlightTest::Run(M, 4.f, FlightTest::MakeInput(true));
	const float Before = M.GetBoostMeter();
	if (!TestTrue(FString::Printf(TEXT("Set up: half a meter (%f)"), Before), Before > 0.3f && Before < 0.7f)) { return false; }
	const float Speed = M.GetSpeed();
	M.AddBoostMeter(0.06f);
	TestNearlyEqual(TEXT("+6 percent"), M.GetBoostMeter(), Before + 0.06f, 0.0001f);
	TestEqual(TEXT("Speed untouched"), M.GetSpeed(), Speed);
	M.AddBoostMeter(0.f);
	M.AddBoostMeter(-0.3f);
	TestNearlyEqual(TEXT("Zero and negative amounts change nothing"), M.GetBoostMeter(), Before + 0.06f, 0.0001f);
	M.AddBoostMeter(5.f);
	TestEqual(TEXT("Clamped at full"), M.GetBoostMeter(), 1.f);
	M.AddBoostMeter(0.12f);
	TestEqual(TEXT("Still full"), M.GetBoostMeter(), 1.f);
	return true;
}

AIM_TEST(FRewModelRecharge, "Test.LaserReward.Model.ARefillDuringTheRechargingLockoutCountsTowardTheTwentyFivePercentUnlock")
bool FRewModelRecharge::RunTest(const FString&)
{
	FShipFlightModel M;
	FlightTest::Snappy(M);
	FlightTest::Settle(M);
	FlightTest::Run(M, 8.1f, FlightTest::MakeInput(true));
	M.OnHazardHit();   // ends Extra Crispy at once (the same set-up the Extra Crispy tests use)
	FlightTest::Run(M, 0.1f, FlightTest::MakeInput(true));   // still holding boost on the empty meter
	if (!TestTrue(TEXT("Set up: the meter ran dry"), M.GetBoostState() == EBoostState::Empty || M.GetBoostState() == EBoostState::Recharging)) { return false; }
	TestTrue(FString::Printf(TEXT("Set up: almost nothing left (%f)"), M.GetBoostMeter()), M.GetBoostMeter() < 0.02f);

	M.AddBoostMeter(0.04f);
	TestTrue(FString::Printf(TEXT("+4 percent: the meter is above 0, still locked out (%f)"), M.GetBoostMeter()), M.GetBoostState() == EBoostState::Recharging);
	FlightTest::Run(M, 0.1f, FlightTest::MakeInput(true));
	TestTrue(TEXT("Boost held while locked out does nothing"), M.GetSpeed() <= M.TopSpeed + 0.5f);
	M.AddBoostMeter(0.12f);
	TestTrue(FString::Printf(TEXT("Still under 25 percent (%f): locked"), M.GetBoostMeter()), M.GetBoostMeter() < M.BoostReuseThreshold && M.GetBoostState() == EBoostState::Recharging);
	M.AddBoostMeter(0.12f);
	TestTrue(FString::Printf(TEXT("Over 25 percent (%f): unlocked at once"), M.GetBoostMeter()), M.GetBoostMeter() >= M.BoostReuseThreshold && M.GetBoostState() != EBoostState::Recharging && M.GetBoostState() != EBoostState::Empty);
	FlightTest::Run(M, 0.5f, FlightTest::MakeInput(true));
	TestTrue(FString::Printf(TEXT("Boost held now works (speed %f)"), M.GetSpeed()), M.GetSpeed() > M.TopSpeed + 1000.f);
	return true;
}

// ================================================================ collisions through the world

AIM_TEST(FRewHit, "Test.LaserReward.Speed.AShipOrAsteroidDropsTheShipToHalfCruiseAndDebrisToThreeQuarters")
bool FRewHit::RunTest(const FString&)
{
	for (const FTypeRow& Row : Rows)
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const float Top = R.P->GetFlightModel().TopSpeed;
		ATrafficObject* O = R.PlaceStatic(Row.Type, 30000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		FHitLog Log;
		Log.Watch(O);
		if (!TestTrue(FString::Printf(TEXT("%s: the ship flew into it"), Row.Name), FlyToCollision(R, Log))) { continue; }
		const float Speed = R.P->GetFlightModel().GetSpeed();
		TestTrue(FString::Printf(TEXT("%s: speed %f is %f of cruise %f (expect %f)"), Row.Name, Speed, Speed / Top, Top, Row.SpeedFraction),
			Speed >= Row.SpeedFraction * Top - 5.f && Speed <= Row.SpeedFraction * Top + 300.f);
		if (Row.Type != ETrafficType::Enforcer)
		{
			TestEqual(FString::Printf(TEXT("%s: the hull damage is the table's"), Row.Name), R.P->GetHull(), R.P->GetMaxHull() - FTrafficSpec::For(Row.Type).HullDamage);
		}
	}
	return true;
}

AIM_TEST(FRewRecover, "Test.LaserReward.Speed.AfterTheHitTheShipAcceleratesBackNormallyAndOnlyLosesSpeedOncePerCollision")
bool FRewRecover::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float Top = R.P->GetFlightModel().TopSpeed;
	const float Accel = R.P->GetFlightModel().Accel;
	ATrafficObject* O = R.PlaceStatic(ETrafficType::LargeAsteroid, 30000.f);   // radius 15 m: the ship is inside it for a good while
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	FHitLog Log;
	Log.Watch(O);
	if (!TestTrue(TEXT("The ship flew into it"), FlyToCollision(R, Log))) { return false; }
	const float Low = R.P->GetFlightModel().GetSpeed();
	TestTrue(FString::Printf(TEXT("Set up: dropped to half (%f)"), Low), FMath::Abs(Low - 0.5f * Top) < 300.f);
	float Min = Low;
	for (int32 i = 0; i < 18; ++i)   // 0.3 s, still inside the object
	{
		R.W.Tick(Frame);
		Min = FMath::Min(Min, R.P->GetFlightModel().GetSpeed());
	}
	TestTrue(FString::Printf(TEXT("The speed never fell lower (%f vs %f)"), Min, Low), Min >= Low - 5.f);
	TestNearlyEqual(TEXT("0.3 s on it has accelerated at the normal rate, not been cut again every frame"), R.P->GetFlightModel().GetSpeed(), Low + Accel * 0.3f, 400.f);
	TestEqual(TEXT("Still the one collision"), Log.Count, 1);
	R.W.Tick(2.f);
	TestNearlyEqual(TEXT("Back at cruise"), R.P->GetFlightModel().GetSpeed(), Top, 1.f);
	return true;
}

AIM_TEST(FRewHitAgain, "Test.LaserReward.Speed.EachCollisionCostsSpeedAgain")
bool FRewHitAgain::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float Top = R.P->GetFlightModel().TopSpeed;
	for (int32 Round = 0; Round < 2; ++Round)
	{
		ATrafficObject* O = R.PlaceStatic(ETrafficType::Civilian, 40000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		FHitLog Log;
		Log.Watch(O);
		if (!TestTrue(FString::Printf(TEXT("Round %d: the ship flew into it"), Round), FlyToCollision(R, Log, 10.f))) { return false; }
		TestTrue(FString::Printf(TEXT("Round %d: dropped to half (%f)"), Round, R.P->GetFlightModel().GetSpeed()), FMath::Abs(R.P->GetFlightModel().GetSpeed() - 0.5f * Top) < 300.f);
		R.W.Tick(2.f);   // back at cruise before the next one
	}
	return true;
}

AIM_TEST(FRewBrake, "Test.LaserReward.Speed.AShipAlreadyBrakingBelowHalfCruiseIsNotSpedUp")
bool FRewBrake::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.bBrake = true;
	R.Run(2.f);
	const float Drift = R.P->GetFlightModel().GetSpeed();
	if (!TestTrue(FString::Printf(TEXT("Set up: at the brake drift (%f)"), Drift), Drift < 0.5f * R.P->GetFlightModel().TopSpeed - 1000.f)) { return false; }
	R.Speed = Drift;
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Civilian, 8000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	FHitLog Log;
	Log.Watch(O);
	if (!TestTrue(TEXT("The ship drifted into it"), FlyToCollision(R, Log, 12.f))) { return false; }
	TestNearlyEqual(TEXT("A collision never raises the speed"), R.P->GetFlightModel().GetSpeed(), Drift, 1.f);
	return true;
}

AIM_TEST(FRewCrispy, "Test.LaserReward.Speed.ACollisionEndsExtraCrispyInTheWorld")
bool FRewCrispy::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float Top = R.P->GetFlightModel().TopSpeed;
	R.bBoost = true;
	for (int32 i = 0; i < 180 && !R.P->IsExtraCrispy(); ++i) { R.Run(Frame); }
	if (!TestTrue(TEXT("Set up: Extra Crispy is running"), R.P->IsExtraCrispy())) { return false; }
	R.bBoost = false;
	R.Run(Frame * 2.f);
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Civilian, 22000.f);   // 1.3 s away at boost speed, inside the 2.5 s hold
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	FHitLog Log;
	Log.Watch(O);
	if (!TestTrue(TEXT("The ship flew into it"), FlyToCollision(R, Log, 3.f))) { return false; }
	TestFalse(TEXT("Extra Crispy ended on the hit"), R.P->IsExtraCrispy());
	TestFalse(TEXT("No ease-down from boost speed"), R.P->GetFlightModel().IsCoolingDown());
	TestTrue(FString::Printf(TEXT("Speed is half of cruise, not boost speed (%f)"), R.P->GetFlightModel().GetSpeed()), FMath::Abs(R.P->GetFlightModel().GetSpeed() - 0.5f * Top) < 300.f);
	float Peak = 0.f;
	for (int32 i = 0; i < 180; ++i)
	{
		R.W.Tick(Frame);
		Peak = FMath::Max(Peak, R.P->GetFlightModel().GetSpeed());
	}
	TestTrue(FString::Printf(TEXT("It does not climb back toward boost speed by itself (peak %f)"), Peak), Peak <= Top + 1.f);
	return true;
}

AIM_TEST(FRewShield, "Test.LaserReward.Speed.CrustShieldPreventsTheSpeedLoss")
bool FRewShield::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float BoostSpeed = R.P->GetFlightModel().BoostSpeed;
	R.P->StyleDrive->SelectAbility(EStyleAbility::CrustShield);
	R.P->StyleDrive->AddStyleCharge(R.P->StyleDrive->MaxStyle);
	if (!TestTrue(TEXT("Crust Shield fired"), R.P->StyleDrive->FireSelectedAbility())) { return false; }
	R.Run(0.8f);
	if (!TestTrue(FString::Printf(TEXT("Set up: shield at boost speed (%f)"), R.P->GetFlightModel().GetSpeed()), R.P->StyleDrive->IsShieldActive() && R.P->GetFlightModel().GetSpeed() > BoostSpeed - 1.f)) { return false; }
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Civilian, 24000.f);   // 1.5 s away, the shield runs 3.2 s more
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	FHitLog Log;
	Log.Watch(O);
	if (!TestTrue(TEXT("The ship flew into it"), FlyToCollision(R, Log, 3.f))) { return false; }
	float Min = R.P->GetFlightModel().GetSpeed();
	for (int32 i = 0; i < 60; ++i)
	{
		R.W.Tick(Frame);
		Min = FMath::Min(Min, R.P->GetFlightModel().GetSpeed());
	}
	TestTrue(TEXT("The shield was still up"), R.P->StyleDrive->IsShieldActive());
	TestTrue(FString::Printf(TEXT("No speed lost through the collision (min %f of %f)"), Min, BoostSpeed), Min >= BoostSpeed - 50.f);
	TestEqual(TEXT("No hull damage either"), R.P->GetHull(), R.P->GetMaxHull());
	TestNearlyEqual(TEXT("Ramming a civilian still raises heat"), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (Hud)
	{
		Hud->UpdateHudData(R.P, nullptr);
		TestTrue(TEXT("No speed lost pop"), Hud->GetHudData().SpeedLostText.IsEmpty());
	}
	return true;
}

AIM_TEST(FRewHeatUnchanged, "Test.LaserReward.Speed.RammingStillRaisesHeatAndCountsTheCivilianHit")
bool FRewHeatUnchanged::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Cargo, 30000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	FHitLog Log;
	Log.Watch(O);
	if (!TestTrue(TEXT("The ship flew into it"), FlyToCollision(R, Log))) { return false; }
	R.W.Tick(0.5f);
	TestNearlyEqual(TEXT("Heat +0.5 for the ram"), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
	TestEqual(TEXT("One civilian hit"), R.P->GetCiviliansHit(), 1);
	TestEqual(TEXT("Hull 100 - 20"), R.P->GetHull(), R.P->GetMaxHull() - 20.f);
	return true;
}

AIM_TEST(FRewSpeedHud, "Test.Hud.LaserReward.ASpeedLossShowsUiHudSpeedLostForAboutASecond")
bool FRewSpeedHud::RunTest(const FString&)
{
	FAimRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("No pop before a hit"), Hud->GetHudData().SpeedLostText.IsEmpty());
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Civilian, 20000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	FHitLog Log;
	Log.Watch(O);
	if (!TestTrue(TEXT("The ship flew into it"), FlyToCollision(R, Log))) { return false; }
	R.W.Tick(0.3f);
	TestTrue(FString::Printf(TEXT("The timer started (%f)"), R.P->GetSecondsSinceSpeedLoss()), R.P->GetSecondsSinceSpeedLoss() < 1.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("UI_HUD_SPEED_LOST"), Hud->GetHudData().SpeedLostText, Ui(TEXT("UI_HUD_SPEED_LOST")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().SpeedLostText.IsEmpty() || Hud->GetHudData().SpeedLostText == TEXT("UI_HUD_SPEED_LOST"));
	R.W.Tick(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Gone after 3 s"), Hud->GetHudData().SpeedLostText.IsEmpty());
	return true;
}

// ================================================================ kill refills

AIM_TEST(FRewRefill, "Test.LaserReward.Refill.EachKillRefillsTheBoostMeterByItsTypeAmount")
bool FRewRefill::RunTest(const FString&)
{
	for (const FTypeRow& Row : Rows)
	{
		if (Row.Hits == 0) { continue; }
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!TestTrue(TEXT("Set up: spent some boost"), R.Drain(4.f))) { return false; }
		const float Spent = R.Meter();
		if (!TestTrue(FString::Printf(TEXT("%s: set up, the meter is part empty (%f)"), Row.Name, Spent), Spent > 0.3f && Spent < 0.85f)) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		if (Row.Hits > 1)
		{
			const float B0 = R.Meter();
			const float T0 = R.Now();
			TestTrue(TEXT("Fired the first bolts"), R.FireBolts(Row.Hits - 1));
			TestFalse(FString::Printf(TEXT("%s: survives the first %d bolts"), Row.Name, Row.Hits - 1), O->IsDestroyed());
			TestTrue(FString::Printf(TEXT("%s: damage without a kill refills nothing (%f -> %f, the slow refill only)"), Row.Name, B0, R.Meter()), R.Meter() - B0 <= R.NaturalRefill(R.Now() - T0));
			R.Idle(0.3f);
		}
		const float Before = R.Meter();
		TestTrue(TEXT("Fired the killing bolt"), R.FireBolts(1));
		TestTrue(FString::Printf(TEXT("%s: destroyed"), Row.Name), O->IsDestroyed());
		TestNearlyEqual(FString::Printf(TEXT("%s: the kill refilled the meter by its amount"), Row.Name), R.Meter() - Before, Row.Refill, 0.004f);
	}
	return true;
}

AIM_TEST(FRewRefillClamp, "Test.LaserReward.Refill.AKillAtAFullMeterStaysAtFullAndANearlyFullMeterClamps")
bool FRewRefillClamp::RunTest(const FString&)
{
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		TestEqual(TEXT("Set up: full"), R.Meter(), 1.f);
		ATrafficObject* O = R.Place(ETrafficType::Cargo, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(4));
		TestTrue(TEXT("Destroyed"), O->IsDestroyed());
		TestEqual(TEXT("A cargo kill on a full meter: still exactly full"), R.Meter(), 1.f);
	}
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.bBoost = true;
		R.Run(0.4f);   // about 5 percent spent
		R.bBoost = false;
		R.Run(Frame);
		R.Speed = R.P->GetFlightModel().GetSpeed();
		ATrafficObject* O = R.Place(ETrafficType::Cargo, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		TestTrue(FString::Printf(TEXT("Set up: just under full (%f)"), R.Meter()), R.Meter() < 0.99f && R.Meter() > 0.9f);
		TestTrue(TEXT("Fired"), R.FireBolts(4));
		TestTrue(TEXT("Destroyed"), O->IsDestroyed());
		TestEqual(TEXT("+12 percent clamps at full"), R.Meter(), 1.f);
	}
	return true;
}

AIM_TEST(FRewRefillNone, "Test.LaserReward.Refill.BlockedAndMissedBoltsRefillNothing")
bool FRewRefillNone::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("Set up: spent some boost"), R.Drain(4.f))) { return false; }
	ATrafficObject* Wall = R.Place(ETrafficType::LargeAsteroid, 9000.f);
	if (!TestNotNull(TEXT("Wall"), Wall)) { return false; }
	const float B0 = R.Meter();
	const float T0 = R.Now();
	TestTrue(TEXT("Fired six bolts at the wall"), R.FireBolts(6));
	TestTrue(FString::Printf(TEXT("Blocked bolts refill nothing (%f -> %f, the slow refill only)"), B0, R.Meter()), R.Meter() - B0 <= R.NaturalRefill(R.Now() - T0));
	FAimRig R2;
	if (!TestTrue(TEXT("Rig"), R2.Valid())) { return false; }
	if (!TestTrue(TEXT("Set up: spent some boost"), R2.Drain(4.f))) { return false; }
	const float C0 = R2.Meter();
	const float U0 = R2.Now();
	TestTrue(TEXT("Fired six bolts at nothing"), R2.FireBolts(6));
	TestTrue(FString::Printf(TEXT("Missed bolts refill nothing (%f -> %f)"), C0, R2.Meter()), R2.Meter() - C0 <= R2.NaturalRefill(R2.Now() - U0));
	return true;
}

AIM_TEST(FRewRefillRecharging, "Test.LaserReward.Refill.AKillDuringTheRechargingLockoutAddsToTheMeterAndUnlocksItAtTwentyFivePercent")
bool FRewRefillRecharging::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	// Boost until the meter runs dry (8 s), then let go. The Extra Crispy hold the last boost frame started carries the ship at a steady boost speed for 2.5 s more,
	// so targets that ride at that speed hold their gap while the three kills below happen.
	R.bBoost = true;
	R.Run(8.05f);
	R.bBoost = false;
	R.Run(0.1f);
	if (!TestTrue(FString::Printf(TEXT("Set up: locked out and refilling (meter %f)"), R.Meter()), R.P->GetBoostState() == EBoostState::Recharging && R.Meter() > 0.f && R.Meter() < 0.05f)) { return false; }
	if (!TestTrue(TEXT("Set up: still in the Extra Crispy hold (steady speed)"), R.P->IsExtraCrispy())) { return false; }
	R.Speed = R.P->GetFlightModel().GetSpeed();
	ATrafficObject* Debris = R.Place(ETrafficType::SmallDebris, 9000.f);
	ATrafficObject* Civ = R.Place(ETrafficType::Civilian, 13000.f);
	ATrafficObject* Cargo = R.Place(ETrafficType::Cargo, 17000.f);
	if (!TestTrue(TEXT("Targets"), Debris && Civ && Cargo)) { return false; }

	float B = R.Meter();
	float T0 = R.Now();
	TestTrue(TEXT("Fired at the debris"), R.FireBolts(1));
	TestTrue(TEXT("Debris destroyed"), Debris->IsDestroyed());
	TestNearlyEqual(TEXT("+4 percent added during the lockout"), R.Meter() - B, 0.04f, 0.004f + R.NaturalRefill(R.Now() - T0));
	TestTrue(TEXT("Still locked out (under 25 percent)"), R.P->GetBoostState() == EBoostState::Recharging);

	R.Idle(0.3f);
	B = R.Meter();
	T0 = R.Now();
	TestTrue(TEXT("Fired at the civilian"), R.FireBolts(2));
	TestTrue(TEXT("Civilian destroyed"), Civ->IsDestroyed());
	TestNearlyEqual(TEXT("+8 percent (plus a hair of the slow refill)"), R.Meter() - B, 0.08f, 0.004f + R.NaturalRefill(R.Now() - T0));
	TestTrue(FString::Printf(TEXT("Still locked out (%f)"), R.Meter()), R.Meter() < R.P->GetFlightModel().BoostReuseThreshold && R.P->GetBoostState() == EBoostState::Recharging);
	R.bBoost = true;
	R.Run(0.2f);
	TestTrue(TEXT("Boost held while locked out does not start"), R.P->GetBoostState() == EBoostState::Recharging);
	R.bBoost = false;

	R.Idle(0.3f);
	B = R.Meter();
	T0 = R.Now();
	TestTrue(TEXT("Fired at the cargo ship"), R.FireBolts(4));
	TestTrue(TEXT("Cargo destroyed"), Cargo->IsDestroyed());
	TestNearlyEqual(TEXT("+12 percent (plus the slow refill over 0.6 s)"), R.Meter() - B, 0.12f, 0.004f + R.NaturalRefill(R.Now() - T0));
	TestTrue(FString::Printf(TEXT("Over 25 percent now (%f)"), R.Meter()), R.Meter() >= R.P->GetFlightModel().BoostReuseThreshold);
	TestTrue(TEXT("The boost is usable again"), R.P->GetBoostState() == EBoostState::Ready);
	R.bBoost = true;
	R.Run(0.2f);
	TestTrue(TEXT("Boost held now starts (the meter drains)"), R.P->GetBoostState() == EBoostState::Draining);
	return true;
}

AIM_TEST(FRewHeat, "Test.LaserReward.Heat.CivilianAndCargoKillsStillRaiseHeatAndOtherKillsDoNot")
bool FRewHeat::RunTest(const FString&)
{
	for (const FTypeRow& Row : Rows)
	{
		if (Row.Hits == 0) { continue; }
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 9000.f);
		if (!TestNotNull(TEXT("Target"), O)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(Row.Hits));
		TestTrue(FString::Printf(TEXT("%s destroyed"), Row.Name), O->IsDestroyed());
		const bool bShip = Row.Type == ETrafficType::Civilian || Row.Type == ETrafficType::Cargo;
		TestNearlyEqual(FString::Printf(TEXT("%s: heat"), Row.Name), R.H->GetHeat(), bShip ? R.H->OffenceHeat : 0.f, 0.001f);
		TestEqual(FString::Printf(TEXT("%s: offence count"), Row.Name), R.P->GetCivilianKills(), bShip ? 1 : 0);
	}
	return true;
}

AIM_TEST(FRewRefillHud, "Test.Hud.LaserReward.AKillRefillShowsUiHudBoostRefillForAboutASecond")
bool FRewRefillHud::RunTest(const FString&)
{
	FAimRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("No pop before a kill"), Hud->GetHudData().BoostRefillText.IsEmpty());
	ATrafficObject* O = R.Place(ETrafficType::SmallDebris, 9000.f);
	if (!TestNotNull(TEXT("Target"), O)) { return false; }
	TestTrue(TEXT("Fired"), R.FireBolts(1));
	R.Run(0.3f);
	TestTrue(FString::Printf(TEXT("The timer started (%f)"), R.P->GetSecondsSinceBoostRefill()), R.P->GetSecondsSinceBoostRefill() < 1.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("UI_HUD_BOOST_REFILL"), Hud->GetHudData().BoostRefillText, Ui(TEXT("UI_HUD_BOOST_REFILL")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().BoostRefillText.IsEmpty() || Hud->GetHudData().BoostRefillText == TEXT("UI_HUD_BOOST_REFILL"));
	R.Run(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Gone after 3 s"), Hud->GetHudData().BoostRefillText.IsEmpty());
	return true;
}

// ================================================================ the cargo cloud

AIM_TEST(FRewCloudSpill, "Test.LaserReward.Cloud.OnlyACargoKillSpillsOneCloudAtTheWreck")
bool FRewCloudSpill::RunTest(const FString&)
{
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.PlaceStatic(ETrafficType::Cargo, 20000.f);
		if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
		const FVector Spot = O->GetActorLocation();
		TestEqual(TEXT("No cloud yet"), CountClouds(R.W.World), 0);
		TestTrue(TEXT("Three bolts"), R.FireBolts(3));
		TestFalse(TEXT("Damaged, not destroyed"), O->IsDestroyed());
		TestEqual(TEXT("Damage alone spills nothing"), CountClouds(R.W.World), 0);
		R.Idle(0.3f);
		TestTrue(TEXT("The killing bolt"), R.FireBolts(1));
		TestTrue(TEXT("Destroyed"), O->IsDestroyed());
		if (!TestEqual(TEXT("One cloud"), CountClouds(R.W.World), 1)) { return false; }
		const ACargoCloud* C = FirstCloud(R.W.World);
		TestTrue(FString::Printf(TEXT("At the wreck (%f cm away)"), FVector::Dist(C->GetActorLocation(), Spot)), FVector::Dist(C->GetActorLocation(), Spot) < 300.f);
		TestTrue(FString::Printf(TEXT("A flyable size (%f cm radius)"), C->GetRadiusCm()), C->GetRadiusCm() > 200.f && C->GetRadiusCm() <= 3500.f);
		TestFalse(TEXT("Not collected yet"), C->IsCollected());
	}
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid })
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.PlaceStatic(Type, 20000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(O->GetToughness()));
		TestTrue(FString::Printf(TEXT("Type %d destroyed"), static_cast<int32>(Type)), O->IsDestroyed());
		TestEqual(FString::Printf(TEXT("Type %d: no cloud"), static_cast<int32>(Type)), CountClouds(R.W.World), 0);
		R.W.Tick(3.f);   // the ship flies through where it died
		TestEqual(FString::Printf(TEXT("Type %d: and no style charged"), static_cast<int32>(Type)), R.P->StyleDrive->GetStyle(), 0.f);
	}
	{
		FAimRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.PlaceStatic(ETrafficType::LargeAsteroid, 20000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(8));
		TestEqual(TEXT("Blocked bolts spill nothing"), CountClouds(R.W.World), 0);
	}
	return true;
}

AIM_TEST(FRewCloudThrough, "Test.LaserReward.Cloud.FlyingThroughTheCloudGivesFivePercentStyleOnce")
bool FRewCloudThrough::RunTest(const FString&)
{
	FAimRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Cargo, 15000.f);
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	const FVector Spot = O->GetActorLocation();
	TestTrue(TEXT("Shot down"), R.FireBolts(4));
	if (!TestTrue(TEXT("Destroyed"), O->IsDestroyed())) { return false; }
	TWeakObjectPtr<ACargoCloud> Cloud(FirstCloud(R.W.World));
	if (!TestTrue(TEXT("There is a cloud"), Cloud.IsValid())) { return false; }
	TestEqual(TEXT("Nothing charged yet"), R.P->StyleDrive->GetStyle(), 0.f);
	R.Run(3.f);   // the ship flies on through the wreck's spot, on the centre line
	TestNearlyEqual(TEXT("+5 style"), R.P->StyleDrive->GetStyle(), R.P->StyleDrive->CargoCloudCharge, 0.01f);
	TestTrue(TEXT("The cloud is taken"), CloudTaken(Cloud));
	TestTrue(FString::Printf(TEXT("The pop timer started (%f)"), R.P->GetSecondsSinceCargoCloud()), R.P->GetSecondsSinceCargoCloud() < 4.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("The HUD style bar shows it (5 percent)"), Hud->GetHudData().StyleFraction, 0.05f, 0.001f);

	// Again, through the same spot: nothing more.
	R.P->SetActorLocation(Spot - FVector(8000.0, 0.0, 0.0));
	R.Run(2.f);
	TestNearlyEqual(TEXT("A second pass gives nothing more"), R.P->StyleDrive->GetStyle(), R.P->StyleDrive->CargoCloudCharge, 0.01f);
	return true;
}

AIM_TEST(FRewCloudHud, "Test.Hud.LaserReward.TheCloudPickupShowsUiHudCargoCloudForAboutASecond")
bool FRewCloudHud::RunTest(const FString&)
{
	FAimRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Cargo, 15000.f);
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("No pop before"), Hud->GetHudData().CargoCloudText.IsEmpty());
	TestTrue(TEXT("Shot down"), R.FireBolts(4));
	R.Run(0.1f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Spilling the cloud is not the pickup: still no pop"), Hud->GetHudData().CargoCloudText.IsEmpty());
	// Fly through it, then look right after the pickup.
	for (int32 i = 0; i < 240 && R.P->StyleDrive->GetStyle() <= 0.f; ++i) { R.W.Tick(Frame); }
	if (!TestTrue(TEXT("Set up: the cloud was picked up"), R.P->StyleDrive->GetStyle() > 0.f)) { return false; }
	R.W.Tick(0.3f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("UI_HUD_CARGO_CLOUD"), Hud->GetHudData().CargoCloudText, Ui(TEXT("UI_HUD_CARGO_CLOUD")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().CargoCloudText.IsEmpty() || Hud->GetHudData().CargoCloudText == TEXT("UI_HUD_CARGO_CLOUD"));
	R.W.Tick(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Gone after 3 s"), Hud->GetHudData().CargoCloudText.IsEmpty());
	return true;
}

AIM_TEST(FRewCloudMiss, "Test.LaserReward.Cloud.NotFlyingThroughTheCloudGivesNothing")
bool FRewCloudMiss::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Cargo, 15000.f);
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	TestTrue(TEXT("Shot down"), R.FireBolts(4));
	if (!TestTrue(TEXT("Destroyed"), O->IsDestroyed())) { return false; }
	TWeakObjectPtr<ACargoCloud> Cloud(FirstCloud(R.W.World));
	if (!TestTrue(TEXT("There is a cloud"), Cloud.IsValid())) { return false; }
	const float Radius = Cloud->GetRadiusCm();
	if (!TestTrue(FString::Printf(TEXT("Set up: the cloud is small enough to dodge (%f)"), Radius), Radius <= 3500.f)) { return false; }
	// Steer round it: the ship is moved clear of the cloud's side and flies on past.
	FVector At = R.P->GetActorLocation();
	At.Y += Radius + R.P->GetShipRadius() + 1200.f;
	R.P->SetActorLocation(At);
	R.Run(3.5f);
	TestTrue(FString::Printf(TEXT("The ship passed the cloud (%f of %f)"), R.P->GetActorLocation().X, Cloud.IsValid() ? Cloud->GetActorLocation().X : 0.f), !Cloud.IsValid() || R.P->GetActorLocation().X > Cloud->GetActorLocation().X + 2000.f);
	TestEqual(TEXT("Style charged nothing"), R.P->StyleDrive->GetStyle(), 0.f);
	TestFalse(TEXT("The cloud was not taken"), Cloud.IsValid() && Cloud->IsCollected());
	return true;
}

AIM_TEST(FRewCloudRestart, "Test.LaserReward.Restart.RestartRunRemovesTheCloudsAndResetsTheShip")
bool FRewCloudRestart::RunTest(const FString&)
{
	FAimRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StartRun(100);
	ATrafficObject* O = R.PlaceStatic(ETrafficType::Cargo, 20000.f);
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	TestTrue(TEXT("Shot down"), R.FireBolts(4));
	if (!TestEqual(TEXT("One cloud"), CountClouds(R.W.World), 1)) { return false; }
	R.T->RestartRun();
	TestEqual(TEXT("No cloud after the restart"), CountClouds(R.W.World), 0);
	TestEqual(TEXT("Style 0"), R.P->StyleDrive->GetStyle(), 0.f);
	TestEqual(TEXT("Boost meter full"), R.Meter(), 1.f);
	TestNearlyEqual(TEXT("Speed back to a fresh start"), R.P->GetFlightModel().GetSpeed(), R.P->GetFlightModel().TopSpeed, 0.5f);
	return true;
}
