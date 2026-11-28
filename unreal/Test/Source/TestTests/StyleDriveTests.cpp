// T-057 (code task T-058): the style drive meter, charging, firing rules, selection, restart and HUD data.
// The API and the rules are documented in StyleTestHelpers.h (read its header first). Ability behaviour is in StyleAbilityTests.cpp, input in StyleInputTests.cpp.

#include "StyleTestHelpers.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace StyleTest;

// ---------------------------------------------------------------- defaults

STYLE_TEST(FStyleMeterDefaults, "Test.Style.Meter.DefaultsMatchTheDesign")
bool FStyleMeterDefaults::RunTest(const FString&)
{
	const UStyleDriveComponent* Cdo = GetDefault<UStyleDriveComponent>();
	TestEqual(TEXT("MaxStyle"), Cdo->MaxStyle, 100.f);
	TestEqual(TEXT("Near miss charge"), Cdo->NearMissCharge, 10.f);
	TestEqual(TEXT("Gate charge"), Cdo->GateCharge, 15.f);
	TestEqual(TEXT("Barrel roll gap charge"), Cdo->RollGapCharge, 20.f);
	TestEqual(TEXT("Chain bonus"), Cdo->ChainBonus, 5.f);
	TestEqual(TEXT("Chain window"), Cdo->ChainWindowSec, 2.f);
	TestEqual(TEXT("Near miss distance 3 m"), Cdo->NearMissDistanceCm, 300.f);
	TestEqual(TEXT("Blink 60 m"), Cdo->BlinkDistanceCm, 6000.f);
	TestEqual(TEXT("Crust Shield 4 s"), Cdo->CrustShieldSec, 4.f);
	TestEqual(TEXT("Warp 800 m (T-071: was 400 m; the full default check is in HighOctaneTests.cpp)"), Cdo->WarpDistanceCm, 80000.f);
	TestEqual(TEXT("Warp steering lock 1 s"), Cdo->WarpSteerLockSec, 1.f);
	TestTrue(TEXT("The prototype unlocks every ability by default"), Cdo->bPrototypeUnlockAllAbilities);

	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestEqual(TEXT("Meter starts empty"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("Not full"), R.S->IsStyleFull());
	TestEqual(TEXT("Blink is selected at the start"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(EStyleAbility::Blink));
	TestFalse(TEXT("Nothing running"), R.S->IsAbilityActive());
	TestFalse(TEXT("Steering free"), R.S->IsSteeringLocked());
	return true;
}

// ---------------------------------------------------------------- charging

STYLE_TEST(FStyleNearMiss, "Test.Style.Charge.NearMissAddsTen")
bool FStyleNearMiss::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid, ETrafficType::LargeAsteroid })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		TestEqual(TEXT("Nothing charged before the pass"), R.S->GetStyle(), 0.f);
		const float After = FlyPastStatic(R, Type, NearGap);
		TestTrue(FString::Printf(TEXT("Type %d: a pass 1.5 m clear of the surface charges 10 (got %f)"), static_cast<int32>(Type), After), FMath::IsNearlyEqual(After, 10.f, 0.01f));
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
	// And a ship that never comes near anything: 2 s of plain cruising at the start.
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
	TestTrue(FString::Printf(TEXT("One near miss, one charge of 10 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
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
		for (int32 i = 0; i < 6 && !O->IsDestroyed(); ++i) { O->ApplyLaserHit(); }
		if (!TestTrue(TEXT("The debris was destroyed"), O->IsDestroyed())) { return false; }
		R.SetLateral(R.OffsetForGap(O, NearGap));
		R.W.Tick(3.5f);
		TestEqual(TEXT("Passing the wreck charges nothing"), R.S->GetStyle(), 0.f);
	}
	// Control: the same pass of a live object charges.
	FStyleRig C;
	if (!TestTrue(TEXT("Control rig built"), C.Valid())) { return false; }
	TestTrue(TEXT("Control: the live object charges 10"), FMath::IsNearlyEqual(FlyPastStatic(C, ETrafficType::SmallDebris, NearGap), 10.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleGate, "Test.Style.Charge.BoostGateAddsFifteen")
bool FStyleGate::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ABoostGate* G = R.Gate(8000.f);
	if (!TestNotNull(TEXT("Gate spawned"), G)) { return false; }
	R.W.Tick(3.f);
	TestTrue(TEXT("The gate was collected"), G->IsCollected());
	TestTrue(FString::Printf(TEXT("A gate charges 15 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 15.f, 0.01f));
	return true;
}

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

STYLE_TEST(FStyleRollGap, "Test.Style.Charge.BarrelRollThroughAGapNearAHazardAddsTwenty")
bool FStyleRollGap::RunTest(const FString&)
{
	const FRollPlan Plan = PlanRollGap(ETrafficType::MediumAsteroid, 100.f);
	if (!TestTrue(FString::Printf(TEXT("The dry run found a usable roll path (lateral start %f, along %f; T-081: solved on the whole path)"), Plan.StartLateral, Plan.AlongCm), Plan.bValid)) { return false; }

	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::MediumAsteroid, Plan.AlongCm, 0.f, ETunnelLane::Right);
	if (!TestNotNull(TEXT("Hazard spawned"), O)) { return false; }
	R.SetLateral(Plan.StartLateral);
	TestTrue(TEXT("The ship starts a barrel roll"), R.BarrelRoll());
	R.W.Tick(2.5f);
	TestEqual(TEXT("No collision on the way (hull untouched)"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(FString::Printf(TEXT("A barrel roll past a hazard charges 20, not 10 and not 30 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleRollGapControl, "Test.Style.Charge.TheSameGapWithoutARollIsAPlainNearMiss")
bool FStyleRollGapControl::RunTest(const FString&)
{
	const FRollPlan Plan = PlanRollGap(ETrafficType::MediumAsteroid, 100.f);
	if (!TestTrue(TEXT("The dry run found a usable roll path"), Plan.bValid)) { return false; }

	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::MediumAsteroid, Plan.AlongCm, 0.f, ETunnelLane::Right);
	if (!TestNotNull(TEXT("Hazard spawned"), O)) { return false; }
	R.SetLateral(Plan.ControlLateral);   // flies straight at the same closest-approach gap
	R.W.Tick(0.1f + 2.5f);
	TestEqual(TEXT("No collision"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(FString::Printf(TEXT("Without a roll it is a plain near miss, 10 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleLaserKills, "Test.Style.Charge.LaserKillsChargeNothing")
bool FStyleLaserKills::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::Civilian, ETrafficType::MediumAsteroid })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		ATrafficObject* O = R.Obj(Type, 6000.f, R.Speed);   // rides with the ship, 60 m ahead, inside laser range
		if (!TestNotNull(TEXT("Target spawned"), O)) { return false; }
		FShipInput In = FlightTest::MakeInput();
		In.bLaser = true;
		R.P->SetDebugInput(In);
		for (int32 i = 0; i < 12 * 60 && !O->IsDestroyed(); ++i) { R.W.Tick(Frame); }
		R.Hands();
		TestTrue(FString::Printf(TEXT("Type %d was destroyed by the laser"), static_cast<int32>(Type)), O->IsDestroyed());
		R.W.Tick(0.5f);
		TestEqual(FString::Printf(TEXT("Type %d: a laser kill charges nothing"), static_cast<int32>(Type)), R.S->GetStyle(), 0.f);
	}
	return true;
}

STYLE_TEST(FStyleClamp, "Test.Style.Meter.ClampsAtOneHundredAndIgnoresNonPositiveCharges")
bool FStyleClamp::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->AddStyleCharge(60.f);
	TestEqual(TEXT("60"), R.S->GetStyle(), 60.f);
	TestTrue(TEXT("Fraction 0.6"), FMath::IsNearlyEqual(R.S->GetStyleFraction(), 0.6f, 0.001f));
	R.S->AddStyleCharge(0.f);
	R.S->AddStyleCharge(-30.f);
	TestEqual(TEXT("Zero and negative charges are ignored"), R.S->GetStyle(), 60.f);
	R.S->AddStyleCharge(150.f);
	TestEqual(TEXT("Clamped at 100"), R.S->GetStyle(), 100.f);
	TestTrue(TEXT("Full"), R.S->IsStyleFull());
	TestEqual(TEXT("Fraction 1"), R.S->GetStyleFraction(), 1.f);

	// A real event on a nearly full meter clamps too.
	FStyleRig G;
	if (!TestTrue(TEXT("Second rig built"), G.Valid())) { return false; }
	G.S->AddStyleCharge(95.f);
	G.Gate(8000.f);
	G.W.Tick(3.f);
	TestEqual(TEXT("95 + a gate (15) is 100, not 110"), G.S->GetStyle(), 100.f);
	return true;
}

// ---------------------------------------------------------------- chains

STYLE_TEST(FStyleChainTwo, "Test.Style.Chain.TwoNearMissesWithinTwoSecondsChargeTenThenFifteen")
bool FStyleChainTwo::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* A = R.Obj(ETrafficType::SmallDebris, D(8000.f));
	R.Obj(ETrafficType::SmallDebris, D(13000.f));   // 50 m later (100 m now): 0.9 s
	if (!TestNotNull(TEXT("Objects spawned"), A)) { return false; }
	R.SetLateral(R.OffsetForGap(A, NearGap));
	R.W.Tick(4.f);
	TestTrue(FString::Printf(TEXT("10 + (10 + 5) = 25 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 25.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleChainThree, "Test.Style.Chain.EachExtraLinkAddsFiveMore")
bool FStyleChainThree::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* A = R.Obj(ETrafficType::SmallDebris, D(8000.f));
	R.Obj(ETrafficType::SmallDebris, D(13000.f));
	R.Obj(ETrafficType::SmallDebris, D(18000.f));
	if (!TestNotNull(TEXT("Objects spawned"), A)) { return false; }
	R.SetLateral(R.OffsetForGap(A, NearGap));
	R.W.Tick(5.f);
	TestTrue(FString::Printf(TEXT("10 + 15 + 20 = 45 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 45.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleChainWindow, "Test.Style.Chain.EventsMoreThanTwoSecondsApartAreNotAChain")
bool FStyleChainWindow::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ATrafficObject* A = R.Obj(ETrafficType::SmallDebris, D(6000.f));
	R.Obj(ETrafficType::SmallDebris, D(6000.f + 14500.f));   // 2.64 s later at cruise
	if (!TestNotNull(TEXT("Objects spawned"), A)) { return false; }
	R.SetLateral(R.OffsetForGap(A, NearGap));
	R.W.Tick(6.f);
	TestTrue(FString::Printf(TEXT("10 + 10 = 20, no chain bonus (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
	return true;
}

STYLE_TEST(FStyleChainMixed, "Test.Style.Chain.AGateThenANearMissChain")
bool FStyleChainMixed::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ABoostGate* G = R.Gate(D(8000.f));
	ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, D(13000.f));   // 0.9 s after the gate
	if (!TestNotNull(TEXT("Gate and object spawned"), G) || !TestNotNull(TEXT("Object"), O)) { return false; }
	R.SetLateral(R.OffsetForGap(O, NearGap));   // about 4.6 m off the centre line: inside the 18 m gate opening (T-071: was 40 m)
	R.W.Tick(4.f);
	TestTrue(TEXT("The gate was collected"), G->IsCollected());
	TestTrue(FString::Printf(TEXT("Gate 15 + near miss (10 + 5) = 30 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 30.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- firing rules

STYLE_TEST(FStyleFireNotFull, "Test.Style.Fire.NotFullDoesNothing")
bool FStyleFireNotFull::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	int32 Fired = 0;
	R.S->OnAbilityFired.AddLambda([&Fired](EStyleAbility) { ++Fired; });
	for (const float Level : { 0.f, 50.f, 99.f })
	{
		R.S->AddStyleCharge(Level - R.S->GetStyle());
		const FVector Before = R.P->GetActorLocation();
		TestFalse(FString::Printf(TEXT("Meter %.0f: firing returns false"), Level), R.S->FireSelectedAbility());
		R.W.Tick(Frame);
		TestEqual(FString::Printf(TEXT("Meter %.0f: nothing drained"), Level), R.S->GetStyle(), Level);
		TestFalse(TEXT("Nothing running"), R.S->IsAbilityActive());
		TestTrue(FString::Printf(TEXT("Meter %.0f: the ship did not jump"), Level), FVector::Dist(Before, R.P->GetActorLocation()) < 500.f);
	}
	TestEqual(TEXT("No ability was fired"), Fired, 0);
	return true;
}

STYLE_TEST(FStyleFireFull, "Test.Style.Fire.FullFiresTheSelectedAbilityAndDrainsTheMeterToZero")
bool FStyleFireFull::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TArray<EStyleAbility> Fired;
	R.S->OnAbilityFired.AddLambda([&Fired](EStyleAbility A) { Fired.Add(A); });
	R.S->AddStyleCharge(100.f);
	TestTrue(TEXT("Ready"), R.S->IsStyleFull());
	TestTrue(TEXT("Full meter: fires"), R.S->FireSelectedAbility());
	TestEqual(TEXT("The meter is drained to 0 at once"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("No longer ready"), R.S->IsStyleFull());
	if (TestEqual(TEXT("One fire event"), Fired.Num(), 1))
	{
		TestEqual(TEXT("It was the selected ability (Blink)"), static_cast<int32>(Fired[0]), static_cast<int32>(EStyleAbility::Blink));
	}
	TestFalse(TEXT("Empty meter: firing again does nothing"), R.S->FireSelectedAbility());
	TestEqual(TEXT("Still one fire event"), Fired.Num(), 1);
	return true;
}

STYLE_TEST(FStyleFireNoStack, "Test.Style.Fire.AbilitiesDoNotStackOrFireDuringAnotherAbility")
bool FStyleFireNoStack::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	int32 Fired = 0;
	R.S->OnAbilityFired.AddLambda([&Fired](EStyleAbility) { ++Fired; });
	TestTrue(TEXT("Crust Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(0.5f);
	TestTrue(TEXT("The shield is running"), R.S->IsAbilityActive());
	TestEqual(TEXT("It is the shield"), static_cast<int32>(R.S->GetActiveAbility()), static_cast<int32>(EStyleAbility::CrustShield));

	// A full meter again while the shield runs: no second fire of the same or another ability.
	R.S->AddStyleCharge(100.f);
	for (const EStyleAbility A : { EStyleAbility::CrustShield, EStyleAbility::Blink, EStyleAbility::Warp })
	{
		R.S->SelectAbility(A);
		TestFalse(FString::Printf(TEXT("Ability %d cannot fire during the shield"), static_cast<int32>(A)), R.S->FireSelectedAbility());
	}
	TestEqual(TEXT("The meter was not drained by the refused fires"), R.S->GetStyle(), 100.f);
	TestEqual(TEXT("Still just the one fire event"), Fired, 1);
	TestEqual(TEXT("Still the shield"), static_cast<int32>(R.S->GetActiveAbility()), static_cast<int32>(EStyleAbility::CrustShield));
	return true;
}

STYLE_TEST(FStyleFireAfterEnd, "Test.Style.Fire.AnAbilityCanFireAgainOnceItEndedAndTheMeterIsFullAgain")
bool FStyleFireAfterEnd::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(5.f);
	TestFalse(TEXT("The shield ended after its 4 s"), R.S->IsAbilityActive());
	TestEqual(TEXT("The meter stayed empty meanwhile"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("Empty: no fire"), R.S->FireSelectedAbility());
	TestTrue(TEXT("Charged again: fires again"), R.Fire(EStyleAbility::CrustShield));
	TestTrue(TEXT("Running again"), R.S->IsAbilityActive());
	return true;
}

// ---------------------------------------------------------------- selection

STYLE_TEST(FStyleSelectDefault, "Test.Style.Select.BlinkIsSelectedAndAllThreeAreOwnedWithThePrototypeFlag")
bool FStyleSelectDefault::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestEqual(TEXT("Blink selected"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(EStyleAbility::Blink));
	for (const EStyleAbility A : { EStyleAbility::Blink, EStyleAbility::CrustShield, EStyleAbility::Warp })
	{
		TestTrue(FString::Printf(TEXT("Ability %d is owned"), static_cast<int32>(A)), R.S->IsAbilityOwned(A));
	}
	return true;
}

STYLE_TEST(FStyleSelectCycle, "Test.Style.Select.CyclingGoesBlinkShieldWarpAndWrapsBothWays")
bool FStyleSelectCycle::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const EStyleAbility Right[] = { EStyleAbility::CrustShield, EStyleAbility::Warp, EStyleAbility::Blink, EStyleAbility::CrustShield };
	for (const EStyleAbility Want : Right)
	{
		R.S->CycleSelection(+1);
		TestEqual(TEXT("D-pad right moves to the next ability"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(Want));
	}
	const EStyleAbility Left[] = { EStyleAbility::Blink, EStyleAbility::Warp, EStyleAbility::CrustShield, EStyleAbility::Blink };
	for (const EStyleAbility Want : Left)
	{
		R.S->CycleSelection(-1);
		TestEqual(TEXT("D-pad left moves to the previous ability"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(Want));
	}
	return true;
}

STYLE_TEST(FStyleSelectDirect, "Test.Style.Select.SelectAbilityPicksDirectlyAndTheSelectionIsWhatFires")
bool FStyleSelectDirect::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TArray<EStyleAbility> Fired;
	R.S->OnAbilityFired.AddLambda([&Fired](EStyleAbility A) { Fired.Add(A); });
	for (const EStyleAbility A : { EStyleAbility::Warp, EStyleAbility::CrustShield, EStyleAbility::Blink })
	{
		TestTrue(TEXT("Select succeeds for an owned ability"), R.S->SelectAbility(A));
		TestEqual(TEXT("It is selected"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(A));
	}
	// Selection does not touch the meter.
	R.S->AddStyleCharge(40.f);
	R.S->SelectAbility(EStyleAbility::Warp);
	TestEqual(TEXT("Selecting does not change the meter"), R.S->GetStyle(), 40.f);

	// The selected one fires, whichever it is.
	R.S->AddStyleCharge(100.f);
	TestTrue(TEXT("Fires"), R.S->FireSelectedAbility());
	if (TestEqual(TEXT("One event"), Fired.Num(), 1)) { TestEqual(TEXT("Warp fired"), static_cast<int32>(Fired[0]), static_cast<int32>(EStyleAbility::Warp)); }
	TestTrue(TEXT("Warp is the running ability"), R.S->IsAbilityActive() && R.S->GetActiveAbility() == EStyleAbility::Warp);
	return true;
}

STYLE_TEST(FStyleSelectLocked, "Test.Style.Select.WithThePrototypeFlagOffOnlyBlinkIsOwnedAndLockedSelectionIsRefused")
bool FStyleSelectLocked::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->bPrototypeUnlockAllAbilities = false;
	TestTrue(TEXT("Blink is owned"), R.S->IsAbilityOwned(EStyleAbility::Blink));
	TestFalse(TEXT("Crust Shield is locked"), R.S->IsAbilityOwned(EStyleAbility::CrustShield));
	TestFalse(TEXT("Warp is locked"), R.S->IsAbilityOwned(EStyleAbility::Warp));
	TestFalse(TEXT("Selecting Crust Shield is refused"), R.S->SelectAbility(EStyleAbility::CrustShield));
	TestFalse(TEXT("Selecting Warp is refused"), R.S->SelectAbility(EStyleAbility::Warp));
	TestEqual(TEXT("The selection is still Blink"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(EStyleAbility::Blink));
	TestTrue(TEXT("Selecting Blink works"), R.S->SelectAbility(EStyleAbility::Blink));
	R.S->CycleSelection(+1);
	TestEqual(TEXT("Cycling right stays on Blink"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(EStyleAbility::Blink));
	R.S->CycleSelection(-1);
	TestEqual(TEXT("Cycling left stays on Blink"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(EStyleAbility::Blink));

	TArray<EStyleAbility> Fired;
	R.S->OnAbilityFired.AddLambda([&Fired](EStyleAbility A) { Fired.Add(A); });
	R.S->AddStyleCharge(100.f);
	TestTrue(TEXT("A full meter fires"), R.S->FireSelectedAbility());
	if (TestEqual(TEXT("One event"), Fired.Num(), 1)) { TestEqual(TEXT("It was Blink"), static_cast<int32>(Fired[0]), static_cast<int32>(EStyleAbility::Blink)); }
	return true;
}

// ---------------------------------------------------------------- restart

STYLE_TEST(FStyleRestartState, "Test.Style.Restart.ResetsTheMeterAndTheRunningAbilityButKeepsTheSelection")
bool FStyleRestartState::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(1.f);
	TestTrue(TEXT("The shield is running"), R.S->IsAbilityActive());
	R.S->AddStyleCharge(60.f);

	R.T->RestartRun();
	TestEqual(TEXT("Meter back to 0"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("No ability running"), R.S->IsAbilityActive());
	TestFalse(TEXT("Steering free"), R.S->IsSteeringLocked());
	TestEqual(TEXT("The selection stays (Crust Shield)"), static_cast<int32>(R.S->GetSelectedAbility()), static_cast<int32>(EStyleAbility::CrustShield));
	TestTrue(TEXT("The shield's invulnerability is gone: damage applies"), R.P->ApplyHullDamage(5.f));

	R.W.Tick(1.5f);
	TestTrue(FString::Printf(TEXT("No shield speed after the restart (%f)"), R.P->GetFlightModel().GetSpeed()), R.P->GetFlightModel().GetSpeed() < R.P->TopSpeed + 100.f);

	// A full meter is emptied too.
	R.S->AddStyleCharge(100.f);
	R.T->RestartRun();
	TestEqual(TEXT("A full meter is emptied by a restart"), R.S->GetStyle(), 0.f);
	TestFalse(TEXT("Not ready"), R.S->IsStyleFull());
	return true;
}

STYLE_TEST(FStyleRestartWarp, "Test.Style.Restart.AWarpInProgressDoesNotContinueAfterTheRestart")
bool FStyleRestartWarp::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Warp fires"), R.Fire(EStyleAbility::Warp));
	R.W.Tick(0.2f);
	R.T->RestartRun();
	TestFalse(TEXT("Not running"), R.S->IsAbilityActive());
	TestFalse(TEXT("Steering free"), R.S->IsSteeringLocked());
	R.W.Tick(3.f);
	TestTrue(FString::Printf(TEXT("3 s later the ship has only cruised from the start (at %f cm, a warp would be past 80000)"), R.Dist()), R.Dist() < 50000.f);
	R.Steer(FVector2D(1.0, 0.0));
	const FVector F0 = R.P->GetFlightModel().GetForward();
	R.W.Tick(0.3f);
	TestTrue(TEXT("Steering works (no leftover lock)"), FlightTest::AngleDeg(F0, R.P->GetFlightModel().GetForward()) > 5.f);   // T-071: 0.3 s on the turn ramp is about 8 deg (was 27 instant); a locked ship turns 0
	return true;
}

STYLE_TEST(FStyleRestartChain, "Test.Style.Restart.TheChainDoesNotCarryOver")
bool FStyleRestartChain::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.Gate(8000.f);
	for (int32 i = 0; i < 5 * 60 && R.S->GetStyle() <= 0.f; ++i) { R.W.Tick(Frame); }
	if (!TestTrue(FString::Printf(TEXT("The first gate charged (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 15.f, 0.01f))) { return false; }

	R.T->RestartRun();   // well inside the 2 s window
	TestEqual(TEXT("Meter 0"), R.S->GetStyle(), 0.f);
	R.Gate(3000.f);
	R.W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("The first event after a restart is a first link: 15, not 20 (got %f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 15.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- HUD data

STYLE_TEST(FStyleHudMeter, "Test.Style.Hud.ExposesTheMeterFractionTheReadyFlagAndTheSelectedAbilityName")
bool FStyleHudMeter::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD spawned"), Hud)) { return false; }

	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Empty meter: fraction 0"), Hud->GetHudData().StyleFraction, 0.f);
	TestFalse(TEXT("Not ready"), Hud->GetHudData().bStyleReady);
	TestEqual(TEXT("Label is UI_HUD_STYLE"), Hud->GetHudData().StyleLabel, Ui(TEXT("UI_HUD_STYLE")));
	TestEqual(TEXT("Charging text"), Hud->GetHudData().StyleStateText, Ui(TEXT("UI_HUD_STYLE_CHARGING")));
	TestEqual(TEXT("Selected: Blink"), Hud->GetHudData().StyleSelectedName, Ui(TEXT("UI_ABILITY_BLINK_NAME")));
	TestTrue(TEXT("No ability running"), Hud->GetHudData().StyleActiveName.IsEmpty());

	R.S->AddStyleCharge(25.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(FString::Printf(TEXT("Fraction 0.25 (got %f)"), Hud->GetHudData().StyleFraction), FMath::IsNearlyEqual(Hud->GetHudData().StyleFraction, 0.25f, 0.001f));
	TestFalse(TEXT("Still not ready"), Hud->GetHudData().bStyleReady);

	R.S->AddStyleCharge(75.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Full: fraction 1"), Hud->GetHudData().StyleFraction, 1.f);
	TestTrue(TEXT("Ready"), Hud->GetHudData().bStyleReady);
	TestEqual(TEXT("Ready text"), Hud->GetHudData().StyleStateText, Ui(TEXT("UI_HUD_STYLE_READY")));

	for (const EStyleAbility A : { EStyleAbility::CrustShield, EStyleAbility::Warp, EStyleAbility::Blink })
	{
		R.S->SelectAbility(A);
		Hud->UpdateHudData(R.P, nullptr);
		TestEqual(FString::Printf(TEXT("Selected ability %d shows its name"), static_cast<int32>(A)), Hud->GetHudData().StyleSelectedName, Ui(NameId(A)));
	}
	return true;
}

STYLE_TEST(FStyleHudActive, "Test.Style.Hud.ExposesTheActiveAbility")
bool FStyleHudActive::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	ACrustBucketHUD* Hud = R.W.Spawn<ACrustBucketHUD>();
	if (!TestNotNull(TEXT("HUD spawned"), Hud)) { return false; }
	TestTrue(TEXT("Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(0.5f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The running ability is named"), Hud->GetHudData().StyleActiveName, Ui(TEXT("UI_ABILITY_CRUST_SHIELD_NAME")));
	TestEqual(TEXT("The meter shows empty"), Hud->GetHudData().StyleFraction, 0.f);
	TestFalse(TEXT("Not ready"), Hud->GetHudData().bStyleReady);
	TestEqual(TEXT("The selection is still shown"), Hud->GetHudData().StyleSelectedName, Ui(TEXT("UI_ABILITY_CRUST_SHIELD_NAME")));
	R.W.Tick(5.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Nothing running after the shield ended"), Hud->GetHudData().StyleActiveName.IsEmpty());

	// Null pawn: no crash, empty style data.
	Hud->UpdateHudData(nullptr, nullptr);
	TestEqual(TEXT("Null pawn: fraction 0"), Hud->GetHudData().StyleFraction, 0.f);
	TestFalse(TEXT("Null pawn: not ready"), Hud->GetHudData().bStyleReady);
	return true;
}

STYLE_TEST(FStyleHudStrings, "Test.Style.Hud.StringsExistInTheUiCsv")
bool FStyleHudStrings::RunTest(const FString&)
{
	for (const TCHAR* Id : { TEXT("UI_HUD_STYLE"), TEXT("UI_HUD_STYLE_READY"), TEXT("UI_HUD_STYLE_CHARGING"),
		TEXT("UI_ABILITY_BLINK_NAME"), TEXT("UI_ABILITY_CRUST_SHIELD_NAME"), TEXT("UI_ABILITY_WARP_NAME") })
	{
		const FString Text = Ui(Id);
		TestTrue(FString::Printf(TEXT("%s has a row in design/ui_text.csv (got '%s')"), Id, *Text), !Text.IsEmpty() && Text != Id);
	}
	return true;
}

STYLE_TEST(FStyleHudNoWarpPanel, "Test.Style.Hud.TheWarpChargePanelIsGone")
bool FStyleHudNoWarpPanel::RunTest(const FString&)
{
	// ProjectDir is <repo>/unreal/Test/. The HUD sources must not carry the old power-up panel.
	for (const TCHAR* File : { TEXT("Source/Test/CrustBucketHUD.cpp"), TEXT("Source/Test/CrustBucketHUD.h") })
	{
		FString Text;
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), File));
		if (!TestTrue(FString::Printf(TEXT("Read %s"), *Path), FFileHelper::LoadFileToString(Text, *Path))) { continue; }
		TestFalse(FString::Printf(TEXT("%s no longer uses UI_HUD_WARP"), File), Text.Contains(TEXT("UI_HUD_WARP")));
		TestFalse(FString::Printf(TEXT("%s no longer has WarpCharges"), File), Text.Contains(TEXT("WarpCharges")));
		TestFalse(FString::Printf(TEXT("%s no longer has WarpSlots"), File), Text.Contains(TEXT("WarpSlots")));
	}
	return true;
}
