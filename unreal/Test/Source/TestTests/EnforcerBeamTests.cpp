// T-075 (code task T-076), reworked by T-078 (code task T-079, M2 round 3, spec work/T-069/m2_round3_spec.md section 4): the telegraphed tractor beam. A Cruiser on station charges
// for 3 s (countdown data for the ring and the "time your roll" cue) and fires. At that moment an open EVADE window (a barrel roll started, or a style ability fired, within the last
// 0.3 s since T-081 (M2 round 4, Nate: "Reduce the tractor beam from 0.5s to 0.3s")) dodges it; otherwise Pip is Captured at once. The 0.5 s post-fire escape window, its prompt and the "already active at fire time counts" rule are gone: their tests are retired
// (see the T-078 handoff). API and rules: Round3Helpers.h (evade) and EnforcerTestHelpers.h (the rig).

#include "EnforcerTestHelpers.h"
#include "Round3Helpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace EnfTest;

namespace EnfTest
{
	/** The charge ran out: dodged (the run goes on, the recharge started) or captured (the run failed on that frame). */
	struct FFireOutcome
	{
		bool bFired = false;
		bool bCaptured = false;
		bool bDodged = false;
	};

	inline FFireOutcome ResolveFire(FEnfRig& R)
	{
		FFireOutcome O;
		O.bFired = R.WaitForFire();
		R.Run(Frame * 2.f);
		O.bCaptured = R.T->IsRunFailed() && R.T->GetRunOutcome().FailReason == ERunFailReason::Captured;
		O.bDodged = !R.T->IsRunFailed() && R.H->GetSecondsSinceBeamDodged() < 1.f;
		return O;
	}

	/** The beam was dodged: checks the dodged state, the 6 s recharge and the fresh charge after it. */
	inline bool CheckDodged(FAutomationTestBase& Test, FEnfRig& R, AEnforcerShip* E)
	{
		Test.TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
		Test.TestFalse(TEXT("The Cruiser's beam is off"), E->IsTractorBeamOn());
		Test.TestFalse(TEXT("No tractor beam on anything"), R3::AnyTractorBeamOn(R.H));
		Test.TestTrue(FString::Printf(TEXT("The dodged state started (%.2f s)"), R.H->GetSecondsSinceBeamDodged()), R.H->GetSecondsSinceBeamDodged() < 0.5f);
		Test.TestTrue(FString::Printf(TEXT("The Cruiser is recharging (%.2f s left of %.1f)"), E->GetBeamRechargeRemainingSec(), R.H->BeamRechargeSec),
			E->GetBeamRechargeRemainingSec() > R.H->BeamRechargeSec - 0.5f && E->GetBeamRechargeRemainingSec() <= R.H->BeamRechargeSec);
		R.Run(1.f);
		Test.TestFalse(TEXT("Not captured a second later"), R.T->IsRunFailed());
		float Resumed = -1.f, RemainingAtResume = 0.f;
		for (int32 i = 0; i < 20 * 60; ++i)
		{
			R.Run(Frame);
			if (R.T->IsRunFailed()) { break; }
			if (R.H->IsBeamCharging()) { Resumed = R.H->GetSecondsSinceBeamDodged(); RemainingAtResume = R.H->GetBeamChargeRemainingSec(); break; }
		}
		if (!Test.TestTrue(TEXT("It charges again after the recharge"), Resumed >= 0.f)) { return false; }
		Test.TestTrue(FString::Printf(TEXT("Not before the 6 s recharge was over (%.2f s after the dodge)"), Resumed), Resumed >= R.H->BeamRechargeSec - 0.3f);
		Test.TestTrue(FString::Printf(TEXT("The new charge starts full (%.2f)"), RemainingAtResume), RemainingAtResume >= R.H->BeamChargeSec - 0.3f);
		return true;
	}
}

// ---------------------------------------------------------------- when it starts

ENF_TEST(FBeamStart, "Test.Beam.Charge.ACruiserOnStationStartsAThreeSecondChargeAtThreeStars")
bool FBeamStart::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts within 25 s of reaching 3 stars"), R.GoToCharge())) { return false; }
	AEnforcerShip* E = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging ship"), E)) { return false; }
	TestTrue(TEXT("It is a Cruiser"), E->GetKind() == EEnforcerKind::Cruiser);
	TestTrue(TEXT("It holds station"), E->IsOnStation());
	TestTrue(TEXT("It is ahead, in the station band"), R.AheadOf(E) >= R.H->StationAheadMinCm - R.H->StationToleranceCm && R.AheadOf(E) <= R.H->StationAheadMaxCm + R.H->StationToleranceCm);
	TestTrue(TEXT("Within beam reach"), FVector::Dist(E->GetActorLocation(), R.P->GetActorLocation()) <= R.H->TractorRangeCm + 300.f);
	TestTrue(TEXT("Its own flag agrees"), E->IsBeamCharging());
	TestTrue(FString::Printf(TEXT("The countdown starts at 3 s (%.2f)"), R.H->GetBeamChargeRemainingSec()),
		R.H->GetBeamChargeRemainingSec() <= R.H->BeamChargeSec + 0.01f && R.H->GetBeamChargeRemainingSec() >= R.H->BeamChargeSec - 0.15f);
	TestTrue(TEXT("The ring is just starting"), R.H->GetBeamChargeFraction() >= 0.f && R.H->GetBeamChargeFraction() < 0.1f);
	TestFalse(TEXT("The beam has not fired"), R3::AnyTractorBeamOn(R.H));
	TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	for (const AEnforcerShip* Other : R.H->GetEnforcers())
	{
		if (Other->GetKind() == EEnforcerKind::Patrol) { TestFalse(TEXT("A patrol saucer never charges"), Other->IsBeamCharging()); }
	}
	return true;
}

ENF_TEST(FBeamNeedsThree, "Test.Beam.Charge.NoChargeBelowThreeStars")
bool FBeamNeedsThree::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.5f);
	if (!TestTrue(TEXT("Enforcers on station (set up)"), R.WaitOnStation(1, 15.f))) { return false; }
	bool bAny = false;
	for (int32 i = 0; i < 15 * 60; ++i) { R.Run(Frame); bAny = bAny || R.H->IsBeamCharging() || R3::AnyTractorBeamOn(R.H); }
	TestFalse(TEXT("No charge and no beam in 15 s at 2.5 stars"), bAny);
	TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	return true;
}

ENF_TEST(FBeamRange, "Test.Beam.Charge.ACruiserOutOfRangeDoesNotCharge")
bool FBeamRange::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->TractorRangeCm = 10.f;   // nothing is that close
	R.H->AddHeat(3.f);
	if (!TestTrue(TEXT("Enforcers on station (set up)"), R.WaitOnStation(1, 20.f))) { return false; }
	TestTrue(TEXT("A Cruiser exists (set up)"), R.CountKind(EEnforcerKind::Cruiser) >= 1);
	bool bAny = false;
	for (int32 i = 0; i < 8 * 60; ++i) { R.Run(Frame); bAny = bAny || R.H->IsBeamCharging(); }
	TestFalse(TEXT("No charge out of range"), bAny);
	return true;
}

// ---------------------------------------------------------------- the countdown

ENF_TEST(FBeamCountdown, "Test.Beam.Charge.TheCountdownDataFallsFromThreeToZeroAndTheRingCloses")
bool FBeamCountdown::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	AEnforcerShip* E = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging ship"), E)) { return false; }
	const float Start = R.H->GetBeamChargeRemainingSec();
	float Prev = Start, Elapsed = 0.f;
	bool bMonotonic = true, bTracksTime = true, bFraction = true, bShipAgrees = true, bShipSame = true;
	int32 Frames = 0;
	while (R.H->IsBeamCharging() && Frames < 6 * 60)
	{
		const float Rem = R.H->GetBeamChargeRemainingSec();
		bMonotonic = bMonotonic && Rem <= Prev + 0.0001f;
		bTracksTime = bTracksTime && FMath::Abs(Rem - (Start - Elapsed)) < 0.08f;
		bFraction = bFraction && FMath::Abs(R.H->GetBeamChargeFraction() - (1.f - Rem / R.H->BeamChargeSec)) < 0.03f;
		bShipAgrees = bShipAgrees && FMath::Abs(E->GetBeamChargeRemainingSec() - Rem) < 0.001f && FMath::Abs(E->GetBeamChargeFraction() - R.H->GetBeamChargeFraction()) < 0.001f;
		bShipSame = bShipSame && R.H->GetChargingEnforcer() == E;
		Prev = Rem;
		R.Run(Frame);
		Elapsed += Frame;
		++Frames;
	}
	TestTrue(TEXT("The remaining time never rises"), bMonotonic);
	TestTrue(TEXT("It falls one second per second"), bTracksTime);
	TestTrue(TEXT("The ring fraction is 1 - remaining / 3"), bFraction);
	TestTrue(TEXT("The ship's own numbers are the same"), bShipAgrees);
	TestTrue(TEXT("The ring stays on one Cruiser"), bShipSame);
	TestTrue(FString::Printf(TEXT("The charge ran its length (%.2f s from %.2f)"), Elapsed, Start), FMath::Abs(Elapsed - Start) < 0.1f);
	R.Run(Frame);   // the beam may fire on the tick after the last countdown frame
	TestFalse(TEXT("No longer charging"), R.H->IsBeamCharging());
	TestEqual(TEXT("The countdown reads 0 when not charging"), R.H->GetBeamChargeRemainingSec(), 0.f);
	TestEqual(TEXT("The ring is empty when not charging"), R.H->GetBeamChargeFraction(), 0.f);
	TestTrue(TEXT("No ship to draw it over"), R.H->GetChargingEnforcer() == nullptr);
	TestTrue(TEXT("The beam fired, and with nothing evaded Pip was captured at once (no half second to escape)"), R.T->IsRunFailed());
	return true;
}

ENF_TEST(FBeamCharge, "Test.Beam.Charge.TheChargeLengthIsATunable")
bool FBeamCharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamChargeSec = 1.f;
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	const float Start = R.H->GetBeamChargeRemainingSec();
	TestTrue(FString::Printf(TEXT("The countdown starts at 1 s (%.2f)"), Start), Start <= 1.01f && Start >= 0.85f);
	float T = 0.f;
	while (!R.T->IsRunFailed() && T < 6.f) { R.Run(Frame); T += Frame; }
	TestTrue(TEXT("Captured"), R.T->IsRunFailed() && R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	TestTrue(FString::Printf(TEXT("When the 1 s charge ran out, with no window after it (%.2f s)"), T), FMath::Abs(T - Start) < 0.2f);
	return true;
}

// ---------------------------------------------------------------- fire: evade open = dodged, closed = captured at once

ENF_TEST(FBeamCapture, "Test.Beam.Capture.NoEvadeWindowAtFireIsAnImmediateCapturedFail")
bool FBeamCapture::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	TestFalse(TEXT("Pip is not evading (set up)"), R.P->IsEvading());
	float Over = 0.f;
	while (R.H->IsBeamCharging() && !R.T->IsRunFailed() && Over < 6.f) { R.Run(Frame); Over += Frame; }
	R.Run(Frame * 2.f);
	if (!TestTrue(TEXT("The run failed"), R.T->IsRunFailed())) { return false; }
	TestTrue(TEXT("The track says Captured"), R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	TestTrue(TEXT("The pawn says Captured"), R.P->GetFailReason() == ERunFailReason::Captured);
	TestEqual(TEXT("The fail event fired once"), R.FailCount, 1);
	TestTrue(TEXT("The event carries Captured"), R.LastOutcome.FailReason == ERunFailReason::Captured);
	R.Run(3.f);
	TestEqual(TEXT("Still once"), R.FailCount, 1);
	TestEqual(TEXT("The Enforcers are gone after the capture"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("No beam"), R3::AnyTractorBeamOn(R.H));
	TestFalse(TEXT("No charge"), R.H->IsBeamCharging());
	return true;
}

ENF_TEST(FBeamCaptureImmediate, "Test.Beam.Capture.TheCaptureComesOnTheFrameTheBeamFiresNotHalfASecondLater")
bool FBeamCaptureImmediate::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The last 0.1 s of the countdown (set up)"), R.WaitForRemaining(0.1f))) { return false; }
	R.Run(0.1f + Frame * 3.f);
	TestTrue(TEXT("Captured within 3 frames of the countdown ending"), R.T->IsRunFailed() && R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	return true;
}

ENF_TEST(FBeamDodgeRoll, "Test.Beam.Evade.ARollStartedJustBeforeTheBeamFiresDodgesIt")
bool FBeamDodgeRoll::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	AEnforcerShip* E = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging Cruiser"), E)) { return false; }
	if (!TestTrue(TEXT("The roll starts with 0.2 s of the countdown left (set up; T-081: the window is 0.3 s, was 0.3 of 0.5)"), R.RollWhenRemaining(0.2f))) { return false; }
	TestTrue(TEXT("Evading (set up)"), R.P->IsEvading());
	const FFireOutcome O = ResolveFire(R);
	TestTrue(TEXT("The beam fired"), O.bFired);
	TestFalse(TEXT("Not captured"), O.bCaptured);
	TestTrue(TEXT("Dodged"), O.bDodged);
	CheckDodged(*this, R, E);
	return true;
}

ENF_TEST(FBeamDodgeBlink, "Test.Beam.Evade.ABlinkJustBeforeTheBeamFiresDodgesIt")
bool FBeamDodgeBlink::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("A Blink with 0.2 s left (set up)"), R.StyleWhenRemaining(0.2f, EStyleAbility::Blink))) { return false; }
	const FFireOutcome O = ResolveFire(R);
	TestTrue(TEXT("The beam fired"), O.bFired);
	TestFalse(TEXT("Not captured"), O.bCaptured);
	TestTrue(TEXT("Dodged"), O.bDodged);
	return true;
}

ENF_TEST(FBeamDodgeShield, "Test.Beam.Evade.ACrustShieldJustBeforeTheBeamFiresDodgesIt")
bool FBeamDodgeShield::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("A Crust Shield with 0.2 s left (set up)"), R.StyleWhenRemaining(0.2f, EStyleAbility::CrustShield))) { return false; }
	const FFireOutcome O = ResolveFire(R);
	TestTrue(TEXT("The beam fired"), O.bFired);
	TestFalse(TEXT("Not captured"), O.bCaptured);
	TestTrue(TEXT("Dodged"), O.bDodged);
	return true;
}

ENF_TEST(FBeamTooEarlyRoll, "Test.Beam.Evade.ARollThatStartedMoreThanThreeTenthsOfASecondBeforeTheFireIsTooEarlyEvenIfItIsStillSpinning")
bool FBeamTooEarlyRoll::RunTest(const FString&)
{
	// The removed rule was "a roll still running at fire time counts". A 0.6 s roll started 0.4 s before the fire is still spinning at the fire, but its evade window (0.3 s) is over.
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The roll starts with about 0.4 s left (set up)"), R.RollWhenRemaining(0.42f))) { return false; }
	const float Left = R.H->GetBeamChargeRemainingSec();
	if (!TestTrue(FString::Printf(TEXT("The roll started between 0.31 and 0.45 s before the fire (%.3f s left, set up)"), Left), Left > 0.33f && Left < 0.43f)) { return false; }
	bool bRollingAtFire = false;
	while (R.H->IsBeamCharging() && !R.T->IsRunFailed())
	{
		R.Run(Frame);
		bRollingAtFire = R.P->GetFlightModel().IsBarrelRolling();
	}
	TestTrue(TEXT("The roll was still spinning when the beam fired (set up)"), bRollingAtFire);
	R.Run(Frame * 2.f);
	TestTrue(TEXT("and Pip was captured anyway"), R.T->IsRunFailed() && R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	return true;
}

ENF_TEST(FBeamTooEarlyShield, "Test.Beam.Evade.ACrustShieldStillRunningButOlderThanThreeTenthsOfASecondDoesNotCount")
bool FBeamTooEarlyShield::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("A Crust Shield with 2 s left (set up)"), R.StyleWhenRemaining(2.f, EStyleAbility::CrustShield))) { return false; }
	R.Run(1.f);
	TestTrue(TEXT("The shield is still up and the beam still charging (set up)"), R.S->IsAbilityActive() && R.H->IsBeamCharging());
	TestFalse(TEXT("but its evade window is closed (set up)"), R.P->IsEvading());
	TestTrue(TEXT("Captured when the beam fires"), R.CapturedWithin(1.5f));
	return true;
}

ENF_TEST(FBeamTooEarlyOldRoll, "Test.Beam.Evade.ARollEarlyInTheCountdownIsNoInsuranceAndDoesNotCancelTheCharge")
bool FBeamTooEarlyOldRoll::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("A roll with 2 s left (set up)"), R.RollWhenRemaining(2.f))) { return false; }
	R.Run(0.5f);
	TestTrue(FString::Printf(TEXT("The charge goes on (%.2f left)"), R.H->GetBeamChargeRemainingSec()), R.H->IsBeamCharging() && R.H->GetBeamChargeRemainingSec() < 1.7f);
	TestEqual(TEXT("It did not count as a dodge"), R.H->GetSecondsSinceBeamDodged() > 1.0e5f, true);
	TestTrue(TEXT("Captured when it fires"), R.CapturedWithin(2.f));
	return true;
}

ENF_TEST(FBeamAfterFireIsTooLate, "Test.Beam.Evade.ARollStartedAfterTheBeamFiredIsTooLate")
bool FBeamAfterFireIsTooLate::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The last frames of the countdown (set up)"), R.WaitForRemaining(0.05f))) { return false; }
	R.Run(0.1f);   // the beam fired: captured on that frame, before any reaction
	TestTrue(TEXT("Captured (set up)"), R.T->IsRunFailed());
	R.BarrelRoll();
	R.Run(0.3f);
	TestTrue(TEXT("Nothing the player does afterwards changes it"), R.T->GetRunOutcome().FailReason == ERunFailReason::Captured && R.FailCount == 1);
	return true;
}

ENF_TEST(FBeamDodgeRecharge, "Test.Beam.Evade.ADodgeRechargesSixSecondsThenChargesAgainFromFull")
bool FBeamDodgeRecharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	AEnforcerShip* E = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging Cruiser"), E)) { return false; }
	TestEqual(TEXT("Not dodged before"), R.H->GetSecondsSinceBeamDodged() > 1.0e5f, true);
	if (!TestTrue(TEXT("Roll with 0.2 s left (set up)"), R.RollWhenRemaining(0.2f))) { return false; }
	const FFireOutcome O = ResolveFire(R);
	if (!TestTrue(TEXT("Dodged (set up)"), O.bFired && O.bDodged)) { return false; }
	CheckDodged(*this, R, E);
	return true;
}

ENF_TEST(FBeamRecharge, "Test.Beam.Evade.TheRechargeTimeIsATunable")
bool FBeamRecharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamRechargeSec = 2.f;
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("Roll with 0.2 s left (set up)"), R.RollWhenRemaining(0.2f))) { return false; }
	if (!TestTrue(TEXT("The beam fired and was dodged (set up)"), ResolveFire(R).bDodged)) { return false; }
	float Resumed = -1.f;
	for (int32 i = 0; i < 8 * 60 && Resumed < 0.f; ++i)
	{
		R.Run(Frame);
		if (R.H->IsBeamCharging()) { Resumed = R.H->GetSecondsSinceBeamDodged(); }
	}
	TestTrue(FString::Printf(TEXT("It charged again about 2 s after the dodge (%.2f)"), Resumed), Resumed >= 1.7f && Resumed <= 2.6f);
	return true;
}

ENF_TEST(FBeamEvadeTunable, "Test.Beam.Evade.TheEvadeWindowLengthDecidesWhatDodges")
bool FBeamEvadeTunable::RunTest(const FString&)
{
	// A roll started 0.8 s before the fire is too early with the 0.3 s window and in time with a 1 s window.
	for (const float Window : { 0.3f, 1.0f })
	{
		FEnfRig R(true, false);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.P->EvadeWindowSec = Window;
		if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
		if (!TestTrue(TEXT("Roll with 0.8 s left (set up)"), R.RollWhenRemaining(0.8f))) { return false; }
		const FFireOutcome O = ResolveFire(R);
		TestTrue(TEXT("The beam fired"), O.bFired);
		if (Window < 0.75f) { TestTrue(FString::Printf(TEXT("Window %.1f s: captured"), Window), O.bCaptured); }
		else { TestTrue(FString::Printf(TEXT("Window %.1f s: dodged"), Window), O.bDodged && !O.bCaptured); }
	}
	return true;
}

// ---------------------------------------------------------------- cancelling the charge

ENF_TEST(FBeamCancelKill, "Test.Beam.Cancel.DestroyingTheCruiserDuringTheChargeCancelsIt")
bool FBeamCancelKill::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamChargeSec = 6.f;   // room to shoot it down
	R.H->AddHeat(3.f);
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 7000.f);
	if (!TestNotNull(TEXT("A Cruiser dead ahead"), E)) { return false; }
	if (!TestTrue(TEXT("It charges"), R.WaitForCharge(5.f))) { return false; }
	TestTrue(TEXT("Shot down while charging"), R.FireBolts(E->GetToughness()));
	R.Run(0.1f);
	TestTrue(TEXT("Destroyed (set up)"), E->IsDestroyed());
	TestFalse(TEXT("The charge is cancelled"), R.H->IsBeamCharging());
	TestEqual(TEXT("The countdown reads 0"), R.H->GetBeamChargeRemainingSec(), 0.f);
	TestTrue(TEXT("No ring ship"), R.H->GetChargingEnforcer() == nullptr);
	bool bBeam = false;
	for (int32 i = 0; i < 9 * 60; ++i) { R.Run(Frame); bBeam = bBeam || R3::AnyTractorBeamOn(R.H) || R.H->IsBeamCharging() || R.T->IsRunFailed(); }
	TestFalse(TEXT("No beam, no charge and no capture in the 9 s that follow (more than the 6 s charge it had left)"), bBeam);
	return true;
}

ENF_TEST(FBeamCancelHeat, "Test.Beam.Cancel.HeatFallingBelowThreeStarsCancelsTheCharge")
bool FBeamCancelHeat::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("Two seconds left (set up)"), R.WaitForRemaining(2.f))) { return false; }
	R.H->SetHeat(2.5f);
	R.Run(0.1f);
	TestFalse(TEXT("The charge is cancelled"), R.H->IsBeamCharging());
	bool bBeam = false;
	for (int32 i = 0; i < 8 * 60; ++i) { R.Run(Frame); bBeam = bBeam || R3::AnyTractorBeamOn(R.H) || R.H->IsBeamCharging() || R.T->IsRunFailed(); }
	TestFalse(TEXT("No charge, beam or capture at 2.5 stars"), bBeam);
	return true;
}

ENF_TEST(FBeamCancelWarp, "Test.Beam.Cancel.AWarpDuringTheChargeBreaksStationAndRestartsTheChargeFromFull")
bool FBeamCancelWarp::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("Two seconds left (set up)"), R.WaitForRemaining(2.f))) { return false; }
	TestTrue(TEXT("Warp fires (set up)"), R.Style(EStyleAbility::Warp));
	R.Run(0.2f);
	TestFalse(TEXT("The Cruiser lost station, so its charge is cancelled"), R.H->IsBeamCharging());
	float Resumed = -1.f;
	bool bBadBeam = false;
	for (int32 i = 0; i < 25 * 60 && Resumed < 0.f; ++i)
	{
		R.Run(Frame);
		bBadBeam = bBadBeam || R3::AnyTractorBeamOn(R.H) || R.T->IsRunFailed();
		if (R.H->IsBeamCharging())
		{
			Resumed = R.H->GetBeamChargeRemainingSec();
			const AEnforcerShip* E = R.H->GetChargingEnforcer();
			TestTrue(TEXT("It only charges once it is back on station"), E && E->IsOnStation());
		}
	}
	TestFalse(TEXT("No beam and no capture meanwhile"), bBadBeam);
	if (TestTrue(TEXT("It charges again after re-taking station"), Resumed >= 0.f)) { TestTrue(FString::Printf(TEXT("A fresh full charge (%.2f)"), Resumed), Resumed >= R.H->BeamChargeSec - 0.3f); }
	return true;
}

ENF_TEST(FBeamCancelDelivery, "Test.Beam.Cancel.TheRunEndingDuringTheChargeCancelsIt")
bool FBeamCancelDelivery::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	R.T->NotifyRingCrossed();
	R.Run(5.f);
	TestFalse(TEXT("Not captured after a delivery"), R.T->IsRunFailed());
	TestFalse(TEXT("No charge"), R.H->IsBeamCharging());
	TestFalse(TEXT("No beam"), R3::AnyTractorBeamOn(R.H));
	TestEqual(TEXT("No Enforcers"), R.H->GetEnforcers().Num(), 0);
	return true;
}

// ---------------------------------------------------------------- restart

ENF_TEST(FBeamRestartCharge, "Test.Beam.Restart.RestartRunDuringAChargeClearsTheBeamState")
bool FBeamRestartCharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	R.T->RestartRun();
	TestFalse(TEXT("No charge"), R.H->IsBeamCharging());
	TestFalse(TEXT("No beam"), R3::AnyTractorBeamOn(R.H));
	TestEqual(TEXT("Countdown 0"), R.H->GetBeamChargeRemainingSec(), 0.f);
	TestEqual(TEXT("Heat 0"), R.H->GetHeat(), 0.f);
	TestEqual(TEXT("No Enforcers (immediately)"), R.H->GetEnforcers().Num(), 0);
	R.Run(5.f);
	TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	TestFalse(TEXT("Still no charge"), R.H->IsBeamCharging());
	// The system works again in the new run, from a full charge.
	if (TestTrue(TEXT("A new charge starts after the retry"), R.GoToCharge()))
	{
		TestTrue(FString::Printf(TEXT("From full (%.2f)"), R.H->GetBeamChargeRemainingSec()), R.H->GetBeamChargeRemainingSec() >= R.H->BeamChargeSec - 0.15f);
	}
	return true;
}

ENF_TEST(FBeamRestartWindow, "Test.Beam.Restart.RestartRunAfterADodgeForgetsTheDodgeAndTheEvadeWindow")
bool FBeamRestartWindow::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("Roll with 0.2 s left (set up)"), R.RollWhenRemaining(0.2f))) { return false; }
	if (!TestTrue(TEXT("The beam fired and was dodged (set up)"), ResolveFire(R).bDodged)) { return false; }
	TestTrue(TEXT("Evading just before the restart (set up)"), R.P->IsEvading() || R.H->GetSecondsSinceBeamDodged() < 1.f);
	R.T->RestartRun();
	TestTrue(TEXT("The dodge timer is back to 'never'"), R.H->GetSecondsSinceBeamDodged() > 1.0e5f);
	TestTrue(TEXT("So is the enforcer-down timer"), R.H->GetSecondsSinceEnforcerDown() > 1.0e5f);
	TestFalse(TEXT("The evade window is closed"), R.P->IsEvading());
	R.Run(3.f);
	TestFalse(TEXT("Nothing captures the new run"), R.T->IsRunFailed());
	TestEqual(TEXT("No fail event"), R.FailCount, 0);
	// The beam works again in the new run, and an evade window left over from before cannot dodge it.
	if (!TestTrue(TEXT("A charge starts again"), R.GoToCharge())) { return false; }
	TestTrue(TEXT("Captured by it: the old evade window is gone"), R.CapturedWithin(5.f));
	return true;
}

// ---------------------------------------------------------------- HUD data

ENF_TEST(FBeamHudIdle, "Test.Hud.Beam.NothingShowsWithoutABeam")
bool FBeamHudIdle::RunTest(const FString&)
{
	FEnfRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestFalse(TEXT("Not charging"), D.bBeamCharging);
	TestEqual(TEXT("Countdown 0"), D.BeamChargeRemainingSec, 0.f);
	TestEqual(TEXT("Ring 0"), D.BeamChargeFraction, 0.f);
	TestTrue(TEXT("No ring ship"), D.BeamChargeShip == nullptr);
	TestTrue(TEXT("No warning"), D.BeamWarningText.IsEmpty());
	TestTrue(TEXT("No time-your-roll cue"), D.BeamTimeRollText.IsEmpty());
	TestTrue(TEXT("No dodged pop"), D.BeamDodgedText.IsEmpty());
	TestTrue(TEXT("No enforcer-down pop"), D.EnforcerDownText.IsEmpty());
	TestEqual(TEXT("The label is UI_HUD_BEAM_CHARGING"), D.BeamChargeLabel, Ui(TEXT("UI_HUD_BEAM_CHARGING")));
	TestTrue(TEXT("The label row exists (not the raw id)"), RowExists(D.BeamChargeLabel, TEXT("UI_HUD_BEAM_CHARGING")));
	return true;
}

ENF_TEST(FBeamHudCharge, "Test.Hud.Beam.TheChargeShowsTheCountdownRingAndTheIncomingWarning")
bool FBeamHudCharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	R.Run(1.f);
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("Charging"), D.bBeamCharging);
	TestNearlyEqual(TEXT("Countdown follows the heat component"), D.BeamChargeRemainingSec, R.H->GetBeamChargeRemainingSec(), 0.001f);
	TestNearlyEqual(TEXT("Ring follows it too"), D.BeamChargeFraction, R.H->GetBeamChargeFraction(), 0.001f);
	TestTrue(FString::Printf(TEXT("About 2 s left, a third of the ring closed (%.2f s, %.2f)"), D.BeamChargeRemainingSec, D.BeamChargeFraction),
		D.BeamChargeRemainingSec > 1.7f && D.BeamChargeRemainingSec < 2.3f && D.BeamChargeFraction > 0.25f && D.BeamChargeFraction < 0.42f);
	TestTrue(TEXT("The ring is over the charging Cruiser"), D.BeamChargeShip != nullptr && D.BeamChargeShip == R.H->GetChargingEnforcer() && D.BeamChargeShip->GetKind() == EEnforcerKind::Cruiser);
	TestEqual(TEXT("Warning is UI_HUD_BEAM_INCOMING"), D.BeamWarningText, Ui(TEXT("UI_HUD_BEAM_INCOMING")));
	TestTrue(TEXT("The warning row exists"), RowExists(D.BeamWarningText, TEXT("UI_HUD_BEAM_INCOMING")));
	TestEqual(TEXT("The label is UI_HUD_BEAM_CHARGING"), D.BeamChargeLabel, Ui(TEXT("UI_HUD_BEAM_CHARGING")));
	TestTrue(TEXT("With 2 s left there is no time-your-roll cue yet"), D.BeamTimeRollText.IsEmpty());
	return true;
}

ENF_TEST(FBeamHudWindow, "Test.Hud.Beam.TheLastThreeTenthsOfASecondOfTheCountdownShowsTheTimeYourRollCue")
bool FBeamHudWindow::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("1.2 s left (set up)"), R.WaitForRemaining(1.2f))) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Not yet with a second and a bit left"), Hud->GetHudData().BeamTimeRollText.IsEmpty());
	TestEqual(TEXT("The incoming warning is up"), Hud->GetHudData().BeamWarningText, Ui(TEXT("UI_HUD_BEAM_INCOMING")));
	if (!TestTrue(TEXT("0.45 s left (set up)"), R.WaitForRemaining(0.45f))) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("T-081: not yet with 0.4 s left (it was shown from 0.5 s with the old window)"), Hud->GetHudData().BeamTimeRollText.IsEmpty());
	if (!TestTrue(TEXT("0.25 s left (set up)"), R.WaitForRemaining(0.25f))) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("Still charging"), D.bBeamCharging);
	TestEqual(TEXT("The cue is UI_HUD_BEAM_TIME_ROLL with 0.3 s or less left"), D.BeamTimeRollText, Ui(TEXT("UI_HUD_BEAM_TIME_ROLL")));
	TestTrue(TEXT("The row exists (not the raw id)"), RowExists(D.BeamTimeRollText, TEXT("UI_HUD_BEAM_TIME_ROLL")));
	// After the fire the cue is gone: either the run failed (captured) or the dodge popped.
	R.Run(0.6f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Gone once the beam has fired"), Hud->GetHudData().BeamTimeRollText.IsEmpty());
	return true;
}

ENF_TEST(FBeamHudCueTunable, "Test.Hud.Beam.TheCueFollowsTheEvadeWindowLength")
bool FBeamHudCueTunable::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	R.P->EvadeWindowSec = 1.5f;
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("1.2 s left (set up)"), R.WaitForRemaining(1.2f))) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("With a 1.5 s window the cue is up at 1.2 s left"), Hud->GetHudData().BeamTimeRollText, Ui(TEXT("UI_HUD_BEAM_TIME_ROLL")));
	return true;
}

ENF_TEST(FBeamHudDodged, "Test.Hud.Beam.ADodgeShowsBeamDodgedForAboutASecond")
bool FBeamHudDodged::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("Roll with 0.2 s left (set up)"), R.RollWhenRemaining(0.2f))) { return false; }
	if (!TestTrue(TEXT("The beam fired and was dodged (set up)"), ResolveFire(R).bDodged)) { return false; }
	R.Run(0.2f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The pop is UI_HUD_BEAM_DODGED"), Hud->GetHudData().BeamDodgedText, Ui(TEXT("UI_HUD_BEAM_DODGED")));
	TestTrue(TEXT("The pop row exists"), RowExists(Hud->GetHudData().BeamDodgedText, TEXT("UI_HUD_BEAM_DODGED")));
	TestTrue(TEXT("No time-your-roll cue any more"), Hud->GetHudData().BeamTimeRollText.IsEmpty());
	TestTrue(TEXT("No incoming warning during the recharge"), Hud->GetHudData().BeamWarningText.IsEmpty());
	R.Run(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The pop is gone after 3 s"), Hud->GetHudData().BeamDodgedText.IsEmpty());
	return true;
}

ENF_TEST(FBeamHudDown, "Test.Hud.Beam.AKillShowsEnforcerDownForAboutASecond")
bool FBeamHudDown::RunTest(const FString&)
{
	FEnfRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol);
	if (!TestNotNull(TEXT("A patrol saucer"), E)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("No pop before the kill"), Hud->GetHudData().EnforcerDownText.IsEmpty());
	TestTrue(TEXT("Shot down"), R.FireBolts(E->GetToughness()));
	R.Run(0.3f);
	TestTrue(TEXT("Destroyed (set up)"), E->IsDestroyed());
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The pop is UI_HUD_ENFORCER_DOWN"), Hud->GetHudData().EnforcerDownText, Ui(TEXT("UI_HUD_ENFORCER_DOWN")));
	TestTrue(TEXT("The pop row exists"), RowExists(Hud->GetHudData().EnforcerDownText, TEXT("UI_HUD_ENFORCER_DOWN")));
	R.Run(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("The pop is gone after 3 s"), Hud->GetHudData().EnforcerDownText.IsEmpty());
	return true;
}

ENF_TEST(FBeamHudRetired, "Test.Hud.Beam.TheCaptureRingAndTheEscapeWindowFieldsAndStringsAreRetired")
bool FBeamHudRetired::RunTest(const FString&)
{
	TestFalse(TEXT("No CaptureRingFraction"), THasCaptureRingFraction<FCrustBucketHudData>::value);
	TestFalse(TEXT("No bCaptureActive"), THasCaptureActive<FCrustBucketHudData>::value);
	TestFalse(TEXT("No CaptureLabel"), THasCaptureLabel<FCrustBucketHudData>::value);
	TestFalse(TEXT("No CaptureWarningText"), THasCaptureWarning<FCrustBucketHudData>::value);
	TestFalse(TEXT("No bBeamEscapeWindow (T-078)"), R3::THasHudEscapeFlag<FCrustBucketHudData>::value);
	TestFalse(TEXT("No BeamEscapeText (T-078)"), R3::THasHudEscapeText<FCrustBucketHudData>::value);
	TestFalse(TEXT("No UHeatComponent::BeamEscapeWindowSec (T-078)"), R3::THasEscapeSec<UHeatComponent>::value);
	TestFalse(TEXT("No UHeatComponent::IsBeamEscapeWindowOpen (T-078)"), R3::THasEscapeOpen<UHeatComponent>::value);
	TestFalse(TEXT("No UHeatComponent::GetBeamEscapeRemainingSec (T-078)"), R3::THasEscapeRemaining<UHeatComponent>::value);
	TestFalse(TEXT("No UHeatComponent::IsBeamOnPip (T-078)"), R3::THasBeamOnPip<UHeatComponent>::value);
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	FString Hud;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/CrustBucketHUD.cpp")));
	if (!TestTrue(TEXT("HUD source loads"), FFileHelper::LoadFileToString(Hud, *Path))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_BEAM_CHARGING"), TEXT("UI_HUD_BEAM_INCOMING"), TEXT("UI_HUD_BEAM_TIME_ROLL"), TEXT("UI_HUD_BEAM_DODGED"), TEXT("UI_HUD_ENFORCER_DOWN") })
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(","), ESearchCase::CaseSensitive));
		TestTrue(FString::Printf(TEXT("HUD source uses %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	for (const TCHAR* Id : { TEXT("UI_HUD_CAPTURE_RING"), TEXT("UI_HUD_CAPTURE_WARNING"), TEXT("UI_HUD_BEAM_ESCAPE") })
	{
		TestFalse(FString::Printf(TEXT("HUD source no longer mentions %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}
