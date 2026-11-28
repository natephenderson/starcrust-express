// T-078 (code task T-079): BOOST GATE SPEED RAMP (spec work/T-069/m2_round3_spec.md section 5). "It is jarring hitting a boost ring now when going slow."
// T-081 (round 4): the ramp length scales with the speed gap (GateRampSecMin from cruise to GateRampSecMax from drift, linear in between); GateSpeedRampSec is gone.
// T-085 (code task T-086, M2 round 5, spec section 3, Nate: "it's too slow moving now"): the ramp is SHORTER and PUNCHIER: GateRampSecMin 0.3 s (was 0.5) from cruise, GateRampSecMax 0.45 s (was 0.9) from
// drift, an ease-in for the first 0.05 s (no one-frame acceleration spike) and then an EASE-OUT (most of the speed gain lands early). The round 4 smoothstep tests (FGateRampSmoothstep, FGateRampGentleStart)
// were REPLACED by FGateRampShape, and the length numbers of the other tests were changed. The shape is pinned as properties (see Round5Helpers.h), not as a formula.
// A boost gate and a Pepperoni Ring share the code path (FShipFlightModel::OnPepperoniRingHit), so both ramp.

#include "Round5Helpers.h"
#include "BoostGate.h"
#include "TunnelTrack.h"

using namespace FlightTest;
using namespace R3;
using namespace R5;

namespace GateRamp
{
	/** Speed fraction of the way from Start to Boost: 0 at Start, 1 at Boost. */
	inline float Progress(float Speed, float Start, float Boost) { return (Speed - Start) / FMath::Max(Boost - Start, 1.f); }

	/** Brakes a cruising model until its speed is at or below Target (then lets the brake go). Returns the speed it reached. */
	inline FShipFlightModel AtSpeed(float Target)
	{
		FShipFlightModel M;
		Settle(M);
		for (int32 i = 0; i < 600 && M.GetSpeed() > Target; ++i) { M.Step(Dt, MakeBrake()); }
		return M;
	}
}
using namespace GateRamp;

R3_TEST(FGateRampDefaults, "Test.GateRamp.Defaults.ThreeTenthsOfASecondFromCruiseFortyFiveHundredthsFromDrift")
bool FGateRampDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("GateRampSecMin 0.3"), M.GateRampSecMin, 0.3f);
	TestEqual(TEXT("GateRampSecMax 0.45"), M.GateRampSecMax, 0.45f);
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Pawn GateRampSecMin"), P->GateRampSecMin, 0.3f);
	TestEqual(TEXT("Pawn GateRampSecMax"), P->GateRampSecMax, 0.45f);
	return true;
}

R3_TEST(FGateRampFromDrift, "Test.GateRamp.Model.FromDriftTheRampTakesFortyFiveHundredthsOfASecondAndMostOfTheGainLandsEarly")
bool FGateRampFromDrift::RunTest(const FString&)
{
	FShipFlightModel M = AtDrift();
	const float Start = M.GetSpeed();
	if (!TestNearlyEqual(TEXT("Set up: drifting"), Start, M.BrakeDriftSpeed, 1.f)) { return false; }
	const TArray<float> V = RampSpeeds(M, 90);   // the hit, then 90 frames
	TestTrue(FString::Printf(TEXT("No snap on the hit (%f after the first frame)"), V[0]), V[0] < Start + 0.04f * (M.BoostSpeed - Start));
	const float End = RampEndSec(V, M);
	TestTrue(FString::Printf(TEXT("From drift it reaches boost speed after about 0.45 s (%f s)"), End), Near(End, 0.45f, 0.05f));
	TestTrue(FString::Printf(TEXT("0.1 s in the speed has already made real progress (%f of the way)"), Progress(V[5], Start, M.BoostSpeed)), Progress(V[5], Start, M.BoostSpeed) > 0.15f && Progress(V[5], Start, M.BoostSpeed) < 0.6f);
	TestTrue(FString::Printf(TEXT("0.2 s in more than half of the gain is there (%f)"), Progress(V[11], Start, M.BoostSpeed)), Progress(V[11], Start, M.BoostSpeed) > 0.45f);
	TestTrue(FString::Printf(TEXT("and at 0.5 s it is at boost speed (%f)"), V[29]), V[29] >= M.BoostSpeed - 1.f);
	TestTrue(FString::Printf(TEXT("Never past it (max %f)"), M.BoostSpeed), V.Last() <= M.BoostSpeed + 1.f);
	return true;
}

R3_TEST(FGateRampFromCruise, "Test.GateRamp.Model.FromCruiseTheRampTakesThreeTenthsOfASecondAndNeverFallsOrOvershoots")
bool FGateRampFromCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const float Start = M.GetSpeed();
	M.OnPepperoniRingHit();
	TestTrue(FString::Printf(TEXT("No snap (%f)"), M.GetSpeed()), M.GetSpeed() < Start + 0.04f * (M.BoostSpeed - Start));
	float Prev = M.GetSpeed();
	bool bMonotonic = true, bBounded = true;
	TArray<float> V;
	for (int32 i = 0; i < 60; ++i)
	{
		M.Step(Dt, MakeInput());
		bMonotonic = bMonotonic && M.GetSpeed() >= Prev - 0.01f;
		bBounded = bBounded && M.GetSpeed() <= M.BoostSpeed + 1.f;
		Prev = M.GetSpeed();
		V.Add(Prev);
	}
	TestTrue(TEXT("The speed never falls during the ramp"), bMonotonic);
	TestTrue(TEXT("And never passes boost speed"), bBounded);
	const float End = RampEndSec(V, M);
	TestTrue(FString::Printf(TEXT("From cruise it reaches boost speed after about 0.3 s (%f s)"), End), Near(End, 0.3f, 0.05f));
	TestTrue(FString::Printf(TEXT("0.1 s in it is already a good part of the way up (%f)"), Progress(V[5], Start, M.BoostSpeed)), Progress(V[5], Start, M.BoostSpeed) > 0.2f && Progress(V[5], Start, M.BoostSpeed) < 0.8f);
	return true;
}

R3_TEST(FGateRampLinearInTheGap, "Test.GateRamp.Model.TheRampLengthIsLinearInTheSpeedGapBetweenThreeTenthsAndFortyFiveHundredths")
bool FGateRampLinearInTheGap::RunTest(const FString&)
{
	for (const float Target : { 11000.f, 9000.f, 6300.f, 3000.f })
	{
		FShipFlightModel M = AtSpeed(Target);
		const float From = M.GetSpeed();
		const float Want = ExpectedGateRampSec(M, From);
		const TArray<float> V = RampSpeeds(M, 80);   // no brake from the hit on
		const float End = RampEndSec(V, M);
		TestTrue(FString::Printf(TEXT("Hit at %f cm/s: the ramp is %f s (expected %f)"), From, End, Want), Near(End, Want, 0.05f));
	}
	// Faster than cruise (a hit during the ease-down) is no shorter than the minimum; slower than drift (after a hazard hit) is no longer than the maximum.
	{
		FShipFlightModel M;
		Settle(M);
		M.OnPepperoniRingHit();
		Run(M, 2.1f, MakeInput());   // the ramp, the 1.5 s hold, 0.3 s or more of the ease-down
		const float From = M.GetSpeed();
		if (TestTrue(FString::Printf(TEXT("Set up: ease-down above cruise (%f)"), From), M.IsCoolingDown() && From > M.TopSpeed + 200.f))
		{
			const TArray<float> V = RampSpeeds(M, 60);
			TestTrue(FString::Printf(TEXT("A hit at %f cm/s (a small gap) ramps in 0.3 s, not less (%f s)"), From, RampEndSec(V, M)), Near(RampEndSec(V, M), M.GateRampSecMin, 0.05f));
		}
	}
	{
		FShipFlightModel M = AtDrift();
		M.OnHazardHit();   // 800 cm/s, below the drift
		const float From = M.GetSpeed();
		const TArray<float> V = RampSpeeds(M, 90);
		TestTrue(FString::Printf(TEXT("A hit at %f cm/s (below the drift speed) ramps in 0.45 s, not more (%f s)"), From, RampEndSec(V, M)), Near(RampEndSec(V, M), M.GateRampSecMax, 0.05f));
	}
	return true;
}

R3_TEST(FGateRampShape, "Test.GateRamp.Model.TheRampEasesInForTheFirstFiftyMillisecondsThenEasesOutSoTheAccelerationPeaksEarlyAndOnlyFalls")
bool FGateRampShape::RunTest(const FString&)
{
	for (const bool bDrift : { true, false })
	{
		FShipFlightModel M = bDrift ? AtDrift() : FShipFlightModel();
		if (!bDrift) { Settle(M); }
		const float From = M.GetSpeed();
		const float D = ExpectedGateRampSec(M, From);
		const float Gap = M.BoostSpeed - From;
		const TArray<float> V = RampSpeeds(M, 60);
		const int32 N = FMath::RoundToInt(D / Dt);
		TArray<float> A;   // cm/s^2 on each ramp frame
		float Prev = From;
		for (int32 i = 0; i < N; ++i) { A.Add((V[i] - Prev) / Dt); Prev = V[i]; }
		int32 PeakI = 0;
		for (int32 i = 0; i < A.Num(); ++i) { if (A[i] > A[PeakI]) { PeakI = i; } }
		const float Peak = A[PeakI];
		const TCHAR* Label = bDrift ? TEXT("Drift") : TEXT("Cruise");
		TestTrue(FString::Printf(TEXT("%s: the peak acceleration is early, on frame %d (ease-in for the first 0.05 s, then ease-out)"), Label, PeakI), PeakI >= 2 && PeakI <= 7);
		TestTrue(FString::Printf(TEXT("%s: the first frame is gentle, no one-frame spike (%f against a peak of %f)"), Label, A[0], Peak), A[0] < 0.4f * Peak);
		TestTrue(FString::Printf(TEXT("%s: the peak is that of an ease-out, 1.5 to 3.3 x gap / length = %f (got %f)"), Label, Gap / D, Peak), Peak > 1.5f * Gap / D && Peak < 3.3f * Gap / D);
		bool bFalls = true;
		for (int32 i = PeakI + 1; i < A.Num(); ++i) { bFalls = bFalls && A[i] <= A[i - 1] + 0.03f * Peak; }
		TestTrue(FString::Printf(TEXT("%s: after the peak the acceleration only falls"), Label), bFalls);
		TestTrue(FString::Printf(TEXT("%s: and it is small on the last ramp frame (%f)"), Label, A.Last()), A.Last() < 0.35f * Peak);
		TestTrue(FString::Printf(TEXT("%s: 0.05 s in the speed has made %f of the gain (1 to 35 percent)"), Label, Progress(V[2], From, M.BoostSpeed)), Progress(V[2], From, M.BoostSpeed) > 0.01f && Progress(V[2], From, M.BoostSpeed) < 0.35f);
		const int32 Half = FMath::RoundToInt(0.5f * D / Dt) - 1;
		TestTrue(FString::Printf(TEXT("%s: half way through the ramp at least 60 percent of the gain has landed (%f)"), Label, Progress(V[Half], From, M.BoostSpeed)), Progress(V[Half], From, M.BoostSpeed) >= 0.6f);
		bool bMonotonic = true;
		float Last = From;
		for (const float S : V) { bMonotonic = bMonotonic && S >= Last - 0.01f && S <= M.BoostSpeed + 1.f; Last = S; }
		TestTrue(FString::Printf(TEXT("%s: the speed never falls and never passes boost speed"), Label), bMonotonic);
	}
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
	TestTrue(FString::Printf(TEXT("and the speed is hardly off the drift after a frame (%f)"), M.GetSpeed()), M.GetSpeed() < M.BrakeDriftSpeed + 0.04f * (M.BoostSpeed - M.BrakeDriftSpeed));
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
	TestFalse(TEXT("1.6 s after the gate the 1.5 s hold is over (a hold counted from the end of the 0.45 s ramp would still run)"), M.IsExtraCrispy());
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
	StepFor(M, M.GateRampSecMin + 0.05f, MakeInput());
	TestTrue(FString::Printf(TEXT("and is at boost speed after the (short, small gap) ramp (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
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

R3_TEST(FGateRampTunable, "Test.GateRamp.Model.TheTwoLengthsAreTunablesAndZeroIsTheOldSnap")
bool FGateRampTunable::RunTest(const FString&)
{
	{
		// Max 2 s: the drift ramp is 2 s (the hold is made long enough to see it).
		FShipFlightModel M = AtDrift();
		M.GateRampSecMax = 2.f;
		M.RingHoldSec = 8.f;
		const TArray<float> V = RampSpeeds(M, 150);
		TestTrue(FString::Printf(TEXT("A 2 s drift ramp is far from done at 1 s (%f)"), V[59]), V[59] < M.BoostSpeed - 1500.f);
		TestTrue(FString::Printf(TEXT("and not done at 1.5 s either (%f)"), V[89]), V[89] < M.BoostSpeed - 1.f);
		TestTrue(FString::Printf(TEXT("but ends at about 2 s (%f)"), RampEndSec(V, M)), Near(RampEndSec(V, M), 2.f, 0.06f));
	}
	{
		// Min 0.6 s: the cruise ramp is 0.6 s and the drift ramp is untouched.
		FShipFlightModel M;
		Settle(M);
		M.GateRampSecMin = 0.6f;
		const TArray<float> V = RampSpeeds(M, 60);
		TestTrue(FString::Printf(TEXT("A 0.6 s cruise ramp ends at about 0.6 s (%f)"), RampEndSec(V, M)), Near(RampEndSec(V, M), 0.6f, 0.06f));
		FShipFlightModel D = AtDrift();
		D.GateRampSecMin = 0.6f;
		const TArray<float> VD = RampSpeeds(D, 90);
		TestTrue(FString::Printf(TEXT("and the drift ramp is still 0.45 s (%f)"), RampEndSec(VD, D)), Near(RampEndSec(VD, D), 0.45f, 0.05f));
	}
	{
		FShipFlightModel M = AtDrift();
		M.GateRampSecMin = 0.f;
		M.GateRampSecMax = 0.f;
		M.OnPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("Both 0 snaps at once (%f)"), M.GetSpeed()), M.GetSpeed() >= M.BoostSpeed - 1.f);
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

R3_TEST(FGateRampPawn, "Test.GateRamp.Pawn.ARingHitFromTheDriftEasesTheShipOverFortyFiveHundredthsOfASecondAndTheDistanceShowsItDidNotSnap")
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
	W.Tick(Dt);
	TestTrue(FString::Printf(TEXT("One frame later the speed has hardly moved (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() < Start + 0.04f * (P->BoostSpeed - Start));
	W.Tick(0.49f);
	const float Flown = static_cast<float>((P->GetActorLocation() - A).X);
	const float Gap = P->BoostSpeed - Start;
	TestTrue(FString::Printf(TEXT("In 0.5 s it flew %f cm; a snap to boost speed would be %f"), Flown, P->BoostSpeed * 0.5f), Flown < 0.5f * P->BoostSpeed - 0.1f * Gap * P->GateRampSecMax);
	TestTrue(FString::Printf(TEXT("and at 0.5 s it is at boost speed (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	return true;
}

R3_TEST(FGateRampPawnTunable, "Test.GateRamp.Pawn.ThePawnTunablesReachTheModel")
bool FGateRampPawnTunable::RunTest(const FString&)
{
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([](ACrustBucketPawn* Pawn) { Pawn->GateRampSecMin = 0.f; Pawn->GateRampSecMax = 0.f; });
		if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
		W.Tick(0.2f);
		P->NotifyPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("GateRampSecMin and Max 0 on the pawn snap (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	}
	{
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
			ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>([](ACrustBucketPawn* Pawn) { Pawn->GateRampSecMin = 0.1f; });
		if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
		W.Tick(0.5f);
		P->NotifyPepperoniRingHit();
		W.Tick(0.15f);
		TestTrue(FString::Printf(TEXT("GateRampSecMin 0.1 on the pawn: a ring at cruise is at boost speed within 0.15 s (%f; the default 0.3 s ramp would not be)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	}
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
	W.Tick(1.0f);
	TestTrue(FString::Printf(TEXT("Then at boost speed (%f)"), P->GetFlightModel().GetSpeed()), P->GetFlightModel().GetSpeed() >= P->BoostSpeed - 1.f);
	return true;
}
