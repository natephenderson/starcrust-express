// T-057 (code task T-058), reworked in T-090 (code task T-091): the Warp, the only style ability left. Blink and Crust Shield are removed in round 7 (their tests are retired; the removal is pinned in
// Round7AControlsTests.cpp and StyleMeterTests.cpp). A Warp needs a banked charge (Round7AHelpers.h): the rig banks one by filling the meter.

#include "StyleTestHelpers.h"

using namespace StyleTest;

// ================================================================ Warp

STYLE_TEST(FWarpStraight, "Test.Style.Warp.JumpsAboutEightHundredMetresAlongTheTunnel")
bool FWarpStraight::RunTest(const FString&)
{
	FStyleRig R;
	if (!TestTrue(TEXT("Rig built"), R.Valid())) { return false; }
	const float S0 = R.Dist();
	TestTrue(TEXT("Warp fires"), R.FireWarp());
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
	TestTrue(TEXT("Warp fires"), R.FireWarp());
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
	TestTrue(TEXT("Warp fires"), R.FireWarp());
	R.W.Tick(Frame);
	TestFalse(TEXT("Right after the fire damage is refused"), R.P->ApplyHullDamage(10.f));
	int32 Checks = 0;
	for (int32 i = 0; i < 300 && R.S->IsWarpActive(); ++i)
	{
		R.W.Tick(Frame);
		if (i % 6 == 0 && R.S->IsWarpActive())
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
	TestTrue(TEXT("Warp fires"), R.FireWarp());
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

