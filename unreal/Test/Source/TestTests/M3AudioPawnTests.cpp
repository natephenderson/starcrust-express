// T-115 (code task T-116): the ship's SFX: laser fire and kill pop, hull hit, scrap pickup, boost gate, the delivery drop, the last-10-seconds timer tick.
// Rig: RatingTest::FRunRig (a tunnel, the ship, a run to start) and FQaTestWorld for the gate. Contract: M3AudioHelpers.h. Test names: Test.M3Audio.<Area>.<Behaviour>.

#include "M3AudioHelpers.h"
#include "RatingTestHelpers.h"
#include "BoostGate.h"
#include "WorldTestHelpers.h"

using namespace M3Audio;

// ---------------------------------------------------------------- laser

M3A_TEST(FAudLaserFire, "Test.M3Audio.Laser.EveryBoltPlaysTheLaserFireCueAndNothingFiresWhenTheTriggerIsNotHeld")
bool FAudLaserFire::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	int32 Bolts = 0;
	R.P->OnLaserBolt.AddLambda([&Bolts](const FLaserBoltEvent&) { ++Bolts; });
	R.W.Tick(0.5f);
	FStarcrustAudio::ClearEvents();
	R.W.Tick(0.5f);
	TestEqual(TEXT("No fire, no cue"), Sfx(TEXT("SFX_LASER_FIRE")), 0);
	FShipInput In = FlightTest::MakeInput(false);
	In.bLaser = true;
	R.P->SetDebugInput(In);
	R.W.Tick(0.8f);
	R.P->SetDebugInput(FlightTest::MakeInput(false));
	TestTrue(FString::Printf(TEXT("Bolts were fired (set up, %d)"), Bolts), Bolts >= 2);
	TestEqual(TEXT("One SFX_LASER_FIRE per bolt"), Sfx(TEXT("SFX_LASER_FIRE")), Bolts);
	R.W.Tick(0.5f);
	TestEqual(TEXT("Trigger released: no more"), Sfx(TEXT("SFX_LASER_FIRE")), Bolts);
	return true;
}

M3A_TEST(FAudLaserKill, "Test.M3Audio.Laser.EveryKillPlaysThePopOnceAndAMissPlaysNone")
bool FAudLaserKill::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R(ECustomerType::None, 600000.f);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	int32 Kills = 0;
	R.P->OnLaserKill.AddLambda([&Kills](const FLaserKillEvent&) { ++Kills; });
	R.W.Tick(0.5f);
	FStarcrustAudio::ClearEvents();
	FShipInput In = FlightTest::MakeInput(false);
	In.bLaser = true;
	R.P->SetDebugInput(In);
	R.W.Tick(1.0f);
	TestEqual(TEXT("An empty tunnel: no kill, no pop"), Sfx(TEXT("SFX_LASER_KILL_POP")), 0);
	R.PlaceAt(ETrafficType::SmallDebris, R.T->GetClosestDistanceAlongTunnel(R.P->GetActorLocation()) + 14000.f);
	R.W.Tick(1.2f);
	R.P->SetDebugInput(FlightTest::MakeInput(false));
	TestTrue(FString::Printf(TEXT("The debris was destroyed (set up, %d)"), Kills), Kills >= 1);
	TestEqual(TEXT("One SFX_LASER_KILL_POP per kill"), Sfx(TEXT("SFX_LASER_KILL_POP")), Kills);
	return true;
}

// ---------------------------------------------------------------- hull, scrap, gate

M3A_TEST(FAudHullHit, "Test.M3Audio.Hull.EveryHullHitThatLandsPlaysTheHitCueAndARefusedOneDoesNot")
bool FAudHullHit::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	R.W.Tick(0.2f);
	FStarcrustAudio::ClearEvents();
	const bool bFirst = R.P->ApplyHullDamage(10.f);
	TestTrue(TEXT("The first hit lands (set up)"), bFirst);
	TestEqual(TEXT("SFX_HULL_HIT once"), Sfx(TEXT("SFX_HULL_HIT")), 1);
	const bool bSecond = R.P->ApplyHullDamage(10.f);
	TestEqual(TEXT("A second call counts only if it landed (the post-hit invulnerability may refuse it)"), Sfx(TEXT("SFX_HULL_HIT")), 1 + (bSecond ? 1 : 0));
	R.W.Tick(2.f);
	const int32 Before = Sfx(TEXT("SFX_HULL_HIT"));
	TestTrue(TEXT("A hit after the invulnerability lands (set up)"), R.P->ApplyHullDamage(5.f));
	TestEqual(TEXT("and plays the cue"), Sfx(TEXT("SFX_HULL_HIT")), Before + 1);
	return true;
}

M3A_TEST(FAudScrapPickup, "Test.M3Audio.Scrap.EveryScrapPickupPlaysTheChimeOnce")
bool FAudScrapPickup::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	FStarcrustAudio::ClearEvents();
	R.P->NotifyScrapCollected(5);
	TestEqual(TEXT("One pickup, one chime"), Sfx(TEXT("SFX_SCRAP_PICKUP")), 1);
	R.P->NotifyScrapCollected(10);
	TestEqual(TEXT("Two pickups, two chimes"), Sfx(TEXT("SFX_SCRAP_PICKUP")), 2);
	R.P->NotifyScrapCollected(0);
	TestEqual(TEXT("A pickup worth nothing is silent"), Sfx(TEXT("SFX_SCRAP_PICKUP")), 2);
	return true;
}

M3A_TEST(FAudBoostGate, "Test.M3Audio.Gate.ACollectedBoostGatePlaysItsCueAndAMissedOneDoesNot")
bool FAudBoostGate::RunTest(const FString&)
{
	for (const float Y : { 0.f, 6000.f })
	{
		FAudioScope A;
		FQaTestWorld W;
		if (!TestTrue(TEXT("World"), W.IsReady())) { return false; }
		ACrustBucketPawn* P = W.Spawn<ACrustBucketPawn>(FVector::ZeroVector);
		ABoostGate* G = W.Spawn<ABoostGate>(FVector(11000.f, Y, 0.f));
		if (!TestTrue(TEXT("Pawn and gate"), P && G)) { return false; }
		FlightTest::Fly(P);
		FStarcrustAudio::ClearEvents();
		W.Tick(1.6f);
		const bool bHit = G->IsCollected();
		TestEqual(Y == 0.f ? TEXT("Through the gate (set up)") : TEXT("Far wide of the gate (set up)"), bHit, Y == 0.f);
		TestEqual(Y == 0.f ? TEXT("SFX_BOOST_GATE once") : TEXT("No cue for a missed gate"), Sfx(TEXT("SFX_BOOST_GATE")), bHit ? 1 : 0);
	}
	return true;
}

// ---------------------------------------------------------------- delivery

M3A_TEST(FAudDeliveryDropOnce, "Test.M3Audio.Delivery.TheDropCuePlaysOncePerDeliveryEvenIfTheRingIsCrossedAgain")
bool FAudDeliveryDropOnce::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	R.W.Tick(1.f);
	FStarcrustAudio::ClearEvents();
	R.Deliver();
	TestEqual(TEXT("SFX_DELIVERY_DROP_SUCCESS once"), Sfx(TEXT("SFX_DELIVERY_DROP_SUCCESS")), 1);
	R.Deliver();
	TestEqual(TEXT("A second crossing of the ring changes nothing"), Sfx(TEXT("SFX_DELIVERY_DROP_SUCCESS")), 1);
	TestEqual(TEXT("and plays no second sting"), Stings(), 1);
	return true;
}

// ---------------------------------------------------------------- the timer tick

namespace
{
	/** Skips the order timer down to Remaining seconds (the playtest exec), then lets one frame pass. */
	bool SkipTo(RatingTest::FRunRig& R, float Remaining)
	{
		UDeliveryOrder* O = R.T->GetActiveOrder();
		if (!O) { return false; }
		R.P->CbSkipTime(O->GetRemaining() - Remaining);
		R.W.Tick(RatingTest::Frame);
		return FMath::Abs(O->GetRemaining() - Remaining) < 0.5f;
	}
}

M3A_TEST(FAudTimerTick, "Test.M3Audio.Timer.TheLastTenSecondsTickOncePerSecondAndNotBefore")
bool FAudTimerTick::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R(ECustomerType::None, 600000.f);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	if (!TestTrue(TEXT("The timer skipped to 12.5 s (set up)"), SkipTo(R, 12.5f))) { return false; }
	FStarcrustAudio::ClearEvents();
	R.W.Tick(1.5f);
	TestTrue(FString::Printf(TEXT("About 11 s left (%.2f)"), R.T->GetActiveOrder()->GetRemaining()), R.T->GetActiveOrder()->GetRemaining() > 10.5f);
	TestEqual(TEXT("Above 10 s: no tick"), Sfx(TEXT("SFX_TIMER_TICK_LAST10")), 0);
	for (int32 i = 0; i < 60 * 12 && R.T->GetActiveOrder()->GetRemaining() > 0.6f && R.T->IsRunOn(); ++i) { R.W.Tick(RatingTest::Frame); }
	TestTrue(TEXT("The run is still on (set up)"), R.T->IsRunOn());
	const int32 Ticks = Sfx(TEXT("SFX_TIMER_TICK_LAST10"));
	TestTrue(FString::Printf(TEXT("About ten ticks for the last ten seconds (%d)"), Ticks), Ticks >= 9 && Ticks <= 11);
	return true;
}

M3A_TEST(FAudTimerTickPaused, "Test.M3Audio.Timer.NoTickWhileThePauseMenuIsUp")
bool FAudTimerTickPaused::RunTest(const FString&)
{
	FAudioScope A;
	RatingTest::FRunRig R(ECustomerType::None, 600000.f);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Start();
	if (!TestTrue(TEXT("The timer skipped to 8 s (set up)"), SkipTo(R, 8.f))) { return false; }
	R.T->SetRunPaused(true);
	FStarcrustAudio::ClearEvents();
	R.W.Tick(3.f);
	TestEqual(TEXT("Paused: silent"), Sfx(TEXT("SFX_TIMER_TICK_LAST10")), 0);
	R.T->SetRunPaused(false);
	R.W.Tick(2.f);
	TestTrue(FString::Printf(TEXT("Resumed: ticking again (%d)"), Sfx(TEXT("SFX_TIMER_TICK_LAST10"))), Sfx(TEXT("SFX_TIMER_TICK_LAST10")) >= 1);
	return true;
}
