// T-075 (code task T-076): the telegraphed tractor beam. A Cruiser on station charges for 3 s (countdown data for the ring and the warning), fires, and the player has a 0.5 s
// escape window (barrel roll, Blink, Warp, Crust Shield); no escape is an immediate Captured fail. API and rules: see the header in EnforcerTestHelpers.h.
// The old held-beam capture tests (3 s of beam, capture progress, drain, re-acquire delay, "Crust Shield does not break the beam") are retired and replaced by these.

#include "EnforcerTestHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace EnfTest;

namespace EnfTest
{
	enum class EEsc : uint8 { Roll, Blink, Warp, Shield, Hook };

	inline bool DoEscape(FEnfRig& R, EEsc A)
	{
		switch (A)
		{
		case EEsc::Roll: return R.BarrelRoll();
		case EEsc::Blink: return R.Style(EStyleAbility::Blink);
		case EEsc::Warp: return R.Style(EStyleAbility::Warp);
		case EEsc::Shield: return R.Style(EStyleAbility::CrustShield);
		default: R.H->BreakTractorBeams(); return true;
		}
	}

	/** The beam fires; the escape is tried at once; checks the escape, the dodged state and the recharge. */
	inline bool CheckEscape(FAutomationTestBase& Test, EEsc A)
	{
		FEnfRig R(true, false);
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!Test.TestTrue(TEXT("A Cruiser starts charging at 3 stars"), R.GoToCharge())) { return false; }
		AEnforcerShip* E = R.H->GetChargingEnforcer();
		if (!Test.TestNotNull(TEXT("The charging Cruiser"), E)) { return false; }
		if (!Test.TestTrue(TEXT("The beam fires and the window opens"), R.WaitForWindow())) { return false; }
		Test.TestTrue(TEXT("The beam is on Pip (set up)"), R.H->IsBeamOnPip());
		Test.TestEqual(TEXT("Not dodged before the escape"), R.H->GetSecondsSinceBeamDodged() > 1.0e5f, true);
		if (!Test.TestTrue(TEXT("The escape was performed (set up)"), DoEscape(R, A))) { return false; }
		R.Run(0.15f);
		Test.TestFalse(TEXT("The window is closed"), R.H->IsBeamEscapeWindowOpen());
		Test.TestFalse(TEXT("The beam is off Pip"), R.H->IsBeamOnPip());
		Test.TestFalse(TEXT("The Cruiser's beam is off"), E->IsTractorBeamOn());
		Test.TestTrue(FString::Printf(TEXT("The dodged state started (%.2f s)"), R.H->GetSecondsSinceBeamDodged()), R.H->GetSecondsSinceBeamDodged() < 1.f);
		R.Run(1.f);
		Test.TestFalse(TEXT("Not captured, even a second after the window would have closed"), R.T->IsRunFailed());
		Test.TestTrue(FString::Printf(TEXT("The Cruiser is recharging (%.2f s left)"), E->GetBeamRechargeRemainingSec()),
			E->GetBeamRechargeRemainingSec() > 0.f && E->GetBeamRechargeRemainingSec() <= R.H->BeamRechargeSec);
		float Resumed = -1.f, RemainingAtResume = 0.f;
		for (int32 i = 0; i < 20 * 60; ++i)
		{
			R.Run(Frame);
			if (R.H->IsBeamOnPip() || R.T->IsRunFailed()) { break; }
			if (R.H->IsBeamCharging()) { Resumed = R.H->GetSecondsSinceBeamDodged(); RemainingAtResume = R.H->GetBeamChargeRemainingSec(); break; }
		}
		if (!Test.TestTrue(TEXT("It charges again after the recharge"), Resumed >= 0.f)) { return false; }
		Test.TestTrue(FString::Printf(TEXT("Not before the 6 s recharge was over (%.2f s after the escape)"), Resumed), Resumed >= R.H->BeamRechargeSec - 0.3f);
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
	TestFalse(TEXT("The beam has not fired"), R.H->IsBeamOnPip());
	TestFalse(TEXT("No window yet"), R.H->IsBeamEscapeWindowOpen());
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
	for (int32 i = 0; i < 15 * 60; ++i) { R.Run(Frame); bAny = bAny || R.H->IsBeamCharging() || R.H->IsBeamOnPip(); }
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
	TestTrue(TEXT("The beam fired: the window is open"), R.H->IsBeamEscapeWindowOpen());
	return true;
}

ENF_TEST(FBeamCharge, "Test.Beam.Charge.TheChargeAndWindowLengthsAreTunables")
bool FBeamCharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamChargeSec = 1.f;
	R.H->BeamEscapeWindowSec = 1.f;
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	const float Start = R.H->GetBeamChargeRemainingSec();
	TestTrue(FString::Printf(TEXT("The countdown starts at 1 s (%.2f)"), Start), Start <= 1.01f && Start >= 0.85f);
	float T = 0.f;
	while (!R.T->IsRunFailed() && T < 6.f) { R.Run(Frame); T += Frame; }
	TestTrue(TEXT("Captured"), R.T->IsRunFailed() && R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	TestTrue(FString::Printf(TEXT("After a 1 s charge and a 1 s window (%.2f s)"), T), FMath::Abs(T - (Start + 1.f)) < 0.2f);
	return true;
}

// ---------------------------------------------------------------- fire, window, capture

ENF_TEST(FBeamFires, "Test.Beam.Window.TheBeamFiresAtZeroAndOpensAHalfSecondWindow")
bool FBeamFires::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	AEnforcerShip* E = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging ship"), E)) { return false; }
	if (!TestTrue(TEXT("The beam fires"), R.WaitForWindow())) { return false; }
	TestTrue(TEXT("The beam is on Pip"), R.H->IsBeamOnPip());
	TestTrue(TEXT("The Cruiser's beam is on"), E->IsTractorBeamOn());
	TestFalse(TEXT("No longer charging"), R.H->IsBeamCharging());
	TestTrue(FString::Printf(TEXT("The window has about 0.5 s left (%.2f)"), R.H->GetBeamEscapeRemainingSec()),
		R.H->GetBeamEscapeRemainingSec() <= R.H->BeamEscapeWindowSec + 0.001f && R.H->GetBeamEscapeRemainingSec() >= R.H->BeamEscapeWindowSec - 0.1f);
	TestFalse(TEXT("Not captured the moment it fires"), R.T->IsRunFailed());
	R.Run(0.3f);
	TestTrue(TEXT("Still open 0.3 s later"), R.H->IsBeamEscapeWindowOpen());
	TestFalse(TEXT("Still not captured at 0.3 s"), R.T->IsRunFailed());
	TestTrue(FString::Printf(TEXT("The window is running down (%.2f)"), R.H->GetBeamEscapeRemainingSec()), R.H->GetBeamEscapeRemainingSec() < 0.3f && R.H->GetBeamEscapeRemainingSec() > 0.05f);
	return true;
}

ENF_TEST(FBeamCapture, "Test.Beam.Capture.NoEscapeInTheWindowIsAnImmediateCapturedFail")
bool FBeamCapture::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The beam fires"), R.WaitForWindow())) { return false; }
	float Open = 0.f;
	while (!R.T->IsRunFailed() && Open < 2.f) { R.Run(Frame); Open += Frame; }
	if (!TestTrue(TEXT("The run failed"), R.T->IsRunFailed())) { return false; }
	TestTrue(FString::Printf(TEXT("The capture came when the window ran out (%.2f s after the beam fired)"), Open), Open >= R.H->BeamEscapeWindowSec - 0.1f && Open <= R.H->BeamEscapeWindowSec + 0.1f);
	TestTrue(TEXT("The track says Captured"), R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	TestTrue(TEXT("The pawn says Captured"), R.P->GetFailReason() == ERunFailReason::Captured);
	TestEqual(TEXT("The fail event fired once"), R.FailCount, 1);
	TestTrue(TEXT("The event carries Captured"), R.LastOutcome.FailReason == ERunFailReason::Captured);
	R.Run(3.f);
	TestEqual(TEXT("Still once"), R.FailCount, 1);
	TestEqual(TEXT("The Enforcers are gone after the capture"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("No beam"), R.H->IsBeamOnPip());
	TestFalse(TEXT("No charge"), R.H->IsBeamCharging());
	return true;
}

// ---------------------------------------------------------------- escaping

ENF_TEST(FBeamEscRoll, "Test.Beam.Escape.ABarrelRollInTheWindowBreaksTheBeam")
bool FBeamEscRoll::RunTest(const FString&) { return CheckEscape(*this, EEsc::Roll); }

ENF_TEST(FBeamEscBlink, "Test.Beam.Escape.BlinkInTheWindowBreaksTheBeam")
bool FBeamEscBlink::RunTest(const FString&) { return CheckEscape(*this, EEsc::Blink); }

ENF_TEST(FBeamEscWarp, "Test.Beam.Escape.WarpInTheWindowBreaksTheBeam")
bool FBeamEscWarp::RunTest(const FString&) { return CheckEscape(*this, EEsc::Warp); }

ENF_TEST(FBeamEscShield, "Test.Beam.Escape.CrustShieldInTheWindowBreaksTheBeam")
bool FBeamEscShield::RunTest(const FString&) { return CheckEscape(*this, EEsc::Shield); }

ENF_TEST(FBeamEscHook, "Test.Beam.Escape.BreakTractorBeamsInTheWindowIsTheEscapeHook")
bool FBeamEscHook::RunTest(const FString&) { return CheckEscape(*this, EEsc::Hook); }

ENF_TEST(FBeamEscEarly, "Test.Beam.Escape.AnActionBeforeTheBeamFiresIsNoInsuranceAndDoesNotCancelTheCharge")
bool FBeamEscEarly::RunTest(const FString&)
{
	for (EEsc A : { EEsc::Roll, EEsc::Blink, EEsc::Hook })
	{
		FEnfRig R(true, false);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
		if (!TestTrue(TEXT("Two seconds left (set up)"), R.WaitForRemaining(2.f))) { return false; }
		if (!TestTrue(TEXT("The early action was performed (set up)"), DoEscape(R, A))) { return false; }
		R.Run(0.5f);
		TestTrue(FString::Printf(TEXT("Action %d: the charge goes on (%.2f left)"), static_cast<int32>(A), R.H->GetBeamChargeRemainingSec()), R.H->IsBeamCharging() && R.H->GetBeamChargeRemainingSec() < 1.7f);
		TestEqual(TEXT("It did not count as a dodge"), R.H->GetSecondsSinceBeamDodged() > 1.0e5f, true);
		TestTrue(TEXT("The beam still fires"), R.WaitForWindow(3.f));
		TestTrue(TEXT("And with nothing running, it captures"), R.CapturedWithin(1.5f));
	}
	return true;
}

ENF_TEST(FBeamEscActive, "Test.Beam.Escape.ARollOrAShieldStillRunningWhenTheBeamFiresEscapesAtOnce")
bool FBeamEscActive::RunTest(const FString&)
{
	for (EEsc A : { EEsc::Roll, EEsc::Shield })
	{
		FEnfRig R(true, false);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
		const float LeftAtStart = A == EEsc::Roll ? 0.3f : 2.f;   // a 0.6 s roll must still be running at 0; the 4 s shield too
		if (!TestTrue(TEXT("Waited (set up)"), R.WaitForRemaining(LeftAtStart))) { return false; }
		if (!TestTrue(TEXT("The action was performed (set up)"), DoEscape(R, A))) { return false; }
		for (int32 i = 0; i < 4 * 60 && R.H->IsBeamCharging(); ++i) { R.Run(Frame); }
		TestFalse(TEXT("The charge ended (set up)"), R.H->IsBeamCharging());
		R.Run(0.2f);
		TestTrue(FString::Printf(TEXT("Action %d: it counts as a dodge (%.2f s ago)"), static_cast<int32>(A), R.H->GetSecondsSinceBeamDodged()), R.H->GetSecondsSinceBeamDodged() < 0.6f);
		TestFalse(TEXT("The window is not left open"), R.H->IsBeamEscapeWindowOpen());
		R.Run(1.5f);
		TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	}
	return true;
}

ENF_TEST(FBeamRecharge, "Test.Beam.Escape.TheRechargeTimeIsATunable")
bool FBeamRecharge::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamRechargeSec = 2.f;
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The beam fires"), R.WaitForWindow())) { return false; }
	TestTrue(TEXT("Rolled out (set up)"), R.BarrelRoll());
	float Resumed = -1.f;
	for (int32 i = 0; i < 8 * 60 && Resumed < 0.f; ++i)
	{
		R.Run(Frame);
		if (R.H->IsBeamCharging()) { Resumed = R.H->GetSecondsSinceBeamDodged(); }
	}
	TestTrue(FString::Printf(TEXT("It charged again about 2 s after the escape (%.2f)"), Resumed), Resumed >= 1.7f && Resumed <= 2.6f);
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
	for (int32 i = 0; i < 9 * 60; ++i) { R.Run(Frame); bBeam = bBeam || R.H->IsBeamOnPip() || R.H->IsBeamCharging() || R.T->IsRunFailed(); }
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
	for (int32 i = 0; i < 8 * 60; ++i) { R.Run(Frame); bBeam = bBeam || R.H->IsBeamOnPip() || R.H->IsBeamCharging() || R.T->IsRunFailed(); }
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
		bBadBeam = bBadBeam || R.H->IsBeamOnPip() || R.T->IsRunFailed();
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
	TestFalse(TEXT("No beam"), R.H->IsBeamOnPip());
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
	TestFalse(TEXT("No window"), R.H->IsBeamEscapeWindowOpen());
	TestFalse(TEXT("No beam"), R.H->IsBeamOnPip());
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

ENF_TEST(FBeamRestartWindow, "Test.Beam.Restart.RestartRunInTheWindowNeverCapturesAndForgetsTheDodge")
bool FBeamRestartWindow::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The beam fires"), R.WaitForWindow())) { return false; }
	R.T->RestartRun();
	R.Run(3.f);
	TestFalse(TEXT("The window never captures the new run"), R.T->IsRunFailed());
	TestEqual(TEXT("No fail event"), R.FailCount, 0);
	TestFalse(TEXT("No window"), R.H->IsBeamEscapeWindowOpen());

	// A dodge is forgotten too.
	if (!TestTrue(TEXT("A charge starts again"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The beam fires again"), R.WaitForWindow())) { return false; }
	TestTrue(TEXT("Rolled out"), R.BarrelRoll());
	R.Run(0.2f);
	TestTrue(TEXT("Dodged (set up)"), R.H->GetSecondsSinceBeamDodged() < 1.f);
	R.T->RestartRun();
	TestTrue(TEXT("The dodge timer is back to 'never'"), R.H->GetSecondsSinceBeamDodged() > 1.0e5f);
	TestTrue(TEXT("So is the enforcer-down timer"), R.H->GetSecondsSinceEnforcerDown() > 1.0e5f);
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
	TestFalse(TEXT("No window"), D.bBeamEscapeWindow);
	TestTrue(TEXT("No escape prompt"), D.BeamEscapeText.IsEmpty());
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
	TestFalse(TEXT("No window yet"), D.bBeamEscapeWindow);
	TestTrue(TEXT("No escape prompt yet"), D.BeamEscapeText.IsEmpty());
	return true;
}

ENF_TEST(FBeamHudWindow, "Test.Hud.Beam.TheWindowShowsTheEscapePromptInsteadOfTheCountdown")
bool FBeamHudWindow::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The beam fires"), R.WaitForWindow())) { return false; }
	R.Run(0.1f);
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("The window flag"), D.bBeamEscapeWindow);
	TestEqual(TEXT("Prompt is UI_HUD_BEAM_ESCAPE"), D.BeamEscapeText, Ui(TEXT("UI_HUD_BEAM_ESCAPE")));
	TestTrue(TEXT("The prompt row exists"), RowExists(D.BeamEscapeText, TEXT("UI_HUD_BEAM_ESCAPE")));
	TestFalse(TEXT("Not charging any more"), D.bBeamCharging);
	TestTrue(TEXT("No incoming warning in the window"), D.BeamWarningText.IsEmpty());
	TestTrue(TEXT("No dodged pop yet"), D.BeamDodgedText.IsEmpty());
	return true;
}

ENF_TEST(FBeamHudDodged, "Test.Hud.Beam.ADodgeShowsBeamDodgedForAboutASecond")
bool FBeamHudDodged::RunTest(const FString&)
{
	FEnfRig R(true, false);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The beam fires"), R.WaitForWindow())) { return false; }
	TestTrue(TEXT("Rolled out (set up)"), R.BarrelRoll());
	R.Run(0.3f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("The pop is UI_HUD_BEAM_DODGED"), Hud->GetHudData().BeamDodgedText, Ui(TEXT("UI_HUD_BEAM_DODGED")));
	TestTrue(TEXT("The pop row exists"), RowExists(Hud->GetHudData().BeamDodgedText, TEXT("UI_HUD_BEAM_DODGED")));
	TestFalse(TEXT("The window is closed"), Hud->GetHudData().bBeamEscapeWindow);
	TestTrue(TEXT("The escape prompt is gone"), Hud->GetHudData().BeamEscapeText.IsEmpty());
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

ENF_TEST(FBeamHudRetired, "Test.Hud.Beam.TheCaptureRingFieldsAndStringsAreRetired")
bool FBeamHudRetired::RunTest(const FString&)
{
	TestFalse(TEXT("No CaptureRingFraction"), THasCaptureRingFraction<FCrustBucketHudData>::value);
	TestFalse(TEXT("No bCaptureActive"), THasCaptureActive<FCrustBucketHudData>::value);
	TestFalse(TEXT("No CaptureLabel"), THasCaptureLabel<FCrustBucketHudData>::value);
	TestFalse(TEXT("No CaptureWarningText"), THasCaptureWarning<FCrustBucketHudData>::value);
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	FString Hud;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/CrustBucketHUD.cpp")));
	if (!TestTrue(TEXT("HUD source loads"), FFileHelper::LoadFileToString(Hud, *Path))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_BEAM_CHARGING"), TEXT("UI_HUD_BEAM_INCOMING"), TEXT("UI_HUD_BEAM_ESCAPE"), TEXT("UI_HUD_BEAM_DODGED"), TEXT("UI_HUD_ENFORCER_DOWN") })
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(","), ESearchCase::CaseSensitive));
		TestTrue(FString::Printf(TEXT("HUD source uses %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	for (const TCHAR* Id : { TEXT("UI_HUD_CAPTURE_RING"), TEXT("UI_HUD_CAPTURE_WARNING") })
	{
		TestFalse(FString::Printf(TEXT("HUD source no longer mentions %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}
