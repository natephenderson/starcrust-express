// T-081 (code task T-082): BARREL ROLL SLIDE (M2 round 4, spec work/T-069/m2_round4_spec.md section 1). Nate: "lower the distance to about 2500 cm, and let some of the slide carry into the main velocity...
// change the direction of the slide to be slightly ahead of the right/left vector depending on the side". 2500 cm over the roll, along the side vector rotated 20 degrees toward the nose (so both
// sides gain about 855 cm forward), a profile that eases in and holds, and 35 percent of the peak slide speed carried into the main velocity that then decays with the velocity lag (0.3 s).
// Cost (10 percent), cooldown (0.6 s), hitbox (0.7) and spin are unchanged (their tests are the old ones). API and the rules QA defined: Round4Helpers.h.
// Measured against a control model that gets the same stick and no button, so only the maneuver shows in the difference.

#include "Round4Helpers.h"
#include "StyleTestHelpers.h"

using namespace FlightTest;
using namespace R4;

namespace RollSlide
{
	constexpr float Distance = 2500.f;
	inline float AngleOf(const FSlideTrace& T) { return FMath::RadiansToDegrees(FMath::Atan2(T.DispFwd, T.DispRight)); }
}
using namespace RollSlide;

R3_TEST(FSlideDefaults, "Test.RollSlide.Defaults.TheSpecNumbersAreTheTunableDefaultsAndTheOldRollRulesAreKept")
bool FSlideDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("Distance 2500 cm (was 3000)"), M.BarrelRollDistance, 2500.f);
	TestEqual(TEXT("Forward angle 20 degrees"), M.BarrelRollForwardAngleDeg, 20.f);
	TestEqual(TEXT("Carry 35 percent"), M.RollCarryFraction, 0.35f);
	TestEqual(TEXT("Still 0.6 s"), M.BarrelRollSec, 0.6f);
	TestEqual(TEXT("Cooldown unchanged 0.6 s"), M.BarrelRollCooldownSec, 0.6f);
	TestEqual(TEXT("Hitbox unchanged 0.7"), M.BarrelRollHitboxScale, 0.7f);
	TestEqual(TEXT("Cost unchanged 10 percent"), M.BarrelRollBoostCost, 0.10f);
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("Pawn forward angle"), P->BarrelRollForwardAngleDeg, 20.f);
	TestEqual(TEXT("Pawn carry"), P->RollCarryFraction, 0.35f);
	return true;
}

R3_TEST(FSlideDisplacement, "Test.RollSlide.Model.TheSlideCoversTwentyFiveHundredCentimetresAlongTheSideVectorTurnedTwentyDegreesToTheNose")
bool FSlideDisplacement::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FSlideTrace T = TraceSlideDefault(Dir);
		const float Right = Distance * FMath::Cos(FMath::DegreesToRadians(20.f));
		const float Fwd = Distance * FMath::Sin(FMath::DegreesToRadians(20.f));
		TestTrue(FString::Printf(TEXT("Dir %d: the roll lasted about 36 frames (%d)"), Dir, T.RollFrames), T.RollFrames >= 35 && T.RollFrames <= 38);
		TestTrue(FString::Printf(TEXT("Dir %d: 2500 cm in all (%f)"), Dir, T.DispTotal), Near(T.DispTotal, Distance, 100.f));
		TestTrue(FString::Printf(TEXT("Dir %d: %f cm to the roll side (expected %f)"), Dir, T.DispRight, Right), Near(T.DispRight, Right, 100.f));
		TestTrue(FString::Printf(TEXT("Dir %d: %f cm ahead (expected about 855)"), Dir, T.DispFwd), Near(T.DispFwd, Fwd, 70.f));
		TestTrue(FString::Printf(TEXT("Dir %d: the slide is %f degrees toward the nose (expected 20)"), Dir, AngleOf(T)), Near(AngleOf(T), 20.f, 1.5f));
		TestTrue(FString::Printf(TEXT("Dir %d: nothing up or down (%f)"), Dir, T.DispUp), FMath::Abs(T.DispUp) < 40.f);
		TestTrue(FString::Printf(TEXT("Dir %d: forward speed untouched by the slide (max diff %f)"), Dir, T.MaxSpeedDiff), T.MaxSpeedDiff < 0.01f);
	}
	return true;
}

R3_TEST(FSlideBothSidesGainForward, "Test.RollSlide.Model.BothRollsGainForwardDistanceAndRightAheadMirrorsLeftAhead")
bool FSlideBothSidesGainForward::RunTest(const FString&)
{
	const FSlideTrace R = TraceSlideDefault(1);
	const FSlideTrace L = TraceSlideDefault(-1);
	TestTrue(FString::Printf(TEXT("A right roll gains forward distance (%f)"), R.DispFwd), R.DispFwd > 700.f);
	TestTrue(FString::Printf(TEXT("A left roll gains forward distance too (%f)"), L.DispFwd), L.DispFwd > 700.f);
	// R.Disp . Right0 is positive, L.Disp . Right0 is negative: the two world vectors mirror across the forward axis.
	const float RRight = static_cast<float>(FVector::DotProduct(R.Disp, R.Right0));
	const float LRight = static_cast<float>(FVector::DotProduct(L.Disp, L.Right0));
	TestTrue(FString::Printf(TEXT("Right goes right (%f), left goes left (%f)"), RRight, LRight), RRight > 2000.f && LRight < -2000.f);
	TestTrue(FString::Printf(TEXT("Same sideways distance both ways (%f vs %f)"), RRight, -LRight), Near(RRight, -LRight, 40.f));
	TestTrue(FString::Printf(TEXT("Same forward distance both ways (%f vs %f)"), R.DispFwd, L.DispFwd), Near(R.DispFwd, L.DispFwd, 40.f));
	return true;
}

R3_TEST(FSlideYawedShip, "Test.RollSlide.Model.TheDirectionIsRelativeToTheShipsHeadingAtTheStartOfTheRoll")
bool FSlideYawedShip::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FSlideTrace T = TraceSlideWith(Dir, 150, [](FShipFlightModel& M) { M.SetOrientation(FQuat(FVector::UpVector, FMath::DegreesToRadians(40.0))); });
		TestTrue(FString::Printf(TEXT("Dir %d, heading 40 degrees: 2500 cm in all (%f)"), Dir, T.DispTotal), Near(T.DispTotal, Distance, 110.f));
		TestTrue(FString::Printf(TEXT("Dir %d: %f degrees toward the nose, measured in the ship's own frame"), Dir, AngleOf(T)), Near(AngleOf(T), 20.f, 2.f));
		TestTrue(FString::Printf(TEXT("Dir %d: level (%f up)"), Dir, T.DispUp), FMath::Abs(T.DispUp) < 40.f);
	}
	return true;
}

R3_TEST(FSlideProfile, "Test.RollSlide.Model.TheSlideSpeedEasesInAndThenHoldsItsPeakToTheEndOfTheRoll")
bool FSlideProfile::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FSlideTrace T = TraceSlideDefault(Dir);
		if (!TestTrue(TEXT("Set up: the roll ended"), T.EndIndex > 30 && T.EndIndex < 45)) { return false; }
		TestTrue(FString::Printf(TEXT("Dir %d: a peak of a few thousand cm/s (%f)"), Dir, T.Peak), T.Peak > 3500.f && T.Peak < 9000.f);
		TestTrue(FString::Printf(TEXT("Dir %d: it eases in, the first frame is far below the peak (%f of %f)"), Dir, T.Speed[0], T.Peak), T.Speed[0] < 0.5f * T.Peak);
		bool bRising = true;
		float Prev = 0.f;
		for (int32 i = 0; i < T.EndIndex; ++i)   // the roll frames; the last one may already carry the hand-off
		{
			bRising = bRising && T.Speed[i] >= Prev - 0.01f * T.Peak;
			Prev = T.Speed[i];
		}
		TestTrue(FString::Printf(TEXT("Dir %d: the slide speed never falls during the roll"), Dir), bRising);
		bool bHolds = true;
		for (int32 i = 27; i < T.EndIndex; ++i) { bHolds = bHolds && T.Speed[i] >= 0.9f * T.Peak && T.Speed[i] <= T.Peak * 1.001f; }
		TestTrue(FString::Printf(TEXT("Dir %d: the last quarter of the roll holds the peak (within 10 percent)"), Dir), bHolds);
	}
	return true;
}

R3_TEST(FSlideCarry, "Test.RollSlide.Model.WhenTheRollEndsThirtyFivePercentOfThePeakSlideSpeedIsStillInTheMainVelocity")
bool FSlideCarry::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FSlideTrace T = TraceSlideDefault(Dir);
		if (!TestTrue(TEXT("Set up: the roll ended"), T.EndIndex > 30 && T.EndIndex < 45)) { return false; }
		const float Carry = T.Speed[T.EndIndex + 1];
		TestTrue(FString::Printf(TEXT("Dir %d: carry %f is about 0.35 of the peak %f (ratio %f)"), Dir, Carry, T.Peak, Carry / T.Peak), Carry / T.Peak > 0.27f && Carry / T.Peak < 0.40f);
		TestTrue(FString::Printf(TEXT("Dir %d: and it is still toward the roll side (%f)"), Dir, T.Side[T.EndIndex + 1]), T.Side[T.EndIndex + 1] > 0.5f * Carry);
		TestTrue(FString::Printf(TEXT("Dir %d: the carry is in the main velocity, not in the maneuver velocity (%f)"), Dir, T.MaxManeuverAfter), T.MaxManeuverAfter < 0.5f);
		TestTrue(FString::Printf(TEXT("Dir %d: forward speed untouched (max diff %f)"), Dir, T.MaxSpeedDiff), T.MaxSpeedDiff < 0.01f);
	}
	return true;
}

R3_TEST(FSlideCarryDecays, "Test.RollSlide.Model.TheCarryDecaysTowardTheNoseWithTheVelocityLagSoTheShipKeepsDriftingForAWhile")
bool FSlideCarryDecays::RunTest(const FString&)
{
	for (const int32 Dir : { -1, 1 })
	{
		const FSlideTrace T = TraceSlideDefault(Dir);
		if (!TestTrue(TEXT("Set up: the roll ended"), T.EndIndex > 30 && T.EndIndex < 45 && T.Speed.Num() > T.EndIndex + 100)) { return false; }
		const int32 B = T.EndIndex + 1;
		const float C0 = T.Speed[B];
		const float At01 = T.Speed[B + 6] / C0;
		const float At03 = T.Speed[B + 18] / C0;
		const float At15 = T.Speed[B + 90] / C0;
		TestTrue(FString::Printf(TEXT("Dir %d: 0.1 s later most of it is left, the ship is still drifting (%f)"), Dir, At01), At01 > 0.6f && At01 < 0.88f);
		TestTrue(FString::Printf(TEXT("Dir %d: one VelocityLagSec (0.3 s) later about 37 percent is left (%f)"), Dir, At03), At03 > 0.25f && At03 < 0.50f);
		TestTrue(FString::Printf(TEXT("Dir %d: 1.5 s later it is gone (%f)"), Dir, At15), At15 < 0.05f);
		bool bFalling = true;
		for (int32 i = B + 1; i < T.Speed.Num(); ++i) { bFalling = bFalling && T.Speed[i] <= T.Speed[i - 1] + 0.01f * C0; }
		TestTrue(FString::Printf(TEXT("Dir %d: it only ever falls (no bounce, no second push)"), Dir), bFalling);
		bool bSameSide = true;
		for (int32 i = B; i < T.Speed.Num(); ++i) { bSameSide = bSameSide && T.Side[i] >= -0.02f * C0; }
		TestTrue(FString::Printf(TEXT("Dir %d: it never swings to the other side"), Dir), bSameSide);
	}
	return true;
}

R3_TEST(FSlideCarryTunables, "Test.RollSlide.Model.TheCarryFractionAndTheVelocityLagAreTunables")
bool FSlideCarryTunables::RunTest(const FString&)
{
	const FSlideTrace Base = TraceSlideDefault(1);
	if (!TestTrue(TEXT("Set up"), Base.EndIndex > 30 && Base.EndIndex < 45)) { return false; }
	const int32 B = Base.EndIndex + 1;
	{
		const FSlideTrace T = TraceSlideWith(1, 150, [](FShipFlightModel& M) { M.RollCarryFraction = 0.f; });
		TestTrue(FString::Printf(TEXT("Carry 0: nothing is handed over (%f of a peak of %f)"), T.Speed[B], T.Peak), T.Speed[B] < 0.06f * T.Peak);
		TestTrue(FString::Printf(TEXT("Carry 0: the slide itself is still 2500 cm (%f)"), T.DispTotal), Near(T.DispTotal, Distance, 100.f));
	}
	{
		const FSlideTrace T = TraceSlideWith(1, 150, [](FShipFlightModel& M) { M.RollCarryFraction = 0.7f; });
		TestTrue(FString::Printf(TEXT("Carry 0.7: twice the hand-over (%f vs %f)"), T.Speed[B], Base.Speed[B]), T.Speed[B] > 1.8f * Base.Speed[B] && T.Speed[B] < 2.2f * Base.Speed[B]);
		TestTrue(FString::Printf(TEXT("Carry 0.7: the roll itself does not change (%f)"), T.DispTotal), Near(T.DispTotal, Base.DispTotal, 40.f));
	}
	{
		const FSlideTrace T = TraceSlideWith(1, 150, [](FShipFlightModel& M) { M.VelocityLagSec = 0.6f; });
		const float R = T.Speed[B + 18] / T.Speed[B];
		TestTrue(FString::Printf(TEXT("VelocityLagSec 0.6: 0.3 s later more is left, about 61 percent (%f)"), R), R > 0.45f && R < 0.78f);
	}
	{
		const FSlideTrace T = TraceSlideWith(1, 150, [](FShipFlightModel& M) { M.VelocityLagSec = 0.f; });
		TestTrue(FString::Printf(TEXT("VelocityLagSec 0 (follows the nose at once): no drift at all after the roll (%f of %f)"), T.Speed[B + 2], T.Peak), T.Speed[B + 2] < 0.1f * T.Peak);
	}
	return true;
}

R3_TEST(FSlideShapeTunables, "Test.RollSlide.Model.TheDistanceAndTheForwardAngleAreTunables")
bool FSlideShapeTunables::RunTest(const FString&)
{
	{
		const FSlideTrace T = TraceSlideWith(1, 150, [](FShipFlightModel& M) { M.BarrelRollForwardAngleDeg = 0.f; });
		TestTrue(FString::Printf(TEXT("Angle 0: purely sideways (%f cm ahead)"), T.DispFwd), FMath::Abs(T.DispFwd) < 40.f);
		TestTrue(FString::Printf(TEXT("Angle 0: 2500 cm to the side (%f)"), T.DispRight), Near(T.DispRight, Distance, 100.f));
	}
	{
		const FSlideTrace T = TraceSlideWith(-1, 150, [](FShipFlightModel& M) { M.BarrelRollForwardAngleDeg = 45.f; });
		TestTrue(FString::Printf(TEXT("Angle 45: %f degrees"), AngleOf(T)), Near(AngleOf(T), 45.f, 2.f));
		TestTrue(FString::Printf(TEXT("Angle 45: still 2500 cm in all (%f)"), T.DispTotal), Near(T.DispTotal, Distance, 100.f));
	}
	{
		const FSlideTrace Base = TraceSlideDefault(1);
		const FSlideTrace T = TraceSlideWith(1, 150, [](FShipFlightModel& M) { M.BarrelRollDistance = 1000.f; });
		TestTrue(FString::Printf(TEXT("Distance 1000: %f cm in all"), T.DispTotal), Near(T.DispTotal, 1000.f, 60.f));
		TestTrue(FString::Printf(TEXT("and a proportionally slower slide (%f vs %f)"), T.Peak, Base.Peak), Near(T.Peak / Base.Peak, 0.4f, 0.05f));
	}
	return true;
}

R3_TEST(FSlideRollRulesUnchanged, "Test.RollSlide.Model.CostCooldownAndHitboxAreTheOldOnes")
bool FSlideRollRulesUnchanged::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	const float Before = M.GetBoostMeter();
	M.Step(Dt, Thr(true, FVector2D(1.0, 0.0)));
	TestTrue(FString::Printf(TEXT("10 percent of the meter at the start (%f -> %f)"), Before, M.GetBoostMeter()), Near(Before - M.GetBoostMeter(), 0.10f, 0.004f));
	TestTrue(FString::Printf(TEXT("Hitbox 0.7 while rolling (%f)"), M.GetHitboxScale()), Near(M.GetHitboxScale(), 0.7f, 0.001f));
	StepFor(M, 0.7f, Thr(false));
	TestTrue(TEXT("The roll is over"), !M.IsBarrelRolling());
	TestTrue(FString::Printf(TEXT("and the hitbox is back to 1.0 (%f)"), M.GetHitboxScale()), Near(M.GetHitboxScale(), 1.f, 0.001f));
	// The cooldown is 0.6 s after the roll: 0.1 s into it a press is refused, 0.7 s after the end it works.
	M.Step(Dt, Thr(true, FVector2D(-1.0, 0.0)));
	TestEqual(TEXT("A press 0.1 s into the cooldown does not roll"), M.GetBarrelRollCount(), 1);
	M.Step(Dt, Thr(false));
	StepFor(M, 0.7f, Thr(false));
	M.Step(Dt, Thr(true, FVector2D(-1.0, 0.0)));
	TestEqual(TEXT("and one 0.8 s after the end does"), M.GetBarrelRollCount(), 2);
	return true;
}

R3_TEST(FSlideRobust, "Test.RollSlide.Model.RandomRollsKeepEverythingFiniteAndTheCarryBounded")
bool FSlideRobust::RunTest(const FString&)
{
	FShipFlightModel M = Fresh();
	FRandomStream Rng(81);
	for (int32 i = 0; i < 4000; ++i)
	{
		FShipInput In;
		In.bThruster = Rng.FRand() < 0.2f;
		In.Steer = FVector2D(Rng.FRandRange(-1.f, 1.f), Rng.FRandRange(-1.f, 1.f));
		In.bBoost = Rng.FRand() < 0.2f;
		In.bBrake = Rng.FRand() < 0.2f;
		M.Step(Rng.FRand() < 0.05f ? 0.f : Dt, In);
		const FVector V = M.GetVelocity();
		if (!IsFiniteVec(V) || V.Size() > 40000.0 || !IsFiniteVec(M.GetManeuverVelocity()) || !FMath::IsFinite(M.GetCameraFOV()))
		{
			AddError(FString::Printf(TEXT("Step %d: velocity %s fov %f"), i, *V.ToString(), M.GetCameraFOV()));
			return false;
		}
	}
	return true;
}

// ---------------------------------------------------------------- the pawn

namespace RollSlide
{
	/** A pawn flying free (no tunnel), settled, rolls right once and is stepped Seconds after the press. Returns where it ended and where it was when the roll ended. */
	struct FPawnRoll { FVector Start, End, AtRollEnd, AtEndPlus03; bool bOk = false; };

	template <class TInit>
	inline FPawnRoll RollPawn(TInit Init, bool bRoll, float Seconds = 2.f)
	{
		FPawnRoll R;
		FQaTestWorld W;
		if (!W.IsReady()) { return R; }
		ACrustBucketPawn* P = W.SpawnWith<ACrustBucketPawn>(Init);
		if (!P) { return R; }
		P->SetDebugInput(MakeInput());
		W.Tick(0.3f);
		R.Start = P->GetActorLocation();
		if (!bRoll) { W.Tick(Dt); }   // the same frames as the rolled pawn (the press frame)
		if (bRoll)
		{
			FShipInput In = MakeInput();
			In.Steer = FVector2D(1.0, 0.0);
			In.bThruster = true;
			P->SetDebugInput(In);
			W.Tick(Dt);
			P->SetDebugInput(MakeInput());
		}
		bool bEnded = false;
		const int32 N = FMath::RoundToInt(Seconds / Dt);
		int32 EndFrame = -1;
		for (int32 i = 0; i < N; ++i)
		{
			W.Tick(Dt);
			if (bRoll && !bEnded && !P->GetFlightModel().IsBarrelRolling()) { bEnded = true; R.AtRollEnd = P->GetActorLocation(); EndFrame = i; }
			if (bEnded && i == EndFrame + 18) { R.AtEndPlus03 = P->GetActorLocation(); }
		}
		R.End = P->GetActorLocation();
		R.bOk = !bRoll || bEnded;
		return R;
	}
}

R3_TEST(FSlidePawnCarry, "Test.RollSlide.Pawn.AfterTheRollTheShipKeepsDriftingSidewaysForAboutAThirdOfASecond")
bool FSlidePawnCarry::RunTest(const FString&)
{
	const FPawnRoll R = RollPawn([](ACrustBucketPawn*) {}, true);
	if (!TestTrue(TEXT("The roll ran"), R.bOk)) { return false; }
	const float Drift = static_cast<float>(R.AtEndPlus03.Y - R.AtRollEnd.Y);
	TestTrue(FString::Printf(TEXT("It drifted %f cm to the right in the 0.3 s after the roll (about 300)"), Drift), Drift > 150.f && Drift < 900.f);
	const float Later = static_cast<float>(R.End.Y - R.AtEndPlus03.Y);
	TestTrue(FString::Printf(TEXT("and a little more, then it stopped (%f cm in the next 1.1 s)"), Later), Later > 0.f && Later < 800.f);
	const float Total = static_cast<float>(R.End.Y - R.Start.Y);
	TestTrue(FString::Printf(TEXT("Total sideways about 2349 plus the drift (%f)"), Total), Total > 2400.f && Total < 3600.f);
	return true;
}

R3_TEST(FSlidePawnForward, "Test.RollSlide.Pawn.TheRollGainsAboutEightHundredAndFiftyCentimetresForwardAndAngleAndCarryReachTheModel")
bool FSlidePawnForward::RunTest(const FString&)
{
	const FPawnRoll Control = RollPawn([](ACrustBucketPawn*) {}, false);
	const FPawnRoll Rolled = RollPawn([](ACrustBucketPawn*) {}, true);
	const FPawnRoll Straight = RollPawn([](ACrustBucketPawn* P) { P->BarrelRollForwardAngleDeg = 0.f; }, true);
	const FPawnRoll NoCarry = RollPawn([](ACrustBucketPawn* P) { P->RollCarryFraction = 0.f; }, true);
	if (!TestTrue(TEXT("The rolls ran"), Rolled.bOk && Straight.bOk && NoCarry.bOk && Control.bOk)) { return false; }
	const float Gain = static_cast<float>(Rolled.End.X - Control.End.X);
	TestTrue(FString::Printf(TEXT("The roll gained %f cm of forward distance over the straight flight (about 855)"), Gain), Gain > 750.f && Gain < 1400.f);
	const float GainStraight = static_cast<float>(Straight.End.X - Control.End.X);
	TestTrue(FString::Printf(TEXT("With BarrelRollForwardAngleDeg 0 on the pawn it gains nothing (%f)"), GainStraight), FMath::Abs(GainStraight) < 120.f);
	const float DriftNone = static_cast<float>(NoCarry.AtEndPlus03.Y - NoCarry.AtRollEnd.Y);
	TestTrue(FString::Printf(TEXT("With RollCarryFraction 0 on the pawn there is no drift after the roll (%f)"), DriftNone), FMath::Abs(DriftNone) < 80.f);
	return true;
}

// ---------------------------------------------------------------- restart

R3_TEST(FSlideRestart, "Test.RollSlide.Restart.RestartRunClearsTheSlideAndTheCarryVelocity")
bool FSlideRestart::RunTest(const FString&)
{
	for (const bool bMidRoll : { false, true })
	{
		StyleTest::FStyleRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		TestTrue(TEXT("The roll started (set up)"), R.BarrelRoll());
		R.W.Tick(bMidRoll ? 0.15f : 0.7f);
		const float Lateral = static_cast<float>(FMath::Abs(R.P->GetFlightModel().GetVelocity().Y));
		TestTrue(FString::Printf(TEXT("%s: the ship is sliding or carrying sideways (%f cm/s, set up)"), bMidRoll ? TEXT("Mid-roll") : TEXT("After the roll"), Lateral), Lateral > 400.f);
		R.T->RestartRun();
		const FVector V = R.P->GetFlightModel().GetVelocity();
		TestFalse(TEXT("Not rolling after the restart"), R.P->GetFlightModel().IsBarrelRolling());
		TestTrue(FString::Printf(TEXT("No sideways velocity at once (%s)"), *V.ToString()), FMath::Abs(V.Y) < 1.0 && FMath::Abs(V.Z) < 1.0);
		const float Y0 = static_cast<float>(R.P->GetActorLocation().Y);
		R.P->SetDebugInput(MakeInput());
		R.W.Tick(0.5f);
		TestTrue(FString::Printf(TEXT("and the ship does not drift sideways afterwards (%f cm)"), R.P->GetActorLocation().Y - Y0), FMath::Abs(static_cast<float>(R.P->GetActorLocation().Y) - Y0) < 5.f);
	}
	return true;
}
