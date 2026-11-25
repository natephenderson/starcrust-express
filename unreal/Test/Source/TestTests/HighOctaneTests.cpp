// T-071 (code task T-072): M2 round 2, section 1 "Speed: high-octane" (work/T-069/m2_round2_spec.md). Nate: "doubling the speed of everything and cutting the time
// requirement in half". Written before the code exists. All values are TUNE; the defaults are pinned ONCE here (the rest of the suite reads the tunables).
//
// New defaults the Programmer sets (QA's list, from the spec):
//   FShipFlightModel and ACrustBucketPawn:  TopSpeed 11000, BoostSpeed 16500, Accel 8000, BrakeDecel 8000 (cm/s and cm/s^2); FShipFlightModel::BrakeDriftSpeed 1600;
//                                           ExtraCrispySpeedFraction stays 0.95 (so the Extra Crispy entry is 15675 cm/s). A fresh model starts at TopSpeed.
//   ATunnelTrack::CruiseSpeedCmPerSec 11000 (par = length / 11000, so the same tunnel has half the par; the 15 s timer grace is unchanged).
//   ACrustBucketPawn::LaserRangeCm 30000 (was 15000).
//   UStyleDriveComponent::WarpDistanceCm 80000 (800 m, was 400 m). Near miss (300 cm surface to surface), Blink (6000 cm) and the hull radius stay.
//   Unchanged: boost drain 0.125/s and refill 0.05/s, MinSpeedAfterHazard 100, barrel roll slide (T-081: now 2500 cm, see RollSlideTests.cpp) and times, Level Out rate, the hit speed halving.
// NOT automated (authored data and internals, T-077 and the Enforcer tasks): the traffic lane speeds in the authored tunnel and the Enforcers' own chase speeds
// ("doubled" in the spec). T-075: the Enforcers keeping pace at cruise and at boost is now tested in EnforcerStationTests.cpp (Test.Enforcer.Speed.*).
// Camera lag at the new speeds: Test.Camera.Tunnel (TunnelCameraTests.cpp) now runs at the model's speeds.

#include "Misc/AutomationTest.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "TunnelTrack.h"
#include "DeliveryRules.h"
#include "StyleDriveComponent.h"
#include "WorldTestHelpers.h"

#define HIGHOCT_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define HIGHOCT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, HIGHOCT_FLAGS)

using namespace FlightTest;

// ---------------------------------------------------------------- the new defaults

HIGHOCT_TEST(FHighOctaneModelDefaults, "Test.HighOctane.Defaults.FlightModelSpeedsAreDoubled")
bool FHighOctaneModelDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("Cruise (TopSpeed)"), M.TopSpeed, 11000.f);
	TestEqual(TEXT("BoostSpeed"), M.BoostSpeed, 16500.f);
	TestEqual(TEXT("Accel"), M.Accel, 8000.f);
	TestEqual(TEXT("BrakeDecel"), M.BrakeDecel, 8000.f);
	TestEqual(TEXT("BrakeDriftSpeed"), M.BrakeDriftSpeed, 1600.f);
	TestEqual(TEXT("ExtraCrispySpeedFraction stays 95 percent"), M.ExtraCrispySpeedFraction, 0.95f);
	TestNearlyEqual(TEXT("Extra Crispy entry is 95 percent of boost: 15675 cm/s"), M.ExtraCrispySpeedFraction * M.BoostSpeed, 15675.f, 0.5f);
	TestEqual(TEXT("A fresh ship already flies at cruise"), M.GetSpeed(), 11000.f);
	// Unchanged by the round.
	TestEqual(TEXT("BoostDrainPerSec"), M.BoostDrainPerSec, 0.125f);
	TestEqual(TEXT("BoostRefillPerSec"), M.BoostRefillPerSec, 0.05f);
	TestEqual(TEXT("MinSpeedAfterHazard"), M.MinSpeedAfterHazard, 100.f);
	TestEqual(TEXT("Barrel roll slide (T-081: 2500, was 3000; see Test.RollSlide.*)"), M.BarrelRollDistance, 2500.f);
	TestEqual(TEXT("SharpTurnMultiplier"), M.SharpTurnMultiplier, 1.75f);
	return true;
}

HIGHOCT_TEST(FHighOctanePawnDefaults, "Test.HighOctane.Defaults.PawnTunablesAreDoubledToo")
bool FHighOctanePawnDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("TopSpeed"), P->TopSpeed, 11000.f);
	TestEqual(TEXT("BoostSpeed"), P->BoostSpeed, 16500.f);
	TestEqual(TEXT("Accel"), P->Accel, 8000.f);
	TestEqual(TEXT("BrakeDecel"), P->BrakeDecel, 8000.f);
	TestEqual(TEXT("Laser range (was 15000)"), P->LaserRangeCm, 30000.f);
	TestEqual(TEXT("ExtraCrispySpeedFraction"), P->ExtraCrispySpeedFraction, 0.95f);
	return true;
}

HIGHOCT_TEST(FHighOctaneStyleDefaults, "Test.HighOctane.Defaults.WarpIs800MetresAndTheShipSizedDistancesDidNotMove")
bool FHighOctaneStyleDefaults::RunTest(const FString&)
{
	const UStyleDriveComponent* S = GetDefault<UStyleDriveComponent>();
	TestEqual(TEXT("Warp 800 m (about the same 7 s of flight as 400 m at the old cruise)"), S->WarpDistanceCm, 80000.f);
	TestEqual(TEXT("Near miss distance stays 3 m"), S->NearMissDistanceCm, 300.f);
	TestEqual(TEXT("Blink stays 60 m"), S->BlinkDistanceCm, 6000.f);
	TestNearlyEqual(TEXT("The new warp is about 7 s of cruise"), S->WarpDistanceCm / FShipFlightModel().TopSpeed, 7.27f, 0.1f);
	return true;
}

HIGHOCT_TEST(FHighOctaneTunnelDefaults, "Test.HighOctane.Defaults.TunnelCruiseSpeedMatchesTheShipAndGraceStaysFifteen")
bool FHighOctaneTunnelDefaults::RunTest(const FString&)
{
	const ATunnelTrack* T = GetDefault<ATunnelTrack>();
	TestEqual(TEXT("Tunnel cruise speed (par base)"), T->CruiseSpeedCmPerSec, 11000.f);
	TestEqual(TEXT("The tunnel's par base is the ship's cruise speed"), T->CruiseSpeedCmPerSec, GetDefault<ACrustBucketPawn>()->TopSpeed);
	TestEqual(TEXT("Timer grace stays 15 s"), T->TimerGraceSec, 15.f);
	TestEqual(TEXT("Safe start is still 5 s"), T->SafeStartSeconds, 5.f);
	return true;
}

// ---------------------------------------------------------------- timer

HIGHOCT_TEST(FHighOctaneTimerHalves, "Test.HighOctane.Timer.TheSameTunnelHasHalfThePar")
bool FHighOctaneTimerHalves::RunTest(const FString&)
{
	// ComputeTimer(par distance, cruise speed, grace) = distance / speed + grace.
	const float Length = 82500.f;
	const float OldPar = FDeliveryRules::ComputeTimer(Length, 5500.f, 0.f);
	const float NewPar = FDeliveryRules::ComputeTimer(Length, FShipFlightModel().TopSpeed, 0.f);
	TestNearlyEqual(TEXT("Old par of 825 m: 15 s"), OldPar, 15.f, 0.01f);
	TestNearlyEqual(TEXT("New par of the same tunnel: 7.5 s"), NewPar, 7.5f, 0.01f);
	TestNearlyEqual(TEXT("Half"), NewPar, OldPar * 0.5f, 0.01f);
	TestNearlyEqual(TEXT("With the 15 s grace: 22.5 s"), FDeliveryRules::ComputeTimer(Length, FShipFlightModel().TopSpeed, 15.f), 22.5f, 0.01f);
	return true;
}

HIGHOCT_TEST(FHighOctaneTrackTimer, "Test.HighOctane.Timer.ATrackUsesTheNewCruiseSpeedForParAndTimer")
bool FHighOctaneTrackTimer::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ATunnelTrack* T = W.Spawn<ATunnelTrack>();
	if (!TestNotNull(TEXT("Track"), T)) { return false; }
	TArray<FVector> Pts;
	for (int32 i = 0; i <= 10; ++i) { Pts.Add(FVector(8250.0 * i, 0, 0)); }   // 825 m
	T->BuildFromPoints(Pts, 6000.f);
	TestNearlyEqual(TEXT("Length"), T->GetLengthCm(), 82500.f, 100.f);
	TestNearlyEqual(TEXT("Par is length / 11000 = 7.5 s (it was 15 s)"), T->GetParSeconds(), 7.5f, 0.05f);
	TestNearlyEqual(TEXT("Timer = par + 15"), T->GetTimerSeconds(), 22.5f, 0.05f);
	TestNearlyEqual(TEXT("Matches FDeliveryRules::ComputeTimer at the ship's cruise speed"), T->GetTimerSeconds(), FDeliveryRules::ComputeTimer(T->GetLengthCm(), GetDefault<ACrustBucketPawn>()->TopSpeed, 15.f), 0.01f);
	TestNearlyEqual(TEXT("The safe start stretch (5 s of cruise) is 550 m"), T->GetSafeStartLengthCm(), 55000.f, 1.f);
	return true;
}

// ---------------------------------------------------------------- the model at the new speeds

HIGHOCT_TEST(FHighOctaneAccelTimes, "Test.HighOctane.Model.AccelAndBrakeTakeTheSameTimesAsBeforeBecauseTheyDoubledWithTheSpeeds")
bool FHighOctaneAccelTimes::RunTest(const FString&)
{
	{
		FShipFlightModel M;
		Settle(M);
		const FShipInput Boost = MakeInput(true);
		// 11000 -> 16500 at 8000 cm/s^2 = 0.6875 s.
		Run(M, 0.6f, Boost);
		TestTrue(FString::Printf(TEXT("Not at boost speed yet after 0.6 s (%f)"), M.GetSpeed()), M.GetSpeed() < 16500.f - 100.f);
		Run(M, 0.15f, Boost);
		TestNearlyEqual(TEXT("At 16500 after 0.75 s"), M.GetSpeed(), 16500.f, 1.f);
	}
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 1.f, MakeBrake());
		TestNearlyEqual(TEXT("1 s of brake: 11000 - 8000"), M.GetSpeed(), 3000.f, 10.f);
		Run(M, 0.5f, MakeBrake());
		TestNearlyEqual(TEXT("Drift speed 1600"), M.GetSpeed(), 1600.f, 0.5f);
		Run(M, 1.f, MakeInput());
		TestNearlyEqual(TEXT("1 s later: 1600 + 8000"), M.GetSpeed(), 9600.f, 10.f);
		Run(M, 0.5f, MakeInput());
		TestNearlyEqual(TEXT("Back at cruise 11000"), M.GetSpeed(), 11000.f, 1.f);
	}
	return true;
}

HIGHOCT_TEST(FHighOctaneExtraCrispyThreshold, "Test.HighOctane.Model.ExtraCrispyStartsAt95PercentOfTheNewBoostSpeed")
bool FHighOctaneExtraCrispyThreshold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);
	for (int32 i = 0; i < 120 && !M.IsExtraCrispy(); ++i)
	{
		const float Before = M.GetSpeed();
		M.Step(Dt, Boost);
		if (!M.IsExtraCrispy()) { TestTrue(FString::Printf(TEXT("Under the threshold the state is off (%f)"), M.GetSpeed()), M.GetSpeed() < 15675.f + 1.f); }
		else { TestTrue(FString::Printf(TEXT("Entered at %f, frame before %f"), M.GetSpeed(), Before), M.GetSpeed() >= 15675.f - 1.f && Before < 15675.f + 1.f); }
	}
	TestTrue(TEXT("Entered while boosting"), M.IsExtraCrispy());
	TestNearlyEqual(TEXT("Boosting entry keeps the 2.5 s hold (only the ring and gate hold changed)"), M.GetExtraCrispyTimeRemaining(), 2.5f, 0.05f);
	return true;
}

HIGHOCT_TEST(FHighOctaneFov, "Test.HighOctane.Model.TheFovCurveRescalesTo11000And16500")
bool FHighOctaneFov::RunTest(const FString&)
{
	FShipFlightModel M;
	M.ExtraCrispySpeedFraction = 2.f;   // no Extra Crispy hold: plain boost
	Settle(M);
	TestNearlyEqual(TEXT("FOV 75 at cruise 11000"), M.GetCameraFOV(), 75.f, 0.01f);
	// T-081: the FOV is smoothed (FOVSmoothSec 0.35), so it is read at a steady speed. Half way: the ship flies on at 11000 while the cruise speed is lowered to 5500 (and the slow-down switched off),
	// which puts 11000 half way between 5500 and 16500: FOV 87.5.
	{
		FShipFlightModel H;
		Settle(H);
		H.BrakeDecel = 1.f;
		H.TopSpeed = 5500.f;
		Run(H, 4.f, MakeInput());
		TestNearlyEqual(TEXT("FOV about 87.5 half way (speed half way between top and boost)"), H.GetCameraFOV(), 87.5f, 1.5f);
	}
	const FShipInput Boost = MakeInput(true);
	Run(M, 4.f, Boost);
	TestNearlyEqual(TEXT("FOV 100 at 16500 once the smoothing has settled"), M.GetCameraFOV(), 100.f, 0.1f);
	return true;
}

// ---------------------------------------------------------------- the pawn in a world

HIGHOCT_TEST(FHighOctanePawnCruise, "Test.HighOctane.World.AShipHandsOffCoversElevenThousandCentimetresPerSecond")
bool FHighOctanePawnCruise::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	Fly(P);
	W.Tick(2.f);
	TestNearlyEqual(TEXT("2 s at cruise: 22000 cm down +X"), static_cast<float>(P->GetActorLocation().X), 22000.f, 600.f);
	TestNearlyEqual(TEXT("Straight: no sideways drift"), static_cast<float>(P->GetActorLocation().Y), 0.f, 1.f);
	TestNearlyEqual(TEXT("Speed 11000"), P->GetFlightModel().GetSpeed(), 11000.f, 1.f);
	return true;
}

HIGHOCT_TEST(FHighOctanePawnBoost, "Test.HighOctane.World.BoostingCoversUpTo16500CentimetresPerSecond")
bool FHighOctanePawnBoost::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeInput(true));
	W.Tick(1.5f);
	TestNearlyEqual(TEXT("Speed 16500 after 1.5 s of boost"), P->GetFlightModel().GetSpeed(), 16500.f, 1.f);
	TestTrue(TEXT("Extra Crispy on the way"), P->IsExtraCrispy());
	const double X0 = P->GetActorLocation().X;
	W.Tick(1.f);
	TestNearlyEqual(TEXT("1 s at boost speed (still held by Extra Crispy)"), static_cast<float>(P->GetActorLocation().X - X0), 16500.f, 400.f);
	return true;
}
