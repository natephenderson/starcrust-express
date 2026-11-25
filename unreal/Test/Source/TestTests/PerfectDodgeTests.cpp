// T-078 (code task T-079): PERFECT DODGE (spec work/T-069/m2_round3_spec.md section 6). A barrel roll or a held thruster (or within 0.2 s after either) that passes a live object with a SURFACE gap
// of 150 cm or less, without touching it, is a Perfect Dodge: +40 style as a chain event (replacing the near miss / roll gap charge), a speed burst (boost speed for 1 s of game time, no drain),
// bullet time (global time dilation 0.3 for 0.6 s of REAL time, easing back over the last 0.15 s), a 2 s real-time cooldown, a HUD pop. bSlowMoEnabled off: the reward without the slow motion.
// API and rules: Round3Helpers.h. Time dilation is reset in teardown (R3::FDilationGuard) so a failing test cannot leave later tests slowed.
//
// How a pass is built (deterministic, no dry run): a static object is spawned 300 cm ahead of the ship on the centre lane and the ship is stepped sideways onto the object's plane so the
// surface gap is exactly GapCm, then the ship flies past it in 2 to 6 frames. The roll, thrust or nothing is already running when the pass starts. The measured gap on the frames of the pass is the
// planned one plus a few tens of cm (the ship moves while it passes), so the tests keep clear of the 150 cm edge by about 30 cm (30 / 60 cm in, 190 / 220 cm out).

#include "StyleTestHelpers.h"
#include "Round3Helpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace StyleTest;
using namespace R3;

namespace PD
{
	/** The thruster pressed with the stick right on one frame, then let go: the roll starts on the next tick. */
	inline bool RollNow(FStyleRig& R)
	{
		FShipInput In = FlightTest::MakeInput();
		In.Steer = FVector2D(1.0, 0.0);
		In.bThruster = true;
		R.P->SetDebugInput(In);
		R.W.Tick(Frame);
		In.bThruster = false;
		In.Steer = FVector2D::ZeroVector;
		R.P->SetDebugInput(In);
		return R.P->GetFlightModel().IsBarrelRolling();
	}

	inline void Frames(FStyleRig& R, int32 N) { for (int32 i = 0; i < N; ++i) { R.W.Tick(Frame); } }

	/** An object 300 cm ahead, the ship stepped sideways onto its plane so the SURFACE gap is GapCm. Static, centre lane. */
	inline ATrafficObject* PlaceBeside(FStyleRig& R, float GapCm, ETrafficType Type = ETrafficType::SmallDebris, float AheadCm = 300.f)
	{
		ATrafficObject* O = R.Obj(Type, AheadCm);
		if (!O) { return nullptr; }
		FVector L = R.P->GetActorLocation();
		L.Y = O->GetActorLocation().Y + R.OffsetForGap(O, GapCm);
		L.Z = O->GetActorLocation().Z;
		R.P->SetActorLocation(L);
		return O;
	}

	/** Ticks until the pass was judged (any style event) or Max frames pass. Returns the frames it took (Max if nothing happened). */
	inline int32 TickUntilJudged(FStyleRig& R, int32 Max = 40)
	{
		const float Style0 = R.S->GetStyleEarned();
		const int32 Count0 = R.S->GetPerfectDodgeCount();
		for (int32 i = 1; i <= Max; ++i)
		{
			R.W.Tick(Frame);
			if (R.S->GetPerfectDodgeCount() != Count0 || R.S->GetStyleEarned() != Style0) { return i; }
		}
		return Max;
	}

	/** Roll right, fly NFrames, then pass an object at GapCm. NFrames 33 = the roll is nearly done (slow slide), still spinning; 40 = ended 0.07 s ago; 56 = ended 0.33 s ago. */
	inline void RollThenPass(FStyleRig& R, int32 NFrames, float GapCm, ETrafficType Type = ETrafficType::SmallDebris)
	{
		RollNow(R);
		Frames(R, NFrames - 1);
		PlaceBeside(R, GapCm, Type);
		TickUntilJudged(R);
	}

	/** Thrust held for HoldFrames (up or down), released, NAfter frames, then a pass at GapCm. Leaves the input released. */
	inline void ThrustThenPass(FStyleRig& R, bool bDown, int32 HoldFrames, int32 NAfter, float GapCm)
	{
		R.P->SetDebugInput(Thr(!bDown, bDown));
		Frames(R, HoldFrames);
		R.P->SetDebugInput(FlightTest::MakeInput());
		Frames(R, NAfter);
		PlaceBeside(R, GapCm);
		TickUntilJudged(R);
	}

	/** Thrust held through the pass itself. */
	inline void ThrustHeldPass(FStyleRig& R, bool bDown, int32 HoldFrames, float GapCm)
	{
		R.P->SetDebugInput(Thr(!bDown, bDown));
		Frames(R, HoldFrames);
		PlaceBeside(R, GapCm);
		TickUntilJudged(R);
		R.P->SetDebugInput(FlightTest::MakeInput());
	}
}
using namespace PD;

// ---------------------------------------------------------------- defaults

R3_TEST(FPdDefaults, "Test.PerfectDodge.Defaults.TheSpecNumbersAreTheTunableDefaults")
bool FPdDefaults::RunTest(const FString&)
{
	const UStyleDriveComponent* C = GetDefault<UStyleDriveComponent>();
	TestEqual(TEXT("Perfect dodge gap 150 cm"), C->PerfectDodgeGapCm, 150.f);
	TestEqual(TEXT("+40 style"), C->PerfectDodgeCharge, 40.f);
	TestEqual(TEXT("0.2 s grace after a roll or thrust"), C->PerfectDodgeGraceSec, 0.2f);
	TestEqual(TEXT("1.0 s speed burst"), C->PerfectDodgeSpeedSec, 1.f);
	TestEqual(TEXT("Time dilation 0.3"), C->SlowMoScale, 0.3f);
	TestEqual(TEXT("for 0.6 s of real time"), C->SlowMoSec, 0.6f);
	TestEqual(TEXT("easing back over the last 0.15 s"), C->SlowMoEaseSec, 0.15f);
	TestEqual(TEXT("2 s cooldown"), C->PerfectDodgeCooldownSec, 2.f);
	TestEqual(TEXT("The near miss stays at 300 cm"), C->NearMissDistanceCm, 300.f);
	TestEqual(TEXT("A near miss is still +10"), C->NearMissCharge, 10.f);
	TestEqual(TEXT("A roll gap is still +20"), C->RollGapCharge, 20.f);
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

// ---------------------------------------------------------------- the trigger

R3_TEST(FPdRoll, "Test.PerfectDodge.Trigger.ABarrelRollPastAnObjectWithin150cmIsAPerfectDodgeWorthExactlyForty")
bool FPdRoll::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	RollThenPass(R, 33, 30.f);
	TestEqual(TEXT("One perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(FString::Printf(TEXT("+40 style, replacing the roll gap +20 (not 60, not 50) (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 40.f, 0.01f));
	TestTrue(TEXT("The event is a PerfectDodge"), R.S->GetLastEvent() == EStyleEvent::PerfectDodge);
	TestTrue(FString::Printf(TEXT("worth 40 (%f)"), R.S->GetLastEventCharge()), FMath::IsNearlyEqual(R.S->GetLastEventCharge(), 40.f, 0.01f));
	TestEqual(TEXT("A chain of one"), R.S->GetLastChainLength(), 1);
	TestEqual(TEXT("No contact: the hull is untouched"), R.P->GetHull(), R.P->GetMaxHull());
	TestTrue(TEXT("The timer was reset"), R.S->GetSecondsSincePerfectDodge() < 0.2f);
	return true;
}

R3_TEST(FPdThrustUpAndDown, "Test.PerfectDodge.Trigger.AHeldThrusterUpOrDownPastAnObjectWithin150cmIsAPerfectDodge")
bool FPdThrustUpAndDown::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ThrustHeldPass(R, bDown, 20, 60.f);
		TestEqual(FString::Printf(TEXT("%s: one perfect dodge"), bDown ? TEXT("Down") : TEXT("Up")), R.S->GetPerfectDodgeCount(), 1);
		TestTrue(FString::Printf(TEXT("%s: +40 style (%f)"), bDown ? TEXT("Down") : TEXT("Up"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 40.f, 0.01f));
		TestTrue(TEXT("The event is a PerfectDodge"), R.S->GetLastEvent() == EStyleEvent::PerfectDodge);
	}
	return true;
}

R3_TEST(FPdGraceRoll, "Test.PerfectDodge.Trigger.ARollThatEndedJustNowStillCountsButOneThatEndedLongAgoDoesNot")
bool FPdGraceRoll::RunTest(const FString&)
{
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		RollThenPass(R, 40, 30.f);   // the 0.6 s roll ended about 0.07 s before the pass
		TestFalse(TEXT("The roll is over at the pass (set up)"), R.P->GetFlightModel().IsBarrelRolling());
		TestEqual(TEXT("Within 0.2 s after the roll: a perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	}
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		RollThenPass(R, 56, 30.f);   // ended about 0.33 s before
		TestEqual(TEXT("0.33 s after the roll: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
		TestTrue(FString::Printf(TEXT("a plain near miss, +10 (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
		TestEqual(TEXT("No bullet time"), Dilation(R.W.World), 1.f);
	}
	return true;
}

R3_TEST(FPdGraceThrust, "Test.PerfectDodge.Trigger.AThrusterThatWasLetGoJustNowStillCountsButOneLetGoLongAgoDoesNot")
bool FPdGraceThrust::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		{
			FStyleRig R;
			FDilationGuard Guard(R.W.World);
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			ThrustThenPass(R, bDown, 20, 5, 60.f);   // let go about 0.1 s before the pass
			TestEqual(FString::Printf(TEXT("%s let go 0.1 s ago: a perfect dodge"), bDown ? TEXT("Down") : TEXT("Up")), R.S->GetPerfectDodgeCount(), 1);
		}
		{
			FStyleRig R;
			FDilationGuard Guard(R.W.World);
			if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
			ThrustThenPass(R, bDown, 20, 20, 60.f);   // let go about 0.37 s before the pass
			TestEqual(FString::Printf(TEXT("%s let go 0.37 s ago: no perfect dodge"), bDown ? TEXT("Down") : TEXT("Up")), R.S->GetPerfectDodgeCount(), 0);
			TestTrue(FString::Printf(TEXT("a plain near miss, +10 (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
		}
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
	TestTrue(FString::Printf(TEXT("+10, the old near miss (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
	TestTrue(TEXT("a NearMiss event"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
	R.W.Tick(1.f);
	TestEqual(TEXT("No bullet time"), Dilation(R.W.World), 1.f);
	TestFalse(TEXT("No burst"), R.S->IsPerfectDodgeBurstActive());
	return true;
}

R3_TEST(FPdOverTheGap, "Test.PerfectDodge.Trigger.AGapOver150cmIsTheOldRuleEvenWithARollOrThrust")
bool FPdOverTheGap::RunTest(const FString&)
{
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		RollThenPass(R, 33, 220.f);
		TestEqual(TEXT("Roll, 220 cm: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
		TestTrue(FString::Printf(TEXT("the old roll gap charge, +20 (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 20.f, 0.01f));
		TestTrue(TEXT("a RollGap event"), R.S->GetLastEvent() == EStyleEvent::RollGap);
		TestEqual(TEXT("No bullet time"), Dilation(R.W.World), 1.f);
	}
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ThrustHeldPass(R, false, 20, 220.f);
		TestEqual(TEXT("Thrust, 220 cm: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
		TestTrue(FString::Printf(TEXT("the plain near miss, +10 (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
	}
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		RollThenPass(R, 33, 330.f);
		TestEqual(TEXT("Roll, 330 cm: not even a near miss"), R.S->GetStyle(), 0.f);
	}
	return true;
}

R3_TEST(FPdEdge, "Test.PerfectDodge.Trigger.TheEdgeIsOneHundredAndFiftyCentimetresOfSurfaceGap")
bool FPdEdge::RunTest(const FString&)
{
	for (const TPair<float, int32> Case : { TPair<float, int32>(120.f, 1), TPair<float, int32>(190.f, 0) })
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ThrustHeldPass(R, false, 20, Case.Key);
		TestEqual(FString::Printf(TEXT("Gap %.0f cm: %d perfect dodges"), Case.Key, Case.Value), R.S->GetPerfectDodgeCount(), Case.Value);
	}
	return true;
}

R3_TEST(FPdGapIsTunable, "Test.PerfectDodge.Trigger.TheGapIsATunable")
bool FPdGapIsTunable::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.S->PerfectDodgeGapCm = 260.f;
	ThrustHeldPass(R, false, 20, 190.f);
	TestEqual(TEXT("A 190 cm pass is a perfect dodge with a 260 cm gap"), R.S->GetPerfectDodgeCount(), 1);
	return true;
}

R3_TEST(FPdTouching, "Test.PerfectDodge.Trigger.TouchingTheObjectIsNotADodgeEvenInARoll")
bool FPdTouching::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	RollThenPass(R, 33, -80.f);   // overlapping: a collision
	R.W.Tick(0.5f);
	TestTrue(FString::Printf(TEXT("It was a hit (hull %f of %f)"), R.P->GetHull(), R.P->GetMaxHull()), R.P->GetHull() < R.P->GetMaxHull());
	TestEqual(TEXT("No perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestEqual(TEXT("and no style"), R.S->GetStyle(), 0.f);
	return true;
}

R3_TEST(FPdDestroyedObject, "Test.PerfectDodge.Trigger.ADestroyedObjectIsNotADodge")
bool FPdDestroyedObject::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.P->SetDebugInput(Thr(true));
	Frames(R, 20);
	ATrafficObject* O = PlaceBeside(R, 60.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	for (int32 i = 0; i < 8 && !O->IsDestroyed(); ++i) { O->ApplyLaserHit(); }   // shot down before the ship passes it
	if (!TestTrue(TEXT("Destroyed (set up)"), O->IsDestroyed())) { return false; }
	TickUntilJudged(R, 20);
	R.P->SetDebugInput(FlightTest::MakeInput());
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
	R.P->SetDebugInput(Thr(true));
	Frames(R, 20);
	ATrafficObject* O = PlaceBeside(R, 60.f, ETrafficType::LargeAsteroid, 300.f);   // a 15 m object: the ship stays inside 3 m of it for several frames
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	R.W.Tick(0.6f);
	R.P->SetDebugInput(FlightTest::MakeInput());
	TestEqual(TEXT("One perfect dodge, not one per frame"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(FString::Printf(TEXT("+40 once (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 40.f, 0.01f));
	return true;
}

// ---------------------------------------------------------------- chain

R3_TEST(FPdChainAfterNearMiss, "Test.PerfectDodge.Chain.ADodgeAfterANearMissIsTheSecondLinkFortyPlusFive")
bool FPdChainAfterNearMiss::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	PlaceBeside(R, 100.f);   // a plain near miss, +10 (no roll or thrust)
	TickUntilJudged(R);
	if (!TestTrue(FString::Printf(TEXT("A plain near miss first (%f, set up)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f))) { return false; }
	Frames(R, 6);
	RollThenPass(R, 33, 30.f);   // 0.7 s later: well inside the 2 s chain window
	TestEqual(TEXT("A perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestEqual(TEXT("The second link of the chain"), R.S->GetLastChainLength(), 2);
	TestTrue(FString::Printf(TEXT("40 + 5 = 45 for it (%f)"), R.S->GetLastEventCharge()), FMath::IsNearlyEqual(R.S->GetLastEventCharge(), 45.f, 0.01f));
	TestTrue(FString::Printf(TEXT("55 in all (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 55.f, 0.01f));
	return true;
}

R3_TEST(FPdChainBeforeNearMiss, "Test.PerfectDodge.Chain.ANearMissAfterADodgeIsTheSecondLinkTenPlusFive")
bool FPdChainBeforeNearMiss::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	RollThenPass(R, 33, 30.f);
	if (!TestEqual(TEXT("A perfect dodge first (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	Frames(R, 60);   // the roll and its grace are long over; the time dilation is on, so this is a short game time and the chain window is open
	PlaceBeside(R, 100.f);
	TickUntilJudged(R, 60);
	TestEqual(TEXT("Still one perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(TEXT("The second event is a plain near miss"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
	TestEqual(TEXT("The second link"), R.S->GetLastChainLength(), 2);
	TestTrue(FString::Printf(TEXT("10 + 5 for it (%f)"), R.S->GetLastEventCharge()), FMath::IsNearlyEqual(R.S->GetLastEventCharge(), 15.f, 0.01f));
	TestTrue(FString::Printf(TEXT("55 in all (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 55.f, 0.01f));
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
	TestEqual(TEXT("A perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(FString::Printf(TEXT("+40 style (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 40.f, 0.01f));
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
	ThrustHeldPass(R, false, 15, 60.f);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	TestTrue(FString::Printf(TEXT("The cooldown is about 2 s right after (%f)"), R.S->GetPerfectDodgeCooldownLeftSec()), R.S->GetPerfectDodgeCooldownLeftSec() > 1.8f && R.S->GetPerfectDodgeCooldownLeftSec() <= 2.001f);
	// About 1.3 s of real time later: a second qualifying pass is refused.
	Frames(R, 50);
	TestTrue(FString::Printf(TEXT("Real time ran down the cooldown, not game time (%f left after 0.9 s)"), R.S->GetPerfectDodgeCooldownLeftSec()), R.S->GetPerfectDodgeCooldownLeftSec() > 0.95f && R.S->GetPerfectDodgeCooldownLeftSec() < 1.25f);
	ThrustHeldPass(R, true, 12, 60.f);
	TestEqual(TEXT("Inside the cooldown: no second perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestTrue(TEXT("it is a plain near miss"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
	TestEqual(TEXT("and no new bullet time"), Dilation(R.W.World), 1.f);
	// 3 s of real time after the first: ready again.
	R.W.Tick(1.3f);
	TestEqual(TEXT("The cooldown is over"), R.S->GetPerfectDodgeCooldownLeftSec(), 0.f);
	ThrustHeldPass(R, false, 12, 60.f);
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
	ThrustHeldPass(R, false, 15, 60.f);
	if (!TestEqual(TEXT("A perfect dodge (set up)"), R.S->GetPerfectDodgeCount(), 1)) { return false; }
	Frames(R, 60);
	ThrustHeldPass(R, true, 12, 60.f);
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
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
	RollThenPass(R, 33, 30.f);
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
		R.P->SetDebugInput(Thr(!bDown, bDown));
		Frames(R, 30);
		if (!TestTrue(FString::Printf(TEXT("Thrusting (set up, %f)"), R.P->GetFlightModel().GetThrustSpeed()), FMath::Abs(R.P->GetFlightModel().GetThrustSpeed()) > 3000.f)) { return false; }
		R.T->RestartRun();
		TestEqual(TEXT("Thrust speed is 0 after the restart"), R.P->GetFlightModel().GetThrustSpeed(), 0.f);
		TestEqual(TEXT("The boost meter is full again"), R.P->GetBoostFraction(), 1.f);
		const float Z0 = static_cast<float>(R.P->GetActorLocation().Z);
		R.W.Tick(1.f);
		TestTrue(FString::Printf(TEXT("%s: the held button was cleared by the restart, the ship does not carry on climbing or diving (%f cm)"), bDown ? TEXT("Down") : TEXT("Up"), R.P->GetActorLocation().Z - Z0), FMath::Abs(static_cast<float>(R.P->GetActorLocation().Z) - Z0) < 5.f);
		TestFalse(TEXT("and no evade window or roll came out of it"), R.P->IsEvading());
	}
	return true;
}
