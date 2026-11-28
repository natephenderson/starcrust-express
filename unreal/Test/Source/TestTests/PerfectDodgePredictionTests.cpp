// T-081 (code task T-082): PERFECT DODGE BY COLLISION PREDICTION (M2 round 4, spec section 2). Nate: "have a collision prediction system, where we are checking if a collision will happen within the next
// 0.3s based on the ships current position and velocity. If the player inputs a thrust or roll within that window and also avoids a collision, they get a perfect dodge."
// Each frame the style drive predicts sphere contact within PerfectDodgeLookaheadSec (0.3 s) of every live traffic object from the ship's position and REAL velocity (flight, thrust, slide, carry) and the
// object's own velocity. A roll start or a thrust start after a threat was predicted and before its contact, and then a pass without contact, is the Perfect Dodge. Not: steering clear with no roll or thrust,
// a roll or thrust when nothing was predicted, a collision that happens anyway, an input after the predicted contact time. The 150 cm gap rule and the 0.2 s grace rule are gone (their tests are retired in
// PerfectDodgeTests.cpp). API and the rules QA defined: Round4Helpers.h. How a dodge is built: PerfectDodgeHelpers.h.
// NOT automated: Enforcers (the existing near miss code skips them and a station-keeping Enforcer is never passed, so there is nothing deterministic to fly past); the HUD hint for a predicted threat.

#include "PerfectDodgeHelpers.h"
#include "WorldTestHelpers.h"

using namespace StyleTest;
using namespace R3;
using namespace PD;

// ---------------------------------------------------------------- the prediction itself

R3_TEST(FPredThreatOnCourse, "Test.PerfectDodge.Prediction.AnObjectOnTheShipsCourseWithinPointThreeSecondsIsAPredictedThreat")
bool FPredThreatOnCourse::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestFalse(TEXT("Nothing predicted at the start"), R.S->HasPredictedThreat());
	TestTrue(TEXT("No predicted threat object"), R.S->GetPredictedThreat() == nullptr);
	TestTrue(TEXT("and no contact time"), R.S->GetPredictedContactSec() < 0.f);
	ATrafficObject* O = ThreatAhead(R);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	TestTrue(TEXT("The object is a predicted threat"), R.S->IsThreatPredicted(O));
	TestTrue(TEXT("and there is one"), R.S->HasPredictedThreat());
	TestTrue(TEXT("and it is the soonest"), R.S->GetPredictedThreat() == O);
	const float T = R.S->GetPredictedContactSec();
	TestTrue(FString::Printf(TEXT("Contact is about a quarter of a second away (%f s; 3300 cm less two frames, less the 310 cm of radii, at 11000 cm/s)"), T), T > 0.15f && T <= 0.3f);
	return true;
}

R3_TEST(FPredBeginsAtTheLookahead, "Test.PerfectDodge.Prediction.AnObjectFurtherThanPointThreeSecondsAwayBecomesAThreatOnlyWhenItIsWithinReach")
bool FPredBeginsAtTheLookahead::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, 6000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	AlignOnCourse(R, O);
	R.W.Tick(Frame);
	TestFalse(TEXT("6000 cm ahead (0.5 s): not predicted"), R.S->IsThreatPredicted(O));
	// The first frame it is predicted: the centre distance is about 310 + 0.3 * 11000 = 3610 cm (the frame is 183 cm, the prediction may be one frame old).
	float DistAtFirst = -1.f;
	for (int32 i = 0; i < 60 && DistAtFirst < 0.f; ++i)
	{
		R.W.Tick(Frame);
		if (R.S->IsThreatPredicted(O)) { DistAtFirst = static_cast<float>(FVector::Dist(R.P->GetActorLocation(), O->GetActorLocation())); }
	}
	TestTrue(FString::Printf(TEXT("It became a threat when it was %f cm away (expected about 3610, +-400)"), DistAtFirst), DistAtFirst > 3200.f && DistAtFirst < 4050.f);
	return true;
}

R3_TEST(FPredMisses, "Test.PerfectDodge.Prediction.ObjectsBesideBehindOrDrawingAwayAreNotThreats")
bool FPredMisses::RunTest(const FString&)
{
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Clear = PlaceBeside(R, 100.f, ETrafficType::SmallDebris, DodgeAheadCm);
		R.W.Tick(Frame);
		TestFalse(TEXT("Passing 100 cm clear (surface gap): not a threat"), R.S->IsThreatPredicted(Clear));
		TestFalse(TEXT("so there is no threat at all"), R.S->HasPredictedThreat());
	}
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Hit = PlaceBeside(R, -100.f, ETrafficType::SmallDebris, DodgeAheadCm);
		R.W.Tick(Frame);
		TestTrue(TEXT("Overlapping the line by 100 cm: a threat (control for the one above)"), R.S->IsThreatPredicted(Hit));
	}
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Behind = R.Obj(ETrafficType::SmallDebris, -2000.f);
		if (Behind) { AlignOnCourse(R, Behind); }
		R.W.Tick(Frame);
		TestTrue(TEXT("Behind the ship"), Behind != nullptr);
		TestFalse(TEXT("An object behind the ship is not a threat"), Behind && R.S->IsThreatPredicted(Behind));
	}
	return true;
}

R3_TEST(FPredObjectVelocity, "Test.PerfectDodge.Prediction.TheObjectsOwnVelocityCountsAnObjectDrawingAwayIsNoThreatAnOncomingOneIsSoonerThanItLooks")
bool FPredObjectVelocity::RunTest(const FString&)
{
	{
		// Drawing away at 14000 cm/s, faster than the ship: never reached. A static object in the same place would be a threat (control, next block).
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Away = R.Obj(ETrafficType::SmallDebris, DodgeAheadCm, 14000.f);
		if (!TestNotNull(TEXT("Object"), Away)) { return false; }
		AlignOnCourse(R, Away);
		Frames(R, 3);
		TestFalse(TEXT("An object flying away faster than the ship is not a threat"), R.S->IsThreatPredicted(Away));
	}
	{
		// Slower than the ship (closing at 3000 cm/s): contact in about a second, still outside the 0.3 s.
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Slow = R.Obj(ETrafficType::SmallDebris, DodgeAheadCm, 8000.f);
		if (!TestNotNull(TEXT("Object"), Slow)) { return false; }
		AlignOnCourse(R, Slow);
		Frames(R, 2);
		TestFalse(TEXT("An object ahead flying the same way at 8000 cm/s closes at only 3000: contact in about a second, not a threat yet (the ship's speed alone would say 0.27 s)"), R.S->IsThreatPredicted(Slow));
	}
	{
		// Control: the same place, static.
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Still = ThreatAhead(R);
		TestTrue(TEXT("Control: the same object standing still is a threat"), Still && R.S->IsThreatPredicted(Still));
	}
	{
		// Oncoming at 11000 cm/s from 6000 cm: the closing speed is 22000, contact in about 0.26 s; a static object there would not be a threat for another quarter second.
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* In = R.Obj(ETrafficType::SmallDebris, 6000.f, -11000.f);
		if (!TestNotNull(TEXT("Object"), In)) { return false; }
		AlignOnCourse(R, In);
		Frames(R, 2);
		TestTrue(TEXT("An oncoming object 6000 cm ahead is already a threat"), R.S->IsThreatPredicted(In));
	}
	return true;
}

R3_TEST(FPredRealVelocity, "Test.PerfectDodge.Prediction.TheShipsRealVelocityCountsARollOrAThrustThatTakesItClearEndsThePrediction")
bool FPredRealVelocity::RunTest(const FString&)
{
	for (const int32 Mode : { 0, 1, 2 })   // roll, thrust up, thrust down
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = ThreatAhead(R);
		if (!TestTrue(TEXT("A threat before the maneuver (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
		if (Mode == 0) { RollNow(R); }
		else { R.P->SetDebugInput(ThrDir(Mode == 2)); }
		Frames(R, 14);   // 0.23 s into it: the object is 370 cm ahead, the ship already hundreds of cm off its line
		const TCHAR* Name = Mode == 0 ? TEXT("roll") : (Mode == 1 ? TEXT("thrust up") : TEXT("thrust down"));
		TestFalse(FString::Printf(TEXT("%s: 0.23 s later the ship is going to pass clear, the prediction (real velocity) says so"), Name), R.S->IsThreatPredicted(O));
		TestFalse(FString::Printf(TEXT("%s: and no threat is left"), Name), R.S->HasPredictedThreat());
		R.P->SetDebugInput(FlightTest::MakeInput());
	}
	return true;
}

R3_TEST(FPredLookaheadTunable, "Test.PerfectDodge.Prediction.PerfectDodgeLookaheadSecIsATunable")
bool FPredLookaheadTunable::RunTest(const FString&)
{
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.S->PerfectDodgeLookaheadSec = 0.1f;
		ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, DodgeAheadCm);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		AlignOnCourse(R, O);
		Frames(R, 2);
		TestFalse(TEXT("With a 0.1 s lookahead an object 0.25 s away is not a threat"), R.S->IsThreatPredicted(O));
		for (int32 i = 0; i < 30 && !R.S->IsThreatPredicted(O) && R.Dist() < O->GetDistanceAlongTunnel(); ++i) { R.W.Tick(Frame); }
		TestTrue(TEXT("but it becomes one when it is closer"), R.S->IsThreatPredicted(O));
	}
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.S->PerfectDodgeLookaheadSec = 0.6f;
		ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, 6000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		AlignOnCourse(R, O);
		Frames(R, 2);
		TestTrue(TEXT("With a 0.6 s lookahead an object 0.5 s away is a threat"), R.S->IsThreatPredicted(O));
	}
	return true;
}

// ---------------------------------------------------------------- what is and is not a perfect dodge

R3_TEST(FPdOldGapRuleIsGone, "Test.PerfectDodge.Rules.ARollPastAnObjectThatWasNeverOnCourseIsNotAPerfectDodgeHoweverCloseItPasses")
bool FPdOldGapRuleIsGone::RunTest(const FString&)
{
	// The old rule: a roll within 150 cm. Now: an object beside the ship (never on a collision course), a roll started with nothing predicted, 60 cm clear: not a perfect dodge.
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = PlaceBeside(R, 60.f, ETrafficType::SmallDebris, DodgeAheadCm);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	R.W.Tick(Frame);
	if (!TestFalse(TEXT("Nothing is predicted (set up)"), R.S->HasPredictedThreat())) { return false; }
	RollNow(R);   // the roll slides the ship to the right, away from the object on its left
	R.W.Tick(1.0f);
	TestEqual(TEXT("A roll with nothing predicted: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("and no PerfectDodge event"), R.S->GetLastEvent() != EStyleEvent::PerfectDodge);
	TestEqual(TEXT("and no bullet time"), Dilation(R.W.World), 1.f);
	return true;
}

R3_TEST(FPdThrustNothingPredicted, "Test.PerfectDodge.Rules.AThrustWhenNothingWasPredictedIsNotAPerfectDodge")
bool FPdThrustNothingPredicted::RunTest(const FString&)
{
	for (const bool bDown : { false, true })
	{
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = PlaceBeside(R, 60.f, ETrafficType::SmallDebris, DodgeAheadCm);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		R.W.Tick(Frame);
		R.P->SetDebugInput(ThrDir(bDown));
		R.W.Tick(1.0f);
		R.P->SetDebugInput(FlightTest::MakeInput());
		TestEqual(FString::Printf(TEXT("%s: a thrust with nothing predicted: no perfect dodge"), bDown ? TEXT("Down") : TEXT("Up")), R.S->GetPerfectDodgeCount(), 0);
		TestEqual(TEXT("and no bullet time"), Dilation(R.W.World), 1.f);
	}
	return true;
}

R3_TEST(FPdSteeringClear, "Test.PerfectDodge.Rules.SteeringClearOfAPredictedThreatWithNoRollOrThrustIsAPlainNearMissNotAPerfectDodge")
bool FPdSteeringClear::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = ThreatAhead(R);
	if (!TestTrue(TEXT("A threat is predicted (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
	SteerClear(R, O, 100.f);   // the player sidestepped by stick alone: 100 cm clear (surface to surface)
	R.W.Tick(Frame);
	TestFalse(TEXT("The threat is gone once the ship is clear"), R.S->IsThreatPredicted(O));
	TickUntilJudged(R);
	TestEqual(TEXT("No perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("It is a plain near miss"), R.S->GetLastEvent() == EStyleEvent::NearMiss);
	TestTrue(FString::Printf(TEXT("worth 10 (%f)"), R.S->GetStyle()), FMath::IsNearlyEqual(R.S->GetStyle(), 10.f, 0.01f));
	TestEqual(TEXT("No bullet time"), Dilation(R.W.World), 1.f);
	return true;
}

R3_TEST(FPdNeutralPress, "Test.PerfectDodge.Rules.PressingAWithANeutralStickIsNotAManeuverSoItIsNotAPerfectDodge")
bool FPdNeutralPress::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = ThreatAhead(R);
	if (!TestTrue(TEXT("A threat is predicted (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
	R.P->SetDebugInput(Thr(true));   // A held, the stick neutral: nothing happens
	R.W.Tick(Frame);
	TestFalse(TEXT("No roll and no thrust started (set up)"), R.P->GetFlightModel().IsBarrelRolling() || FMath::Abs(R.P->GetFlightModel().GetThrustSpeed()) > 1.f);
	SteerClear(R, O, 100.f);
	TickUntilJudged(R);
	R.P->SetDebugInput(FlightTest::MakeInput());
	TestEqual(TEXT("No perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("Not a PerfectDodge event"), R.S->GetLastEvent() != EStyleEvent::PerfectDodge);
	return true;
}

R3_TEST(FPdTooEarly, "Test.PerfectDodge.Rules.ARollStartedBeforeTheObjectWasEverPredictedIsNotAPerfectDodge")
bool FPdTooEarly::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Obj(ETrafficType::SmallDebris, 6000.f);   // 0.5 s away: outside the 0.3 s
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	AlignOnCourse(R, O);
	Frames(R, 2);
	if (!TestFalse(TEXT("Not predicted yet (set up)"), R.S->IsThreatPredicted(O))) { return false; }
	RollNow(R);   // the ship slides off the course at once
	Frames(R, 4);
	TestFalse(TEXT("It never becomes a threat: the slide took the ship off its course"), R.S->IsThreatPredicted(O));
	R.W.Tick(1.5f);
	TestEqual(TEXT("An early roll: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("and no PerfectDodge event"), R.S->GetLastEvent() != EStyleEvent::PerfectDodge);
	return true;
}

R3_TEST(FPdInputAfterContact, "Test.PerfectDodge.Rules.ARollAfterThePredictedContactTimeIsNotAPerfectDodge")
bool FPdInputAfterContact::RunTest(const FString&)
{
	{
		// No input at all until the object has been hit: a collision happens anyway; a roll afterwards is too late.
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = ThreatAhead(R);
		if (!TestTrue(TEXT("A threat is predicted (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
		Frames(R, 22);   // 0.37 s: the predicted contact (0.25 s) is over
		RollNow(R);
		R.W.Tick(1.0f);
		TestTrue(FString::Printf(TEXT("The ship hit it (hull %f of %f)"), R.P->GetHull(), R.P->GetMaxHull()), R.P->GetHull() < R.P->GetMaxHull());
		TestEqual(TEXT("A roll after the contact: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
		TestEqual(TEXT("and no bullet time"), Dilation(R.W.World), 1.f);
	}
	{
		// The player sidestepped by stick; the roll comes after the predicted contact time (the object is beside the ship by then): still not a perfect dodge.
		FStyleRig R;
		FDilationGuard Guard(R.W.World);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = ThreatAhead(R);
		if (!TestTrue(TEXT("A threat is predicted (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
		SteerClear(R, O, 100.f);
		Frames(R, 17);   // 0.28 s: level with the object
		RollNow(R);
		R.W.Tick(1.0f);
		TestEqual(TEXT("A roll after the predicted contact time: no perfect dodge"), R.S->GetPerfectDodgeCount(), 0);
		TestTrue(TEXT("and no PerfectDodge event"), R.S->GetLastEvent() != EStyleEvent::PerfectDodge);
		TestEqual(TEXT("and no bullet time"), Dilation(R.W.World), 1.f);
	}
	return true;
}

R3_TEST(FPdOncoming, "Test.PerfectDodge.Rules.ARollPastAnOncomingObjectThatWasPredictedIsAPerfectDodge")
bool FPdOncoming::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = ThreatAhead(R, ETrafficType::SmallDebris, 6000.f, -11000.f);
	if (!TestTrue(TEXT("The oncoming object is a predicted threat (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
	RollNow(R);
	TickUntilJudged(R);
	TestEqual(TEXT("One perfect dodge"), R.S->GetPerfectDodgeCount(), 1);
	TestEqual(TEXT("No contact"), R.P->GetHull(), R.P->GetMaxHull());
	return true;
}

// ---------------------------------------------------------------- restart

R3_TEST(FPdRestartClearsThePrediction, "Test.PerfectDodge.Restart.RestartRunClearsThePredictionStateSoAThreatBeforeTheRestartCanNeverMakeADodgeAfterIt")
bool FPdRestartClearsThePrediction::RunTest(const FString&)
{
	FStyleRig R;
	FDilationGuard Guard(R.W.World);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = ThreatAhead(R);
	if (!TestTrue(TEXT("A threat is predicted (set up)"), O && R.S->IsThreatPredicted(O))) { return false; }
	RollNow(R);   // the roll starts after the prediction: the dodge is armed
	Frames(R, 3);
	R.T->RestartRun();
	TestFalse(TEXT("No threat after the restart"), R.S->HasPredictedThreat());
	TestTrue(TEXT("and no predicted threat object"), R.S->GetPredictedThreat() == nullptr);
	TestEqual(TEXT("Time is back to 1.0"), Dilation(R.W.World), 1.f);
	// The same object (still standing 3300 cm ahead of the start) is passed 100 cm clear by plain steering: a plain near miss. A dodge armed before the restart would turn it into a perfect dodge.
	R.P->SetDebugInput(FlightTest::MakeInput());
	ATrafficObject* Target = IsValid(O) ? O : R.Obj(ETrafficType::SmallDebris, DodgeAheadCm);   // the restart may have cleared the world's traffic: then a fresh object does the same job
	if (!TestNotNull(TEXT("An object to pass"), Target)) { return false; }
	SteerClear(R, Target, 100.f);
	TickUntilJudged(R, 90);
	TestEqual(TEXT("No perfect dodge from a state that belonged to the old run"), R.S->GetPerfectDodgeCount(), 0);
	TestTrue(TEXT("It is a plain near miss"), R.S->GetLastEvent() == EStyleEvent::NearMiss || R.S->GetLastEvent() == EStyleEvent::None);
	return true;
}
