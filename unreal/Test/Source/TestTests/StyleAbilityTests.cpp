// T-057 (code task T-058): the three style abilities, Blink, Crust Shield and Warp. API and rules: see the header in StyleTestHelpers.h.
// Meter charging, firing rules, selection, restart and HUD are in StyleDriveTests.cpp; the buttons are in StyleInputTests.cpp.

#include "StyleTestHelpers.h"

using namespace StyleTest;

namespace StyleTest
{
	/** A beam on Pip that has held for a second (so the capture ring is clearly filling). Out: the capture progress now. */
	inline bool SetUpBeam(FAutomationTestBase& T, FStyleRig& R, float& OutProgress)
	{
		if (!T.TestTrue(TEXT("A Cruiser beam comes on at heat 3"), R.GoToBeam())) { return false; }
		R.W.Tick(1.f);
		if (!T.TestTrue(TEXT("The beam is still on a second later"), R.H->IsBeamOnPip())) { return false; }
		OutProgress = R.H->GetCaptureProgress();
		return T.TestTrue(FString::Printf(TEXT("The capture ring is filling (%f)"), OutProgress), OutProgress > 0.1f);
	}
}

// ================================================================ Blink

STYLE_TEST(FBlinkForward, "Test.Style.Blink.TeleportsAboutSixtyMetresForwardWithNoSteer")
bool FBlinkForward::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const FVector A = R.P->GetActorLocation();
	TestTrue(TEXT("Blink fires"), R.Fire(EStyleAbility::Blink));
	R.W.Tick(Frame);
	const FVector D = R.P->GetActorLocation() - A;
	TestTrue(FString::Printf(TEXT("About 60 m forward (moved %f cm along the tunnel)"), D.X), D.X > 5400.f && D.X < 6800.f);
	TestTrue(FString::Printf(TEXT("No sideways or vertical drift (%f, %f)"), D.Y, D.Z), FMath::Abs(D.Y) < 300.f && FMath::Abs(D.Z) < 300.f);
	return true;
}

STYLE_TEST(FBlinkSteer, "Test.Style.Blink.GoesInTheSteerDirectionAtTheMomentOfFiring")
bool FBlinkSteer::RunTest(const FString&)
{
	struct FCase { FVector2D Stick; FVector Dir; const TCHAR* Label; };
	const FCase Cases[] = {
		{ FVector2D(1.0, 0.0),  FVector(0, 1, 0),  TEXT("stick right") },
		{ FVector2D(-1.0, 0.0), FVector(0, -1, 0), TEXT("stick left") },
		{ FVector2D(0.0, 1.0),  FVector(0, 0, 1),  TEXT("stick up") },
		{ FVector2D(0.0, -1.0), FVector(0, 0, -1), TEXT("stick down") },
	};
	for (const FCase& C : Cases)
	{
		FStyleRig R(7500.f);   // the widest tube (150 m): 60 m sideways stays inside it
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		const FVector A = R.P->GetActorLocation();
		R.S->SelectAbility(EStyleAbility::Blink);
		R.S->AddStyleCharge(100.f);
		R.Steer(C.Stick);
		TestTrue(FString::Printf(TEXT("%s: Blink fires"), C.Label), R.S->FireSelectedAbility());
		R.Hands();   // the stick is let go right after: only the input at the moment of firing counts
		R.W.Tick(Frame);
		const FVector D = R.P->GetActorLocation() - A;
		const float Along = static_cast<float>(D | C.Dir);
		TestTrue(FString::Printf(TEXT("%s: about 60 m that way (%f cm, moved %s)"), C.Label, Along, *D.ToString()), Along > 5400.f && Along < 6800.f);
		const FVector Orth = D - C.Dir * Along;
		TestTrue(FString::Printf(TEXT("%s: not forward or the other way (off-axis %s)"), C.Label, *Orth.ToString()), Orth.Size() < 1500.f);
	}
	return true;
}

STYLE_TEST(FBlinkThrough, "Test.Style.Blink.PassesThroughObjectsWithoutHullDamageOrHeat")
bool FBlinkThrough::RunTest(const FString&)
{
	for (const ETrafficType Type : { ETrafficType::Civilian, ETrafficType::LargeAsteroid })
	{
		FStyleRig R;
		if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
		ATrafficObject* O = R.Obj(Type, 3000.f);   // 30 m ahead, dead centre, between the ship and the blink target
		if (!TestNotNull(TEXT("Object spawned"), O)) { return false; }
		TestTrue(TEXT("Blink fires"), R.Fire(EStyleAbility::Blink));
		R.W.Tick(1.f);
		TestTrue(FString::Printf(TEXT("Type %d: the ship is beyond the object (ship %f, object %f)"), static_cast<int32>(Type), R.Dist(), O->GetDistanceAlongTunnel()), R.Dist() > O->GetDistanceAlongTunnel() + 2000.f);
		TestEqual(FString::Printf(TEXT("Type %d: no hull damage"), static_cast<int32>(Type)), R.P->GetHull(), R.P->GetMaxHull());
		TestEqual(FString::Printf(TEXT("Type %d: no heat from a ram that never happened"), static_cast<int32>(Type)), R.H->GetHeat(), 0.f);
	}
	return true;
}

STYLE_TEST(FBlinkStaysInside, "Test.Style.Blink.StaysInsideTheTube")
bool FBlinkStaysInside::RunTest(const FString&)
{
	FStyleRig R(5000.f);   // the narrowest tube: 60 m sideways from the centre line would be 10 m into the wall
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	R.S->SelectAbility(EStyleAbility::Blink);
	R.S->AddStyleCharge(100.f);
	R.Steer(FVector2D(1.0, 0.0));
	TestTrue(TEXT("Blink fires"), R.S->FireSelectedAbility());
	R.Hands();
	R.W.Tick(Frame * 2.f);
	const FVector L = R.P->GetActorLocation();
	TestTrue(FString::Printf(TEXT("Inside the tube (lateral %f of 5000)"), L.Y), R.T->IsInside(L, 0.f));
	TestTrue(FString::Printf(TEXT("It did move that way, to the wall (lateral %f)"), L.Y), L.Y > 3000.f && L.Y < 5000.f);
	return true;
}

STYLE_TEST(FBlinkInvulnerable, "Test.Style.Blink.GivesBriefInvulnerability")
bool FBlinkInvulnerable::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Blink fires"), R.Fire(EStyleAbility::Blink));
	R.W.Tick(0.1f);
	TestFalse(TEXT("Right after the blink damage is refused"), R.P->ApplyHullDamage(10.f));
	TestEqual(TEXT("Hull untouched"), R.P->GetHull(), R.P->GetMaxHull());
	R.W.Tick(3.f);
	TestTrue(TEXT("The invulnerability is brief: damage applies 3 s later"), R.P->ApplyHullDamage(10.f));
	TestEqual(TEXT("Hull lost 10"), R.P->GetHull(), R.P->GetMaxHull() - 10.f);
	return true;
}

STYLE_TEST(FBlinkBeam, "Test.Style.Blink.BreaksTractorBeams")
bool FBlinkBeam::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	float Before = 0.f;
	if (!SetUpBeam(*this, R, Before)) { return false; }
	TestTrue(TEXT("Blink fires"), R.Fire(EStyleAbility::Blink));
	R.W.Tick(0.1f);
	TestFalse(TEXT("The beam is broken"), R.H->IsBeamOnPip());
	R.W.Tick(0.5f);
	TestFalse(TEXT("And stays off for now"), R.H->IsBeamOnPip());
	TestTrue(FString::Printf(TEXT("The capture ring drains (%f -> %f)"), Before, R.H->GetCaptureProgress()), R.H->GetCaptureProgress() < Before);
	return true;
}

// ================================================================ Crust Shield

STYLE_TEST(FShieldNoDamage, "Test.Style.CrustShield.NoHullDamageForFourSeconds")
bool FShieldNoDamage::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Crust Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(0.2f);
	// Debris right on the ship (10 hull damage in a plain run).
	R.Obj(ETrafficType::SmallDebris, 0.f, R.P->GetFlightModel().GetSpeed());
	R.W.Tick(0.3f);
	TestEqual(TEXT("A collision does no hull damage"), R.P->GetHull(), R.P->GetMaxHull());
	TestFalse(TEXT("Direct damage is refused"), R.P->ApplyHullDamage(20.f));
	R.W.Tick(3.0f);   // 3.5 s since the fire
	TestTrue(TEXT("Still running at 3.5 s"), R.S->IsAbilityActive());
	TestFalse(TEXT("Still refused at 3.5 s"), R.P->ApplyHullDamage(20.f));
	TestEqual(TEXT("Hull untouched"), R.P->GetHull(), R.P->GetMaxHull());
	R.W.Tick(1.3f);   // 4.8 s
	TestFalse(TEXT("Over after its 4 s"), R.S->IsAbilityActive());
	TestTrue(TEXT("Damage applies again"), R.P->ApplyHullDamage(20.f));
	TestEqual(TEXT("Hull lost 20"), R.P->GetHull(), R.P->GetMaxHull() - 20.f);
	return true;
}

STYLE_TEST(FShieldSpeed, "Test.Style.CrustShield.RunsAtBoostSpeedWithoutDrainingTheBoostMeter")
bool FShieldSpeed::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(FString::Printf(TEXT("Starts at cruise (%f)"), R.Speed), FMath::IsNearlyEqual(R.Speed, R.P->TopSpeed, 50.f));
	TestTrue(TEXT("Boost meter full"), R.P->GetBoostFraction() > 0.999f);
	TestTrue(TEXT("Crust Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("2 s in: at boost speed (%f of %f)"), R.P->GetFlightModel().GetSpeed(), R.P->BoostSpeed), FMath::IsNearlyEqual(R.P->GetFlightModel().GetSpeed(), R.P->BoostSpeed, 150.f));
	R.W.Tick(1.f);
	TestTrue(TEXT("3 s in: still running"), R.S->IsAbilityActive());
	TestTrue(FString::Printf(TEXT("3 s in: still at boost speed (%f)"), R.P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(R.P->GetFlightModel().GetSpeed(), R.P->BoostSpeed, 150.f));
	TestTrue(FString::Printf(TEXT("3 s in: the boost meter did not drain (%f; boosting would have used 0.375)"), R.P->GetBoostFraction()), R.P->GetBoostFraction() > 0.999f);
	R.W.Tick(10.f);
	TestFalse(TEXT("Over"), R.S->IsAbilityActive());
	TestTrue(FString::Printf(TEXT("Back to cruise speed afterwards (%f)"), R.P->GetFlightModel().GetSpeed()), FMath::IsNearlyEqual(R.P->GetFlightModel().GetSpeed(), R.P->TopSpeed, 150.f));
	return true;
}

STYLE_TEST(FShieldHeat, "Test.Style.CrustShield.RammingACivilianStillRaisesHeat")
bool FShieldHeat::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Crust Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(0.1f);
	R.Obj(ETrafficType::Civilian, 0.f, R.P->GetFlightModel().GetSpeed());   // right on the ship
	R.W.Tick(0.5f);
	TestEqual(TEXT("No hull damage from the ram"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(FString::Printf(TEXT("But the ram is an offence: half a star (got %f)"), R.H->GetHeat()), FMath::IsNearlyEqual(R.H->GetHeat(), R.H->OffenceHeat, 0.01f));
	return true;
}

STYLE_TEST(FShieldBeam, "Test.Style.CrustShield.DoesNotBreakTractorBeams")
bool FShieldBeam::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	float Before = 0.f;
	if (!SetUpBeam(*this, R, Before)) { return false; }
	TestTrue(TEXT("Crust Shield fires"), R.Fire(EStyleAbility::CrustShield));
	R.W.Tick(0.1f);
	TestTrue(TEXT("The beam is still on"), R.H->IsBeamOnPip());
	R.W.Tick(0.3f);
	TestTrue(FString::Printf(TEXT("The capture ring keeps filling (%f -> %f)"), Before, R.H->GetCaptureProgress()), R.H->GetCaptureProgress() > Before);
	return true;
}

// ================================================================ Warp

STYLE_TEST(FWarpStraight, "Test.Style.Warp.JumpsAboutEightHundredMetresAlongTheTunnel")
bool FWarpStraight::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const float S0 = R.Dist();
	TestTrue(TEXT("Warp fires"), R.Fire(EStyleAbility::Warp));
	TestTrue(TEXT("The jump ends within 5 s"), R.WaitForAbilityEnd());
	R.W.Tick(Frame);
	const float Jumped = R.Dist() - S0;
	TestTrue(FString::Printf(TEXT("About 800 m ahead along the tunnel (%f cm; T-071: was 400 m)"), Jumped), Jumped > 72000.f && Jumped < 88000.f);
	TestTrue(TEXT("Inside the tube"), R.T->IsInside(R.P->GetActorLocation(), 0.f));
	TestEqual(TEXT("No hull damage on the way"), R.P->GetHull(), R.P->GetMaxHull());
	return true;
}

STYLE_TEST(FWarpCurve, "Test.Style.Warp.FollowsTheTunnelCurveAndLandsInsideTheTube")
bool FWarpCurve::RunTest(const FString&)
{
	FStyleRig R(6000.f, true);   // a 400 m radius bend: flying 800 m straight on would end far outside the 60 m radius tube
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const float S0 = R.Dist();
	TestTrue(TEXT("Warp fires"), R.Fire(EStyleAbility::Warp));
	TestTrue(TEXT("The jump ends within 5 s"), R.WaitForAbilityEnd());
	R.W.Tick(Frame);
	const float S1 = R.Dist();
	const FVector L = R.P->GetActorLocation();
	TestTrue(FString::Printf(TEXT("800 m along the CURVE, not along the old heading (%f cm along the tunnel)"), S1 - S0), S1 - S0 > 72000.f && S1 - S0 < 88000.f);
	TestTrue(TEXT("Lands inside the tube"), R.T->IsInside(L, 0.f));
	const FTunnelFrame F = R.T->GetTunnelFrameAt(S1);
	TestTrue(FString::Printf(TEXT("Lands near the centre line (%f cm off it)"), FVector::Dist(L, F.Center)), FVector::Dist(L, F.Center) < 3000.f);
	TestTrue(FString::Printf(TEXT("Heading follows the tunnel (%f deg off)"), R.HeadingOffTunnelDeg()), R.HeadingOffTunnelDeg() < 35.f);

	// Flight resumes inside the tube: 1.5 s on, still no wall hit.
	R.W.Tick(1.5f);
	TestEqual(TEXT("No wall hit after landing"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(TEXT("Still inside the tube"), R.T->IsInside(R.P->GetActorLocation(), 0.f));
	return true;
}

STYLE_TEST(FWarpInvulnerable, "Test.Style.Warp.IsInvulnerableDuringTheJump")
bool FWarpInvulnerable::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Warp fires"), R.Fire(EStyleAbility::Warp));
	R.W.Tick(Frame);
	TestFalse(TEXT("Right after the fire damage is refused"), R.P->ApplyHullDamage(10.f));
	int32 Checks = 0;
	for (int32 i = 0; i < 300 && R.S->IsAbilityActive(); ++i)
	{
		R.W.Tick(Frame);
		if (i % 6 == 0 && R.S->IsAbilityActive())
		{
			++Checks;
			TestFalse(FString::Printf(TEXT("Damage refused during the jump (frame %d)"), i), R.P->ApplyHullDamage(10.f));
		}
	}
	TestEqual(TEXT("Hull untouched through the jump"), R.P->GetHull(), R.P->GetMaxHull());
	R.W.Tick(3.f);
	TestTrue(TEXT("Damage applies again well after the jump"), R.P->ApplyHullDamage(10.f));
	return true;
}

STYLE_TEST(FWarpSteerLock, "Test.Style.Warp.LocksSteeringForAboutOneSecond")
bool FWarpSteerLock::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	TestTrue(TEXT("Warp fires"), R.Fire(EStyleAbility::Warp));
	R.W.Tick(Frame);
	const FVector F0 = R.P->GetFlightModel().GetForward();
	R.Steer(FVector2D(1.0, 0.0));   // full right, held
	R.W.Tick(0.7f);
	TestTrue(TEXT("Steering is locked 0.7 s in"), R.S->IsSteeringLocked());
	TestTrue(FString::Printf(TEXT("The ship did not turn while locked (%f deg)"), FlightTest::AngleDeg(F0, R.P->GetFlightModel().GetForward())), FlightTest::AngleDeg(F0, R.P->GetFlightModel().GetForward()) < 3.f);

	R.Hands();
	R.W.Tick(1.0f);   // 1.7 s in
	TestFalse(TEXT("Steering is free again 1.7 s in"), R.S->IsSteeringLocked());
	const FVector F1 = R.P->GetFlightModel().GetForward();
	R.Steer(FVector2D(1.0, 0.0));
	R.W.Tick(0.5f);
	TestTrue(FString::Printf(TEXT("And steering works (%f deg in 0.5 s)"), FlightTest::AngleDeg(F1, R.P->GetFlightModel().GetForward())), FlightTest::AngleDeg(F1, R.P->GetFlightModel().GetForward()) > 15.f);
	return true;
}

STYLE_TEST(FWarpBeam, "Test.Style.Warp.BreaksTractorBeams")
bool FWarpBeam::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	float Before = 0.f;
	if (!SetUpBeam(*this, R, Before)) { return false; }
	TestTrue(TEXT("Warp fires"), R.Fire(EStyleAbility::Warp));
	R.W.Tick(0.1f);
	TestFalse(TEXT("The beam is broken"), R.H->IsBeamOnPip());
	R.W.Tick(0.5f);
	TestFalse(TEXT("And stays off for now"), R.H->IsBeamOnPip());
	TestTrue(FString::Printf(TEXT("The capture ring drains (%f -> %f)"), Before, R.H->GetCaptureProgress()), R.H->GetCaptureProgress() < Before);
	return true;
}
