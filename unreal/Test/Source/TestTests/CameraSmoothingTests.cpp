// T-081 (code task T-082): CAMERA AT BOOST RINGS (M2 round 4, spec section 5, the Director's diagnosis of Nate's "Hitting a boost ring at low speed still feels jerky. The distance between the camera and
// ship changes too quickly."): the FOV follows the ship's actual speed, smoothed critically damped over FOVSmoothSec; the speed that drives the camera lag is low-pass filtered over CameraSpeedSmoothSec.
// T-085 (code task T-086, M2 round 5, spec section 3, Nate: "its too slow moving now"): FOVSmoothSec 0.35 -> 0.12 s and CameraSpeedSmoothSec 0.3 -> 0.1 s, and the camera now also carries the
// acceleration KICK (CameraKickTests.cpp): Camera->FieldOfView is the flight model's FOV plus GetCameraKickFOV(), so the pawn tests below read the flight model's FOV where they mean the speed-driven part.
// The numbers are pinned as "no jump in one frame" and "reaches its target within a fraction of a second"; whether it LOOKS right is for the Director to playtest. API and rules: Round5Helpers.h, Round4Helpers.h.

#include "Round5Helpers.h"
#include "StyleTestHelpers.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

using namespace FlightTest;
using namespace R3;
using namespace R5;

namespace CamSmooth
{
	/** A model flying at boost speed in one step: Crust Shield style (no meter, no ramp). The FOV target jumps 75 -> 100 and the speed does not move. */
	inline FShipFlightModel StepToBoost()
	{
		FShipFlightModel M;
		Settle(M);
		M.bForceBoostSpeed = true;
		M.SetSpeedAtLeast(M.BoostSpeed);
		return M;
	}

	/** Progress of the FOV from cruise to boost, 0..1. */
	inline float FovProgress(const FShipFlightModel& M) { return (M.GetCameraFOV() - M.CameraFOVCruise) / (M.CameraFOVBoost - M.CameraFOVCruise); }
}
using namespace CamSmooth;

R3_TEST(FCamDefaults, "Test.Camera.Defaults.TheSmoothingTimesAreTheTunableDefaults")
bool FCamDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("FOVSmoothSec 0.12"), M.FOVSmoothSec, 0.12f);
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Pawn FOVSmoothSec"), P->FOVSmoothSec, 0.12f);
	TestEqual(TEXT("Pawn CameraSpeedSmoothSec 0.1"), P->CameraSpeedSmoothSec, 0.1f);
	TestEqual(TEXT("CameraLagMaxCm is unchanged"), P->CameraLagMaxCm, 700.f);
	TestEqual(TEXT("The end values are unchanged: 75"), M.CameraFOVCruise, 75.f);
	TestEqual(TEXT("and 100"), M.CameraFOVBoost, 100.f);
	return true;
}

R3_TEST(FFovStepResponse, "Test.Camera.Fov.ASuddenSpeedJumpMovesTheFovCriticallyDampedOverAboutAnEighthOfASecondPerTimeConstantWithNoOvershoot")
bool FFovStepResponse::RunTest(const FString&)
{
	FShipFlightModel M = StepToBoost();
	if (!TestNearlyEqual(TEXT("Set up: the FOV is at cruise before the step"), M.GetCameraFOV(), 75.f, 0.01f)) { return false; }
	TArray<float> P;
	for (int32 i = 0; i < 180; ++i) { M.Step(Dt, MakeInput()); P.Add(FovProgress(M)); }
	TestTrue(FString::Printf(TEXT("The first frame moves the FOV by under 5 percent of the step (%f)"), P[0]), P[0] >= 0.f && P[0] < 0.05f);
	TestTrue(FString::Printf(TEXT("After FOVSmoothSec (0.12 s, seven frames) it is part of the way, between 15 and 55 percent (%f)"), P[6]), P[6] > 0.15f && P[6] < 0.55f);
	TestTrue(FString::Printf(TEXT("After 0.5 s most of the way (%f)"), P[29]), P[29] > 0.85f);
	TestTrue(FString::Printf(TEXT("After 1.5 s it is there (%f)"), P[89]), P[89] > 0.98f);
	bool bMonotonic = true, bNoOvershoot = true;
	float MaxStep = 0.f;
	for (int32 i = 1; i < P.Num(); ++i) { bMonotonic = bMonotonic && P[i] >= P[i - 1] - 1.0e-4f; bNoOvershoot = bNoOvershoot && P[i] <= 1.0005f; MaxStep = FMath::Max(MaxStep, (P[i] - P[i - 1]) * 25.f); }
	TestTrue(TEXT("It only rises (critically damped: no overshoot, no wobble)"), bMonotonic && bNoOvershoot);
	TestTrue(FString::Printf(TEXT("and never by more than 1.6 degrees in a frame (the old snap was 25) (%f)"), MaxStep), MaxStep < 1.6f);
	return true;
}

R3_TEST(FFovStepTunable, "Test.Camera.Fov.FOVSmoothSecIsATunable")
bool FFovStepTunable::RunTest(const FString&)
{
	FShipFlightModel Fast = StepToBoost();
	FShipFlightModel Slow = StepToBoost();
	Slow.FOVSmoothSec = 1.0f;
	for (int32 i = 0; i < 21; ++i) { Fast.Step(Dt, MakeInput()); Slow.Step(Dt, MakeInput()); }
	TestTrue(FString::Printf(TEXT("After 0.35 s a 1.0 s smoothing is well behind the default 0.12 s (%f vs %f)"), FovProgress(Slow), FovProgress(Fast)), FovProgress(Slow) < 0.25f && FovProgress(Fast) > FovProgress(Slow) + 0.2f);
	for (int32 i = 0; i < 300; ++i) { Slow.Step(Dt, MakeInput()); }
	TestNearlyEqual(TEXT("and it gets there in the end"), Slow.GetCameraFOV(), 100.f, 0.1f);
	return true;
}

R3_TEST(FFovStepDown, "Test.Camera.Fov.ASuddenSlowDownAlsoEasesTheFovBackWithNoUndershoot")
bool FFovStepDown::RunTest(const FString&)
{
	FShipFlightModel M = StepToBoost();
	for (int32 i = 0; i < 300; ++i) { M.Step(Dt, MakeInput()); }
	if (!TestNearlyEqual(TEXT("Set up: the FOV is at boost"), M.GetCameraFOV(), 100.f, 0.1f)) { return false; }
	M.bForceBoostSpeed = false;
	M.OnHazardHit();   // the speed halves at once: below cruise, the FOV target is 75
	float Prev = M.GetCameraFOV(), First = 0.f, Min = 1000.f;
	bool bFalling = true;
	for (int32 i = 0; i < 180; ++i)
	{
		M.Step(Dt, MakeInput());
		if (i == 0) { First = Prev - M.GetCameraFOV(); }
		bFalling = bFalling && M.GetCameraFOV() <= Prev + 1.0e-4f;
		Min = FMath::Min(Min, M.GetCameraFOV());
		Prev = M.GetCameraFOV();
	}
	TestTrue(FString::Printf(TEXT("The first frame falls by under 1.6 degrees (%f)"), First), First >= 0.f && First < 1.6f);
	TestTrue(TEXT("It only falls (the ship is back at cruise after 0.7 s, so the target is 75 all along)"), bFalling);
	TestTrue(FString::Printf(TEXT("and never below 75 (%f)"), Min), Min >= 74.99f);
	TestTrue(FString::Printf(TEXT("3 s later it is at cruise FOV (%f)"), M.GetCameraFOV()), M.GetCameraFOV() < 75.2f);
	return true;
}

R3_TEST(FFovNoSnapAtAGateFromCruise, "Test.Camera.Fov.AGateAtCruiseDoesNotSnapTheFovToBoostItFollowsTheRampingSpeedBehind")
bool FFovNoSnapAtAGateFromCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	M.RingHoldSec = 8.f;
	Settle(M);
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy is on (set up)"), M.IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("The hit itself does not move the FOV (%f; it was 100 at once before)"), M.GetCameraFOV()), Near(M.GetCameraFOV(), 75.f, 0.01f));
	float Prev = M.GetCameraFOV(), MaxStep = 0.f, MaxAheadOfTarget = -1000.f;
	bool bRising = true, bBounded = true;
	for (int32 i = 0; i < 180; ++i)
	{
		M.Step(Dt, MakeInput());
		const float F = M.GetCameraFOV();
		bRising = bRising && F >= Prev - 1.0e-4f;
		bBounded = bBounded && F <= 100.001f;
		MaxStep = FMath::Max(MaxStep, F - Prev);
		MaxAheadOfTarget = FMath::Max(MaxAheadOfTarget, F - FovTarget(M, M.GetSpeed()));
		Prev = F;
		if (i == 0) { TestTrue(FString::Printf(TEXT("One frame after the hit the FOV is still at cruise (%f)"), F), F < 76.f); }
	}
	TestTrue(TEXT("It only rises and never passes 100"), bRising && bBounded);
	TestTrue(FString::Printf(TEXT("No frame moves it by more than 2.0 degrees (%f; the 0.3 s ramp from cruise is steep)"), MaxStep), MaxStep < 2.0f);
	TestTrue(FString::Printf(TEXT("It never gets ahead of the speed it follows (%f degrees past the target)"), MaxAheadOfTarget), MaxAheadOfTarget < 0.05f);
	TestTrue(FString::Printf(TEXT("3 s after the hit it is at boost FOV (%f)"), M.GetCameraFOV()), M.GetCameraFOV() > 99.5f);
	return true;
}

R3_TEST(FFovFromDriftStaysLowWhileTheSpeedIsLow, "Test.Camera.Fov.AGateFromDriftLeavesTheFovAtCruiseWhileTheSpeedIsBelowCruiseAndReachesBoostOnlyAsTheSpeedGetsThere")
bool FFovFromDriftStaysLowWhileTheSpeedIsLow::RunTest(const FString&)
{
	FShipFlightModel M = AtDrift();
	M.RingHoldSec = 8.f;
	if (!TestNearlyEqual(TEXT("Set up: drifting, the FOV at cruise"), M.GetCameraFOV(), 75.f, 0.01f)) { return false; }
	M.OnPepperoniRingHit();
	float At01 = 0.f, At035 = 0.f, Min = 1000.f, Prev = 75.f, MaxStep = 0.f;
	for (int32 i = 0; i < 200; ++i)
	{
		M.Step(Dt, MakeInput());
		Min = FMath::Min(Min, M.GetCameraFOV());
		MaxStep = FMath::Max(MaxStep, FMath::Abs(M.GetCameraFOV() - Prev));
		Prev = M.GetCameraFOV();
		if (i == 5) { At01 = Prev; }
		if (i == 20) { At035 = Prev; }
	}
	TestTrue(FString::Printf(TEXT("0.1 s after the hit the ship is still far below cruise and the FOV is at its cruise value (%f)"), At01), At01 < 75.3f);
	TestTrue(FString::Printf(TEXT("0.35 s: the speed is past cruise and near boost, the FOV is on its way, not there yet (%f)"), At035), At035 > 75.3f && At035 < 99.5f);
	TestTrue(FString::Printf(TEXT("It never goes below 75 (%f)"), Min), Min >= 74.99f);
	TestTrue(FString::Printf(TEXT("No frame moves it by more than 2.0 degrees (%f)"), MaxStep), MaxStep < 2.0f);
	TestTrue(FString::Printf(TEXT("3.3 s later it has reached boost FOV (%f)"), M.GetCameraFOV()), M.GetCameraFOV() > 99.5f);
	return true;
}

R3_TEST(FFovFollowsSpeedNotTheHold, "Test.Camera.Fov.TheFovDependsOnTheActualSpeedNotOnExtraCrispy")
bool FFovFollowsSpeedNotTheHold::RunTest(const FString&)
{
	// Two ships at the same drift speed, one with an Extra Crispy hold that has just started and one without: the same FOV.
	FShipFlightModel A = AtDrift();
	FShipFlightModel B = AtDrift();
	A.GateRampSecMin = A.GateRampSecMax = 5.f;   // a very long ramp: the speed is still at the bottom
	A.OnPepperoniRingHit();
	for (int32 i = 0; i < 12; ++i) { A.Step(Dt, MakeInput()); B.Step(Dt, MakeInput()); }
	TestTrue(TEXT("Extra Crispy is on in A only (set up)"), A.IsExtraCrispy() && !B.IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("Same speed class (%f and %f)"), A.GetSpeed(), B.GetSpeed()), A.GetSpeed() < A.TopSpeed && B.GetSpeed() < B.TopSpeed);
	TestNearlyEqual(TEXT("and the same FOV, the hold does not matter"), A.GetCameraFOV(), B.GetCameraFOV(), 0.01f);
	return true;
}

// ---------------------------------------------------------------- the pawn: FOV and the trail speed

namespace CamSmooth
{
	inline float V(const ACrustBucketPawn* P) { return static_cast<float>(P->GetFlightModel().GetVelocity().Size()); }
	inline float LagFor(const ACrustBucketPawn* P, float Trail) { return FMath::Clamp(Trail / FMath::Max(P->CameraLagMaxCm, 100.f), P->CameraLagSpeedBase, 200.f); }
}

R3_TEST(FCamPawnFov, "Test.Camera.Pawn.ARingHitFromTheDriftDoesNotSnapTheFlightFovAndTheCameraShowsItPlusTheKick")
bool FCamPawnFov::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([](ACrustBucketPawn* Pawn) { Pawn->RingHoldSec = 8.f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeBrake());
	W.Tick(2.5f);
	P->SetDebugInput(MakeInput());
	W.Tick(0.1f);
	TestNearlyEqual(TEXT("Set up: the speed-driven FOV is at cruise"), P->GetFlightModel().GetCameraFOV(), 75.f, 0.1f);
	P->NotifyPepperoniRingHit();
	W.Tick(Dt);
	TestTrue(FString::Printf(TEXT("The frame after the hit the speed-driven FOV is still at cruise (%f; it snapped to 100)"), P->GetFlightModel().GetCameraFOV()), P->GetFlightModel().GetCameraFOV() < 76.f);
	W.Tick(0.05f);
	TestTrue(FString::Printf(TEXT("0.1 s later, the ship far below cruise speed: still (%f)"), P->GetFlightModel().GetCameraFOV()), P->GetFlightModel().GetCameraFOV() < 75.3f);
	TestNearlyEqual(TEXT("The camera shows the flight model's FOV plus the kick FOV"), P->Camera->FieldOfView, P->GetFlightModel().GetCameraFOV() + P->GetCameraKickFOV(), 0.05f);
	W.Tick(3.f);
	TestTrue(FString::Printf(TEXT("3 s later at boost FOV (%f)"), P->Camera->FieldOfView), P->Camera->FieldOfView > 99.5f);
	return true;
}

R3_TEST(FCamTrailFollowsTheSpeed, "Test.Camera.Pawn.TheTrailSpeedIsTheShipsSpeedOnceItHasSettledAndTheLagSpeedFollowsIt")
bool FCamTrailFollowsTheSpeed::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeInput());
	W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("At cruise the trail speed is the ship's speed (%f of %f)"), P->GetCameraTrailSpeed(), V(P)), Near(P->GetCameraTrailSpeed(), V(P), 0.02f * V(P)));
	TestTrue(FString::Printf(TEXT("The lag speed is the old formula on the trail speed (%f)"), P->SpringArm->CameraLagSpeed), Near(P->SpringArm->CameraLagSpeed, LagFor(P, P->GetCameraTrailSpeed()), 0.05f));
	P->SetDebugInput(MakeBrake());
	W.Tick(3.f);
	TestTrue(FString::Printf(TEXT("At the brake drift speed it is that speed (%f)"), P->GetCameraTrailSpeed()), Near(P->GetCameraTrailSpeed(), V(P), 0.03f * V(P) + 30.f));
	TestTrue(FString::Printf(TEXT("and the lag speed is the base (%f)"), P->SpringArm->CameraLagSpeed), Near(P->SpringArm->CameraLagSpeed, LagFor(P, P->GetCameraTrailSpeed()), 0.05f));
	return true;
}

R3_TEST(FCamTrailStep, "Test.Camera.Pawn.AnInstantSpeedJumpMovesTheTrailSpeedAndTheLagSpeedGraduallyNotInOneFrame")
bool FCamTrailStep::RunTest(const FString&)
{
	// Accel is huge so the speed itself steps from 11000 to 16500 in one frame when boost goes down. The camera must not follow in one frame.
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([](ACrustBucketPawn* Pawn) { Pawn->Accel = 1.0e6f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeInput());
	W.Tick(2.f);
	const float T0 = P->GetCameraTrailSpeed();
	if (!TestTrue(FString::Printf(TEXT("Set up: settled at cruise (%f)"), T0), Near(T0, P->TopSpeed, 0.03f * P->TopSpeed))) { return false; }
	const float Step = P->BoostSpeed - T0;
	P->SetDebugInput(MakeInput(true));
	TArray<float> Trail, Lag;
	float PrevTrail = T0, PrevLag = P->SpringArm->CameraLagSpeed, PrevGap = Step, MaxDLag = 0.f;
	bool bBounded = true, bMonotonic = true, bLagFollows = true;
	for (int32 i = 0; i < 120; ++i)
	{
		W.Tick(Dt);
		const float Tr = P->GetCameraTrailSpeed();
		const float Gap = V(P) - PrevTrail;
		bBounded = bBounded && FMath::Abs(Tr - PrevTrail) <= 0.18f * FMath::Max(FMath::Abs(Gap), FMath::Abs(PrevGap)) + 1.f;
		bMonotonic = bMonotonic && Tr >= PrevTrail - 1.f && Tr <= P->BoostSpeed * 1.002f;
		bLagFollows = bLagFollows && Near(P->SpringArm->CameraLagSpeed, LagFor(P, Tr), 0.05f);
		MaxDLag = FMath::Max(MaxDLag, FMath::Abs(P->SpringArm->CameraLagSpeed - PrevLag));
		PrevGap = Gap;
		PrevTrail = Tr;
		PrevLag = P->SpringArm->CameraLagSpeed;
		Trail.Add(Tr);
		Lag.Add(P->SpringArm->CameraLagSpeed);
	}
	TestTrue(FString::Printf(TEXT("The ship's speed did step (set up, %f)"), V(P)), V(P) > P->BoostSpeed - 100.f);
	TestTrue(FString::Printf(TEXT("The first frame moves the trail speed by under 20 percent of the step (%f of %f)"), Trail[0] - T0, Step), Trail[0] - T0 < 0.2f * Step && Trail[0] >= T0 - 1.f);
	TestTrue(TEXT("No frame moves it by more than 18 percent of what is left to follow (the raw speed would take all of it in one)"), bBounded);
	TestTrue(TEXT("It only rises and never passes the ship's speed"), bMonotonic);
	const float P01 = (Trail[5] - T0) / Step;
	TestTrue(FString::Printf(TEXT("0.1 s (CameraSpeedSmoothSec) later it is part of the way, 20 to 80 percent (%f)"), P01), P01 > 0.2f && P01 < 0.8f);
	TestTrue(FString::Printf(TEXT("0.4 s later it is there, at least 85 percent (%f)"), (Trail[23] - T0) / Step), (Trail[23] - T0) / Step > 0.85f);
	TestTrue(TEXT("The lag speed is the old formula (speed / CameraLagMaxCm, clamped) on the FILTERED speed, every frame"), bLagFollows);
	TestTrue(FString::Printf(TEXT("and it never jumps by more than 1.6 in a frame (largest %f; the raw speed jumped it by 7.9)"), MaxDLag), MaxDLag < 1.6f);
	return true;
}

R3_TEST(FCamTrailTunable, "Test.Camera.Pawn.CameraSpeedSmoothSecIsATunable")
bool FCamTrailTunable::RunTest(const FString&)
{
	auto Progress03 = [](float Smooth)
	{
		FQaTestWorld W;
		if (!W.IsReady()) { return -1.f; }
		ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([Smooth](ACrustBucketPawn* Pawn) { Pawn->Accel = 1.0e6f; Pawn->CameraSpeedSmoothSec = Smooth; });
		if (!P) { return -1.f; }
		P->SetDebugInput(MakeInput());
		W.Tick(2.f);
		const float T0 = P->GetCameraTrailSpeed();
		P->SetDebugInput(MakeInput(true));
		for (int32 i = 0; i < 18; ++i) { W.Tick(Dt); }
		return (P->GetCameraTrailSpeed() - T0) / FMath::Max(P->BoostSpeed - T0, 1.f);
	};
	const float Fast = Progress03(0.1f);
	const float Slow = Progress03(1.0f);
	TestTrue(FString::Printf(TEXT("0.3 s after a speed jump: %f with 0.1 s smoothing, %f with 1.0 s"), Fast, Slow), Fast > 0.6f && Slow >= 0.f && Slow < 0.3f && Fast > Slow + 0.3f);
	return true;
}

R3_TEST(FCamTrailDrop, "Test.Camera.Pawn.AHazardHitHalvingTheSpeedDoesNotJumpTheTrailSpeedEither")
bool FCamTrailDrop::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeInput());
	W.Tick(2.f);
	const float T0 = P->GetCameraTrailSpeed();
	P->NotifyHazardHit();
	W.Tick(Dt);
	TestTrue(FString::Printf(TEXT("The speed halved (set up, %f)"), V(P)), V(P) < 0.6f * T0);
	TestTrue(FString::Printf(TEXT("One frame later the trail speed is still near the old speed (%f of %f)"), P->GetCameraTrailSpeed(), T0), P->GetCameraTrailSpeed() > 0.88f * T0);
	float Prev = P->GetCameraTrailSpeed(), PrevLag = P->SpringArm->CameraLagSpeed, MaxStep = 0.f, MaxDLag = 0.f;
	for (int32 i = 0; i < 60; ++i)
	{
		W.Tick(Dt);
		MaxStep = FMath::Max(MaxStep, FMath::Abs(P->GetCameraTrailSpeed() - Prev));
		MaxDLag = FMath::Max(MaxDLag, FMath::Abs(P->SpringArm->CameraLagSpeed - PrevLag));
		Prev = P->GetCameraTrailSpeed();
		PrevLag = P->SpringArm->CameraLagSpeed;
	}
	TestTrue(FString::Printf(TEXT("No frame moves the trail speed by more than 10 percent of the old speed (%f)"), MaxStep), MaxStep < 0.10f * T0);
	TestTrue(FString::Printf(TEXT("or the lag speed by more than 1.6 (%f)"), MaxDLag), MaxDLag < 1.6f);
	return true;
}

// ---------------------------------------------------------------- restart

R3_TEST(FCamRestart, "Test.Camera.Restart.RestartRunClearsTheCameraSmoothing")
bool FCamRestart::RunTest(const FString&)
{
	StyleTest::FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetDebugInput(MakeInput(true));
	R.W.Tick(3.f);
	if (!TestTrue(FString::Printf(TEXT("Set up: at boost with the FOV up (%f) and the trail speed up (%f)"), R.P->Camera->FieldOfView, R.P->GetCameraTrailSpeed()), R.P->Camera->FieldOfView > 95.f && R.P->GetCameraTrailSpeed() > R.P->BoostSpeed * 0.95f)) { return false; }
	R.T->RestartRun();
	R.P->SetDebugInput(MakeInput());
	TestTrue(FString::Printf(TEXT("The flight model's FOV is at cruise at once (%f)"), R.P->GetFlightModel().GetCameraFOV()), Near(R.P->GetFlightModel().GetCameraFOV(), 75.f, 0.1f));
	R.W.Tick(Dt);
	TestTrue(FString::Printf(TEXT("The camera FOV is at cruise (%f), no history of the old run (and no kick)"), R.P->Camera->FieldOfView), Near(R.P->Camera->FieldOfView, 75.f, 0.5f));
	TestTrue(FString::Printf(TEXT("The trail speed is the new ship's speed (%f of %f), not the old 16500"), R.P->GetCameraTrailSpeed(), V(R.P)), Near(R.P->GetCameraTrailSpeed(), V(R.P), 0.05f * V(R.P)));
	TestTrue(FString::Printf(TEXT("and the lag speed follows it (%f)"), R.P->SpringArm->CameraLagSpeed), Near(R.P->SpringArm->CameraLagSpeed, LagFor(R.P, R.P->GetCameraTrailSpeed()), 0.05f));
	return true;
}
