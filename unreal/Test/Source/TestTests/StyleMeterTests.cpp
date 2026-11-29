// T-090 (code task T-091): the round 7 style meter (spec work/T-069/m2_round7_spec.md section 6). Replaces StyleDriveTests.cpp. API and rules: Round7AHelpers.h.
// Gains (near miss +4, perfect dodge +20, perfect parry +30), the chain (4 s, 1 + 0.5 x steps, 3x cap, near misses neutral), the -15 collision loss, the sources that no longer give style,
// the banked Warp charge (max 1), restart and the HUD data. Perfect dodge DETECTION is tested in PerfectDodge*Tests.cpp; here the DebugPerfectDodge / DebugPerfectParry hooks drive the meter.
// Parry itself (the shield, the beam reflect) is T-092; its +30 is tested through DebugPerfectParry.

#include "Round7AHelpers.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace StyleTest;
using namespace R7A;

namespace StyleTest
{
	/**
	 * A barrel roll to the right passing a hazard. A dry run in an empty tunnel records the roll's path (position and ship radius on each frame), then the hazard is put in the Right lane at the along-tunnel
	 * position the rolling ship has at 0.4 s into the roll, and the ship's starting lateral position is solved (bisection on the recorded path) so that the CLOSEST APPROACH of the rolling ship to the
	 * hazard is GapCm, surface to surface. GapCm is 100 (it was 280): the rolling ship now flies 20 degrees off its nose, so the pass is judged only if the hazard is still ahead of the NOSE when the 300 cm zone is entered. Deterministic: both runs tick the same frames. T-081 (round 4): the slide now holds its speed to the end of the roll (it used to be 98 percent done at 0.55 s) and
	 * runs 20 degrees ahead, so the closest approach is solved on the whole path instead of one sample.
	 */
	struct FRollPlan
	{
		bool bValid = false;
		float StartLateral = 0.f;     // where the ship starts, so the rolling ship's closest approach to the hazard is GapCm
		float AlongCm = 0.f;          // the hazard's distance ahead of the ship at the start
		float ControlLateral = 0.f;   // the lateral position from which a ship flying straight (no roll) passes at GapCm: the control
	};

	inline FRollPlan PlanRollGap(ETrafficType Type, float GapCm)
	{
		FRollPlan Plan;
		FStyleRig D;
		if (!D.Valid()) { return Plan; }
		const FVector S0 = D.P->GetActorLocation();
		const float NormalRadius = D.P->GetShipRadius();
		if (!D.BarrelRoll()) { return Plan; }
		constexpr int32 SampleFrame = 24;   // 0.4 s into the roll: well inside the 0.6 s spin
		TArray<FVector> Path;
		TArray<float> Rad;
		bool bRollingAtSample = false;
		for (int32 i = 0; i < 40; ++i)
		{
			D.W.Tick(Frame);
			Path.Add(D.P->GetActorLocation() - S0);
			Rad.Add(D.P->GetShipRadius());
			if (i == SampleFrame) { bRollingAtSample = D.P->GetFlightModel().IsBarrelRolling(); }
		}
		const float HazardRadius = FTrafficSpec::For(Type).RadiusCm;
		const float HazardY = D.T->GetLaneOffsetCm(ETunnelLane::Right, 0.f).X;   // the Right lane's lateral offset (tunnel Right = +Y)
		const FVector& Sample = Path[SampleFrame];
		auto MinGap = [&](float StartY)
		{
			float Min = 1.0e9f;
			for (int32 i = 0; i < Path.Num(); ++i)
			{
				const double Dx = Path[i].X - Sample.X;
				const double Dy = static_cast<double>(StartY) + Path[i].Y - HazardY;
				const double Dz = Path[i].Z;
				Min = FMath::Min(Min, static_cast<float>(FMath::Sqrt(Dx * Dx + Dy * Dy + Dz * Dz)) - Rad[i] - HazardRadius);
			}
			return Min;
		};
		float Lo = HazardY - 9000.f, Hi = HazardY;   // far left: a big gap; on the hazard's own line: a collision
		for (int32 i = 0; i < 60; ++i)
		{
			const float Mid = 0.5f * (Lo + Hi);
			if (MinGap(Mid) > GapCm) { Lo = Mid; } else { Hi = Mid; }
		}
		Plan.StartLateral = 0.5f * (Lo + Hi);
		Plan.AlongCm = static_cast<float>(Sample.X);
		Plan.ControlLateral = HazardY - (NormalRadius + HazardRadius + GapCm);
		Plan.bValid = bRollingAtSample && Sample.Y > 500.f && Sample.X > 100.f && MinGap(Plan.StartLateral) > GapCm - 5.f && MinGap(Plan.StartLateral) < GapCm + 5.f;
		return Plan;
	}
}



// ---------------------------------------------------------------- defaults and the removed abilities

STYLE_TEST(FStyleMeterDefaults, "Test.Style.Meter.DefaultsMatchRoundSeven")
bool FStyleMeterDefaults::RunTest(const FString&)
{
	const UStyleDriveComponent* Cdo = GetDefault<UStyleDriveComponent>();
	TestEqual(TEXT("MaxStyle"), Cdo->MaxStyle, 100.f);
	TestEqual(TEXT("Near miss +4"), Cdo->NearMissCharge, 4.f);
	TestEqual(TEXT("Perfect dodge +20"), Cdo->PerfectDodgeCharge, 20.f);
	TestEqual(TEXT("Perfect parry +30"), Cdo->PerfectParryCharge, 30.f);
	TestEqual(TEXT("Chain window 4 s"), Cdo->StyleChainWindowSec, 4.f);
	TestEqual(TEXT("Each chain step adds 0.5"), Cdo->StyleChainStepBonus, 0.5f);
	TestEqual(TEXT("The chain multiplier caps at 3"), Cdo->StyleChainMaxMultiplier, 3.f);
	TestEqual(TEXT("A collision costs 15"), Cdo->CollisionStylePenalty, 15.f);
	TestEqual(TEXT("One Warp charge at most"), Cdo->MaxWarpCharges, 1);
	TestEqual(TEXT("Near miss distance 3 m"), Cdo->NearMissDistanceCm, 300.f);
	TestEqual(TEXT("Warp 800 m"), Cdo->WarpDistanceCm, 80000.f);
	TestEqual(TEXT("Warp steering lock 1 s"), Cdo->WarpSteerLockSec, 1.f);

	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestEqual(TEXT("Meter starts empty"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("Not full"), R.S->IsStyleFull());
	TestEqual(TEXT("No Warp banked"), R.S->GetWarpCharges(), 0);
	TestFalse(TEXT("so none is ready"), R.S->HasWarpCharge());
	TestFalse(TEXT("No Warp running"), R.S->IsWarpActive());
	TestFalse(TEXT("Steering free"), R.S->IsSteeringLocked());
	TestEqual(TEXT("No chain"), R.S->GetChainCount(), 0);
	return true;
}

STYLE_TEST(FStyleBlinkAndShieldGone, "Test.Style.Abilities.BlinkCrustShieldAndTheAbilitySelectAreGone")
bool FStyleBlinkAndShieldGone::RunTest(const FString&)
{
	static_assert(!THasBlinkDistance<UStyleDriveComponent>::value, "Blink must be removed");
	static_assert(!THasCrustShieldSec<UStyleDriveComponent>::value, "Crust Shield must be removed");
	static_assert(!THasGateCharge<UStyleDriveComponent>::value, "Gates no longer charge the meter");
	static_assert(!THasRollGapCharge<UStyleDriveComponent>::value, "The roll gap bonus is gone");
	static_assert(!THasCargoCloudCharge<UStyleDriveComponent>::value, "The cargo cloud gives no style");
	static_assert(!THasSelectAbility<UStyleDriveComponent>::value, "No ability select");
	static_assert(!THasCycleSelection<UStyleDriveComponent>::value, "No ability select");
	static_assert(!THasFireSelectedAbility<UStyleDriveComponent>::value, "FireWarp replaces FireSelectedAbility");
	TestTrue(TEXT("The pawn has no ability select console command"), ACrustBucketPawn::StaticClass()->FindFunctionByName(TEXT("CbStyleSelect")) == nullptr);
	TestTrue(TEXT("Nor a Blink command"), ACrustBucketPawn::StaticClass()->FindFunctionByName(TEXT("CbBlink")) == nullptr);
	TestTrue(TEXT("Nor a Crust Shield command"), ACrustBucketPawn::StaticClass()->FindFunctionByName(TEXT("CbShield")) == nullptr);
	return true;
}

STYLE_TEST(FStyleBlinkAndShieldSource, "Test.Style.Abilities.NoBlinkOrCrustShieldIsLeftInTheGameSourceOrTheUiText")
bool FStyleBlinkAndShieldSource::RunTest(const FString&)
{
	// ProjectDir is <repo>/unreal/Test/. Identifiers only; comments that merely mention history use other words.
	const TCHAR* Banned[] = { TEXT("EStyleAbility"), TEXT("CrustShield"), TEXT("BlinkDistanceCm"), TEXT("DoBlink"), TEXT("StyleSelect"), TEXT("UI_ABILITY_BLINK"), TEXT("UI_ABILITY_CRUST") };
	for (const TCHAR* File : { TEXT("Source/Test/CrustBucketHUD.cpp"), TEXT("Source/Test/CrustBucketHUD.h"), TEXT("Source/Test/CrustBucketPawn.cpp"), TEXT("Source/Test/CrustBucketPawn.h"),
		TEXT("Source/Test/StyleDriveComponent.cpp"), TEXT("Source/Test/StyleDriveComponent.h"), TEXT("Source/Test/TrafficObject.cpp") })
	{
		FString Text;
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), File));
		if (!TestTrue(FString::Printf(TEXT("Read %s"), *Path), FFileHelper::LoadFileToString(Text, *Path))) { continue; }
		for (const TCHAR* B : Banned) { TestFalse(FString::Printf(TEXT("%s no longer mentions %s"), File, B), Text.Contains(B)); }
	}
	FString Csv;
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	if (TestTrue(FString::Printf(TEXT("Read %s"), *CsvPath), FFileHelper::LoadFileToString(Csv, *CsvPath)))
	{
		TestFalse(TEXT("ui_text.csv has no Blink ability name any more (the Writer removes it, T-089)"), Csv.Contains(TEXT("UI_ABILITY_BLINK")));
		TestFalse(TEXT("nor a Crust Shield name"), Csv.Contains(TEXT("UI_ABILITY_CRUST")));
	}
	return true;
}

// ---------------------------------------------------------------- near misses

STYLE_TEST(FStyleNearMiss, "Test.Style.Charge.NearMissAddsFour")
bool FStyleNearMiss::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::LargeAsteroid })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("Nothing charged before the pass"), R.S->GetStyle(), 0.f);
		const float After = FlyPastStatic(R, Type, NearGap);
		TestTrue(FString::Printf(TEXT("Type %d: a pass 1.5 m clear of the surface charges 4 (got %f)"), static_cast<int32>(Type), After), FMath::IsNearlyEqual(After, 4.f, 0.01f));
		TestTrue(TEXT("The event is a near miss"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
		TestEqual(FString::Printf(TEXT("Type %d: no hull damage (it was a near miss)"), static_cast<int32>(Type)), R.P->GetHull(), R.P->GetMaxHull());
	}
	return true;
}

STYLE_TEST(FStyleFarMiss, "Test.Style.Charge.PassingMoreThanThreeMetresAwayChargesNothing")
bool FStyleFarMiss::RunTest(const FString&)
{
	for (const float Gap : { 600.f, 1500.f, 2400.f })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		const float After = FlyPastStatic(R, ETrafficType::SmallDebris, Gap);
		TestTrue(FString::Printf(TEXT("A pass %.0f cm clear charges nothing (got %f)"), Gap, After), After == 0.f);
	}
	FStyleRig Quiet;
	if (!TestTrue(TEXT("Rig built"), Quiet.Valid())) { return false; }
	Quiet.W.Tick(3.f);
	TestEqual(TEXT("Cruising alone charges nothing"), Quiet.S->GetStyle(), 0.f);
	return true;
}

STYLE_TEST(FStyleNearMissOnce, "Test.Style.Charge.NearMissCountsOncePerObjectEvenWhenTheShipStaysNearIt")
bool FStyleNearMissOnce::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	// The object crawls 4 m/s slower than the ship, so the ship takes seconds to overtake it and stays within 3 m of it for about a second or more.
	ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, 3000.f, R.Speed - 400.f);
	if (!TestNotNull(TEXT("Object spawned"), O)) { return false; }
	R.SetLateral(R.OffsetForGap(O, NearGap));
	R.W.Tick(14.f);
	TestTrue(FString::Printf(TEXT("Ship is well past the object now (ship %f, object %f)"), R.Dist(), O->GetDistanceAlongTunnel()), R.Dist() > O->GetDistanceAlongTunnel() + 2000.f);
	TestTrue(FString::Printf(TEXT("One near miss, one charge of 4 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 4.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleNearMissLiveOnly, "Test.Style.Charge.ADestroyedObjectIsNotANearMiss")
bool FStyleNearMissLiveOnly::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, 12000.f);
		if (!TestNotNull(TEXT("Object spawned"), O)) { return false; }
		if (!TestTrue(TEXT("The debris was destroyed"), Kill(O))) { return false; }
		R.SetLateral(R.OffsetForGap(O, NearGap));
		R.W.Tick(3.5f);
		TestEqual(TEXT("Passing the wreck charges nothing"), R.S->GetStyle(), 0.f);
	}
	FStyleRig C;
	if (!TestTrue(TEXT("Control rig built"), C.Valid())) { return false; }
	TestTrue(TEXT("Control: the live object charges 4"), FMath::IsNearlyEqual(FlyPastStatic(C, ETrafficType::SmallDebris, NearGap), 4.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleRollGapIsJustANearMiss, "Test.Style.Charge.ARollThroughAGapNearAHazardIsAPlainFourPointNearMissNowNotTwenty")
bool FStyleRollGapIsJustANearMiss::RunTest(const FString&)
{
	const FRollPlan Plan = PlanRollGap(ETrafficType::MediumAsteroid, 100.f);
	if (!TestTrue(FString::Printf(TEXT("The dry run found a usable roll path (lateral start %f, along %f)"), Plan.StartLateral, Plan.AlongCm), Plan.bValid)) { return false; }
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::MediumAsteroid, Plan.AlongCm, 0.f, ETunnelLane::Right);
	if (!TestNotNull(TEXT("Hazard spawned"), O)) { return false; }
	R.SetLateral(Plan.StartLateral);
	TestTrue(TEXT("The ship starts a barrel roll"), R.BarrelRoll());
	R.W.Tick(2.5f);
	TestEqual(TEXT("No collision on the way (hull untouched)"), R.P->GetHull(), R.P->GetMaxHull());
	TestEqual(TEXT("The roll through the gap is not a perfect dodge (nothing was predicted before it started)"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(FString::Printf(TEXT("A roll past a hazard charges the plain 4 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 4.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- what no longer charges the meter

STYLE_TEST(FStyleGateGivesNothing, "Test.Style.Charge.BoostGatesGiveNoStyle")
bool FStyleGateGivesNothing::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ABoostGate* G = R.Gate(8000.f);
	if (!TestNotNull(TEXT("Gate spawned"), G)) { return false; }
	R.W.Tick(3.f);
	TestTrue(TEXT("The gate was collected (set up)"), G->IsCollected());
	TestEqual(TEXT("No style from a gate"), R.S->GetStyle(), 0.f);
	TestEqual(TEXT("Nothing earned"), R.S->GetStyleEarned(), 0.f);
	TestEqual(TEXT("No chain started"), R.S->GetChainCount(), 0);
	return true;
}

STYLE_TEST(FStyleLaserKills, "Test.Style.Charge.LaserKillsGiveNoStyle")
bool FStyleLaserKills::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::Cargo })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		ATrafficObject* O = R.Obj(Type, 6000.f, R.Speed);   // rides with the ship, 60 m ahead, inside laser range
		if (!TestNotNull(TEXT("Target spawned"), O)) { return false; }
		FShipInput In = FlightTest::MakeInput();
		In.bLaser = true;
		R.P->SetDebugInput(In);
		for (int32 i = 0; i < 20 * 60 && !O->IsDestroyed(); ++i) { R.W.Tick(StyleTest::Frame); }
		R.Hands();
		TestTrue(FString::Printf(TEXT("Type %d was destroyed by the laser"), static_cast<int32>(Type)), O->IsDestroyed());
		R.W.Tick(0.5f);
		TestEqual(FString::Printf(TEXT("Type %d: a laser kill gives no style"), static_cast<int32>(Type)), R.S->GetStyle(), 0.f);
		TestEqual(FString::Printf(TEXT("Type %d: nor earned style"), static_cast<int32>(Type)), R.S->GetStyleEarned(), 0.f);
	}
	return true;
}

STYLE_TEST(FStyleCargoCloudGivesNothing, "Test.Style.Charge.TheCargoCloudStaysButGivesNoStyle")
bool FStyleCargoCloudGivesNothing::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::Cargo, 12000.f);
	if (!TestNotNull(TEXT("Cargo ship"), O)) { return false; }
	if (!TestTrue(TEXT("Destroyed (set up)"), Kill(O))) { return false; }
	int32 Clouds = 0;
	for (TActorIterator<ACargoCloud> It(R.W.World); It; ++It) { ++Clouds; }
	TestEqual(TEXT("The cargo kill still spills its cloud"), Clouds, 1);
	R.W.Tick(3.5f);   // the ship flies through the wreck's position
	TestEqual(TEXT("Flying through it gives no style"), R.S->GetStyle(), 0.f);
	TestEqual(TEXT("Nor earned"), R.S->GetStyleEarned(), 0.f);
	return true;
}

STYLE_TEST(FStyleRollsAndTimeGiveNothing, "Test.Style.Charge.RollingBoostingAndCruisingGiveNoStyle")
bool FStyleRollsAndTimeGiveNothing::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("A roll in empty space (set up)"), R.BarrelRoll());
	R.W.Tick(1.f);
	R.P->SetDebugInput(FlightTest::MakeInput(true));   // boost
	R.W.Tick(1.f);
	R.Hands();
	R.W.Tick(2.f);
	TestEqual(TEXT("No style from any of it"), R.S->GetStyle(), 0.f);
	TestEqual(TEXT("Nothing earned"), R.S->GetStyleEarned(), 0.f);
	return true;
}

// ---------------------------------------------------------------- the debug hooks and the chain

STYLE_TEST(FStyleHookGains, "Test.Style.Gain.APerfectDodgeIsTwentyAndAPerfectParryIsThirty")
bool FStyleHookGains::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("Perfect dodge +20"), Dodge(R), 20.f);
		TestTrue(TEXT("The event is a PerfectDodge"), R.S->GetLastEvent() == EStyleEvent::PerfectDodge);
		TestEqual(TEXT("The meter is 20"), R.S->GetStyle(), 20.f);
		TestEqual(TEXT("Earned 20"), R.S->GetStyleEarned(), 20.f);
		TestEqual(TEXT("A chain of one"), R.S->GetChainCount(), 1);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("Perfect parry +30"), Parry(R), 30.f);
		TestTrue(TEXT("The event is a PerfectParry"), R.S->GetLastEvent() == EStyleEvent::PerfectParry);
		TestEqual(TEXT("The meter is 30"), R.S->GetStyle(), 30.f);
		TestEqual(TEXT("A chain of one"), R.S->GetChainCount(), 1);
	}
	return true;
}

STYLE_TEST(FStyleChainDodges, "Test.Style.Chain.DodgesInAChainAreTwentyThirtyFortyFiftySixtyAndCapAtSixty")
bool FStyleChainDodges::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const float Want[] = { 20.f, 30.f, 40.f, 50.f, 60.f, 60.f, 60.f };
	for (int32 i = 0; i < 7; ++i)
	{
		R.S->SetStyle(0.f);   // keep the meter away from banking so the gain is what is read
		TestEqual(FString::Printf(TEXT("Dodge %d of the chain"), i + 1), Dodge(R), Want[i]);
		TestEqual(FString::Printf(TEXT("Chain count after dodge %d"), i + 1), R.S->GetChainCount(), i + 1);
		Wait(R, 1.f);
	}
	return true;
}

STYLE_TEST(FStyleChainParries, "Test.Style.Chain.ParriesInAChainAreThirtyFortyFiveSixtySeventyFiveNinetyAndCapAtNinety")
bool FStyleChainParries::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const float Want[] = { 30.f, 45.f, 60.f, 75.f, 90.f, 90.f };
	for (int32 i = 0; i < 6; ++i)
	{
		R.S->SetStyle(0.f);
		TestEqual(FString::Printf(TEXT("Parry %d of the chain"), i + 1), Parry(R), Want[i]);
		Wait(R, 1.f);
	}
	return true;
}

STYLE_TEST(FStyleChainMixed, "Test.Style.Chain.DodgesAndParriesShareOneChain")
bool FStyleChainMixed::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("A dodge first: 20"), Dodge(R), 20.f);
		Wait(R, 1.f);
		TestEqual(TEXT("then a parry is the second step: 30 x 1.5"), Parry(R), 45.f);
		TestEqual(TEXT("Chain of two"), R.S->GetChainCount(), 2);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("A parry first: 30"), Parry(R), 30.f);
		Wait(R, 1.f);
		TestEqual(TEXT("then a dodge is the second step: 20 x 1.5"), Dodge(R), 30.f);
	}
	return true;
}

STYLE_TEST(FStyleChainWindow, "Test.Style.Chain.TheWindowIsFourSecondsBetweenTwoPerfectEvents")
bool FStyleChainWindow::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		Dodge(R);
		Wait(R, 3.8f);
		TestEqual(TEXT("3.8 s later it still chains: 20 x 1.5"), Dodge(R), 30.f);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		Dodge(R);
		Wait(R, 4.2f);
		TestEqual(TEXT("The chain ran out: no live chain"), R.S->GetChainCount(), 0);
		TestEqual(TEXT("4.2 s later it starts over: 20"), Dodge(R), 20.f);
		TestEqual(TEXT("A new chain of one"), R.S->GetChainCount(), 1);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		Dodge(R);
		Wait(R, 3.f);
		Dodge(R);   // 30, the second step
		Wait(R, 3.f);
		TestEqual(TEXT("3 s after the previous one it is the third step: 20 x 2"), Dodge(R), 40.f);
	}
	return true;
}

STYLE_TEST(FStyleChainWindowTunable, "Test.Style.Chain.TheWindowTheStepAndTheCapAreTunables")
bool FStyleChainWindowTunable::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->StyleChainWindowSec = 1.f;
	R.S->StyleChainStepBonus = 1.f;
	R.S->StyleChainMaxMultiplier = 2.5f;
	R.S->PerfectDodgeCharge = 10.f;
	TestEqual(TEXT("First: 10"), Dodge(R), 10.f);
	Wait(R, 0.5f);
	TestEqual(TEXT("Inside the 1 s window, step bonus 1: 10 x 2"), Dodge(R), 20.f);
	Wait(R, 0.5f);
	TestEqual(TEXT("Third: 10 x 3 capped at 2.5"), Dodge(R), 25.f);
	Wait(R, 1.5f);
	TestEqual(TEXT("Past the 1 s window it starts over"), Dodge(R), 10.f);
	return true;
}

STYLE_TEST(FStyleChainNearMissNeutral, "Test.Style.Chain.NearMissesAreNeutralTheyNeitherBreakNorExtendNorCountAsAStep")
bool FStyleChainNearMissNeutral::RunTest(const FString&)
{
	{
		// A near miss between two dodges: the chain survives it and the near miss is a flat 4.
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("A dodge: 20"), Dodge(R), 20.f);
		const float After = FlyPastStatic(R, ETrafficType::SmallDebris, NearGap);   // about 3.5 s
		TestTrue(FString::Printf(TEXT("The near miss added a flat 4 (meter %f)"), After), FMath::IsNearlyEqual(After, 24.f, 0.01f));
		TestEqual(TEXT("It is no multiplied gain"), R.S->GetLastEventCharge(), 4.f);
		TestEqual(TEXT("and no chain step: still a chain of one"), R.S->GetChainCount(), 1);
		Wait(R, 0.2f);   // about 3.7 s after the first dodge
		TestEqual(TEXT("The chain survived the near miss: the second dodge is 20 x 1.5"), Dodge(R), 30.f);
	}
	{
		// A near miss does not refresh the window: the window runs from the last PERFECT event.
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		Dodge(R);
		FlyPastStatic(R, ETrafficType::SmallDebris, NearGap);
		Wait(R, 1.4f);   // about 4.9 s after the dodge
		TestEqual(TEXT("More than 4 s after the dodge, the near miss in between did not keep the chain alive: 20"), Dodge(R), 20.f);
	}
	return true;
}

// ---------------------------------------------------------------- the loss

STYLE_TEST(FStyleCollisionCosts, "Test.Style.Loss.ACollisionWithAnyTrafficObjectCostsFifteenAndBreaksTheChain")
bool FStyleCollisionCosts::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::Cargo })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		R.S->SetStyle(0.f);
		Dodge(R);
		Wait(R, 0.5f);
		Dodge(R);   // 20 + 30 = 50 on the meter, a chain of two
		if (!TestEqual(TEXT("Set up: 50 on the meter and a chain of two"), R.S->GetStyle(), 50.f)) { return false; }
		R.Obj(Type, 3000.f);   // dead ahead on the line
		R.W.Tick(1.5f);
		TestTrue(FString::Printf(TEXT("Type %d: the ship hit it (hull below full)"), static_cast<int32>(Type)), R.P->GetHull() < R.P->GetMaxHull());
		TestTrue(FString::Printf(TEXT("Type %d: the collision cost exactly 15 (meter %f)"), static_cast<int32>(Type), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 35.f, 0.01f));
		TestEqual(FString::Printf(TEXT("Type %d: the chain is broken"), static_cast<int32>(Type)), R.S->GetChainCount(), 0);
		TestEqual(FString::Printf(TEXT("Type %d: the next perfect dodge starts over at 20"), static_cast<int32>(Type)), Dodge(R), 20.f);
	}
	return true;
}

STYLE_TEST(FStyleCollisionEnforcer, "Test.Style.Loss.ACollisionWithAnEnforcerCostsFifteenToo")
bool FStyleCollisionEnforcer::RunTest(const FString&)
{
	// An Enforcer is a traffic object of type Enforcer (a plain one here: parked dead ahead on the line, so the ship flies into it, the same collision path the Enforcer ships use).
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->SetStyle(50.f);
	ATrafficObject* E = R.Obj(ETrafficType::Enforcer, 3000.f);
	if (!TestNotNull(TEXT("Enforcer spawned"), E)) { return false; }
	R.W.Tick(1.5f);
	TestTrue(TEXT("The ship was hit (hull below full)"), R.P->GetHull() < R.P->GetMaxHull());
	TestTrue(FString::Printf(TEXT("It cost 15 (meter %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 35.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleCollisionOncePerEpisode, "Test.Style.Loss.OneCollisionCostsOnceAndEachNewOneCostsAgain")
bool FStyleCollisionOncePerEpisode::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->SetStyle(60.f);
	R.Obj(ETrafficType::MediumAsteroid, 3000.f);
	R.W.Tick(1.5f);
	TestTrue(FString::Printf(TEXT("One collision, one 15 (meter %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 45.f, 0.01f));
	R.W.Tick(2.f);   // the hull's invulnerability window is long over
	R.Obj(ETrafficType::SmallDebris, 3000.f);
	R.W.Tick(1.5f);
	TestTrue(FString::Printf(TEXT("A second collision costs 15 again (meter %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 30.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleCollisionFloorAndBank, "Test.Style.Loss.TheMeterNeverGoesBelowZeroAndABankedWarpIsKept")
bool FStyleCollisionFloorAndBank::RunTest(const FString&)
{
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		R.S->SetStyle(5.f);
		R.Obj(ETrafficType::MediumAsteroid, 3000.f);
		R.W.Tick(1.5f);
		TestEqual(TEXT("5 - 15 stops at 0"), R.S->GetStyle(), 0.f);
	}
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		BankWarp(R);
		R.S->SetStyle(30.f);
		R.Obj(ETrafficType::MediumAsteroid, 3000.f);
		R.W.Tick(1.5f);
		TestTrue(FString::Printf(TEXT("The meter took the 15 (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 15.f, 0.01f));
		TestEqual(TEXT("The banked Warp charge is untouched"), R.S->GetWarpCharges(), 1);
	}
	return true;
}

STYLE_TEST(FStyleWallScrapFree, "Test.Style.Loss.WallScrapesCostNoStyleAndKeepTheChain")
bool FStyleWallScrapFree::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->SetStyle(0.f);
	Dodge(R);   // 20 on the meter, a chain of one
	R.SetLateral(R.T->GetRadiusAt(R.Dist()) - 400.f);   // close to the wall on the right
	R.Steer(FVector2D(1.0, 0.0));
	float Elapsed = 0.f;
	for (int32 i = 0; i < 180 && R.T->GetWallHitCount() == 0; ++i) { R.W.Tick(StyleTest::Frame); Elapsed += StyleTest::Frame; }
	R.Hands();
	if (!TestTrue(TEXT("The ship hit the wall (set up)"), R.T->GetWallHitCount() > 0)) { return false; }
	TestEqual(TEXT("A wall hit costs no style"), R.S->GetStyle(), 20.f);
	TestTrue(TEXT("and the chain is alive (it is well inside the 4 s window)"), Elapsed < 3.f && R.S->GetChainCount() == 1);
	return true;
}

STYLE_TEST(FStyleWarpPhasesNoLoss, "Test.Style.Loss.AWarpJumpThroughTrafficCostsNothing")
bool FStyleWarpPhasesNoLoss::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	BankWarp(R);
	R.S->SetStyle(50.f);
	R.Obj(ETrafficType::MediumAsteroid, 30000.f);
	R.Obj(ETrafficType::Civilian, 50000.f);
	if (!TestTrue(TEXT("Warp fires (set up)"), R.S->FireWarp())) { return false; }
	TestTrue(TEXT("The jump ends"), R.WaitForAbilityEnd());
	R.W.Tick(0.5f);
	TestEqual(TEXT("No hull damage: nothing was hit"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(FString::Printf(TEXT("No style lost (meter %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 50.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- banking

STYLE_TEST(FStyleBankFull, "Test.Style.Bank.AFullMeterBanksOneWarpChargeAndResetsToZero")
bool FStyleBankFull::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->AddStyleCharge(60.f);
	TestEqual(TEXT("60 on the meter"), R.S->GetStyle(), 60.f);
	TestTrue(TEXT("Fraction 0.6"), FMath::IsNearlyEqual(R.S->GetStyleFraction(), 0.6f, 0.001f));
	R.S->AddStyleCharge(0.f);
	R.S->AddStyleCharge(-30.f);
	TestEqual(TEXT("Zero and negative charges are ignored"), R.S->GetStyle(), 60.f);
	TestEqual(TEXT("No charge yet"), R.S->GetWarpCharges(), 0);
	R.S->AddStyleCharge(40.f);
	TestEqual(TEXT("A full meter banks one charge"), R.S->GetWarpCharges(), 1);
	TestTrue(TEXT("and it is ready"), R.S->HasWarpCharge());
	TestEqual(TEXT("and the meter reset to 0"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("Not 'full' any more"), R.S->IsStyleFull());
	return true;
}

STYLE_TEST(FStyleBankOverflow, "Test.Style.Bank.AGainThatOverfillsBanksAndTheMeterStartsFromZero")
bool FStyleBankOverflow::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->SetStyle(90.f);
	TestEqual(TEXT("A dodge adds 20"), Dodge(R), 20.f);
	TestEqual(TEXT("90 + 20 banked a charge"), R.S->GetWarpCharges(), 1);
	TestEqual(TEXT("and the meter is 0, the overflow is dropped"), R.S->GetStyle(), 0.f);
	return true;
}

STYLE_TEST(FStyleBankCaps, "Test.Style.Bank.WhileAChargeIsBankedTheMeterKeepsFillingButCapsAtFull")
bool FStyleBankCaps::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	BankWarp(R);
	if (!TestEqual(TEXT("A charge is banked (set up)"), R.S->GetWarpCharges(), 1)) { return false; }
	R.S->AddStyleCharge(30.f);
	TestEqual(TEXT("The meter keeps filling: 30"), R.S->GetStyle(), 30.f);
	R.S->AddStyleCharge(500.f);
	TestEqual(TEXT("and caps at 100"), R.S->GetStyle(), 100.f);
	TestTrue(TEXT("Full"), R.S->IsStyleFull());
	TestEqual(TEXT("with fraction 1"), R.S->GetStyleFraction(), 1.f);
	TestEqual(TEXT("No second charge (max 1)"), R.S->GetWarpCharges(), 1);
	R.S->SetStyle(98.f);
	Dodge(R);
	TestEqual(TEXT("A real gain on a nearly full meter also caps"), R.S->GetStyle(), 100.f);
	TestEqual(TEXT("and still no second charge"), R.S->GetWarpCharges(), 1);
	return true;
}

STYLE_TEST(FStyleBankMaxTunable, "Test.Style.Bank.MaxWarpChargesIsATunable")
bool FStyleBankMaxTunable::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->MaxWarpCharges = 2;
	R.S->AddStyleCharge(100.f);
	R.S->AddStyleCharge(100.f);
	TestEqual(TEXT("Two charges with a max of 2"), R.S->GetWarpCharges(), 2);
	TestEqual(TEXT("and the meter reset after the second"), R.S->GetStyle(), 0.f);
	R.S->AddStyleCharge(100.f);
	TestEqual(TEXT("A third is not banked"), R.S->GetWarpCharges(), 2);
	TestEqual(TEXT("the meter caps"), R.S->GetStyle(), 100.f);
	return true;
}

STYLE_TEST(FStyleFireWarp, "Test.Style.Bank.FireWarpNeedsAChargeSpendsItAndLeavesTheMeterAlone")
bool FStyleFireWarp::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	int32 Fired = 0;
	R.S->OnWarpFired.AddLambda([&Fired]() { ++Fired; });
	R.S->SetStyle(80.f);
	TestFalse(TEXT("No charge: the Warp does not fire, whatever the meter holds"), R.S->FireWarp());
	TestEqual(TEXT("Nothing changed"), R.S->GetStyle(), 80.f);
	TestFalse(TEXT("No Warp running"), R.S->IsWarpActive());
	TestEqual(TEXT("No event"), Fired, 0);

	BankWarp(R);
	R.S->SetStyle(40.f);
	TestTrue(TEXT("With a charge it fires"), R.S->FireWarp());
	TestEqual(TEXT("One fire event"), Fired, 1);
	TestEqual(TEXT("The charge is spent"), R.S->GetWarpCharges(), 0);
	TestTrue(TEXT("The Warp runs"), R.S->IsWarpActive());
	TestEqual(TEXT("The meter was not touched: still 40"), R.S->GetStyle(), 40.f);
	TestFalse(TEXT("A second fire while it runs does nothing"), R.S->FireWarp());
	TestEqual(TEXT("Still one fire event"), Fired, 1);
	TestTrue(TEXT("The jump ends"), R.WaitForAbilityEnd());
	TestFalse(TEXT("No charge left: no second jump"), R.S->FireWarp());
	R.S->AddStyleCharge(60.f);   // 40 + 60: a full meter banks again
	TestEqual(TEXT("A full meter banks the next charge"), R.S->GetWarpCharges(), 1);
	TestTrue(TEXT("and it fires again"), R.S->FireWarp());
	TestEqual(TEXT("Two fire events in all"), Fired, 2);
	return true;
}

STYLE_TEST(FStyleRestartState, "Test.Style.Restart.ResetsTheMeterTheBankedChargeTheWarpAndTheChain")
bool FStyleRestartState::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	BankWarp(R);
	R.S->SetStyle(60.f);
	Dodge(R);
	R.T->RestartRun();
	TestEqual(TEXT("Meter back to 0"), R.S->GetStyle(), 0.f);
	TestEqual(TEXT("The banked charge is gone"), R.S->GetWarpCharges(), 0);
	TestEqual(TEXT("No chain"), R.S->GetChainCount(), 0);
	TestEqual(TEXT("Earned 0"), R.S->GetStyleEarned(), 0.f);
	TestEqual(TEXT("The first dodge after the restart is a first link: 20"), Dodge(R), 20.f);

	R.T->RestartRun();
	BankWarp(R);
	TestTrue(TEXT("Warp fires (set up)"), R.S->FireWarp());
	R.W.Tick(0.2f);
	R.T->RestartRun();
	TestFalse(TEXT("The Warp does not continue after the restart"), R.S->IsWarpActive());
	TestFalse(TEXT("Steering free"), R.S->IsSteeringLocked());
	R.W.Tick(3.f);
	TestTrue(FString::Printf(TEXT("3 s later the ship has only cruised from the start (at %f cm, a warp would be past 80000)"), R.Dist()), R.Dist() < 50000.f);
	return true;
}

// ---------------------------------------------------------------- HUD data

STYLE_TEST(FStyleHudMeter, "Test.Style.Hud.ExposesTheMeterTheWarpChargeAndTheChain")
bool FStyleHudMeter::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD spawned"), Hud)) { return false; }

	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Empty meter: fraction 0"), Hud->GetHudData().StyleFraction, 0.f);
	TestFalse(TEXT("No Warp ready"), Hud->GetHudData().bWarpReady);
	TestEqual(TEXT("No charges"), Hud->GetHudData().WarpCharges, 0);
	TestEqual(TEXT("No chain"), Hud->GetHudData().ChainCount, 0);
	TestTrue(TEXT("No chain text"), Hud->GetHudData().ChainText.IsEmpty());
	TestEqual(TEXT("Label is UI_HUD_STYLE"), Hud->GetHudData().StyleLabel, StyleTest::Ui(TEXT("UI_HUD_STYLE")));
	TestEqual(TEXT("Charging text"), Hud->GetHudData().StyleStateText, StyleTest::Ui(TEXT("UI_HUD_STYLE_CHARGING")));

	R.S->AddStyleCharge(25.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(FString::Printf(TEXT("Fraction 0.25 (got %f)"), Hud->GetHudData().StyleFraction), FMath::IsNearlyEqual(Hud->GetHudData().StyleFraction, 0.25f, 0.001f));
	TestFalse(TEXT("Still no Warp"), Hud->GetHudData().bWarpReady);

	R.S->AddStyleCharge(75.f);   // banks
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("A Warp is ready"), Hud->GetHudData().bWarpReady);
	TestEqual(TEXT("One charge"), Hud->GetHudData().WarpCharges, 1);
	TestEqual(TEXT("The meter reset: fraction 0"), Hud->GetHudData().StyleFraction, 0.f);
	TestEqual(TEXT("Ready text"), Hud->GetHudData().StyleStateText, StyleTest::Ui(TEXT("UI_HUD_STYLE_READY")));

	R.S->SetStyle(0.f);
	Dodge(R);
	R.S->SetStyle(0.f);
	Dodge(R);
	R.S->SetStyle(0.f);
	Dodge(R);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Chain count 3"), Hud->GetHudData().ChainCount, 3);
	TestTrue(FString::Printf(TEXT("Chain text shows the number (got '%s')"), *Hud->GetHudData().ChainText), Hud->GetHudData().ChainText.Contains(TEXT("3")) && Hud->GetHudData().ChainText != TEXT("UI_HUD_CHAIN"));
	Wait(R, 4.5f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The chain ran out"), Hud->GetHudData().ChainCount, 0);
	TestTrue(TEXT("and its text is gone"), Hud->GetHudData().ChainText.IsEmpty());

	Hud->UpdateHudData(nullptr, nullptr);
	TestEqual(TEXT("Null pawn: fraction 0"), Hud->GetHudData().StyleFraction, 0.f);
	TestFalse(TEXT("Null pawn: no Warp"), Hud->GetHudData().bWarpReady);
	return true;
}

STYLE_TEST(FStyleHudStrings, "Test.Style.Hud.StringsExistInTheUiCsv")
bool FStyleHudStrings::RunTest(const FString&)
{
	for (const TCHAR* Id : { TEXT("UI_HUD_STYLE"), TEXT("UI_HUD_STYLE_READY"), TEXT("UI_HUD_STYLE_CHARGING"), TEXT("UI_HUD_CHAIN") })
	{
		const FString Text = StyleTest::Ui(Id);
		TestTrue(FString::Printf(TEXT("%s has a row in design/ui_text.csv (got '%s'; the Writer adds UI_HUD_CHAIN, T-089)"), Id, *Text), !Text.IsEmpty() && Text != Id);
	}
	return true;
}
