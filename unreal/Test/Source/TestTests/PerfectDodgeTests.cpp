// T-078 (code task T-079): PERFECT DODGE (spec work/T-069/m2_round3_spec.md section 6): +20 style (T-091: was +40; replacing the near miss charge; it is a chain event with the round 7 chain rules, see Round7AHelpers.h), a speed burst (boost speed for 1 s of game
// time, no drain), bullet time (global time dilation 0.3 for 0.6 s of REAL time, easing back over the last 0.15 s), a 2 s real-time cooldown, a HUD pop. bSlowMoEnabled off: the reward without the slow motion.
// T-081 (code task T-082, M2 round 4, spec section 2): the TRIGGER changed. It is no longer "within 150 cm while rolling or thrusting (or 0.2 s after)": every frame the game PREDICTS a collision within
// PerfectDodgeLookaheadSec (0.3 s) from the ship's position and real velocity, and a roll start or thrust start after a threat was predicted (and before its contact), followed by a pass WITHOUT contact, is the
// Perfect Dodge. The trigger tests are in PerfectDodgePredictionTests.cpp; the tests below that were about the removed 150 cm gap rule and the 0.2 s grace rule are RETIRED (FPdGraceRoll, FPdGraceThrust,
// FPdOverTheGap, FPdEdge, FPdGapIsTunable) and the rest now build their dodge by prediction (PerfectDodgeHelpers.h). Reward, burst, bullet time, cooldown, HUD, restart: the same checks as before.
// API and rules: Round4Helpers.h (and Round3Helpers.h for the reward). Time dilation is reset in teardown (R3::FDilationGuard) so a failing test cannot leave later tests slowed.

#include "PerfectDodgeHelpers.h"

using namespace StyleTest;
using namespace R3;
using namespace PD;

// ---------------------------------------------------------------- defaults

R3_TEST(FPdDefaults, "Test.PerfectDodge.Defaults.TheSpecNumbersAreTheTunableDefaults")
bool FPdDefaults::RunTest(const FString&)
{
	const UStyleDriveComponent* C = GetDefault<UStyleDriveComponent>();
	TestEqual(TEXT("T-081: the prediction looks 0.3 s ahead"), C->PerfectDodgeLookaheadSec, 0.3f);
	TestEqual(TEXT("+20 style (T-091: was 40)"), C->PerfectDodgeCharge, 20.f);
	TestEqual(TEXT("1.0 s speed burst"), C->PerfectDodgeSpeedSec, 1.f);
	TestEqual(TEXT("Time dilation 0.3"), C->SlowMoScale, 0.3f);
	TestEqual(TEXT("for 0.6 s of real time"), C->SlowMoSec, 0.6f);
	TestEqual(TEXT("easing back over the last 0.15 s"), C->SlowMoEaseSec, 0.15f);
	TestEqual(TEXT("2 s cooldown"), C->PerfectDodgeCooldownSec, 2.f);
	TestEqual(TEXT("The near miss stays at 300 cm"), C->NearMissDistanceCm, 300.f);
	TestEqual(TEXT("A near miss is +4 (T-091: was 10)"), C->NearMissCharge, 4.f);
	TestTrue(TEXT("The Bullet Time option is on by default"), GetDefault<ACrustBucketPawn>()->bSlowMoEnabled);
	FStyleRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestEqual(TEXT("No perfect dodge yet"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("and the timer says never"), R.S->GetSecondsSincePerfectDodge() > 1.0e5f);
	TestEqual(TEXT("No cooldown"), R.S->GetPerfectDodgeCooldownLeftSec(), 0.f);
	TestFalse(TEXT("No burst"), R.S->IsPerfectDodgeBurstActive());
	TestEqual(TEXT("Dilation 1"), Dilation(R.W.World), 1.f);
	return true;
}

// ---------------------------------------------------------------- the trigger (the full rules are in PerfectDodgePredictionTests.cpp)

R3_TEST(FPdRoll, "Test.PerfectDodge.Trigger.ABarrelRollStartedAfterAThreatWasPredictedThatClearsItIsAPerfectDodgeWorthExactlyTwenty")
bool FPdRoll::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	DodgeByRoll(R);
	TestEqual(TEXT("One perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(FString::Printf(TEXT("+20 style, replacing the near miss (not 24) (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
	TestTrue(TEXT("The event is a PerfectDodge"), R.S->GetLastEvent() == EStyleEvent::PerfectDodge);
	TestTrue(FString::Printf(TEXT("worth 20 (%f)"), R.S->GetLastEventCharge()), FMath::IsNearlyEqual(R.S->GetLastEventCharge(), 20.f, 0.01f));
	TestEqual(TEXT("A chain of one"), R.S->GetChainCount(), 1);
	TestEqual(TEXT("No contact: the hull is untouched"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(TEXT("The timer was reset"), R.S->GetSecondsSincePerfectDodge() < 0.2f);
	return true;
}

R3_TEST(FPdThrustUpAndDown, "Test.PerfectDodge.Trigger.AThrustStartedAfterAThreatWasPredictedUpOrDownThatClearsItIsAPerfectDodge")
bool FPdThrustUpAndDown::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		DodgeByThrust(R, bDown);
		TestEqual(FString::Printf(TEXT("%s: one perfect dodge"), bDown ? TEXT("Down") : TEXT("Up")), R.S->GetPerfectDodgeCount(), 1);
		TestTrue(FString::Printf(TEXT("%s: +20 style (%f)"), bDown ? TEXT("Down") : TEXT("Up"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
		TestTrue(TEXT("The event is a PerfectDodge"), R.S->GetLastEvent() == EStyleEvent::PerfectDodge);
		TestEqual(TEXT("No contact"), R.P->GetHull(), R.P->GetMaxHull());
	}
	return true;
}

R3_TEST(FPdNoManeuver, "Test.PerfectDodge.Trigger.WithoutARollOrThrustAClosePassIsAPlainNearMiss")
bool FPdNoManeuver::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	PlaceBeside(R, 30.f);
	TickUntilJudged(R);
	TestEqual(TEXT("No perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(FString::Printf(TEXT("+4, the near miss (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 4.f, 0.01f));
	TestTrue(TEXT("a NearMiss event"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
	R.W.Tick(1.f);
	TestEqual(TEXT("No bullet time"), Dilation(R.W.World), 1.f);
	TestFalse(TEXT("No burst"), R.S->IsPerfectDodgeBurstActive());
	return true;
}

R3_TEST(FPdTouching, "Test.PerfectDodge.Trigger.TouchingTheObjectIsNotADodgeEvenWithARollAfterThePrediction")
bool FPdTouching::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	// A 15 m asteroid dead ahead (radius 1500 cm): the roll's impulse moves the ship about 1000 cm sideways (T-087) in the 0.12 s that are left, nowhere near the 1660 cm it needs to clear it, so the ship hits it.
	ATrafficObject* O = ThreatAhead(R, ETrafficType::LargeAsteroid);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	if (!TestTrue(TEXT("It is a predicted threat (set up)"), R.S->IsThreatPredicted(O))) { return false; }
	RollNow(R);
	R.W.Tick(1.0f);
	TestTrue(FString::Printf(TEXT("It was a hit (hull %f of %f)"), R.P->GetHull(), R.P->GetMaxHull()), R.P->GetHull() < R.P->GetMaxHull());
	TestEqual(TEXT("No perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestEqual(TEXT("and no style"), R.S->GetStyle(), 0.f);
	TestEqual(TEXT("and no bullet time"), Dilation(R.W.World), 1.f);
	return true;
}

R3_TEST(FPdDestroyedObject, "Test.PerfectDodge.Trigger.ADestroyedObjectIsNotADodge")
bool FPdDestroyedObject::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = ThreatAhead(R);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	for (int32 i = 0; i < 8 && !O->IsDestroyed(); ++i) { O->ApplyLaserHit(); }   // shot down before the ship passes it
	if (!TestTrue(TEXT("Destroyed (set up)"), O->IsDestroyed())) { return false; }
	R.W.Tick(Frame);
	TestFalse(TEXT("A destroyed object is no threat"), R.S->IsThreatPredicted(O));
	RollNow(R);
	TickUntilJudged(R, 40);
	TestEqual(TEXT("No perfect dodge past a destroyed object"), R.S->GetPerfectDodgeCount(), 0);
	TestEqual(TEXT("and no style"), R.S->GetStyle(), 0.f);
	return true;
}

R3_TEST(FPdOncePerObject, "Test.PerfectDodge.Trigger.AnObjectCountsOnceHoweverLongTheShipStaysNearIt")
bool FPdOncePerObject::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	DodgeByThrust(R, false);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	R.W.Tick(3.0f);   // the thrust is let go; the ship flies on, the object is far behind
	TestEqual(TEXT("One perfect dodge, however long it takes afterwards"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(FString::Printf(TEXT("+20 once (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- chain

R3_TEST(FPdChainAfterNearMiss, "Test.PerfectDodge.Chain.ANearMissBeforeADodgeIsNeutralTheDodgeIsTheFirstLinkAtTwenty")
bool FPdChainAfterNearMiss::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	PlaceBeside(R, 100.f);   // a plain near miss, +4 (no roll or thrust)
	TickUntilJudged(R);
	if (!TestTrue(FString::Printf(TEXT("A plain near miss first (%f, set up)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 4.f, 0.01f))) { return false; }
	Frames(R, 6);
	DodgeByRoll(R);
	TestEqual(TEXT("A perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestEqual(TEXT("A near miss is not a chain step: the dodge is the first link"), R.S->GetChainCount(), 1);
	TestTrue(FString::Printf(TEXT("a plain 20 for it, no multiplier (%f)"), R.S->GetLastEventCharge()), FMath::IsNearlyEqual(R.S->GetLastEventCharge(), 20.f, 0.01f));
	TestTrue(FString::Printf(TEXT("24 in all (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 24.f, 0.01f));
	return true;
}

R3_TEST(FPdChainBeforeNearMiss, "Test.PerfectDodge.Chain.ANearMissAfterADodgeIsNeutralAndKeepsTheChainAtOne")
bool FPdChainBeforeNearMiss::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge first (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	Frames(R, 60);   // the roll and its grace are long over; the time dilation is on, so this is a short game time and the chain window is open
	PlaceBeside(R, 100.f);
	TickUntilJudged(R, 60);
	TestEqual(TEXT("Still one perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(TEXT("The second event is a plain near miss"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
	TestEqual(TEXT("It is not a chain step: the chain is still one dodge"), R.S->GetChainCount(), 1);
	TestTrue(FString::Printf(TEXT("a plain 4 for it (%f)"), R.S->GetLastEventCharge()), FMath::IsNearlyEqual(R.S->GetLastEventCharge(), 4.f, 0.01f));
	TestTrue(FString::Printf(TEXT("24 in all (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 24.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- reward: speed burst

R3_TEST(FPdBurst, "Test.PerfectDodge.Burst.SpeedIsAtLeastBoostSpeedForOneSecondOfGameTimeWithNoDrainThenFalls")
bool FPdBurst::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetDebugInput(FlightTest::MakeInput());
	const float Boost = R.P->BoostSpeed;
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	Frames(R, 2);
	TestTrue(TEXT("The burst is on"), R.S->IsPerfectDodgeBurstActive());
	TestTrue(FString::Printf(TEXT("Speed is at boost speed at once (%f; a frame of braking decay is tolerated)"), R.P->GetFlightModel().GetSpeed()), R.P->GetFlightModel().GetSpeed() >= Boost * 0.99f);
	const float Meter0 = R.P->GetBoostFraction();
	const float Game0 = R.W.World->GetTimeSeconds();
	float MinSpeed = 1.0e9f, GameNow = 0.f;
	int32 RealFrames = 0;
	while (GameNow < 0.9f && RealFrames < 6 * 60)   // 0.9 s of GAME time: with bullet time on, this takes more than 1 s of real time
	{
		R.W.Tick(Frame);
		++RealFrames;
		GameNow = R.W.World->GetTimeSeconds() - Game0;
		MinSpeed = FMath::Min(MinSpeed, R.P->GetFlightModel().GetSpeed());
	}
	TestTrue(FString::Printf(TEXT("It held boost speed for the first 0.9 s of game time (min %f)"), MinSpeed), MinSpeed >= Boost * 0.99f);
	TestTrue(FString::Printf(TEXT("and the burst spent no boost (%f -> %f)"), Meter0, R.P->GetBoostFraction()), R.P->GetBoostFraction() >= Meter0 - 0.003f);
	while (GameNow < 1.9f && RealFrames < 8 * 60)
	{
		R.W.Tick(Frame);
		++RealFrames;
		GameNow = R.W.World->GetTimeSeconds() - Game0;
	}
	TestFalse(TEXT("The burst is over 1.9 s of game time later"), R.S->IsPerfectDodgeBurstActive());
	TestTrue(FString::Printf(TEXT("and the speed came back down (%f)"), R.P->GetFlightModel().GetSpeed()), R.P->GetFlightModel().GetSpeed() < Boost - 1000.f);
	return true;
}

R3_TEST(FPdBurstTunable, "Test.PerfectDodge.Burst.TheBurstLengthIsATunable")
bool FPdBurstTunable::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->bSlowMoEnabled = false;   // plain game time, so 1 s of game time is 1 s of real time
	R.S->PerfectDodgeSpeedSec = 0.3f;
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	R.W.Tick(1.f);
	TestTrue(FString::Printf(TEXT("A 0.3 s burst is long over after 1 s (speed %f)"), R.P->GetFlightModel().GetSpeed()), R.P->GetFlightModel().GetSpeed() < R.P->BoostSpeed - 500.f);
	return true;
}

// ---------------------------------------------------------------- reward: bullet time

R3_TEST(FPdBulletTime, "Test.PerfectDodge.SlowMo.TimeDilationIsPointThreeForPointSixSecondsOfRealTimeEasingBackOverTheLastPointOneFive")
bool FPdBulletTime::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestEqual(TEXT("Normal time before"), Dilation(R.W.World), 1.f);
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	// t counts REAL seconds from the frame the dodge registered: every World tick below is 1/60 s of real time.
	TArray<float> D;
	const float Game0 = R.W.World->GetTimeSeconds();
	float GameAt400 = 0.f, GameAt100 = 0.f;
	for (int32 k = 1; k <= 60; ++k)
	{
		R.W.Tick(Frame);
		D.Add(Dilation(R.W.World));
		if (k == 6) { GameAt100 = R.W.World->GetTimeSeconds() - Game0; }
		if (k == 24) { GameAt400 = R.W.World->GetTimeSeconds() - Game0; }
	}
	auto At = [&D](float T) { return D[FMath::Clamp(FMath::RoundToInt(T * 60.f) - 1, 0, D.Num() - 1)]; };
	bool bFlat = true;
	for (float T = 0.1f; T <= 0.4f; T += Frame) { bFlat = bFlat && FMath::IsNearlyEqual(At(T), 0.3f, 0.015f); }
	TestTrue(FString::Printf(TEXT("0.3 from 0.1 s to 0.4 s of real time (%f %f %f)"), At(0.1f), At(0.25f), At(0.4f)), bFlat);
	bool bRising = true;
	for (float T = 0.46f; T <= 0.6f; T += Frame) { bRising = bRising && At(T + Frame) >= At(T) - 0.002f && At(T) >= 0.3f - 0.015f && At(T) <= 1.001f; }
	TestTrue(FString::Printf(TEXT("easing back up over the last 0.15 s without a dip or an overshoot (%f %f %f)"), At(0.46f), At(0.53f), At(0.6f)), bRising);
	TestTrue(FString::Printf(TEXT("part of the way back by 0.55 s (%f)"), At(0.55f)), At(0.55f) > 0.35f && At(0.55f) < 0.99f);
	bool bBack = true;
	for (float T = 0.67f; T <= 1.0f; T += Frame) { bBack = bBack && FMath::IsNearlyEqual(At(T), 1.f, 0.001f); }
	TestTrue(FString::Printf(TEXT("and exactly 1.0 from 0.67 s on (%f %f)"), At(0.67f), At(1.0f)), bBack);
	TestTrue(FString::Printf(TEXT("Game time ran slow: %f s of game time in the 0.1 s to 0.4 s real window (0.3 x 0.3 = 0.09)"), GameAt400 - GameAt100), FMath::IsNearlyEqual(GameAt400 - GameAt100, 0.09f, 0.02f));
	TestTrue(TEXT("The global dilation is the world's own (WorldSettings)"), FMath::IsNearlyEqual(R.W.World->GetWorldSettings()->TimeDilation, 1.f, 0.001f));
	return true;
}

R3_TEST(FPdBulletTimeTunables, "Test.PerfectDodge.SlowMo.ScaleAndLengthAreTunables")
bool FPdBulletTimeTunables::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.S->SlowMoScale = 0.5f;
	R.S->SlowMoSec = 1.2f;
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	R.W.Tick(0.5f);
	TestTrue(FString::Printf(TEXT("0.5 at 0.5 s (%f)"), Dilation(R.W.World)), FMath::IsNearlyEqual(Dilation(R.W.World), 0.5f, 0.02f));
	R.W.Tick(0.4f);
	TestTrue(FString::Printf(TEXT("still slow at 0.9 s of a 1.2 s bullet time (%f)"), Dilation(R.W.World)), Dilation(R.W.World) < 0.9f);
	R.W.Tick(0.5f);
	TestTrue(FString::Printf(TEXT("back to 1.0 by 1.4 s (%f)"), Dilation(R.W.World)), FMath::IsNearlyEqual(Dilation(R.W.World), 1.f, 0.001f));
	return true;
}

R3_TEST(FPdGameTimers, "Test.PerfectDodge.SlowMo.GameTimersRunSlowedExtraCrispyAndTheShipSlowDownToo")
bool FPdGameTimers::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	R.W.Tick(Frame * 3.f);
	R.P->NotifyPepperoniRingHit();   // a 1.5 s Extra Crispy hold (game time)
	const float Hold0 = R.P->GetFlightModel().GetExtraCrispyTimeRemaining();
	const float X0 = static_cast<float>(R.P->GetActorLocation().X);
	R.W.Tick(0.3f);   // 0.3 s of real time at 0.3 time dilation
	const float HoldUsed = Hold0 - R.P->GetFlightModel().GetExtraCrispyTimeRemaining();
	const float Flown = static_cast<float>(R.P->GetActorLocation().X) - X0;
	TestTrue(FString::Printf(TEXT("The Extra Crispy hold ran in game time: %f s of it used in 0.3 s of real time (about 0.09)"), HoldUsed), HoldUsed > 0.05f && HoldUsed < 0.15f);
	TestTrue(FString::Printf(TEXT("and the ship covered a third of the ground (%f cm; at boost speed 0.3 s would be %f)"), Flown, R.P->BoostSpeed * 0.3f), Flown > 0.f && Flown < R.P->BoostSpeed * 0.3f * 0.5f);
	return true;
}

R3_TEST(FPdSlowMoOff, "Test.PerfectDodge.SlowMo.WithBulletTimeOffTheRewardStillAppliesButTimeStaysAtOne")
bool FPdSlowMoOff::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->bSlowMoEnabled = false;
	DodgeByRoll(R);
	TestEqual(TEXT("A perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(FString::Printf(TEXT("+20 style (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
	Frames(R, 2);
	TestTrue(TEXT("the speed burst (set up)"), R.S->IsPerfectDodgeBurstActive() && R.P->GetFlightModel().GetSpeed() >= R.P->BoostSpeed * 0.99f);
	float MinD = 2.f, MaxD = 0.f;
	for (int32 i = 0; i < 90; ++i) { R.W.Tick(Frame); MinD = FMath::Min(MinD, Dilation(R.W.World)); MaxD = FMath::Max(MaxD, Dilation(R.W.World)); }
	TestTrue(FString::Printf(TEXT("Time never left 1.0 (%f to %f)"), MinD, MaxD), FMath::IsNearlyEqual(MinD, 1.f, 0.0001f) && FMath::IsNearlyEqual(MaxD, 1.f, 0.0001f));
	return true;
}

// ---------------------------------------------------------------- cooldown

R3_TEST(FPdCooldown, "Test.PerfectDodge.Cooldown.TwoSecondsOfRealTimeBetweenPerfectDodges")
bool FPdCooldown::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	// First one.
	DodgeByThrust(R, false);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	TestTrue(FString::Printf(TEXT("The cooldown is about 2 s right after (%f)"), R.S->GetPerfectDodgeCooldownLeftSec()), R.S->GetPerfectDodgeCooldownLeftSec() > 1.8f && R.S->GetPerfectDodgeCooldownLeftSec() <= 2.001f);
	// About 0.9 s of real time later: a second qualifying dodge is refused.
	Frames(R, 50);
	TestTrue(FString::Printf(TEXT("Real time ran down the cooldown, not game time (%f left after 0.9 s)"), R.S->GetPerfectDodgeCooldownLeftSec()), R.S->GetPerfectDodgeCooldownLeftSec() > 0.95f && R.S->GetPerfectDodgeCooldownLeftSec() < 1.25f);
	const float Style1 = R.S->GetStyleEarned();
	DodgeByThrust(R, true);
	TestEqual(TEXT("Inside the cooldown: no second perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(TEXT("whatever else it was (nothing, a near miss), it is not a perfect dodge event"), R.S->GetLastEvent() != EStyleEvent::PerfectDodge || R.S->GetStyleEarned() == Style1);
	TestTrue(FString::Printf(TEXT("and it earned no 20 (%f -> %f)"), Style1, R.S->GetStyleEarned()), R.S->GetStyleEarned() - Style1 < 19.f);
	TestEqual(TEXT("and no new bullet time"), Dilation(R.W.World), 1.f);
	// 3 s of real time after the first: ready again.
	R.W.Tick(1.3f);
	TestEqual(TEXT("The cooldown is over"), R.S->GetPerfectDodgeCooldownLeftSec(), 0.f);
	DodgeByThrust(R, false);
	TestEqual(TEXT("After 2 s of real time a second perfect dodge works"), R.S->GetPerfectDodgeCount(), 2);
	R.W.Tick(Frame * 8.f);
	TestTrue(FString::Printf(TEXT("with its own bullet time (%f)"), Dilation(R.W.World)), Dilation(R.W.World) < 0.5f);
	return true;
}

R3_TEST(FPdCooldownTunable, "Test.PerfectDodge.Cooldown.TheCooldownIsATunable")
bool FPdCooldownTunable::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.S->PerfectDodgeCooldownSec = 0.5f;
	R.P->bSlowMoEnabled = false;
	DodgeByThrust(R, false);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	Frames(R, 60);
	DodgeByThrust(R, true);
	TestEqual(TEXT("With a 0.5 s cooldown the next one 1 s later counts"), R.S->GetPerfectDodgeCount(), 2);
	return true;
}

// ---------------------------------------------------------------- HUD

R3_TEST(FPdHud, "Test.PerfectDodge.Hud.ThePopShowsPerfectDodgeForAboutASecond")
bool FPdHud::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("No pop before"), Hud->GetHudData().PerfectDodgeText.IsEmpty());
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	R.W.Tick(1.0f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The pop is UI_HUD_PERFECT_DODGE"), Hud->GetHudData().PerfectDodgeText, UiText(TEXT("UI_HUD_PERFECT_DODGE")));
	TestTrue(TEXT("The row exists (not the raw id)"), HasRow(Hud->GetHudData().PerfectDodgeText, TEXT("UI_HUD_PERFECT_DODGE")));
	R.W.Tick(6.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Gone 7 s later"), Hud->GetHudData().PerfectDodgeText.IsEmpty());
	return true;
}

R3_TEST(FPdStrings, "Test.PerfectDodge.Hud.TheRound3StringsExistAndTheHudSourceUsesTheHudOnes")
bool FPdStrings::RunTest(const FString&)
{
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_PERFECT_DODGE"), TEXT("UI_HUD_NO_BOOST"), TEXT("UI_HUD_BEAM_TIME_ROLL"), TEXT("UI_CTRL_THRUST_UP"), TEXT("UI_CTRL_THRUST_DOWN"), TEXT("UI_OPT_SLOWMO") })
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(","), ESearchCase::CaseSensitive));
	}
	FString Hud;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/CrustBucketHUD.cpp")));
	if (!TestTrue(TEXT("HUD source loads"), FFileHelper::LoadFileToString(Hud, *Path))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_PERFECT_DODGE"), TEXT("UI_HUD_NO_BOOST"), TEXT("UI_HUD_BEAM_TIME_ROLL") })
	{
		TestTrue(FString::Printf(TEXT("HUD source uses %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}

// ---------------------------------------------------------------- restart

R3_TEST(FPdRestart, "Test.PerfectDodge.Restart.RestartRunClearsTheCooldownTheBurstTheCountAndTimeDilation")
bool FPdRestart::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	DodgeByRoll(R);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	Frames(R, 10);
	if (!TestTrue(FString::Printf(TEXT("In bullet time (set up, %f)"), Dilation(R.W.World)), Dilation(R.W.World) < 0.5f)) { return false; }
	TestTrue(TEXT("Cooldown and burst running (set up)"), R.S->GetPerfectDodgeCooldownLeftSec() > 1.f && R.S->IsPerfectDodgeBurstActive());
	R.T->RestartRun();
	TestTrue(FString::Printf(TEXT("Time is back to 1.0 at once (%f)"), Dilation(R.W.World)), FMath::IsNearlyEqual(Dilation(R.W.World), 1.f, 0.0001f));
	TestEqual(TEXT("No cooldown"), R.S->GetPerfectDodgeCooldownLeftSec(), 0.f);
	TestFalse(TEXT("No burst"), R.S->IsPerfectDodgeBurstActive());
	TestEqual(TEXT("The count is back to 0"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("The timer says never"), R.S->GetSecondsSincePerfectDodge() > 1.0e5f);
	TestEqual(TEXT("The style meter is 0"), R.S->GetStyle(), 0.f);
	R.W.Tick(1.f);
	TestTrue(TEXT("and time stays at 1.0"), FMath::IsNearlyEqual(Dilation(R.W.World), 1.f, 0.0001f));
	// The new run can dodge at once: no cooldown carried over.
	R.P->SetDebugInput(FlightTest::MakeInput());
	DodgeByRoll(R);
	TestEqual(TEXT("A perfect dodge in the new run, straight away"), R.S->GetPerfectDodgeCount(), 1);
	R.W.Tick(Frame * 8.f);
	TestTrue(TEXT("with its bullet time"), Dilation(R.W.World) < 0.5f);
	return true;
}

R3_TEST(FPdRestartThrust, "Test.Thrust.Restart.RestartRunClearsTheThrustStateAndTheHeldThrusterInput")
bool FPdRestartThrust::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.P->SetDebugInput(ThrDir(bDown));
		Frames(R, 30);
		if (!TestTrue(FString::Printf(TEXT("Thrusting (set up, %f)"), R.P->GetFlightModel().GetThrustSpeed()), FMath::Abs(R.P->GetFlightModel().GetThrustSpeed()) > 3000.f)) { return false; }
		R.T->RestartRun();
		TestEqual(TEXT("Thrust speed is 0 after the restart"), R.P->GetFlightModel().GetThrustSpeed(), 0.f);
		TestEqual(TEXT("The boost meter is full again"), R.P->GetBoostFraction(), 1.f);
		// The stick is still held (the debug input is the player's hand): it pitches the ship as usual, but with the button cleared by the restart it must not thrust again.
		float MaxThrust = 0.f;
		for (int32 i = 0; i < 60; ++i) { R.W.Tick(Frame); MaxThrust = FMath::Max(MaxThrust, FMath::Abs(R.P->GetFlightModel().GetThrustSpeed())); }
		TestTrue(FString::Printf(TEXT("%s: the held button was cleared by the restart, the ship does not thrust again (max thrust %f)"), bDown ? TEXT("Down") : TEXT("Up"), MaxThrust), MaxThrust < 0.5f);
		TestFalse(TEXT("and no roll came out of it"), R.P->GetFlightModel().IsBarrelRolling());
	}
	return true;
}
