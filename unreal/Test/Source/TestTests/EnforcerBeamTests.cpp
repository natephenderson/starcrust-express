// T-075 (code task T-076), reworked by T-078 and, in M2 round 7, by T-092 (code task T-093; spec work/T-069/m2_round7_spec.md sections 3-5): the telegraphed tractor beam. A Cruiser on station charges for
// 3 s (countdown data for the ring and the "PARRY... NOW!" cue) and fires. Round 7: heat is gone (a Cruiser charges as soon as it is on station), the beam no longer captures: an unparried beam is a LOCKDOWN
// (LockdownTests.cpp) and a beam that connects inside the parry shield is a perfect parry (ParryTests.cpp). The evade window, the instant Captured game over, the roll cue and the dodge recharge are RETIRED with
// their tests; the recharge became the BeamCooldownSec of a break free (LockdownTests.cpp). API and rules: Round7BHelpers.h (and EnforcerTestHelpers.h for the rig).

#include "Round7BHelpers.h"

using namespace EnfTest;

// ---------------------------------------------------------------- when it starts

ENF_TEST(FBeamStart, "Test.Beam.Charge.ACruiserOnStationStartsAThreeSecondChargeAsSoonAsItIsThere")
bool FBeamStart::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts within 25 s of the Cruiser being on station"), R.GoToCharge())) { return false; }
	AEnforcerShip* E = R.H->GetChargingEnforcer();
	if (!TestNotNull(TEXT("The charging ship"), E)) { return false; }
	TestTrue(TEXT("It is a Cruiser"), E->GetKind() == EEnforcerKind::Cruiser);
	TestTrue(TEXT("It holds station"), E->IsOnStation());
	TestTrue(TEXT("Within beam reach"), FVector::Dist(E->GetActorLocation(), R.P->GetActorLocation()) <= R.H->TractorRangeCm + 300.f);
	TestTrue(TEXT("Its own flag agrees"), E->IsBeamCharging());
	TestTrue(FString::Printf(TEXT("The countdown starts at 3 s (%.2f)"), R.H->GetBeamChargeRemainingSec()),
		R.H->GetBeamChargeRemainingSec() <= R.H->BeamChargeSec + 0.01f && R.H->GetBeamChargeRemainingSec() >= R.H->BeamChargeSec - 0.8f);
	TestTrue(TEXT("The ring is just starting"), R.H->GetBeamChargeFraction() >= 0.f && R.H->GetBeamChargeFraction() < 0.3f);
	TestFalse(TEXT("The beam has not fired"), R3::AnyTractorBeamOn(R.H));
	TestFalse(TEXT("Not locked down"), R.H->IsLockedDown());
	TestFalse(TEXT("Not failed"), R.T->IsRunFailed());
	return true;
}

ENF_TEST(FBeamPatrolNever, "Test.Beam.Charge.ASaucerNeverCharges")
bool FBeamPatrolNever::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.Station(EEnforcerKind::Patrol, 7000.f);
	if (!TestNotNull(TEXT("A saucer on station"), E)) { return false; }
	bool bAny = false;
	for (int32 i = 0; i < 10 * 60; ++i) { R.Run(Frame); bAny = bAny || R.H->IsBeamCharging() || E->IsBeamCharging() || R.H->IsLockedDown(); }
	TestFalse(TEXT("No charge and no lockdown in 10 s"), bAny);
	return true;
}

ENF_TEST(FBeamRange, "Test.Beam.Charge.ACruiserOutOfRangeDoesNotCharge")
bool FBeamRange::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->TractorRangeCm = 10.f;   // nothing is that close
	AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 7000.f);
	if (!TestNotNull(TEXT("A Cruiser on station"), E)) { return false; }
	bool bAny = false;
	for (int32 i = 0; i < 8 * 60; ++i) { R.Run(Frame); bAny = bAny || R.H->IsBeamCharging(); }
	TestFalse(TEXT("No charge out of range"), bAny);
	return true;
}

ENF_TEST(FBeamOnStationOnly, "Test.Beam.Charge.ACruiserOnlyChargesOnceItIsOnStation")
bool FBeamOnStationOnly::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	AEnforcerShip* E = R.H->SpawnEnforcer(EEnforcerKind::Cruiser, R.Dist() + 40000.f);   // far ahead: it has to come to its station first
	if (!TestNotNull(TEXT("A Cruiser far ahead"), E)) { return false; }
	bool bChargedOffStation = false, bCharged = false;
	for (int32 i = 0; i < 40 * 60 && !bCharged; ++i)
	{
		R.Run(Frame);
		if (E->IsBeamCharging())
		{
			bCharged = true;
			bChargedOffStation = !E->IsOnStation();
		}
	}
	TestTrue(TEXT("It charges eventually"), bCharged);
	TestFalse(TEXT("and only when it is on station"), bChargedOffStation);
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
	TestTrue(TEXT("The beam fired and, unparried, locked the ship down"), R.H->IsLockedDown());
	TestFalse(TEXT("It did not fail the run (no capture game over)"), R.T->IsRunFailed());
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
	TestTrue(FString::Printf(TEXT("The countdown starts at 1 s (%.2f)"), Start), Start <= 1.01f && Start >= 0.7f);
	float T = 0.f;
	while (!R.H->IsLockedDown() && !R.T->IsRunFailed() && T < 6.f) { R.Run(Frame); T += Frame; }
	TestTrue(TEXT("The lockdown starts"), R.H->IsLockedDown());
	TestFalse(TEXT("The run did not fail"), R.T->IsRunFailed());
	TestTrue(FString::Printf(TEXT("When the 1 s charge ran out (%.2f s)"), T), FMath::Abs(T - Start) < 0.2f);
	return true;
}

// ---------------------------------------------------------------- the fire: no game over

ENF_TEST(FBeamNoCapture, "Test.Beam.Fire.AnUnparriedBeamIsALockdownAndNeverAnInstantGameOver")
bool FBeamNoCapture::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	TestFalse(TEXT("Not locked down before the fire (set up)"), R.H->IsLockedDown());
	TestTrue(TEXT("The beam fires"), R.WaitForFire());
	R.Run(Frame * 2.f);
	TestTrue(TEXT("Locked down"), R.H->IsLockedDown());
	TestFalse(TEXT("The run did not fail"), R.T->IsRunFailed());
	TestEqual(TEXT("No fail event"), R.FailCount, 0);
	R.Run(1.f);
	TestFalse(TEXT("Still not failed a second later"), R.T->IsRunFailed());
	TestTrue(TEXT("The pawn has no fail reason"), R.P->GetFailReason() == ERunFailReason::None);
	TestTrue(FString::Printf(TEXT("Hull is still high (%.1f)"), R.P->GetHull()), R.P->GetHull() > 80.f);
	return true;
}

ENF_TEST(FBeamFireOnTheFrame, "Test.Beam.Fire.TheLockdownStartsOnTheFrameTheCountdownEnds")
bool FBeamFireOnTheFrame::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("The last 0.1 s of the countdown (set up)"), R.WaitForRemaining(0.1f))) { return false; }
	TestFalse(TEXT("Not locked yet"), R.H->IsLockedDown());
	R.Run(0.1f + Frame * 3.f);
	TestTrue(TEXT("Locked down within 3 frames of the countdown ending"), R.H->IsLockedDown());
	return true;
}

// ---------------------------------------------------------------- cancelling the charge

ENF_TEST(FBeamCancelKill, "Test.Beam.Cancel.DestroyingTheCruiserDuringTheChargeCancelsIt")
bool FBeamCancelKill::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamChargeSec = 6.f;   // room to shoot it down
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
	for (int32 i = 0; i < 9 * 60; ++i) { R.Run(Frame); bBeam = bBeam || R3::AnyTractorBeamOn(R.H) || R.H->IsBeamCharging() || R.H->IsLockedDown() || R.T->IsRunFailed(); }
	TestFalse(TEXT("No beam, no charge, no lockdown in the 9 s that follow (more than the 6 s charge it had left)"), bBeam);
	return true;
}

ENF_TEST(FBeamCancelWarp, "Test.Beam.Cancel.AWarpDuringTheChargeBreaksStationAndRestartsTheChargeFromFull")
bool FBeamCancelWarp::RunTest(const FString&)
{
	FEnfRig R(true, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A charge starts"), R.GoToCharge())) { return false; }
	if (!TestTrue(TEXT("Two seconds left (set up)"), R.WaitForRemaining(2.f))) { return false; }
	TestTrue(TEXT("Warp fires (set up)"), R.Style());
	R.Run(0.2f);
	TestFalse(TEXT("The Cruiser lost station, so its charge is cancelled"), R.H->IsBeamCharging());
	float Resumed = -1.f;
	bool bBadBeam = false;
	for (int32 i = 0; i < 25 * 60 && Resumed < 0.f; ++i)
	{
		R.Run(Frame);
		bBadBeam = bBadBeam || R3::AnyTractorBeamOn(R.H) || R.H->IsLockedDown() || R.T->IsRunFailed();
		if (R.H->IsBeamCharging())
		{
			Resumed = R.H->GetBeamChargeRemainingSec();
			const AEnforcerShip* E = R.H->GetChargingEnforcer();
			TestTrue(TEXT("It only charges once it is back on station"), E && E->IsOnStation());
		}
	}
	TestFalse(TEXT("No beam and no lockdown meanwhile"), bBadBeam);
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
	TestFalse(TEXT("The run did not fail after a delivery"), R.T->IsRunFailed());
	TestFalse(TEXT("No charge"), R.H->IsBeamCharging());
	TestFalse(TEXT("No beam"), R3::AnyTractorBeamOn(R.H));
	TestFalse(TEXT("No lockdown"), R.H->IsLockedDown());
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
	TestEqual(TEXT("No Enforcers (immediately)"), R.H->GetEnforcers().Num(), 0);
	R.Run(5.f);
	TestFalse(TEXT("Not failed"), R.T->IsRunFailed());
	TestFalse(TEXT("Still no charge"), R.H->IsBeamCharging());
	// The system works again in the new run, from a full charge.
	if (TestTrue(TEXT("A new charge starts after the retry"), R.GoToCharge()))
	{
		TestTrue(FString::Printf(TEXT("From full (%.2f)"), R.H->GetBeamChargeRemainingSec()), R.H->GetBeamChargeRemainingSec() >= R.H->BeamChargeSec - 0.8f);
	}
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
	TestTrue(TEXT("No parry cue"), D.BeamTimeParryText.IsEmpty());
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
	R.H->BeamChargeSec = 3.f;
	AEnforcerShip* Cruiser = R.Station(EEnforcerKind::Cruiser, 7000.f);
	if (!TestTrue(TEXT("A charge starts"), Cruiser && R.WaitForCharge(5.f))) { return false; }
	if (!TestTrue(TEXT("About 2 s left (set up)"), R.WaitForRemaining(2.f))) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	const FCrustBucketHudData& D = Hud->GetHudData();
	TestTrue(TEXT("Charging"), D.bBeamCharging);
	TestNearlyEqual(TEXT("Countdown follows the component"), D.BeamChargeRemainingSec, R.H->GetBeamChargeRemainingSec(), 0.001f);
	TestNearlyEqual(TEXT("Ring follows it too"), D.BeamChargeFraction, R.H->GetBeamChargeFraction(), 0.001f);
	TestTrue(FString::Printf(TEXT("About 2 s left, a third of the ring closed (%.2f s, %.2f)"), D.BeamChargeRemainingSec, D.BeamChargeFraction),
		D.BeamChargeRemainingSec > 1.7f && D.BeamChargeRemainingSec < 2.3f && D.BeamChargeFraction > 0.25f && D.BeamChargeFraction < 0.42f);
	TestTrue(TEXT("The ring is over the charging Cruiser"), D.BeamChargeShip != nullptr && D.BeamChargeShip == R.H->GetChargingEnforcer() && D.BeamChargeShip->GetKind() == EEnforcerKind::Cruiser);
	TestEqual(TEXT("Warning is UI_HUD_BEAM_INCOMING"), D.BeamWarningText, Ui(TEXT("UI_HUD_BEAM_INCOMING")));
	TestTrue(TEXT("The warning row exists"), RowExists(D.BeamWarningText, TEXT("UI_HUD_BEAM_INCOMING")));
	TestEqual(TEXT("The label is UI_HUD_BEAM_CHARGING"), D.BeamChargeLabel, Ui(TEXT("UI_HUD_BEAM_CHARGING")));
	TestTrue(TEXT("With 2 s left there is no parry cue yet"), D.BeamTimeParryText.IsEmpty());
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

ENF_TEST(FBeamHudRetired, "Test.Hud.Beam.TheCaptureRingTheEscapeWindowAndTheRollCueAreRetired")
bool FBeamHudRetired::RunTest(const FString&)
{
	TestFalse(TEXT("No CaptureRingFraction"), THasCaptureRingFraction<FCrustBucketHudData>::value);
	TestFalse(TEXT("No bCaptureActive"), THasCaptureActive<FCrustBucketHudData>::value);
	TestFalse(TEXT("No CaptureLabel"), THasCaptureLabel<FCrustBucketHudData>::value);
	TestFalse(TEXT("No CaptureWarningText"), THasCaptureWarning<FCrustBucketHudData>::value);
	TestFalse(TEXT("No bBeamEscapeWindow (T-078)"), R3::THasHudEscapeFlag<FCrustBucketHudData>::value);
	TestFalse(TEXT("No BeamEscapeText (T-078)"), R3::THasHudEscapeText<FCrustBucketHudData>::value);
	TestFalse(TEXT("No BeamTimeRollText (T-092)"), R7B::THasHudTimeRoll<FCrustBucketHudData>::value);
	TestFalse(TEXT("No BeamDodgedText (T-092)"), R7B::THasHudDodged<FCrustBucketHudData>::value);
	TestFalse(TEXT("No UEnforcerComponent::BeamEscapeWindowSec (T-078)"), R3::THasEscapeSec<UEnforcerComponent>::value);
	TestFalse(TEXT("No UEnforcerComponent::IsBeamEscapeWindowOpen (T-078)"), R3::THasEscapeOpen<UEnforcerComponent>::value);
	TestFalse(TEXT("No UEnforcerComponent::GetBeamEscapeRemainingSec (T-078)"), R3::THasEscapeRemaining<UEnforcerComponent>::value);
	TestFalse(TEXT("No UEnforcerComponent::IsBeamOnPip (T-078)"), R3::THasBeamOnPip<UEnforcerComponent>::value);
	TestFalse(TEXT("No BeamRechargeSec (renamed BeamCooldownSec)"), R7B::THasBeamRecharge<UEnforcerComponent>::value);
	TestFalse(TEXT("No GetSecondsSinceBeamDodged"), R7B::THasSinceDodged<UEnforcerComponent>::value);
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	FString Hud;
	if (!TestTrue(TEXT("HUD source loads"), R7B::LoadSource(TEXT("CrustBucketHUD.cpp"), Hud))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_BEAM_CHARGING"), TEXT("UI_HUD_BEAM_INCOMING"), TEXT("UI_HUD_BEAM_TIME_PARRY"), TEXT("UI_HUD_ENFORCER_DOWN"), TEXT("UI_HUD_LOCKDOWN"), TEXT("UI_HUD_MASH_BOOST"),
		TEXT("UI_HUD_OR_WARP"), TEXT("UI_HUD_BEAM_SNAPPED"), TEXT("UI_HUD_PERFECT_PARRY"), TEXT("UI_HUD_PARRY_MISS") })
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(","), ESearchCase::CaseSensitive));
		TestTrue(FString::Printf(TEXT("HUD source uses %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	for (const TCHAR* Id : { TEXT("UI_HUD_CAPTURE_RING"), TEXT("UI_HUD_CAPTURE_WARNING"), TEXT("UI_HUD_BEAM_ESCAPE"), TEXT("UI_HUD_BEAM_TIME_ROLL"), TEXT("UI_HUD_BEAM_DODGED"), TEXT("UI_HUD_HEAT") })
	{
		TestFalse(FString::Printf(TEXT("HUD source no longer mentions %s"), Id), Hud.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}
