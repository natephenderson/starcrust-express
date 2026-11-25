// T-053 (code task T-054): the laser. Written before the code exists, so this file does not compile until the Programmer adds the API below.
// Names are QA's; match them (or tell QA in a task note, never weaken a check).
// Design Doc: Laser, Traffic and obstacles (toughness table), Controls table (R2 / RT, left mouse), HUD (UI_HUD_LASER_COIL, UI_HUD_LASER_OVERHEATED).
//
// ADDITIONS to FShipInput (ShipFlightModel.h):
//   bool bLaser = false;      // fire is held this frame (what the IA_Laser binding sets); SetDebugInput(In) with bLaser drives the laser with no real input
//
// INPUT (CrustBucketPawn.cpp, the mapping context): action IA_Laser (name contains "Laser"; Boolean, held).
//   Gamepad_RightTriggerAxis counts as held past 30 percent pull (TUNE, like IA_Brake on the left trigger) and EKeys::LeftMouseButton. Both map to
//   Laser only. RightMouseButton stays the camera pan hold and maps to nothing else. (The old "RT unbound" tests were updated in this task.)
//   T-073: the camera pan is gone; RightMouseButton is the reticle nudge hold now (see ReticleLockTests.cpp). The aim along the nose below is the aim with the reticle CENTRED; the
//   Enforcer row in the indestructible list is untouched until T-076 makes Enforcers destructible (that task retires or changes it).
//
// ADDITIONS to ACrustBucketPawn (CrustBucketPawn.h):
//   struct FLaserBoltEvent { ATrafficObject* Target = nullptr;   // the first live object hit, null when the bolt hit nothing in range
//                            bool bBlocked = false;              // Target is indestructible: the bolt sparks off it, no damage
//                            bool bKilled = false; };           // this bolt destroyed Target
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnLaserBolt, const FLaserBoltEvent&);
//   FOnLaserBolt OnLaserBolt;   // broadcast once for EVERY bolt fired (hit or miss)
//   struct FLaserKillEvent { ETrafficType Type; bool bRaisesHeat = false;   // bRaisesHeat = the type's LaserRule is RaisesHeat (Civilian, Cargo)
//                            ATrafficObject* Object = nullptr; };
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnLaserKill, const FLaserKillEvent&);
//   FOnLaserKill OnLaserKill;   // broadcast once per object the laser destroys (debris and asteroids too, with bRaisesHeat false). The future heat system
//                               // (T-055) listens to it. Never broadcast for blocked hits or partial damage.
//   int32 GetCivilianKills() const;   // civilian and cargo ships destroyed by the laser this run (the offence count); 0 after a restart
//   float GetLaserCoil() const;       // 0..1, the laser coil
//   bool  IsLaserOverheated() const;  // locked out
//   UPROPERTY(EditAnywhere, Category = "Laser") float LaserFireRate = 5.f;          // bolts per second while fire is held
//   UPROPERTY(EditAnywhere, Category = "Laser") float LaserRangeCm = 15000.f;       // hitscan range from the ship's location along its nose
//   UPROPERTY(EditAnywhere, Category = "Laser") float LaserFullSeconds = 4.f;       // continuous fire fills the coil in this long: heat per bolt = 1 / (LaserFireRate * LaserFullSeconds)
//   UPROPERTY(EditAnywhere, Category = "Laser") float LaserCoolPerSec = 0.25f;      // coil cooling per second while NOT firing (also while locked out with fire held)
//   UPROPERTY(EditAnywhere, Category = "Laser") float LaserResumeFraction = 0.4f;   // locked out until the coil cools to this
//   Rules: the first bolt fires on the frame fire becomes held, then one every 1 / LaserFireRate while held (the rate limit also holds across a release
//   and re-press). Hitscan from GetActorLocation() along GetFlightModel().GetForward(): the nearest live (not destroyed) ATrafficObject whose collision
//   sphere (GetCollisionRadius()) the ray crosses within LaserRangeCm is hit; bolts stop there (no piercing). Boost gates, the tunnel shell, the pawn
//   itself and every other actor are ignored. No auto-aim.
//   A hit adds 1 to the object's hits taken; at GetToughness() hits it is destroyed. Indestructible objects (IsIndestructible()) take no hits: bBlocked.
//   Heat: each bolt adds 1 / (LaserFireRate * LaserFullSeconds) to the coil (clamped to 1), also on a miss. At 1 the laser locks out: no bolts, even with
//   fire held. While firing the coil does not cool; when not firing (or locked out) it cools by LaserCoolPerSec per second down to 0. A locked out laser
//   unlocks when the coil is at or below LaserResumeFraction, fire held or not.
//   ResetForRetry (so RestartRun) sets the coil to 0, clears the lockout and GetCivilianKills().
//
// ADDITIONS to ATrafficObject (TrafficObject.h):
//   int32 GetLaserHitsTaken() const;   // laser hits that counted (0 for indestructible ones)
//   bool  IsDestroyed() const;         // destroyed by the laser: hidden, GetActorEnableCollision() false, no OnPlayerCollision, invisible to bolts. The actor is
//                                      // removed (destroyed) within 3 s of the kill (Design Doc: debris cleans up after 3 seconds).
//   RestartRun respawns the placements, so destroyed traffic is back (fresh actors, IsDestroyed() false, hits taken 0).
//
// ADDITIONS to FCrustBucketHudData (CrustBucketHUD.h), filled by UpdateHudData(Pawn, Zone):
//   float LaserCoilFraction = 0.f;      // the pawn's GetLaserCoil()
//   bool  bLaserOverheated = false;     // the pawn's IsLaserOverheated()
//   FString LaserCoilLabel;             // GetUIText("UI_HUD_LASER_COIL") ("Laser Coil"), always
//   FString LaserOverheatedText;        // GetUIText("UI_HUD_LASER_OVERHEATED") ("Overheated") while locked out, "" otherwise
//
// NOT AUTOMATED (Director to playtest): the spark, the kill flash and sound, the crosshair flash, the red flash on heat targets, bolt visuals, the pop
// look of destroyed ships, how the coil bar looks and whether 5 bolts per second feels right.

#include "ControlsTestHelpers.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "CrustBucketHUD.h"
#include "WorldTestHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#define LASER_TEST(Class, Name) CONTROLS_TEST(Class, Name)

namespace LaserTest
{
	/** A straight tunnel with the ship settled at cruise. Traffic is placed ahead of the ship at the ship's own speed, so it holds its distance. */
	struct FRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		TArray<FLaserBoltEvent> Bolts;
		TArray<FLaserKillEvent> Kills;
		float Speed = 0.f;

		FRig()
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 10; ++i) { Pts.Add(FVector(12000.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			const FTransform S = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(S.GetLocation(), S.Rotator());
			if (!P) { return; }
			FlightTest::Fly(P);
			W.Tick(3.f);
			Speed = P->GetFlightModel().GetSpeed();
			P->OnLaserBolt.AddLambda([this](const FLaserBoltEvent& E) { Bolts.Add(E); });
			P->OnLaserKill.AddLambda([this](const FLaserKillEvent& E) { Kills.Add(E); });
		}

		bool Valid() const { return W.IsReady() && T && P; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }

		/** A traffic object AheadCm in front of the ship that moves with it (same speed), so the gap holds. */
		ATrafficObject* Place(ETrafficType Type, float AheadCm, ETunnelLane Lane = ETunnelLane::Centre)
		{
			ATrafficObject* O = W.Spawn<ATrafficObject>();
			if (O) { O->InitOnTrack(T, Type, Lane, Dist() + AheadCm, Speed); }
			return O;
		}

		void Hold(bool bFire) const
		{
			FShipInput In = FlightTest::MakeInput();
			In.bLaser = bFire;
			P->SetDebugInput(In);
		}

		/** Holds fire for Seconds, then lets go. */
		void Fire(float Seconds)
		{
			Hold(true);
			W.Tick(Seconds);
			Hold(false);
		}

		/** Holds fire frame by frame until exactly N more bolts were fired, then lets go. False if it took more than 10 s. */
		bool FireBolts(int32 N)
		{
			const int32 Target = Bolts.Num() + N;
			Hold(true);
			for (int32 i = 0; i < 600 && Bolts.Num() < Target; ++i) { W.Tick(1.f / 60.f); }
			Hold(false);
			return Bolts.Num() == Target;
		}

		/** Holds fire until the laser locks out (or 15 s pass). Fire stays held. */
		bool FireUntilOverheated()
		{
			Hold(true);
			for (int32 i = 0; i < 900 && !P->IsLaserOverheated(); ++i) { W.Tick(1.f / 60.f); }
			return P->IsLaserOverheated();
		}

		void Idle(float Seconds) { Hold(false); W.Tick(Seconds); }

		int32 Hits(const ATrafficObject* O) const
		{
			int32 N = 0;
			for (const FLaserBoltEvent& E : Bolts) { if (E.Target == O) { ++N; } }
			return N;
		}
	};

	struct FToughRow { ETrafficType Type; int32 Hits; const TCHAR* Name; };
	const FToughRow Destructible[4] = {
		{ ETrafficType::SmallDebris,    1, TEXT("Small debris") },
		{ ETrafficType::Civilian,       2, TEXT("Civilian ship") },
		{ ETrafficType::MediumAsteroid, 4, TEXT("Medium asteroid") },
		{ ETrafficType::Cargo,          4, TEXT("Cargo ship") },
	};
	const FToughRow Indestructible[3] = {
		{ ETrafficType::LargeAsteroid, 0, TEXT("Large asteroid") },
		{ ETrafficType::StarCruiser,   0, TEXT("Star cruiser") },
		{ ETrafficType::Enforcer,      0, TEXT("Enforcer cruiser") },
	};

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	/** A local player with a possessed pawn, counting bolts, for the real-input tests. */
	struct FInputRig
	{
		FQaPlayerWorld W;
		ACrustBucketPawn* P = nullptr;
		int32 Bolts = 0;
		bool Init(FAutomationTestBase& T)
		{
			if (!CtlTest::Setup(T, W, P)) { return false; }
			P->OnLaserBolt.AddLambda([this](const FLaserBoltEvent&) { ++Bolts; });
			return true;
		}
	};
}
using namespace LaserTest;

// ---------------------------------------------------------------- input

LASER_TEST(FLaserMap, "Test.Laser.Input.MapRightTriggerAndLeftMouseToTheLaserOnly")
bool FLaserMap::RunTest(const FString&)
{
	FQaPlayerWorld W;
	ACrustBucketPawn* P = nullptr;
	if (!CtlTest::Setup(*this, W, P)) { return false; }
	CtlTest::FReleaseAll Guard(W);
	for (const FKey& K : { FKey(EKeys::Gamepad_RightTriggerAxis), FKey(EKeys::LeftMouseButton) })
	{
		const TArray<FString> Names = CtlTest::ActionNamesForKey(W.GetEnhancedInput(), K);
		TestTrue(FString::Printf(TEXT("%s maps to the laser (got: %s)"), *K.ToString(), *CtlTest::Join(Names)), CtlTest::AnyNameContains(Names, TEXT("Laser")));
		TestEqual(FString::Printf(TEXT("%s maps to nothing else (got: %s)"), *K.ToString(), *CtlTest::Join(Names)), Names.Num(), 1);
	}
	return true;
}

// T-073: was RightMouseButtonStaysFreeForTheCameraPan; the right mouse button is the reticle nudge hold now (the camera pan is gone).
LASER_TEST(FLaserRmbFree, "Test.Laser.Input.RightMouseButtonIsTheReticleNudgeNotTheLaser")
bool FLaserRmbFree::RunTest(const FString&)
{
	FInputRig R;
	if (!R.Init(*this)) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	const TArray<FString> Names = CtlTest::ActionNamesForKey(R.W.GetEnhancedInput(), EKeys::RightMouseButton);
	TestTrue(FString::Printf(TEXT("RMB nudges the reticle (got: %s)"), *CtlTest::Join(Names)), CtlTest::AnyNameContains(Names, TEXT("Reticle")));
	TestFalse(TEXT("RMB is not the laser"), CtlTest::AnyNameContains(Names, TEXT("Laser")));
	R.W.Press(EKeys::RightMouseButton);
	CtlTest::Wait(R.W, 1.f);
	R.W.Release(EKeys::RightMouseButton);
	TestEqual(TEXT("Holding RMB fires nothing"), R.Bolts, 0);
	return true;
}

LASER_TEST(FLaserLmbFires, "Test.Laser.Input.LeftMouseButtonFiresWhileHeld")
bool FLaserLmbFires::RunTest(const FString&)
{
	FInputRig R;
	if (!R.Init(*this)) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	R.W.Press(EKeys::LeftMouseButton);
	CtlTest::Wait(R.W, 1.f);
	const int32 Held = R.Bolts;
	R.W.Release(EKeys::LeftMouseButton);
	TestTrue(FString::Printf(TEXT("Holding LMB for 1 s fired bolts (%d)"), Held), Held >= 3 && Held <= 7);
	CtlTest::Wait(R.W, 1.f);
	TestEqual(TEXT("Released: no more bolts"), R.Bolts, Held);
	return true;
}

LASER_TEST(FLaserRtFires, "Test.Laser.Input.RightTriggerFiresPastThirtyPercentOnly")
bool FLaserRtFires::RunTest(const FString&)
{
	FInputRig R;
	if (!R.Init(*this)) { return false; }
	CtlTest::FReleaseAll Guard(R.W);
	CtlTest::FSticks S;
	S.RT = 0.2f;
	CtlTest::Run(R.W, S, 1.f);
	TestEqual(TEXT("RT at 20 percent fires nothing"), R.Bolts, 0);
	S.RT = 0.5f;
	CtlTest::Run(R.W, S, 1.f);
	const int32 Held = R.Bolts;
	TestTrue(FString::Printf(TEXT("RT at 50 percent for 1 s fires (%d)"), Held), Held >= 3 && Held <= 7);
	S.RT = 0.f;
	CtlTest::Run(R.W, S, 1.f);
	TestEqual(TEXT("RT released: no more bolts"), R.Bolts, Held);
	return true;
}

// ---------------------------------------------------------------- fire rate

LASER_TEST(FLaserDefaults, "Test.Laser.Tunables.DefaultsMatchTheDesignDoc")
bool FLaserDefaults::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestEqual(TEXT("5 bolts per second"), R.P->LaserFireRate, 5.f);
	TestEqual(TEXT("Full in 4 s"), R.P->LaserFullSeconds, 4.f);
	TestEqual(TEXT("Cools at 0.25 per second"), R.P->LaserCoolPerSec, 0.25f);
	TestEqual(TEXT("Resumes at 40 percent"), R.P->LaserResumeFraction, 0.4f);
	TestTrue(TEXT("A positive range"), R.P->LaserRangeCm > 0.f);
	TestEqual(TEXT("Coil starts empty"), R.P->GetLaserCoil(), 0.f);
	TestFalse(TEXT("Not overheated"), R.P->IsLaserOverheated());
	TestEqual(TEXT("No civilian kills"), R.P->GetCivilianKills(), 0);
	return true;
}

LASER_TEST(FLaserRate, "Test.Laser.Fire.HoldingFireMakesAboutFiveBoltsPerSecond")
bool FLaserRate::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Fire(2.f);
	const float Expect = R.P->LaserFireRate * 2.f;
	TestTrue(FString::Printf(TEXT("2 s of fire made %d bolts (expect about %f)"), R.Bolts.Num(), Expect), FMath::Abs(R.Bolts.Num() - Expect) <= 1.5f);
	return true;
}

LASER_TEST(FLaserFirstBolt, "Test.Laser.Fire.TheFirstBoltFiresWhenFireIsPressedNotOneBoltPerFrame")
bool FLaserFirstBolt::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Hold(true);
	R.W.Tick(3.f / 60.f);
	TestEqual(TEXT("Three frames of fire: one bolt (the rate limits it)"), R.Bolts.Num(), 1);
	return true;
}

LASER_TEST(FLaserStops, "Test.Laser.Fire.ReleasingStopsFiringAndNothingFiresWithoutInput")
bool FLaserStops::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Idle(2.f);
	TestEqual(TEXT("Hands off: no bolts"), R.Bolts.Num(), 0);
	R.Fire(1.f);
	const int32 N = R.Bolts.Num();
	TestTrue(TEXT("Fired while held"), N >= 3);
	R.Idle(2.f);
	TestEqual(TEXT("Released: no more bolts"), R.Bolts.Num(), N);
	R.Fire(0.05f);
	TestTrue(TEXT("A short press can fire again"), R.Bolts.Num() > N);
	return true;
}

// ---------------------------------------------------------------- aim and range

LASER_TEST(FLaserAheadHit, "Test.Laser.Aim.ATargetDeadAheadIsHit")
bool FLaserAheadHit::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::MediumAsteroid, 8000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	TestTrue(TEXT("One bolt"), R.FireBolts(1));
	TestTrue(TEXT("The bolt hit it"), R.Bolts.Num() == 1 && R.Bolts[0].Target == O);
	TestEqual(TEXT("It took one hit"), O->GetLaserHitsTaken(), 1);
	return true;
}

LASER_TEST(FLaserSideMiss, "Test.Laser.Aim.ATargetToTheSideIsNotHitAndThereIsNoAutoAim")
bool FLaserSideMiss::RunTest(const FString&)
{
	for (ETunnelLane Lane : { ETunnelLane::Left, ETunnelLane::Right, ETunnelLane::Top, ETunnelLane::Bottom })
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(ETrafficType::SmallDebris, 8000.f, Lane);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		R.Fire(1.f);
		TestTrue(TEXT("Bolts were fired"), R.Bolts.Num() >= 3);
		TestEqual(FString::Printf(TEXT("Lane %d: no bolt hit the object beside the nose"), static_cast<int32>(Lane)), R.Hits(O), 0);
		TestEqual(TEXT("It took no damage"), O->GetLaserHitsTaken(), 0);
		TestFalse(TEXT("Not destroyed"), O->IsDestroyed());
		for (const FLaserBoltEvent& E : R.Bolts) { TestTrue(TEXT("Every bolt missed"), E.Target == nullptr && !E.bBlocked && !E.bKilled); }
	}
	return true;
}

LASER_TEST(FLaserRange, "Test.Laser.Aim.RangeIsTheTunableInsideHitsOutsideMisses")
bool FLaserRange::RunTest(const FString&)
{
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* In = R.Place(ETrafficType::MediumAsteroid, R.P->LaserRangeCm - 2000.f);
		if (!TestNotNull(TEXT("Object"), In)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(1));
		TestEqual(TEXT("Just inside the range: hit"), R.Hits(In), 1);
	}
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Out = R.Place(ETrafficType::MediumAsteroid, R.P->LaserRangeCm + 2000.f);
		if (!TestNotNull(TEXT("Object"), Out)) { return false; }
		R.Fire(1.f);
		TestEqual(TEXT("Just beyond the range: no hit"), R.Hits(Out), 0);
	}
	{
		// The tunable really is the range: shorten it and a target that was inside is out; lengthen it and it is hit.
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		const float Half = R.P->LaserRangeCm * 0.5f;
		R.P->LaserRangeCm = Half;
		ATrafficObject* A = R.Place(ETrafficType::MediumAsteroid, Half + 2000.f);
		if (!TestNotNull(TEXT("Object"), A)) { return false; }
		R.Fire(1.f);
		TestEqual(TEXT("Beyond the shortened range: no hit"), R.Hits(A), 0);
		R.Idle(0.3f);
		R.P->LaserRangeCm = Half + 4000.f;
		R.Fire(0.5f);
		TestTrue(TEXT("After lengthening it: hit"), R.Hits(A) >= 1);
	}
	return true;
}

// ---------------------------------------------------------------- toughness

LASER_TEST(FLaserToughness, "Test.Laser.Toughness.DebrisOneCivilianTwoMediumAsteroidAndCargoFour")
bool FLaserToughness::RunTest(const FString&)
{
	for (const FToughRow& Row : Destructible)
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 8000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestEqual(FString::Printf(TEXT("%s: toughness data"), Row.Name), O->GetToughness(), Row.Hits);
		if (Row.Hits > 1)
		{
			TestTrue(TEXT("Fired"), R.FireBolts(Row.Hits - 1));
			TestFalse(FString::Printf(TEXT("%s survives %d bolts"), Row.Name, Row.Hits - 1), O->IsDestroyed());
			TestEqual(FString::Printf(TEXT("%s hits taken"), Row.Name), O->GetLaserHitsTaken(), Row.Hits - 1);
			TestEqual(TEXT("No kill yet"), R.Kills.Num(), 0);
			R.Idle(0.3f);   // let the rate limit pass so the last bolt is a fresh press
		}
		TestTrue(TEXT("Fired the last bolt"), R.FireBolts(1));
		TestTrue(FString::Printf(TEXT("%s is destroyed by bolt %d"), Row.Name, Row.Hits), O->IsDestroyed());
		TestTrue(TEXT("The last bolt reports the kill"), R.Bolts.Num() >= 1 && R.Bolts.Last().Target == O && R.Bolts.Last().bKilled && !R.Bolts.Last().bBlocked);
		TestEqual(TEXT("One kill event"), R.Kills.Num(), 1);
	}
	return true;
}

LASER_TEST(FLaserIndestructible, "Test.Laser.Toughness.LargeAsteroidStarCruiserAndEnforcerBlockBoltsAndNeverDie")
bool FLaserIndestructible::RunTest(const FString&)
{
	for (const FToughRow& Row : Indestructible)
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 9000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestTrue(FString::Printf(TEXT("%s is indestructible data"), Row.Name), O->IsIndestructible());
		TestTrue(TEXT("Fired 12 bolts"), R.FireBolts(12));
		int32 Blocked = 0;
		for (const FLaserBoltEvent& E : R.Bolts) { if (E.Target == O && E.bBlocked && !E.bKilled) { ++Blocked; } }
		TestEqual(FString::Printf(TEXT("%s: every bolt registers as a blocked hit"), Row.Name), Blocked, 12);
		TestFalse(FString::Printf(TEXT("%s never dies"), Row.Name), O->IsDestroyed());
		TestEqual(TEXT("It takes no hits"), O->GetLaserHitsTaken(), 0);
		TestEqual(TEXT("No kill events"), R.Kills.Num(), 0);
		TestEqual(TEXT("No offence"), R.P->GetCivilianKills(), 0);
	}
	return true;
}

// ---------------------------------------------------------------- what bolts stop at, pass through and never hurt

LASER_TEST(FLaserNoPierce, "Test.Laser.Bolts.StopAtTheFirstObjectAndDoNotPierce")
bool FLaserNoPierce::RunTest(const FString&)
{
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Front = R.Place(ETrafficType::MediumAsteroid, 8000.f);
		ATrafficObject* Back = R.Place(ETrafficType::SmallDebris, 12000.f);
		if (!TestTrue(TEXT("Objects"), Front && Back)) { return false; }
		TestTrue(TEXT("Fired 3"), R.FireBolts(3));
		TestEqual(TEXT("The front asteroid took all 3"), R.Hits(Front), 3);
		TestEqual(TEXT("The debris behind it took none"), R.Hits(Back), 0);
		TestFalse(TEXT("The debris behind is alive"), Back->IsDestroyed());
	}
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* Wall = R.Place(ETrafficType::LargeAsteroid, 8000.f);
		ATrafficObject* Back = R.Place(ETrafficType::SmallDebris, 12000.f);
		if (!TestTrue(TEXT("Objects"), Wall && Back)) { return false; }
		TestTrue(TEXT("Fired 6"), R.FireBolts(6));
		TestEqual(TEXT("A large asteroid stops every bolt"), R.Hits(Wall), 6);
		TestEqual(TEXT("Nothing reaches the debris behind it"), R.Hits(Back), 0);
		TestFalse(TEXT("The debris behind is alive"), Back->IsDestroyed());
	}
	return true;
}

LASER_TEST(FLaserGates, "Test.Laser.Bolts.PassThroughBoostGates")
bool FLaserGates::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ABoostGate* Gate = R.W.Spawn<ABoostGate>();
	if (!TestNotNull(TEXT("Gate"), Gate)) { return false; }
	Gate->InitOnTrack(R.T, ETunnelLane::Centre, R.Dist() + 5000.f);
	ATrafficObject* Behind = R.Place(ETrafficType::SmallDebris, 10000.f);
	if (!TestNotNull(TEXT("Debris"), Behind)) { return false; }
	TestTrue(TEXT("Fired"), R.FireBolts(1));
	TestTrue(TEXT("The bolt went through the gate and killed the debris behind it"), R.Hits(Behind) == 1 && Behind->IsDestroyed());
	TestFalse(TEXT("The gate was not collected by a bolt"), Gate->IsCollected());
	// The gate alone in the line of fire: the bolt hits nothing.
	R.Idle(0.3f);
	const int32 Before = R.Bolts.Num();
	TestTrue(TEXT("Fired again"), R.FireBolts(1));
	TestTrue(TEXT("With the debris gone the bolt hits nothing"), R.Bolts.Num() == Before + 1 && R.Bolts.Last().Target == nullptr && !R.Bolts.Last().bBlocked);
	return true;
}

LASER_TEST(FLaserHarmless, "Test.Laser.Bolts.NeverHurtThePlayerOrTheTunnelShell")
bool FLaserHarmless::RunTest(const FString&)
{
	{
		// Blocked bolts at a large asteroid right ahead.
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Place(ETrafficType::LargeAsteroid, 6000.f);
		R.Fire(1.f);
		R.Idle(0.5f);
		TestTrue(TEXT("Bolts were fired"), R.Bolts.Num() >= 3);
		TestEqual(TEXT("Hull untouched"), R.P->GetHull(), R.P->GetMaxHull());
		TestFalse(TEXT("No invulnerability window was started"), R.P->IsInvulnerable());
		TestEqual(TEXT("No wall hit counted"), R.T->GetWallHitCount(), 0);
		TestFalse(TEXT("Not blown up"), R.P->IsBlownUp());
	}
	{
		// A clear shot down the tunnel: the bolts reach the end of their range (the shell and the rest are not targets).
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.Fire(2.f);
		TestTrue(TEXT("Bolts were fired"), R.Bolts.Num() >= 8);
		TestEqual(TEXT("Hull untouched"), R.P->GetHull(), R.P->GetMaxHull());
		TestEqual(TEXT("No wall hit counted"), R.T->GetWallHitCount(), 0);
		for (const FLaserBoltEvent& E : R.Bolts) { TestTrue(TEXT("A clear shot hits nothing"), E.Target == nullptr && !E.bBlocked && !E.bKilled); }
	}
	return true;
}

// ---------------------------------------------------------------- the laser coil

LASER_TEST(FCoilBolt, "Test.Laser.Coil.EachBoltAddsHeatAndFiringDoesNotCool")
bool FCoilBolt::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	const float PerBolt = 1.f / (R.P->LaserFireRate * R.P->LaserFullSeconds);
	TestTrue(TEXT("One bolt"), R.FireBolts(1));
	TestNearlyEqual(TEXT("One bolt adds one bolt of heat"), R.P->GetLaserCoil(), PerBolt, PerBolt * 0.3f);
	R.Idle(4.f);
	TestEqual(TEXT("Cooled back to empty"), R.P->GetLaserCoil(), 0.f);
	TestTrue(TEXT("Five bolts"), R.FireBolts(5));
	TestNearlyEqual(TEXT("Five bolts: five bolts of heat (no cooling while firing)"), R.P->GetLaserCoil(), 5.f * PerBolt, 0.06f);
	return true;
}

LASER_TEST(FCoilFill, "Test.Laser.Coil.ContinuousFireFillsItInAboutFourSeconds")
bool FCoilFill::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Hold(true);
	R.W.Tick(3.f);
	TestFalse(TEXT("Not overheated at 3 s"), R.P->IsLaserOverheated());
	TestNearlyEqual(TEXT("Coil about 0.75 at 3 s"), R.P->GetLaserCoil(), 0.75f, 0.12f);
	R.W.Tick(1.0f);
	TestTrue(TEXT("Overheated by 4 s"), R.P->IsLaserOverheated());
	TestTrue(FString::Printf(TEXT("Coil is at the top (%f)"), R.P->GetLaserCoil()), R.P->GetLaserCoil() > 0.85f);
	const float Expect = R.P->LaserFireRate * R.P->LaserFullSeconds;
	TestTrue(FString::Printf(TEXT("About %f bolts filled the coil (got %d)"), Expect, R.Bolts.Num()), FMath::Abs(R.Bolts.Num() - Expect) <= 2.f);
	return true;
}

LASER_TEST(FCoilLockout, "Test.Laser.Coil.LockedOutAtFullFiresNothingButKeepsCooling")
bool FCoilLockout::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("Overheated after continuous fire"), R.FireUntilOverheated())) { return false; }
	const int32 AtLockout = R.Bolts.Num();
	const float CoilAtLockout = R.P->GetLaserCoil();
	TestTrue(TEXT("The coil is full at the lockout"), CoilAtLockout > 0.9f);
	R.W.Tick(0.5f);   // fire still held
	TestEqual(TEXT("Fire held while locked out: no bolts"), R.Bolts.Num(), AtLockout);
	TestTrue(FString::Printf(TEXT("The coil keeps cooling with fire held (%f to %f)"), CoilAtLockout, R.P->GetLaserCoil()), R.P->GetLaserCoil() < CoilAtLockout - 0.06f);
	TestTrue(TEXT("Still overheated"), R.P->IsLaserOverheated());
	return true;
}

LASER_TEST(FCoilLockoutHold, "Test.Laser.Coil.StaysLockedOutAfterReleaseUntilItCoolsToFortyPercent")
bool FCoilLockoutHold::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("Overheated"), R.FireUntilOverheated())) { return false; }
	R.Hold(false);
	TestTrue(TEXT("Coil is full at the lockout"), R.P->GetLaserCoil() > 0.9f);
	R.W.Tick(1.f);
	TestTrue(FString::Printf(TEXT("1 s later still overheated (coil %f)"), R.P->GetLaserCoil()), R.P->IsLaserOverheated());
	TestNearlyEqual(TEXT("Cooling 0.25 per second"), R.P->GetLaserCoil(), 1.f - R.P->LaserCoolPerSec, 0.08f);
	// A press while locked out does nothing (it takes 0.3 s: coil about 0.675 after).
	const int32 N = R.Bolts.Num();
	R.Fire(0.3f);
	TestEqual(TEXT("A press while locked out fires nothing"), R.Bolts.Num(), N);
	// From 0.675 to 0.4 takes 1.1 s more: after 0.6 s it is still locked, after 0.8 s more it is free.
	R.Idle(0.6f);
	TestTrue(FString::Printf(TEXT("Still overheated at coil %f"), R.P->GetLaserCoil()), R.P->IsLaserOverheated() && R.P->GetLaserCoil() > R.P->LaserResumeFraction);
	R.Idle(0.8f);
	TestFalse(FString::Printf(TEXT("Cooled to %f: no longer overheated"), R.P->GetLaserCoil()), R.P->IsLaserOverheated());
	TestTrue(TEXT("Coil is around the resume level or below"), R.P->GetLaserCoil() <= R.P->LaserResumeFraction + 0.05f);
	R.Fire(0.1f);
	TestTrue(TEXT("Fires again"), R.Bolts.Num() > N);
	return true;
}

LASER_TEST(FCoilResumeHeld, "Test.Laser.Coil.HoldingFireThroughTheLockoutResumesAtFortyPercent")
bool FCoilResumeHeld::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("Overheated"), R.FireUntilOverheated())) { return false; }
	const int32 AtLockout = R.Bolts.Num();
	R.W.Tick(2.0f);   // cooling 1 to about 0.5
	TestEqual(TEXT("Nothing fired for 2 s of locked out fire"), R.Bolts.Num(), AtLockout);
	R.W.Tick(1.0f);   // passes 0.4 about 0.4 s into this
	TestTrue(TEXT("Fire never let go: it resumes on its own after the cooldown"), R.Bolts.Num() > AtLockout);
	return true;
}

LASER_TEST(FCoilCool, "Test.Laser.Coil.CoolsAtTheTunableRateWhenNotFiringAndNeverBelowZero")
bool FCoilCool::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.Fire(2.f);
	const float After = R.P->GetLaserCoil();
	TestNearlyEqual(TEXT("2 s of fire: about 0.5"), After, 0.5f, 0.1f);
	R.Idle(1.f);
	TestNearlyEqual(TEXT("1 s idle: 0.25 less"), R.P->GetLaserCoil(), After - R.P->LaserCoolPerSec, 0.06f);
	R.P->LaserCoolPerSec = 0.5f;
	const float Mid = R.P->GetLaserCoil();
	R.Idle(0.4f);
	TestNearlyEqual(TEXT("The tunable sets the rate"), R.P->GetLaserCoil(), FMath::Max(0.f, Mid - 0.2f), 0.06f);
	R.Idle(5.f);
	TestEqual(TEXT("Never below 0"), R.P->GetLaserCoil(), 0.f);
	TestFalse(TEXT("Not overheated"), R.P->IsLaserOverheated());
	return true;
}

// ---------------------------------------------------------------- the offence hook for the heat system

LASER_TEST(FOffenceShips, "Test.Laser.Offence.DestroyingACivilianOrCargoShipRaisesHeat")
bool FOffenceShips::RunTest(const FString&)
{
	for (const FToughRow& Row : { Destructible[1], Destructible[3] })
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 8000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestTrue(TEXT("Fired all but the last bolt"), R.FireBolts(Row.Hits - 1));
		TestEqual(FString::Printf(TEXT("%s: damaged but not destroyed: no offence yet"), Row.Name), R.Kills.Num(), 0);
		TestEqual(TEXT("No civilian kill yet"), R.P->GetCivilianKills(), 0);
		R.Idle(0.3f);
		TestTrue(TEXT("Last bolt"), R.FireBolts(1));
		if (!TestEqual(FString::Printf(TEXT("%s: one kill event"), Row.Name), R.Kills.Num(), 1)) { return false; }
		TestTrue(TEXT("It raises heat"), R.Kills[0].bRaisesHeat);
		TestTrue(TEXT("It names the type and the object"), R.Kills[0].Type == Row.Type && R.Kills[0].Object == O);
		TestEqual(TEXT("Civilian kill count"), R.P->GetCivilianKills(), 1);
	}
	return true;
}

LASER_TEST(FOffenceFree, "Test.Laser.Offence.DestroyingDebrisOrAnAsteroidIsFree")
bool FOffenceFree::RunTest(const FString&)
{
	for (const FToughRow& Row : { Destructible[0], Destructible[2] })
	{
		FRig R;
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 8000.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		TestTrue(TEXT("Fired"), R.FireBolts(Row.Hits));
		TestTrue(FString::Printf(TEXT("%s destroyed"), Row.Name), O->IsDestroyed());
		for (const FLaserKillEvent& E : R.Kills) { TestFalse(FString::Printf(TEXT("%s: no heat"), Row.Name), E.bRaisesHeat); }
		TestEqual(FString::Printf(TEXT("%s: no offence counted"), Row.Name), R.P->GetCivilianKills(), 0);
	}
	return true;
}

LASER_TEST(FOffenceMissed, "Test.Laser.Offence.AShipBesideTheNoseIsNeverAnOffence")
bool FOffenceMissed::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::Civilian, 8000.f, ETunnelLane::Left);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	R.Fire(2.f);
	TestEqual(TEXT("No kill"), R.Kills.Num(), 0);
	TestEqual(TEXT("No offence"), R.P->GetCivilianKills(), 0);
	TestEqual(TEXT("Untouched"), O->GetLaserHitsTaken(), 0);
	return true;
}

// ---------------------------------------------------------------- destroyed objects go away

LASER_TEST(FDestroyedNoCollide, "Test.Laser.Destroy.ADestroyedObjectNoLongerCollidesWithTheShip")
bool FDestroyedNoCollide::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	// A static asteroid in the ship's way (speed 0), shot down, then flown through.
	ATrafficObject* O = R.W.Spawn<ATrafficObject>();
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	O->InitOnTrack(R.T, ETrafficType::MediumAsteroid, ETunnelLane::Centre, R.Dist() + R.P->LaserRangeCm * 0.9f, 0.f);
	int32 Collisions = 0;
	O->OnPlayerCollision.AddLambda([&Collisions](const FTrafficCollisionEvent&) { ++Collisions; });
	const float Hull = R.P->GetHull();
	R.Hold(true);
	for (int32 i = 0; i < 300 && !O->IsDestroyed(); ++i) { R.W.Tick(1.f / 60.f); }
	R.Hold(false);
	if (!TestTrue(TEXT("The asteroid was shot down before the ship got there"), O->IsDestroyed())) { return false; }
	R.W.Tick(4.f);   // the ship flies through where it was
	TestEqual(TEXT("No collision event"), Collisions, 0);
	TestEqual(TEXT("Hull untouched"), R.P->GetHull(), Hull);
	return true;
}

LASER_TEST(FDestroyedNoBlock, "Test.Laser.Destroy.ADestroyedObjectNoLongerBlocksBolts")
bool FDestroyedNoBlock::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* Front = R.Place(ETrafficType::SmallDebris, 8000.f);
	ATrafficObject* Back = R.Place(ETrafficType::Civilian, 12000.f);
	if (!TestTrue(TEXT("Objects"), Front && Back)) { return false; }
	TestTrue(TEXT("Fired 3"), R.FireBolts(3));
	TestTrue(TEXT("Front debris died on bolt 1"), R.Bolts[0].Target == Front && R.Bolts[0].bKilled);
	TestEqual(TEXT("Bolts 2 and 3 went on to the ship behind it"), R.Hits(Back), 2);
	TestTrue(TEXT("The ship behind is destroyed"), Back->IsDestroyed());
	return true;
}

LASER_TEST(FDestroyedCleanup, "Test.Laser.Destroy.DebrisCleansUpWithinThreeSeconds")
bool FDestroyedCleanup::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::SmallDebris, 8000.f);
	if (!TestNotNull(TEXT("Object"), O)) { return false; }
	TWeakObjectPtr<ATrafficObject> Weak(O);
	TestTrue(TEXT("Fired"), R.FireBolts(1));
	TestTrue(TEXT("Destroyed"), O->IsDestroyed());
	TestFalse(TEXT("Collision is off from the first frame"), O->GetActorEnableCollision());
	R.Idle(3.3f);
	TestFalse(TEXT("The actor is removed within 3 s"), Weak.IsValid());
	return true;
}

// ---------------------------------------------------------------- run restart

LASER_TEST(FRestart, "Test.Laser.Restart.RestartRunResetsTheCoilAndRestoresDestroyedTraffic")
bool FRestart::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	FTunnelTrafficPlacement Civ;
	Civ.Type = ETrafficType::Civilian;
	Civ.DistanceCm = 30000.f * FlightTest::CruiseScale();   // T-071: past the safe start (5 s of the new cruise speed)
	Civ.Lane = ETunnelLane::Centre;
	Civ.SpeedCmPerSec = 0.f;
	R.T->TrafficPlacements.Add(Civ);
	R.T->StartRun(100);
	R.T->RestartRun();   // spawns the placement and puts the ship back at the start
	ATrafficObject* O = R.T->GetSpawnedTraffic().Num() == 1 ? R.T->GetSpawnedTraffic()[0] : nullptr;
	if (!TestNotNull(TEXT("One spawned civilian"), O)) { return false; }
	// Fly up to just inside the range, then shoot it down (static, the ship closes in at cruise).
	for (int32 i = 0; i < 900 && O->GetDistanceAlongTunnel() - R.Dist() > R.P->LaserRangeCm - 1500.f; ++i) { R.W.Tick(1.f / 60.f); }
	R.Hold(true);
	for (int32 i = 0; i < 300 && R.P->GetCivilianKills() == 0; ++i) { R.W.Tick(1.f / 60.f); }
	R.Hold(false);
	TestTrue(TEXT("Civilian destroyed"), O->IsDestroyed());
	TestEqual(TEXT("One offence"), R.P->GetCivilianKills(), 1);
	TestTrue(TEXT("The coil has heat"), R.P->GetLaserCoil() > 0.f);

	R.T->RestartRun();
	TestEqual(TEXT("Coil back to 0"), R.P->GetLaserCoil(), 0.f);
	TestFalse(TEXT("Not overheated"), R.P->IsLaserOverheated());
	TestEqual(TEXT("Offence count cleared"), R.P->GetCivilianKills(), 0);
	if (!TestEqual(TEXT("Traffic is back"), R.T->GetSpawnedTraffic().Num(), 1)) { return false; }
	ATrafficObject* Fresh = R.T->GetSpawnedTraffic()[0];
	TestTrue(TEXT("It is alive and untouched"), IsValid(Fresh) && !Fresh->IsDestroyed() && Fresh->GetLaserHitsTaken() == 0);
	return true;
}

LASER_TEST(FRestartLockout, "Test.Laser.Restart.RestartRunClearsAnOverheatedLockout")
bool FRestartLockout::RunTest(const FString&)
{
	FRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StartRun(100);
	if (!TestTrue(TEXT("Overheated"), R.FireUntilOverheated())) { return false; }
	R.Hold(false);
	R.T->RestartRun();
	TestEqual(TEXT("Coil 0"), R.P->GetLaserCoil(), 0.f);
	TestFalse(TEXT("Lockout cleared"), R.P->IsLaserOverheated());
	const int32 N = R.Bolts.Num();
	R.Fire(0.2f);
	TestTrue(TEXT("Fires right away after the retry"), R.Bolts.Num() > N);
	return true;
}

// ---------------------------------------------------------------- HUD data

LASER_TEST(FLaserHud, "Test.Hud.Laser.CoilBarShowsTheFractionAndTheOverheatedFlag")
bool FLaserHud::RunTest(const FString&)
{
	FRig R;
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Empty coil"), Hud->GetHudData().LaserCoilFraction, 0.f);
	TestFalse(TEXT("Not overheated"), Hud->GetHudData().bLaserOverheated);
	TestTrue(TEXT("No overheated text"), Hud->GetHudData().LaserOverheatedText.IsEmpty());
	TestEqual(TEXT("Label from UI_HUD_LASER_COIL"), Hud->GetHudData().LaserCoilLabel, Ui(TEXT("UI_HUD_LASER_COIL")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().LaserCoilLabel.IsEmpty() || Hud->GetHudData().LaserCoilLabel == TEXT("UI_HUD_LASER_COIL"));

	R.Fire(2.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("Fraction follows the pawn"), Hud->GetHudData().LaserCoilFraction, R.P->GetLaserCoil(), 0.001f);
	TestTrue(TEXT("Partly full"), Hud->GetHudData().LaserCoilFraction > 0.3f && Hud->GetHudData().LaserCoilFraction < 0.8f);
	TestFalse(TEXT("Still not overheated"), Hud->GetHudData().bLaserOverheated);

	R.FireUntilOverheated();
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Overheated flag"), Hud->GetHudData().bLaserOverheated);
	TestEqual(TEXT("Overheated text from UI_HUD_LASER_OVERHEATED"), Hud->GetHudData().LaserOverheatedText, Ui(TEXT("UI_HUD_LASER_OVERHEATED")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().LaserOverheatedText.IsEmpty() || Hud->GetHudData().LaserOverheatedText == TEXT("UI_HUD_LASER_OVERHEATED"));

	R.Idle(3.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("Cooled: flag clears"), Hud->GetHudData().bLaserOverheated);
	TestTrue(TEXT("Text clears"), Hud->GetHudData().LaserOverheatedText.IsEmpty());
	return true;
}

LASER_TEST(FLaserHudRows, "Test.Hud.Laser.UiTextRowsExistAndTheHudSourceUsesThem")
bool FLaserHudRows::RunTest(const FString&)
{
	const FString CsvPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
	FString Csv;
	if (!TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *CsvPath))) { return false; }
	for (const TCHAR* Id : { TEXT("UI_HUD_LASER_COIL"), TEXT("UI_HUD_LASER_OVERHEATED") })
	{
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Id), Csv.Contains(FString(Id) + TEXT(","), ESearchCase::CaseSensitive));
	}
	FString Hud;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test/CrustBucketHUD.cpp")));
	if (!TestTrue(TEXT("HUD source loads"), FFileHelper::LoadFileToString(Hud, *Path))) { return false; }
	TestTrue(TEXT("HUD source uses UI_HUD_LASER_COIL"), Hud.Contains(TEXT("UI_HUD_LASER_COIL"), ESearchCase::CaseSensitive));
	TestTrue(TEXT("HUD source uses UI_HUD_LASER_OVERHEATED"), Hud.Contains(TEXT("UI_HUD_LASER_OVERHEATED"), ESearchCase::CaseSensitive));
	return true;
}
