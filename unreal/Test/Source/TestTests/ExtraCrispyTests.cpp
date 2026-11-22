// T-032 (code task T-033): Extra Crispy (the held-speed state) and the model side of Pepperoni Rings. Written before the code exists.
// Design Doc: "Boost, Extra Crispy and Pepperoni Rings". Names chosen by QA (the Programmer matches them):
//
//   FShipFlightModel (ShipFlightModel.h) gains:
//     float ExtraCrispySpeedFraction = 0.95f;   // of BoostSpeed: 5225 cm/s
//     float ExtraCrispyHoldSec       = 2.5f;
//     float ExtraCrispyEaseSec       = 1.5f;    // linear-ish ease from BoostSpeed to CruiseSpeed after the hold
//     float ExtraCrispyMaxHoldSec    = 6.f;     // cap on the remaining hold
//     float RingMeterBonus           = 0.10f;
//     float RingHoldExtendSec        = 2.5f;
//     bool  IsExtraCrispy() const;              // true during the hold only (NOT during the ease-down)
//     bool  IsCoolingDown() const;              // true during the ease-down only
//     float GetExtraCrispyTimeRemaining() const;// seconds of hold left; 0 when not Extra Crispy
//     void  OnPepperoniRingHit();               // meter +RingMeterBonus (clamp 1); not Extra Crispy (or cooling): jump to BoostSpeed, hold = 2.5 s;
//                                               // already Extra Crispy: hold += 2.5 s, capped at 6 s
//   Behaviour pinned by the tests below:
//     - Entering: speed reaches ExtraCrispySpeedFraction * BoostSpeed while boosting (or a ring). Hold at BoostSpeed for 2.5 s with or without boost input.
//     - Boosting during the hold does NOT extend it (it still drains the meter). Not boosting: the meter does not drain.
//     - After the hold, ease to cruise over ~1.5 s, then normal flight. Boosting back up to 5225 while easing starts a fresh 2.5 s hold.
//     - Airbrake or OnHazardHit ends the state (hold or ease) at once. The ship does not get back to boost speed on its own.
//     - A ring is a jump to BoostSpeed (not a ramp), so IsExtraCrispy() is true right after OnPepperoniRingHit() with no Step.
//   ACrustBucketPawn gains: bool IsExtraCrispy() const; void NotifyPepperoniRingHit(); (HUD side is in ExtraCrispyHudTests.cpp.)

#include "Misc/AutomationTest.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "WorldTestHelpers.h"

#define XC_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define XC_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, XC_FLAGS)

using namespace FlightTest;

namespace XcTest
{
	// Boosts from cruise until the model reports Extra Crispy (bounded). The last Step had boost held.
	inline bool EnterByBoost(FShipFlightModel& M)
	{
		const FShipInput Boost = MakeInput(true);
		for (int32 i = 0; i < 180; ++i)
		{
			M.Step(Dt, Boost);
			if (M.IsExtraCrispy()) { return true; }
		}
		return false;
	}

	inline void RunDry(FShipFlightModel& M)
	{
		Settle(M);
		Run(M, 4.5f, MakeInput(true));
		Run(M, 4.5f, MakeInput(true));
	}
}
using namespace XcTest;

// ---------------------------------------------------------------- defaults and entering

XC_TEST(FXcDefaults, "Test.ExtraCrispy.Defaults")
bool FXcDefaults::RunTest(const FString&)
{
	const FShipFlightModel M;
	TestEqual(TEXT("ExtraCrispySpeedFraction"), M.ExtraCrispySpeedFraction, 0.95f);
	TestEqual(TEXT("ExtraCrispyHoldSec"), M.ExtraCrispyHoldSec, 2.5f);
	TestEqual(TEXT("ExtraCrispyEaseSec"), M.ExtraCrispyEaseSec, 1.5f);
	TestEqual(TEXT("ExtraCrispyMaxHoldSec"), M.ExtraCrispyMaxHoldSec, 6.f);
	TestEqual(TEXT("RingMeterBonus"), M.RingMeterBonus, 0.10f);
	TestEqual(TEXT("RingHoldExtendSec"), M.RingHoldExtendSec, 2.5f);
	TestTrue(TEXT("0.95 * BoostSpeed is 5225 cm/s"), FMath::IsNearlyEqual(M.ExtraCrispySpeedFraction * M.BoostSpeed, 5225.f, 0.5f));
	return true;
}

XC_TEST(FXcNotAtCruise, "Test.ExtraCrispy.NotActiveAtStartOrCruise")
bool FXcNotAtCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	TestFalse(TEXT("Not Extra Crispy on a fresh model"), M.IsExtraCrispy());
	TestFalse(TEXT("Not cooling down"), M.IsCoolingDown());
	TestEqual(TEXT("No hold left"), M.GetExtraCrispyTimeRemaining(), 0.f);
	Settle(M);
	TestFalse(TEXT("Not Extra Crispy at cruise"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcEnterAtThreshold, "Test.ExtraCrispy.EnteredWhenBoostingReaches5225")
bool FXcEnterAtThreshold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	const FShipInput Boost = MakeInput(true);
	const float Threshold = M.ExtraCrispySpeedFraction * M.BoostSpeed;
	bool bEntered = false;
	for (int32 i = 0; i < 180 && !bEntered; ++i)
	{
		const float Before = M.GetSpeed();
		M.Step(Dt, Boost);
		if (M.IsExtraCrispy())
		{
			bEntered = true;
			TestTrue(FString::Printf(TEXT("Entered at speed %f, the frame before was %f (threshold %f)"), M.GetSpeed(), Before, Threshold),
				M.GetSpeed() >= Threshold - 1.f && Before < Threshold + 1.f);
			TestTrue(FString::Printf(TEXT("Hold starts at about 2.5 s (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 2.4f && M.GetExtraCrispyTimeRemaining() <= 2.501f);
		}
		else
		{
			TestTrue(FString::Printf(TEXT("Below the threshold the state is off (speed %f)"), M.GetSpeed()), M.GetSpeed() < Threshold + 1.f);
		}
	}
	TestTrue(TEXT("Entered while boosting"), bEntered);
	return true;
}

XC_TEST(FXcNotBelowThreshold, "Test.ExtraCrispy.ShortBoostBelowThresholdNeverEntersIt")
bool FXcNotBelowThreshold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 0.4f, MakeInput(true));   // 3000 + 4000 * 0.4 = 4600 cm/s, under 5225
	for (int32 i = 0; i < 600; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.IsExtraCrispy() || M.IsCoolingDown())
		{
			AddError(FString::Printf(TEXT("Extra Crispy or cooling at frame %d (speed %f)"), i, M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Back at cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

// ---------------------------------------------------------------- hold, ease

XC_TEST(FXcHold, "Test.ExtraCrispy.HoldsBoostSpeedForTwoAndAHalfSecondsWithNoBoostInput")
bool FXcHold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	// Let go of boost at once.
	for (int32 i = 0; i < FMath::RoundToInt(2.3f / Dt); ++i)
	{
		M.Step(Dt, MakeInput());
		if (!M.IsExtraCrispy() || M.GetSpeed() < M.BoostSpeed - 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d after letting go: Extra Crispy %d speed %f (expected held at %f)"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed(), M.BoostSpeed));
			break;
		}
	}
	TestTrue(FString::Printf(TEXT("Remaining hold is small but positive (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 0.f && M.GetExtraCrispyTimeRemaining() < 0.3f);
	return true;
}

XC_TEST(FXcEase, "Test.ExtraCrispy.EasesDownToCruiseOverAboutOnePointFiveSeconds")
bool FXcEase::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 2.6f, MakeInput());   // 2.5 s hold, then 0.1 s into the ease
	TestFalse(TEXT("Not Extra Crispy once the hold is over"), M.IsExtraCrispy());
	TestTrue(TEXT("Cooling down"), M.IsCoolingDown());
	TestTrue(FString::Printf(TEXT("Easing has begun (%f)"), M.GetSpeed()), M.GetSpeed() < M.BoostSpeed - 20.f && M.GetSpeed() > M.CruiseSpeed);

	float Prev = M.GetSpeed();
	Run(M, 0.65f, MakeInput());  // 0.75 s into the ease
	TestTrue(FString::Printf(TEXT("About half way down (%f)"), M.GetSpeed()), M.GetSpeed() > M.CruiseSpeed + 300.f && M.GetSpeed() < M.BoostSpeed - 300.f);
	TestTrue(TEXT("Still cooling down"), M.IsCoolingDown());
	Prev = M.GetSpeed();
	for (int32 i = 0; i < FMath::RoundToInt(1.4f / Dt); ++i)   // up to 2.75 s into the ease
	{
		M.Step(Dt, MakeInput());
		if (M.GetSpeed() > Prev + 0.01f)
		{
			AddError(FString::Printf(TEXT("Speed rose during the ease (%f -> %f)"), Prev, M.GetSpeed()));
			break;
		}
		Prev = M.GetSpeed();
	}
	TestNearlyEqual(TEXT("At cruise about 1.5 s after the hold ended"), M.GetSpeed(), M.CruiseSpeed, 30.f);
	TestFalse(TEXT("Cooling down is over"), M.IsCoolingDown());
	TestFalse(TEXT("Not Extra Crispy"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcBoostDoesNotExtend, "Test.ExtraCrispy.HoldingBoostDoesNotExtendTheHoldButStillDrainsTheMeter")
bool FXcBoostDoesNotExtend::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	const float Meter0 = M.GetBoostMeter();
	Run(M, 1.f, MakeInput(true));
	TestTrue(FString::Printf(TEXT("1 s later the hold has 1.5 s left, not 2.5 (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 1.35f && M.GetExtraCrispyTimeRemaining() < 1.65f);
	TestNearlyEqual(TEXT("Boosting during the state still drains the meter (0.25/s)"), M.GetBoostMeter(), Meter0 - 0.25f, 0.03f);
	return true;
}

XC_TEST(FXcNoDrainWhenReleased, "Test.ExtraCrispy.LettingGoOfBoostStopsTheMeterDraining")
bool FXcNoDrainWhenReleased::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	const float Meter0 = M.GetBoostMeter();
	Run(M, 1.5f, MakeInput());
	TestTrue(FString::Printf(TEXT("Meter did not fall while coasting (%f -> %f)"), Meter0, M.GetBoostMeter()), M.GetBoostMeter() >= Meter0 - 0.001f);
	TestTrue(TEXT("Still Extra Crispy"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcReenter, "Test.ExtraCrispy.BoostingBackUpTo5225WhileEasingStartsAFreshHold")
bool FXcReenter::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 3.25f, MakeInput());   // 2.5 s hold + 0.75 s ease
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	bool bBack = false;
	const FShipInput Boost = MakeInput(true);
	for (int32 i = 0; i < 60 && !bBack; ++i)
	{
		M.Step(Dt, Boost);
		bBack = M.IsExtraCrispy();
	}
	TestTrue(TEXT("Extra Crispy again within a second of boosting"), bBack);
	TestTrue(FString::Printf(TEXT("Fresh 2.5 s hold (%f)"), M.GetExtraCrispyTimeRemaining()), M.GetExtraCrispyTimeRemaining() > 2.4f);
	TestFalse(TEXT("No longer cooling down"), M.IsCoolingDown());
	return true;
}

// ---------------------------------------------------------------- ending early

XC_TEST(FXcAirbrake, "Test.ExtraCrispy.AirbrakeEndsItAtOnceAndItDoesNotComeBack")
bool FXcAirbrake::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	TestTrue(TEXT("Holding"), M.IsExtraCrispy());
	M.Step(Dt, MakeInput(false, true));
	TestFalse(TEXT("One airbrake frame ends it"), M.IsExtraCrispy());
	TestEqual(TEXT("No hold left"), M.GetExtraCrispyTimeRemaining(), 0.f);
	Run(M, 1.f, MakeInput(false, true));
	TestTrue(FString::Printf(TEXT("Slowed well below boost speed (%f)"), M.GetSpeed()), M.GetSpeed() <= M.CruiseSpeed);
	for (int32 i = 0; i < 360; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.IsExtraCrispy() || M.GetSpeed() > M.CruiseSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d after the brake: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Back at cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

XC_TEST(FXcAirbrakeWhileCooling, "Test.ExtraCrispy.AirbrakeEndsTheCoolingDownToo")
bool FXcAirbrakeWhileCooling::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 3.f, MakeInput());
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	M.Step(Dt, MakeInput(false, true));
	TestFalse(TEXT("Cooling down ended by the brake"), M.IsCoolingDown());
	TestFalse(TEXT("Not Extra Crispy"), M.IsExtraCrispy());
	return true;
}

XC_TEST(FXcHazard, "Test.ExtraCrispy.HazardHitEndsItAtOnceAndTheShipRecoversToCruiseNotBoost")
bool FXcHazard::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 0.5f, MakeInput());
	const float Before = M.GetSpeed();
	M.OnHazardHit();
	TestFalse(TEXT("Hazard hit ends it at once"), M.IsExtraCrispy());
	TestFalse(TEXT("And not cooling down"), M.IsCoolingDown());
	TestNearlyEqual(TEXT("Speed halved"), M.GetSpeed(), Before * 0.5f, 1.f);
	for (int32 i = 0; i < 480; ++i)
	{
		M.Step(Dt, MakeInput());
		if (M.IsExtraCrispy() || M.GetSpeed() > M.CruiseSpeed + 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d after the hit: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	TestNearlyEqual(TEXT("Back at cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

XC_TEST(FXcHazardWhileCooling, "Test.ExtraCrispy.HazardHitEndsTheCoolingDownToo")
bool FXcHazardWhileCooling::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 3.f, MakeInput());
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	M.OnHazardHit();
	TestFalse(TEXT("Not cooling down after the hit"), M.IsCoolingDown());
	Run(M, 5.f, MakeInput());
	TestNearlyEqual(TEXT("Cruise"), M.GetSpeed(), M.CruiseSpeed, 1.f);
	return true;
}

XC_TEST(FXcManeuversDoNotEnd, "Test.ExtraCrispy.SteeringAndRollDoNotEndIt")
bool FXcManeuversDoNotEnd::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	if (!TestTrue(TEXT("Entered"), EnterByBoost(M))) { return false; }
	Run(M, 1.5f, MakeInput(false, false, FVector2D(1.f, 0.5f), 1.f));
	TestTrue(TEXT("Still Extra Crispy while steering and rolling"), M.IsExtraCrispy());
	TestNearlyEqual(TEXT("Speed held"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

// ---------------------------------------------------------------- Pepperoni Rings (model)

XC_TEST(FXcRingFromCruise, "Test.Ring.Model.GivesInstantExtraCrispyEvenAtCruiseAndHoldsTwoAndAHalfSeconds")
bool FXcRingFromCruise::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	TestFalse(TEXT("Not Extra Crispy before"), M.IsExtraCrispy());
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy right away (no Step needed)"), M.IsExtraCrispy());
	TestTrue(FString::Printf(TEXT("Speed jumped to boost speed (%f)"), M.GetSpeed()), M.GetSpeed() >= M.ExtraCrispySpeedFraction * M.BoostSpeed);
	TestTrue(FString::Printf(TEXT("Hold is 2.5 s (%f)"), M.GetExtraCrispyTimeRemaining()), FMath::IsNearlyEqual(M.GetExtraCrispyTimeRemaining(), 2.5f, 0.01f));
	for (int32 i = 0; i < FMath::RoundToInt(2.4f / Dt); ++i)
	{
		M.Step(Dt, MakeInput());
		if (!M.IsExtraCrispy() || M.GetSpeed() < M.BoostSpeed - 1.f)
		{
			AddError(FString::Printf(TEXT("Frame %d: Extra Crispy %d speed %f"), i, static_cast<int32>(M.IsExtraCrispy()), M.GetSpeed()));
			break;
		}
	}
	return true;
}

XC_TEST(FXcRingMeter, "Test.Ring.Model.AddsTenPercentOfTheMeterAndClampsAtFull")
bool FXcRingMeter::RunTest(const FString&)
{
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 2.f, MakeInput(true));   // 0.5
		const float Before = M.GetBoostMeter();
		M.OnPepperoniRingHit();
		TestNearlyEqual(TEXT("+0.10"), M.GetBoostMeter(), Before + 0.10f, 0.001f);
	}
	{
		FShipFlightModel M;
		Settle(M);
		M.OnPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("Full meter stays at 1 (%f)"), M.GetBoostMeter()), M.GetBoostMeter() <= 1.f && M.GetBoostMeter() > 0.999f);
	}
	{
		FShipFlightModel M;
		Settle(M);
		Run(M, 0.4f, MakeInput(true));   // 0.9
		M.OnPepperoniRingHit();
		M.OnPepperoniRingHit();
		TestTrue(FString::Printf(TEXT("Clamped at 1 (%f)"), M.GetBoostMeter()), M.GetBoostMeter() <= 1.f && M.GetBoostMeter() > 0.999f);
	}
	return true;
}

XC_TEST(FXcRingExtends, "Test.Ring.Model.ExtendsTheHoldByTwoAndAHalfSecondsAndCapsAtSix")
bool FXcRingExtends::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("First ring: 2.5 s"), M.GetExtraCrispyTimeRemaining(), 2.5f, 0.01f);
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("Second ring while Extra Crispy: 5.0 s"), M.GetExtraCrispyTimeRemaining(), 5.f, 0.01f);
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("Third ring: capped at 6 s"), M.GetExtraCrispyTimeRemaining(), 6.f, 0.01f);
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("Fourth ring: still 6 s"), M.GetExtraCrispyTimeRemaining(), 6.f, 0.01f);
	Run(M, 1.f, MakeInput());
	TestNearlyEqual(TEXT("1 s later: 5 s left"), M.GetExtraCrispyTimeRemaining(), 5.f, 0.05f);
	TestNearlyEqual(TEXT("Speed held"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcRingExtendsMidHold, "Test.Ring.Model.AddsToWhatIsLeftNotToAFreshHold")
bool FXcRingExtendsMidHold::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	Run(M, 1.f, MakeInput());   // 1.5 s left
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("1.5 + 2.5"), M.GetExtraCrispyTimeRemaining(), 4.f, 0.05f);
	return true;
}

XC_TEST(FXcRingWhileCooling, "Test.Ring.Model.DuringTheEaseDownStartsAFreshHold")
bool FXcRingWhileCooling::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	M.OnPepperoniRingHit();
	Run(M, 3.25f, MakeInput());
	if (!TestTrue(TEXT("Cooling down"), M.IsCoolingDown())) { return false; }
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy again"), M.IsExtraCrispy());
	TestFalse(TEXT("Not cooling down"), M.IsCoolingDown());
	TestNearlyEqual(TEXT("Fresh 2.5 s"), M.GetExtraCrispyTimeRemaining(), 2.5f, 0.01f);
	TestNearlyEqual(TEXT("Back at boost speed"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcRingWhileAirbraking, "Test.Ring.Model.AfterAnAirbrakeStillGivesExtraCrispy")
bool FXcRingWhileAirbraking::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	Run(M, 3.f, MakeInput(false, true));   // 1500 cm/s
	M.OnPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy from a slow ship"), M.IsExtraCrispy());
	TestNearlyEqual(TEXT("At boost speed"), M.GetSpeed(), M.BoostSpeed, 1.f);
	return true;
}

XC_TEST(FXcRingRecharging, "Test.Ring.Model.CountsTowardTheTwentyFivePercentNeededToUnlockBoost")
bool FXcRingRecharging::RunTest(const FString&)
{
	FShipFlightModel M;
	RunDry(M);
	Run(M, 1.8f, MakeInput());   // 0.18
	TestTrue(TEXT("Recharging"), M.GetBoostState() == EBoostState::Recharging);
	M.OnPepperoniRingHit();
	TestNearlyEqual(TEXT("Meter 0.28"), M.GetBoostMeter(), 0.28f, 0.02f);
	TestTrue(TEXT("Ready again"), M.GetBoostState() == EBoostState::Ready);
	return true;
}

XC_TEST(FXcRingEdgeLimits, "Test.Ring.Model.RepeatedRingsAndInputNeverBreakLimits")
bool FXcRingEdgeLimits::RunTest(const FString&)
{
	FShipFlightModel M;
	Settle(M);
	for (int32 i = 0; i < 1800; ++i)
	{
		if (i % 7 == 0) { M.OnPepperoniRingHit(); }
		if (i % 90 == 45) { M.OnHazardHit(); }
		M.Step(Dt, MakeInput((i % 3) == 0, (i % 11) == 0, FVector2D(0.3f, -0.2f), 0.5f));
		const float S = M.GetSpeed(), B = M.GetBoostMeter(), R = M.GetExtraCrispyTimeRemaining();
		if (!FMath::IsFinite(S) || S <= 0.f || S > M.BoostSpeed + 1.f || B < 0.f || B > 1.f || R < 0.f || R > M.ExtraCrispyMaxHoldSec + 0.001f)
		{
			AddError(FString::Printf(TEXT("Frame %d: speed %f meter %f hold %f"), i, S, B, R));
			break;
		}
	}
	return true;
}

// ---------------------------------------------------------------- pawn

XC_TEST(FXcPawnDefaults, "Test.ExtraCrispy.Pawn.TunableDefaultsAreTheNewValues")
bool FXcPawnDefaults::RunTest(const FString&)
{
	const ACrustBucketPawn* P = GetDefault<ACrustBucketPawn>();
	TestEqual(TEXT("AutoLevelRate"), P->AutoLevelRate, 65.f);
	TestEqual(TEXT("BoostDrainPerSec"), P->BoostDrainPerSec, 0.25f);
	TestEqual(TEXT("BoostRefillPerSec"), P->BoostRefillPerSec, 0.10f);
	return true;
}

XC_TEST(FXcPawnBoostDrainRefill, "Test.ExtraCrispy.Pawn.UsesTheNewDrainAndRefillRates")
bool FXcPawnBoostDrainRefill::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	FShipInput Boost;
	Boost.bBoost = true;
	P->SetDebugInput(Boost);
	W.Tick(0.4f);   // under the 5225 threshold
	P->SetDebugInput(FShipInput());   // released
	TestNearlyEqual(TEXT("Meter after 0.4 s of boost (0.25/s)"), P->GetBoostFraction(), 0.9f, 0.02f);
	W.Tick(1.f);
	TestNearlyEqual(TEXT("Meter 1 s later (0.10/s refill)"), P->GetBoostFraction(), 1.f, 0.02f);
	return true;
}

XC_TEST(FXcPawnRing, "Test.ExtraCrispy.Pawn.RingHitMakesItExtraCrispyAndHazardEndsIt")
bool FXcPawnRing::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.3f);
	TestFalse(TEXT("Not Extra Crispy at cruise"), P->IsExtraCrispy());
	P->NotifyPepperoniRingHit();
	TestTrue(TEXT("Extra Crispy after a ring"), P->IsExtraCrispy());
	W.Tick(1.f);
	TestTrue(TEXT("Still holding"), P->IsExtraCrispy());
	TestNearlyEqual(TEXT("At boost speed"), P->GetFlightModel().GetSpeed(), P->BoostSpeed, 1.f);
	P->NotifyHazardHit();
	TestFalse(TEXT("Hazard hit ends it"), P->IsExtraCrispy());
	W.Tick(0.2f);
	TestFalse(TEXT("And it stays ended"), P->IsExtraCrispy());
	return true;
}

XC_TEST(FXcPawnRingMeter, "Test.ExtraCrispy.Pawn.RingHitAddsTenPercentOfTheMeter")
bool FXcPawnRingMeter::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.2f);
	FShipInput Boost;
	Boost.bBoost = true;
	for (int32 Tap = 0; Tap < 2; ++Tap)   // two short taps, each under the 5225 cm/s threshold, spend about 0.2
	{
		P->SetDebugInput(Boost);
		W.Tick(0.4f);
		P->SetDebugInput(FShipInput());   // released
		W.Tick(0.3f);
	}
	TestFalse(TEXT("Taps did not make it Extra Crispy"), P->IsExtraCrispy());
	const float Before = P->GetBoostFraction();
	TestTrue(FString::Printf(TEXT("Meter is below 0.9 (%f)"), Before), Before < 0.9f);
	P->NotifyPepperoniRingHit();
	TestNearlyEqual(TEXT("+0.10"), P->GetBoostFraction(), Before + 0.10f, 0.005f);
	return true;
}

XC_TEST(FXcPawnAirbrake, "Test.ExtraCrispy.Pawn.AirbrakeEndsIt")
bool FXcPawnAirbrake::RunTest(const FString&)
{
	FQaTestWorld W;
	if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
	ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>();
	if (!TestNotNull(TEXT("Pawn"), P)) { return false; }
	W.Tick(0.3f);
	P->NotifyPepperoniRingHit();
	W.Tick(0.5f);
	TestTrue(TEXT("Holding"), P->IsExtraCrispy());
	FShipInput Brake;
	Brake.bAirbrake = true;
	P->SetDebugInput(Brake);
	W.Tick(0.1f);
	P->SetDebugInput(FShipInput());   // released
	TestFalse(TEXT("Ended by the airbrake"), P->IsExtraCrispy());
	return true;
}
