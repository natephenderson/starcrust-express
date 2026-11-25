// T-078 (code task T-079): BOOST GATE SPEED RAMP (spec work/T-069/m2_round3_spec.md section 5). "It is jarring hitting a boost ring now when going slow."
// Flying through a gate still starts Extra Crispy, the HUD state, the +10 percent meter and the 1.5 s hold at once, but the speed EASES from where it was to boost speed over
// GateSpeedRampSec (0.5 s, ease-out) instead of snapping. API and rules: Round3Helpers.h. The old tests that assumed a snap were updated (see the T-078 handoff).
// A boost gate and a Pepperoni Ring share the code path (FShipFlightModel::OnPepperoniRingHit), so both ramp.

#include "Round3Helpers.h"
#include "BoostGate.h"
#include "TunnelTrack.h"

using namespace FlightTest;
using namespace R3;

namespace GateRamp
{
	/** Speed fraction of the way from Start to Boost: 0 at Start, 1 at Boost. */
	inline float Progress(float Speed, float Start, float Boost) { return (Speed - Start) / FMath::Max(Boost - Start, 1.f); }

	/** A model drifting at the brake drift speed (1600), with the brake let go, ready for a gate. */
	inline FShipFlightModel AtDrift()
	{
		FShipFlightModel M;
		Settle(M);
		SlowToDrift(M);
		return M;
	}
}
using namespace GateRamp;

R3_TEST(FGateRampFromDrift, "Test.GateRamp.Model.FromDriftTheSpeedIsClearlyBelowBoostAtTenthOfASecondAndAtBoostByHalfASecond")
bool FGateRampFromDrift::RunTest(const FString&)
{
	FShipFlightModel M = AtDrift();
	const float Start = M.GetSpeed();
	if (!TestNearlyEqual(TEXT("Set up: drifting"), Start, M.BrakeDriftSpeed, 1.f)) { return false; }
	M.OnPepperoniRingHit();
	TestTrue(FString::Printf(TEXT("No snap on the hit itself (%f)"), M.GetSpeed()), M.GetSpeed() < Start + 0.1f * (M.BoostSpeed - Start));
	StepFor(M, 0.1f, MakeInput());
	const float At100 = M.GetSpeed();
	TestTrue(FString::Printf(TEXT("0.1 s later the speed is clearly below boost speed (%f of %f)"), At100, M.BoostSpeed), At100 < Start + 0.7f * (M.BoostSpeed - Start));
	TestTrue(FString::Printf(TEXT("but it is on its way up (%f)"), At100), At100 > Start + 0.05f * (M.BoostSpeed - Start));
	StepFor(M, 0.15f, MakeInput());
	TestTrue(FString::Printf(TEXT("Ease-out: a quarter second in it is more than halfway (%f)"), M.GetSpeed()), Progress(M.GetSpeed(), Start, M.BoostSpeed) >= 0.5f);
	StepFor(M, 0.3f, MakeInput());   // 0.55 s
	TestTrue(FString::Printf(TEXT("By 0.55 s it is at boost speed (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
	TestTrue(TEXT("Never past it"), M.GetSpeed() <= M.BoostSpeed + 1.f);
	return true;
}

R3_TEST(FGateRampFromCruise, "Test.GateRamp.Model.FromCruiseTheSpeedAlsoEasesAndNeverFallsOrOvershoots")
bool FGateRampFromCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const float Start = M.GetSpeed();
	M.OnPepperoniRingHit();
	TestTrue(FString::Printf(TEXT("No snap (%f)"), M.GetSpeed()), M.GetSpeed() < Start + 0.1f * (M.BoostSpeed - Start));
	float Prev = M.GetSpeed(), At100 = 0.f;
	bool bMonotonic = true, bBounded = true;
	for (int32 i = 0; i < 40; ++i)
	{
		M.Step(Dt, MakeInput());
		bMonotonic = bMonotonic && M.GetSpeed() >= Prev - 0.01f;
		bBounded = bBounded && M.GetSpeed() <= M.BoostSpeed + 1.f;
		Prev = M.GetSpeed();
		if (i == 5) { At100 = M.GetSpeed(); }
	}
	TestTrue(TEXT("The speed never falls during the ramp"), bMonotonic);
	TestTrue(TEXT("And never passes boost speed"), bBounded);
	TestTrue(FString::Printf(TEXT("0.1 s in it is clearly below boost speed (%f)"), At100), At100 < Start + 0.7f * (M.BoostSpeed - Start));
	TestTrue(FString::Printf(TEXT("0.67 s in it is at boost speed (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
	return true;
}

R3_TEST(FGateRampEverythingElseAtOnce, "Test.GateRamp.Model.ExtraCrispyTheMeterBonusAndTheHoldStartOnTheHitFrame")
bool FGateRampEverythingElseAtOnce::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	DrainTo(M, 0.3f);
	SlowToDrift(M);   // 8 s of braking refills the meter by 0.4: it is about 0.7 and the ship drifts
	if (!TestNearlyEqual(TEXT("Set up: drifting"), M.GetSpeed(), M.BrakeDriftSpeed, 1.f)) { return false; }
	const float Meter0 = M.GetBoostMeter();
	if (!TestTrue(FString::Printf(TEXT("Set up: the meter is below 0.9 (%f)"), Meter0), Meter0 < 0.9f)) { return false; }
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy is on at once"), M.IsExtraCrispy());
	TestNearlyEqual(TEXT("The hold is the full 1.5 s at once"), M.GetExtraCrispyTimeRemaining(), M.RingHoldSec, 0.01f);
	TestNearlyEqual(TEXT("+10 percent meter at once"), M.GetBoostMeter(), Meter0 + M.RingMeterBonus, 0.001f);
	M.Step(Dt, MakeInput());
	TestTrue(TEXT("Still Extra Crispy while the speed ramps"), M.IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("and the speed is not there yet (%f)"), M.GetSpeed()), M.GetSpeed() < M.BoostSpeed - 3000.f);
	return true;
}

R3_TEST(FGateRampHoldFromTheGate, "Test.GateRamp.Model.TheHoldCountsFromTheGateNotFromTheEndOfTheRamp")
bool FGateRampHoldFromTheGate::RunTest(const FString&)
{
	FShipFlightModel M = AtDrift();
	M.OnPepperoniRingHit();
	StepFor(M, 1.4f, MakeInput());
	TestTrue(FString::Printf(TEXT("1.4 s after the gate it is still holding (%f s left)"), M.GetExtraCrispyTimeRemaining()), M.IsExtraCrispy() && M.GetExtraCrispyTimeRemaining() < 0.15f);
	StepFor(M, 0.2f, MakeInput());
	TestFalse(TEXT("1.6 s after the gate the 1.5 s hold is over (a hold counted from the end of the ramp would still run)"), M.IsExtraCrispy());
	TestTrue(TEXT("and the ease-down has begun"), M.IsCoolingDown());
	return true;
}

R3_TEST(FGateRampAtBoostSpeed, "Test.GateRamp.Model.AShipAlreadyAtBoostSpeedDoesNotChange")
bool FGateRampAtBoostSpeed::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	StepFor(M, 0.8f, MakeInput());
	M.OnPepperoniRingHit();   // a second gate while holding at boost speed
	float Min = 1.0e9f;
	for (int32 i = 0; i < 30; ++i) { M.Step(Dt, MakeInput()); Min = FMath::Min(Min, M.GetSpeed()); }
	TestTrue(FString::Printf(TEXT("The speed never dipped (min %f)"), Min), Min >= M.BoostSpeed - 1.f);
	return true;
}

R3_TEST(FGateRampDuringTheEase, "Test.GateRamp.Model.AGateDuringTheEaseDownRampsAgainFromTheCurrentSpeed")
bool FGateRampDuringTheEase::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	StepFor(M, M.RingHoldSec + 0.9f, MakeInput());   // the hold, then 0.9 s into the 1.5 s ease
	if (!TestTrue(TEXT("Set up: cooling down"), M.IsCoolingDown())) { return false; }
	const float Start = M.GetSpeed();
	if (!TestTrue(FString::Printf(TEXT("Set up: between cruise and boost (%f)"), Start), Start > M.TopSpeed + 500.f && Start < M.BoostSpeed - 500.f)) { return false; }
	M.OnPepperoniRingHit();
	TestTrue(TEXT("A fresh hold at once"), M.IsExtraCrispy() && !M.IsCoolingDown());
	TestTrue(FString::Printf(TEXT("The speed did not snap (%f from %f)"), M.GetSpeed(), Start), M.GetSpeed() < Start + 0.5f * (M.BoostSpeed - Start));
	StepFor(M, 0.55f, MakeInput());
	TestTrue(FString::Printf(TEXT("and is at boost speed after the ramp (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
	return true;
}

R3_TEST(FGateRampNoBoostSpend, "Test.GateRamp.Model.TheRampSpendsNoBoostMeter")
bool FGateRampNoBoostSpend::RunTest(const FString&)
{
	FShipFlightModel M = AtDrift();
	DrainTo(M, 0.6f);
	StepFor(M, 0.2f, MakeInput());
	M.OnPepperoniRingHit();
	float Prev = M.GetBoostMeter();
	bool bNeverDrops = true;
	for (int32 i = 0; i < 90; ++i) { M.Step(Dt, MakeInput()); bNeverDrops = bNeverDrops && M.GetBoostMeter() >= Prev - 1.0e-6f; Prev = M.GetBoostMeter(); }
	TestTrue(TEXT("The meter never drops during the ramp and the hold"), bNeverDrops);
	return true;
}

R3_TEST(FGateRampTunable, "Test.GateRamp.Model.TheRampLengthIsATunableAndZeroIsTheOldSnap")
bool FGateRampTunable::RunTest(const FString&)
{
	{
		FShipFlightModel M = AtDrift();
		M.GateSpeedRampSec = 1.f;
		M.OnPepperoniRingHit();
		StepFor(M, 0.5f, MakeInput());
		TestTrue(FString::Printf(TEXT("A 1 s ramp is not done at 0.5 s (%f)"), M.GetSpeed()), M.GetSpeed() < M.BoostSpeed - 500.f);
		StepFor(M, 0.55f, MakeInput());
		TestTrue(FString::Printf(TEXT("but is at 1.05 s (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
	}
	{
		FShipFlightModel M = AtDrift();
		M.GateSpeedRampSec = 0.f;
		M.OnPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("A ramp of 0 snaps at once (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
	}
	return true;
}

R3_TEST(FGateRampBrake, "Test.GateRamp.Model.BrakeStillEndsExtraCrispyAtOnceDuringTheRamp")
bool FGateRampBrake::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	StepFor(M, 0.1f, MakeInput());
	M.Step(Dt, MakeBrake());
	TestFalse(TEXT("The brake ended it"), M.IsExtraCrispy());
	const float V = M.GetSpeed();
	StepFor(M, 0.3f, MakeBrake());
	TestTrue(FString::Printf(TEXT("and the ship slows (%f -> %f)"), V, M.GetSpeed()), M.GetSpeed() < V);
	return true;
}

// ---------------------------------------------------------------- the pawn

R3_TEST(FGateRampPawn, "Test.GateRamp.Pawn.ARingHitFromTheDriftEasesTheShipAndTheDistanceShowsItDidNotSnap")
bool FGateRampPawn::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeBrake());
	W.Tick(2.5f);
	P->SetDebugInput(MakeInput());
	if (!TestNearlyEqual(TEXT("Set up: drifting"), P->GetFlightModel().GetSpeed(), P->GetFlightModel().BrakeDriftSpeed, 5.f)) { return false; }
	const float Start = P->GetFlightModel().GetSpeed();
	const FVector A = P->GetActorLocation();
	P->NotifyPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy at once"), P->IsExtraCrispy());
	W.Tick(0.1f);
	TestTrue(FString::Printf(TEXT("0.1 s later clearly below boost speed (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() < Start + 0.7f * (P->BoostSpeed - Start));
	W.Tick(0.4f);
	const float Flown = static_cast<float>((P->GetActorLocation() - A).X);
	TestTrue(FString::Printf(TEXT("In 0.5 s it flew %f cm; a snap to boost speed would be %f"), Flown, P->BoostSpeed * 0.5f), Flown < 0.8f * P->BoostSpeed * 0.5f);
	W.Tick(0.1f);
	TestTrue(FString::Printf(TEXT("At boost speed by 0.6 s (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	return true;
}

R3_TEST(FGateRampPawnTunable, "Test.GateRamp.Pawn.ThePawnTunableReachesTheModel")
bool FGateRampPawnTunable::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([](ACrustBucketPawn* Pawn) { Pawn->GateSpeedRampSec = 0.f; });
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	P->NotifyPepperoniRingHit();
	TestTrue(FString::Printf(TEXT("GateSpeedRampSec 0 on the pawn snaps (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	return true;
}

R3_TEST(FGateRampRealGate, "Test.GateRamp.World.FlyingThroughARealGateFromTheDriftRampsAndStartsTheHoldAtOnce")
bool FGateRampRealGate::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	P->SetDebugInput(MakeBrake());
	W.Tick(2.5f);
	const FVector Here = P->GetActorLocation();
	ABoostGate* G = W.Spawn<ABoostGate>(Here + FVector(1200.f, 0.f, 0.f));
	if (!TestNotNull(TEXT("Gate"), G)) { return false; }
	// Release the brake and fly at the gate from the drift: it is crossed about 0.4 s later, still slow.
	P->SetDebugInput(MakeInput());
	for (int32 i = 0; i < 120 && !G->IsCollected(); ++i) { W.Tick(Dt); }
	if (!TestTrue(TEXT("Flew through the gate"), G->IsCollected())) { return false; }
	TestTrue(TEXT("Extra Crispy started on the crossing"), P->IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("Hold about 1.5 s (%f)"), P->GetFlightModel().GetExtraCrispyTimeRemaining()), P->GetFlightModel().GetExtraCrispyTimeRemaining() > 1.3f);
	TestTrue(FString::Printf(TEXT("The ship was slow when it hit and is not snapped to boost speed (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() < P->BoostSpeed - 4000.f);
	W.Tick(0.6f);
	TestTrue(FString::Printf(TEXT("Then at boost speed (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	return true;
}
