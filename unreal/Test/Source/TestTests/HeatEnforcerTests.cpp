// T-055 (code task T-056): heat and Enforcers. Written before the code exists, so this file does not compile until the Programmer adds the API below.
// Names are QA's; match them (or tell QA in a task note, never weaken a check).
// Design Doc: Heat and enforcers, Traffic and obstacles (Enforcer cruiser row), Hull and fail states (Captured), Rating (heat peak), HUD (heat stars, capture ring).
//
// NEW FILES (module Test)
//   HeatComponent.h : UHeatComponent (UActorComponent, a default subobject of ACrustBucketPawn, one per pawn). It listens to the pawn's OnLaserBolt / OnLaserKill and
//                     to the pawn's traffic collisions. Heat is plain data on it; the Enforcers are actors it spawns and owns.
//   EnforcerShip.h  : enum class EEnforcerKind : uint8 { Patrol, Cruiser };   // Patrol = the small saucer, Cruiser = the big hazard-stripe ship
//                     class AEnforcerShip : public ATrafficObject            // a CHASING Enforcer. ATrafficObject so the laser hitscan, GetCollisionRadius() and
//                                                                            // IsIndestructible() just work: GetTrafficType() == ETrafficType::Enforcer, indestructible.
//
// ADDITIONS to ACrustBucketPawn (CrustBucketPawn.h):
//   UPROPERTY(VisibleAnywhere) TObjectPtr<UHeatComponent> HeatComp;   // public, like WarpDrive and Inventory
//   ResetForRetry (so ATunnelTrack::RestartRun) calls HeatComp->ResetForRetry().
//   A barrel roll that starts calls HeatComp->BreakTractorBeams() (Blink and Warp will later; not tested).
//   Hull damage from Enforcers goes through ApplyHullDamage like every other source (invulnerability, blow-up and Captured/BlownUp rules apply as before).
//
// ADDITION to FTunnelRunOutcome (RunTypes.h):   float HeatPeak = 0.f;   // the highest heat of the run; set when the run ends (fail or delivery)
//
// UHeatComponent (all values are tunables, EditAnywhere, defaults = Design Doc)
//   float MaxHeat = 3.f;               // clamp
//   float OffenceHeat = 0.5f;          // one offence
//   float DecayDelaySec = 8.f;         // no decay until this long after the last offence (AddHeat counts as an offence)
//   float DecaySecPerStar = 4.f;       // then heat falls CONTINUOUSLY at 1 star per DecaySecPerStar: heat(t) = start - (t - DecayDelaySec) / DecaySecPerStar, floor 0
//   int32 ChaserCount = 2;             // chasing Enforcers kept alive while heat >= 1 (the "small count"; the tests accept 1..4 for the default)
//   float ShootDamage = 5.f;           // hull per Enforcer shot hit, heat >= 2 only
//   float RamDamage = 15.f;            // hull per Enforcer ram, heat >= 2 only. Chaser contact never uses the 40 of the authored cruiser row.
//   float TractorRangeCm = 8000.f;     // a Cruiser within this of the ship beams (heat >= 3 only)
//   float CaptureSec = 3.f;            // beam held this long = FailRun(Captured)
//   float CaptureDrainSec = 1.5f;      // progress goes from 1 to 0 in this long while no beam is on Pip
//   float BeamReacquireDelaySec = 2.f; // after BreakTractorBeams() no beam can start for this long
//   float StaggerSec = 0.5f;           // a laser bolt on an Enforcer staggers it this long
//   Queries / hooks:
//   float GetHeat() const;                       // 0..MaxHeat, fractional
//   int32 GetHeatStars() const;                  // whole stars = floor(GetHeat()), 0..3 (an epsilon of 0.0001 is allowed, so 0.9999 float noise cannot lose a star)
//   float GetHeatPeak() const;                   // highest GetHeat() since the last ResetForRetry
//   void  AddHeat(float Amount);                 // an offence: heat += Amount clamped to 0..MaxHeat, peak updated, the decay wait restarts. Amount <= 0 is ignored.
//                                                // Every real offence below calls it with OffenceHeat; tests also call it directly to set a star level.
//   const TArray<AEnforcerShip*>& GetEnforcers() const;   // the live chasing Enforcers (no nulls, no destroyed actors)
//   AEnforcerShip* SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm);   // spawns a chaser at that distance on the centre line and registers it (test and
//                                                // system use). It is dropped like any chaser when heat reaches 0 or the run ends.
//   bool  IsBeamOnPip() const;                   // at least one Cruiser beam is on the ship now
//   float GetCaptureProgress() const;            // 0..1 = beam held time / CaptureSec; drains when no beam is on Pip; 1 calls FailRun(Captured) on the tunnel
//   void  BreakTractorBeams();                   // all beams off now; no new beam for BeamReacquireDelaySec. Does not clear the progress (it drains)
//   void  ResetForRetry();                       // heat, peak, progress 0; every chaser destroyed
//
// AEnforcerShip
//   EEnforcerKind GetKind() const;
//   bool  IsStaggered() const;  float GetStaggerSecondsLeft() const;   // set by a laser bolt that hits it (any bolt on a chaser, even while staggered: restarts, never stacks)
//   bool  IsChasing() const;                     // false while staggered (and while it is leaving), true otherwise
//   bool  IsTractorBeamOn() const;               // this ship's beam is on Pip
//   Chasers ride the tunnel (inside the tube, IsInside), spawn BEHIND the ship, keep up with it (within 150 m while the ship cruises) and never get destroyed.
//
// RULES
//   Offences (AddHeat(OffenceHeat), once each): the laser DESTROYS a civilian or cargo ship (FLaserKillEvent::bRaisesHeat); the ship collides with a civilian or
//   cargo ship (one overlap episode = one offence, ATrafficObject::OnPlayerCollision); each laser bolt that hits an Enforcer (authored ATrafficObject of type Enforcer or
//   a chaser; the bolt event's Target). Nothing else: debris and asteroids killed or rammed, a bolt that hits a civilian but does not kill it, bolts that miss,
//   wall hits, being shot by an Enforcer.
//   Stars 1: chasers exist (ChaserCount of them) from heat >= 1. Heat 2: they shoot and ram (ShootDamage / RamDamage through ApplyHullDamage). Heat 3: at least one chaser
//   is a Cruiser, and a Cruiser within TractorRangeCm beams Pip. Falling below 1 star: chasers drop back and are destroyed within 8 s, and none respawn. The run ending
//   (FailRun of any reason, or delivery) removes every chaser within 1 s and none respawn. A staggered Enforcer does not chase, shoot or ram.
//   Authored patrol Enforcers (plain ATrafficObject of type Enforcer) never move off their lane before heat 1 and are not in GetEnforcers().
//
// ADDITIONS to FCrustBucketHudData (CrustBucketHUD.h), filled by UpdateHudData(Pawn, Zone). Decision: the HUD gets BOTH the fractional value and the whole stars; the
//   widget may draw partial stars from HeatValue.
//   float   HeatValue = 0.f;            // GetHeat()
//   int32   HeatStars = 0;              // GetHeatStars()
//   FString HeatLabel;                  // GetUIText("UI_HUD_HEAT") ("Heat"), always
//   FString HeatStageText;              // GetUIText("UI_HUD_HEAT_1" / "_2" / "_3") for 1, 2, 3 whole stars; "" at 0
//   float   CaptureRingFraction = 0.f;  // GetCaptureProgress(): rises with a beam, drains after it breaks, 0 otherwise
//   bool    bCaptureActive = false;     // IsBeamOnPip()
//   FString CaptureLabel;               // GetUIText("UI_HUD_CAPTURE_RING") ("Tractor Beam"), always
//   FString CaptureWarningText;         // GetUIText("UI_HUD_CAPTURE_WARNING") while bCaptureActive, "" otherwise
//
// EXISTING TESTS: none conflicts. Note for the Programmer: older tests that ram or destroy several civilian ships in one world now raise heat (2 offences = 1 star = chasers),
//   which only shoots from 2 stars. No existing test does 4 offences in a run.
//
// NOT AUTOMATED (Director to playtest): siren and radio shouts, the beam look and hum, the look of the patrol saucer and cruiser, how the chase and the shots feel, the HUD star
//   flash and the screen-edge Enforcer arrows, whether 5 / 15 hull and the star timings are fair, whether the capture ring is readable, audio.

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "RunTypes.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "HeatComponent.h"
#include "EnforcerShip.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define HEAT_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define HEAT_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, HEAT_FLAGS)

namespace HeatTest
{
	constexpr float Frame = 1.f / 60.f;

	/** A long straight tunnel (3 km) with the ship at the start, cruising hands off. Decay is off unless asked; damage is off unless asked. */
	struct FHeatRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		UHeatComponent* H = nullptr;
		TArray<FLaserBoltEvent> Bolts;
		float Speed = 0.f;
		int32 FailCount = 0;
		FTunnelRunOutcome LastOutcome;

		explicit FHeatRig(bool bDecay = false, bool bHarmless = false)
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 10; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			const FTransform S = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(S.GetLocation(), S.Rotator());
			if (!P) { return; }
			H = P->HeatComp;
			if (!H) { return; }
			FlightTest::Fly(P);
			if (!bDecay) { H->DecayDelaySec = 1.0e6f; }
			if (bHarmless) { H->ShootDamage = 0.f; H->RamDamage = 0.f; }
			T->StartRun(100);
			T->OnRunFailed.AddLambda([this](const FTunnelRunOutcome& O) { ++FailCount; LastOutcome = O; });
			P->OnLaserBolt.AddLambda([this](const FLaserBoltEvent& E) { Bolts.Add(E); });
			W.Tick(2.f);
			Speed = P->GetFlightModel().GetSpeed();
		}

		bool Valid() const { return W.IsReady() && T && P && H; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }
		float DistOf(const AActor* A) const { return T->GetClosestDistanceAlongTunnel(A->GetActorLocation()); }

		/** A traffic object AheadCm in front of the ship that moves with it, so the gap holds (AheadCm 0 overlaps the ship). */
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

		/** Holds fire frame by frame until exactly N more bolts were fired, then lets go. False if it took more than 10 s. */
		bool FireBolts(int32 N)
		{
			const int32 Target = Bolts.Num() + N;
			Hold(true);
			for (int32 i = 0; i < 600 && Bolts.Num() < Target; ++i) { W.Tick(Frame); }
			Hold(false);
			return Bolts.Num() == Target;
		}

		/** Ticks until the heat system has at least N chasers (or Max seconds pass). */
		bool WaitForEnforcers(int32 N, float Max = 2.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && H->GetEnforcers().Num() < N; ++i) { W.Tick(Frame); }
			return H->GetEnforcers().Num() >= N;
		}

		bool WaitForBeam(float Max = 12.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !H->IsBeamOnPip(); ++i) { W.Tick(Frame); }
			return H->IsBeamOnPip();
		}

		/** Heat 3 and run until a beam is on Pip. */
		bool GoToBeam()
		{
			H->AddHeat(3.f);
			return WaitForBeam();
		}

		/** A barrel roll to the right through the debug input (a press of the thruster with the stick right). */
		bool BarrelRoll()
		{
			FShipInput In = FlightTest::MakeInput();
			In.Steer = FVector2D(1.0, 0.0);
			P->SetDebugInput(In);
			W.Tick(0.05f);
			In.bThruster = true;
			P->SetDebugInput(In);
			W.Tick(Frame * 2.f);
			In.bThruster = false;
			In.Steer = FVector2D::ZeroVector;
			P->SetDebugInput(In);
			return P->GetFlightModel().IsBarrelRolling();
		}

		int32 CountKind(EEnforcerKind Kind) const
		{
			int32 N = 0;
			for (const AEnforcerShip* E : H->GetEnforcers()) { if (E && E->GetKind() == Kind) { ++N; } }
			return N;
		}
	};

	/** Hull drops seen while flying: how much each was and when (seconds from the start of the trace). */
	struct FHullTrace
	{
		TArray<float> Drops;
		TArray<float> Times;
		float End = 0.f;
	};

	/** Flies up to Seconds frame by frame (stops early when the hull is nearly gone) and records every hull drop. */
	inline FHullTrace TraceHull(FHeatRig& R, float Seconds)
	{
		FHullTrace Tr;
		float Prev = R.P->GetHull();
		const int32 Frames = FMath::RoundToInt(Seconds / Frame);
		for (int32 i = 0; i < Frames; ++i)
		{
			R.W.Tick(Frame);
			const float Now = R.P->GetHull();
			if (Now < Prev - 0.001f) { Tr.Drops.Add(Prev - Now); Tr.Times.Add(i * Frame); }
			Prev = Now;
			Tr.End = i * Frame;
			if (Now <= 30.f) { break; }
		}
		return Tr;
	}

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }
}
using namespace HeatTest;

// ---------------------------------------------------------------- defaults and basics

HEAT_TEST(FHtDefaults, "Test.Heat.Tunables.DefaultsMatchTheDesignDoc")
bool FHtDefaults::RunTest(const FString&)
{
	FHeatRig R;
	if (!TestTrue(TEXT("Rig (the pawn has a HeatComp)"), R.Valid())) { return false; }
	UHeatComponent* H = R.H;
	TestEqual(TEXT("Max heat 3"), H->MaxHeat, 3.f);
	TestEqual(TEXT("An offence is half a star"), H->OffenceHeat, 0.5f);
	const UHeatComponent* Cdo = GetDefault<UHeatComponent>();
	TestEqual(TEXT("Default decay delay 8 s"), Cdo->DecayDelaySec, 8.f);
	TestEqual(TEXT("1 star per 4 s"), Cdo->DecaySecPerStar, 4.f);
	TestEqual(TEXT("Shot 5 hull"), Cdo->ShootDamage, 5.f);
	TestEqual(TEXT("Ram 15 hull"), Cdo->RamDamage, 15.f);
	TestEqual(TEXT("Beam reaches 80 m"), Cdo->TractorRangeCm, 8000.f);
	TestEqual(TEXT("Capture after 3 s"), Cdo->CaptureSec, 3.f);
	TestEqual(TEXT("Stagger 0.5 s"), Cdo->StaggerSec, 0.5f);
	TestTrue(TEXT("A small chaser count (1 to 4)"), Cdo->ChaserCount >= 1 && Cdo->ChaserCount <= 4);
	TestEqual(TEXT("Heat starts at 0"), H->GetHeat(), 0.f);
	TestEqual(TEXT("Stars start at 0"), H->GetHeatStars(), 0);
	TestEqual(TEXT("Peak starts at 0"), H->GetHeatPeak(), 0.f);
	TestEqual(TEXT("No Enforcers at heat 0"), H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("No beam"), H->IsBeamOnPip());
	TestEqual(TEXT("No capture progress"), H->GetCaptureProgress(), 0.f);
	return true;
}

HEAT_TEST(FHtFractional, "Test.Heat.Stars.AreFractionalInternallyAndWholeForTheStarCount")
bool FHtFractional::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(R.H->OffenceHeat);
	TestNearlyEqual(TEXT("Half a star of heat"), R.H->GetHeat(), 0.5f, 0.001f);
	TestEqual(TEXT("Still 0 whole stars"), R.H->GetHeatStars(), 0);
	R.H->AddHeat(R.H->OffenceHeat);
	TestNearlyEqual(TEXT("Heat 1"), R.H->GetHeat(), 1.f, 0.001f);
	TestEqual(TEXT("1 whole star"), R.H->GetHeatStars(), 1);
	R.H->AddHeat(R.H->OffenceHeat);
	TestEqual(TEXT("1.5 is still 1 star"), R.H->GetHeatStars(), 1);
	R.H->AddHeat(0.f);
	R.H->AddHeat(-1.f);
	TestNearlyEqual(TEXT("Zero and negative amounts are ignored"), R.H->GetHeat(), 1.5f, 0.001f);
	return true;
}

HEAT_TEST(FHtClamp, "Test.Heat.Stars.ClampAtThree")
bool FHtClamp::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.8f);
	TestNearlyEqual(TEXT("2.8"), R.H->GetHeat(), 2.8f, 0.001f);
	R.H->AddHeat(R.H->OffenceHeat);
	TestNearlyEqual(TEXT("Clamped at 3"), R.H->GetHeat(), 3.f, 0.001f);
	TestEqual(TEXT("3 stars"), R.H->GetHeatStars(), 3);
	R.H->AddHeat(10.f);
	TestNearlyEqual(TEXT("Still 3"), R.H->GetHeat(), 3.f, 0.001f);
	TestNearlyEqual(TEXT("Peak 3"), R.H->GetHeatPeak(), 3.f, 0.001f);
	// A real offence at the cap changes nothing.
	ATrafficObject* Enf = R.Place(ETrafficType::Enforcer, 8000.f);
	TestNotNull(TEXT("Authored Enforcer placed"), Enf);
	TestTrue(TEXT("Fired a bolt"), R.FireBolts(1));
	TestNearlyEqual(TEXT("A bolt at the cap stays at 3"), R.H->GetHeat(), 3.f, 0.001f);
	return true;
}

// ---------------------------------------------------------------- offences

HEAT_TEST(FHtKillCiv, "Test.Heat.Offence.LaserDestroyingACivilianShipAddsHalfAStar")
bool FHtKillCiv::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::Civilian, 9000.f);
	if (!TestNotNull(TEXT("Civilian"), O)) { return false; }
	TestTrue(TEXT("Two bolts"), R.FireBolts(2));
	R.W.Tick(0.1f);
	TestTrue(TEXT("It was destroyed (set up)"), O->IsDestroyed());
	TestNearlyEqual(TEXT("Heat +0.5"), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
	TestNearlyEqual(TEXT("Peak 0.5"), R.H->GetHeatPeak(), R.H->OffenceHeat, 0.001f);
	return true;
}

HEAT_TEST(FHtKillCargo, "Test.Heat.Offence.LaserDestroyingACargoShipAddsHalfAStar")
bool FHtKillCargo::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::Cargo, 9000.f);
	if (!TestNotNull(TEXT("Cargo"), O)) { return false; }
	TestTrue(TEXT("Four bolts"), R.FireBolts(4));
	R.W.Tick(0.1f);
	TestTrue(TEXT("It was destroyed (set up)"), O->IsDestroyed());
	TestNearlyEqual(TEXT("Heat +0.5 (once, not per bolt)"), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
	return true;
}

HEAT_TEST(FHtPartial, "Test.Heat.Offence.AHitThatDoesNotDestroyACivilianShipAddsNothing")
bool FHtPartial::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* O = R.Place(ETrafficType::Civilian, 9000.f);
	if (!TestNotNull(TEXT("Civilian"), O)) { return false; }
	TestTrue(TEXT("One bolt"), R.FireBolts(1));
	R.W.Tick(0.1f);
	TestFalse(TEXT("Still alive (set up)"), O->IsDestroyed());
	TestEqual(TEXT("No heat"), R.H->GetHeat(), 0.f);
	return true;
}

HEAT_TEST(FHtFree, "Test.Heat.Offence.DebrisAndAsteroidKillsAddNothing")
bool FHtFree::RunTest(const FString&)
{
	struct FRow { ETrafficType Type; int32 Bolts; const TCHAR* Name; };
	const FRow Rows[2] = { { ETrafficType::SmallDebris, 1, TEXT("Small debris") }, { ETrafficType::MediumAsteroid, 4, TEXT("Medium asteroid") } };
	for (const FRow& Row : Rows)
	{
		FHeatRig R(false, true);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Row.Type, 9000.f);
		if (!TestNotNull(Row.Name, O)) { return false; }
		TestTrue(TEXT("Bolts fired"), R.FireBolts(Row.Bolts));
		R.W.Tick(0.1f);
		TestTrue(FString::Printf(TEXT("%s destroyed (set up)"), Row.Name), O->IsDestroyed());
		TestEqual(FString::Printf(TEXT("%s: no heat"), Row.Name), R.H->GetHeat(), 0.f);
		TestEqual(FString::Printf(TEXT("%s: no peak"), Row.Name), R.H->GetHeatPeak(), 0.f);
	}
	return true;
}

HEAT_TEST(FHtMissBolts, "Test.Heat.Offence.BoltsThatMissAddNothing")
bool FHtMissBolts::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	TestTrue(TEXT("Three bolts at nothing"), R.FireBolts(3));
	TestEqual(TEXT("No heat"), R.H->GetHeat(), 0.f);
	return true;
}

HEAT_TEST(FHtRam, "Test.Heat.Offence.RammingACivilianOrCargoShipAddsHalfAStar")
bool FHtRam::RunTest(const FString&)
{
	for (ETrafficType Type : { ETrafficType::Civilian, ETrafficType::Cargo })
	{
		FHeatRig R(false, true);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Type, 0.f);
		if (!TestNotNull(TEXT("Ship"), O)) { return false; }
		R.W.Tick(0.5f);
		TestNearlyEqual(FString::Printf(TEXT("Rammed type %d: heat +0.5"), static_cast<int32>(Type)), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
		R.W.Tick(1.5f);
		TestNearlyEqual(TEXT("Staying in contact is one offence, not one per frame"), R.H->GetHeat(), R.H->OffenceHeat, 0.001f);
	}
	return true;
}

HEAT_TEST(FHtRamFree, "Test.Heat.Offence.RammingDebrisOrAnAsteroidAddsNothing")
bool FHtRamFree::RunTest(const FString&)
{
	for (ETrafficType Type : { ETrafficType::SmallDebris, ETrafficType::MediumAsteroid, ETrafficType::LargeAsteroid })
	{
		FHeatRig R(false, true);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		ATrafficObject* O = R.Place(Type, 0.f);
		if (!TestNotNull(TEXT("Object"), O)) { return false; }
		R.W.Tick(0.5f);
		TestEqual(FString::Printf(TEXT("Rammed type %d: no heat"), static_cast<int32>(Type)), R.H->GetHeat(), 0.f);
	}
	return true;
}

HEAT_TEST(FHtWall, "Test.Heat.Offence.WallHitsAddNothing")
bool FHtWall::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	// A second ship, 45 degrees toward the +Y wall, hands off (as in the hull tests).
	ACrustBucketPawn* Wall = R.W.Spawn<ACrustBucketPawn>(FVector(5000.f, 5000.f, 0.f), FRotator(0.f, 45.f, 0.f));
	if (!TestTrue(TEXT("Second ship with a HeatComp"), Wall && Wall->HeatComp)) { return false; }
	FlightTest::Fly(Wall);
	for (int32 i = 0; i < 600 && R.T->GetWallHitCount() < 1; ++i) { R.W.Tick(Frame); }
	if (!TestTrue(TEXT("The ship hit the wall (set up)"), R.T->GetWallHitCount() >= 1)) { return false; }
	TestEqual(TEXT("No heat from a wall hit"), Wall->HeatComp->GetHeat(), 0.f);
	TestEqual(TEXT("No peak either"), Wall->HeatComp->GetHeatPeak(), 0.f);
	return true;
}

HEAT_TEST(FHtBoltOnEnforcer, "Test.Heat.Offence.EachBoltThatHitsAnEnforcerAddsHalfAStar")
bool FHtBoltOnEnforcer::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* Enf = R.Place(ETrafficType::Enforcer, 9000.f);
	if (!TestNotNull(TEXT("Authored Enforcer"), Enf)) { return false; }
	TestTrue(TEXT("Three bolts"), R.FireBolts(3));
	int32 OnEnforcer = 0;
	for (const FLaserBoltEvent& E : R.Bolts) { if (E.Target == Enf) { ++OnEnforcer; } }
	TestEqual(TEXT("All three hit it (set up)"), OnEnforcer, 3);
	TestNearlyEqual(TEXT("Heat +0.5 per bolt"), R.H->GetHeat(), 3.f * R.H->OffenceHeat, 0.001f);
	TestFalse(TEXT("It cannot be destroyed"), Enf->IsDestroyed());
	return true;
}

HEAT_TEST(FHtEnfIndestructible, "Test.Enforcer.Laser.EnforcersCannotBeDestroyed")
bool FHtEnfIndestructible::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* Enf = R.Place(ETrafficType::Enforcer, 9000.f);
	if (!TestNotNull(TEXT("Authored Enforcer"), Enf)) { return false; }
	TestTrue(TEXT("Twelve bolts"), R.FireBolts(12));
	TestFalse(TEXT("Authored Enforcer survives"), Enf->IsDestroyed());
	TestEqual(TEXT("It took no counted hits"), Enf->GetLaserHitsTaken(), 0);
	for (const FLaserBoltEvent& E : R.Bolts) { if (E.Target == Enf) { TestFalse(TEXT("Bolt did not kill"), E.bKilled); } }
	TestNearlyEqual(TEXT("Twelve bolts push heat to the cap"), R.H->GetHeat(), 3.f, 0.001f);

	// A chasing one too.
	FHeatRig R2(false, true);
	if (!TestTrue(TEXT("Rig 2"), R2.Valid())) { return false; }
	R2.H->AddHeat(1.f);
	AEnforcerShip* C = R2.H->SpawnEnforcer(EEnforcerKind::Patrol, R2.Dist() + 5000.f);
	if (!TestNotNull(TEXT("Chaser"), C)) { return false; }
	TestTrue(TEXT("One bolt"), R2.FireBolts(1));
	R2.W.Tick(1.f);
	TestTrue(TEXT("Chaser still alive and registered"), IsValid(C) && R2.H->GetEnforcers().Contains(C));
	TestFalse(TEXT("Chaser not destroyed"), C->IsDestroyed());
	return true;
}

// ---------------------------------------------------------------- decay

HEAT_TEST(FHtNoEarlyDecay, "Test.Heat.Decay.NothingFallsInTheFirstEightSeconds")
bool FHtNoEarlyDecay::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.f);
	R.W.Tick(7.5f);
	TestNearlyEqual(TEXT("Still 2 after 7.5 s"), R.H->GetHeat(), 2.f, 0.001f);
	return true;
}

HEAT_TEST(FHtDecay, "Test.Heat.Decay.FallsOneStarEveryFourSecondsAfterEightDownToZero")
bool FHtDecay::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.f);
	float Prev = R.H->GetHeat();
	bool bMonotonic = true;
	auto Run = [&](float Seconds)
	{
		const int32 Frames = FMath::RoundToInt(Seconds / Frame);
		for (int32 i = 0; i < Frames; ++i)
		{
			R.W.Tick(Frame);
			const float Now = R.H->GetHeat();
			if (Now > Prev + 0.0001f) { bMonotonic = false; }
			Prev = Now;
		}
	};
	Run(10.f);   // 2 s into the decay
	TestNearlyEqual(TEXT("8 s + 2 s: 1.5"), R.H->GetHeat(), 1.5f, 0.15f);
	Run(2.f);    // 4 s into the decay
	TestNearlyEqual(TEXT("8 s + 4 s: 1"), R.H->GetHeat(), 1.0f, 0.15f);
	Run(4.f);    // 8 s into the decay
	TestNearlyEqual(TEXT("8 s + 8 s: 0"), R.H->GetHeat(), 0.f, 0.15f);
	Run(5.f);
	TestEqual(TEXT("Stays at 0, never negative"), R.H->GetHeat(), 0.f);
	TestEqual(TEXT("0 stars"), R.H->GetHeatStars(), 0);
	TestTrue(TEXT("Heat never rose by itself"), bMonotonic);
	TestNearlyEqual(TEXT("The peak is remembered"), R.H->GetHeatPeak(), 2.f, 0.001f);
	return true;
}

HEAT_TEST(FHtDecayReset, "Test.Heat.Decay.ANewOffenceRestartsTheEightSecondWait")
bool FHtDecayReset::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.f);
	R.W.Tick(6.f);
	R.H->AddHeat(R.H->OffenceHeat);
	TestNearlyEqual(TEXT("2.5 after the offence"), R.H->GetHeat(), 2.5f, 0.001f);
	R.W.Tick(7.5f);
	TestNearlyEqual(TEXT("7.5 s after the offence: still 2.5 (the first 8 s would be over)"), R.H->GetHeat(), 2.5f, 0.001f);
	R.W.Tick(4.5f);   // 4 s into the new decay
	TestNearlyEqual(TEXT("8 s + 4 s after the offence: 1.5"), R.H->GetHeat(), 1.5f, 0.15f);
	TestNearlyEqual(TEXT("Peak 2.5"), R.H->GetHeatPeak(), 2.5f, 0.001f);
	return true;
}

HEAT_TEST(FHtDecayTunable, "Test.Heat.Decay.FollowsTheTunables")
bool FHtDecayTunable::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->DecayDelaySec = 2.f;
	R.H->DecaySecPerStar = 1.f;
	R.H->AddHeat(2.f);
	R.W.Tick(1.8f);
	TestNearlyEqual(TEXT("Nothing before the 2 s delay"), R.H->GetHeat(), 2.f, 0.001f);
	R.W.Tick(1.2f);   // 3.0 s: 1 s into the decay
	TestNearlyEqual(TEXT("1 s later: 1 star down"), R.H->GetHeat(), 1.f, 0.15f);
	R.W.Tick(1.f);
	TestNearlyEqual(TEXT("1 s later: 0"), R.H->GetHeat(), 0.f, 0.15f);
	return true;
}

HEAT_TEST(FHtPeak, "Test.Heat.Peak.TheHighestHeatOfTheRunIsRecordedAndReportedInTheOutcome")
bool FHtPeak::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->DecayDelaySec = 1.f;
	R.H->DecaySecPerStar = 1.f;
	R.H->AddHeat(1.5f);
	R.W.Tick(0.5f);
	R.H->AddHeat(1.f);
	TestNearlyEqual(TEXT("Peak 2.5"), R.H->GetHeatPeak(), 2.5f, 0.001f);
	R.W.Tick(8.f);
	TestEqual(TEXT("Cooled to 0"), R.H->GetHeat(), 0.f);
	TestNearlyEqual(TEXT("The peak stays"), R.H->GetHeatPeak(), 2.5f, 0.001f);
	R.H->AddHeat(0.5f);
	TestNearlyEqual(TEXT("A smaller later heat does not lower it"), R.H->GetHeatPeak(), 2.5f, 0.001f);
	R.T->FailRun(ERunFailReason::OutOfTime);
	TestEqual(TEXT("Failed once"), R.FailCount, 1);
	TestNearlyEqual(TEXT("The outcome carries the peak"), R.LastOutcome.HeatPeak, 2.5f, 0.001f);
	TestNearlyEqual(TEXT("The track's outcome carries it too"), R.T->GetRunOutcome().HeatPeak, 2.5f, 0.001f);
	return true;
}

// ---------------------------------------------------------------- chasing (heat >= 1)

HEAT_TEST(FHtNoChaseBelowOne, "Test.Enforcer.Chase.NoChasersBelowOneStar")
bool FHtNoChaseBelowOne::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(0.5f);
	R.W.Tick(3.f);
	TestEqual(TEXT("Half a star: no chasers"), R.H->GetEnforcers().Num(), 0);
	return true;
}

HEAT_TEST(FHtChaseSpawn, "Test.Enforcer.Chase.OneStarSpawnsChasersBehindTheShipInsideTheTube")
bool FHtChaseSpawn::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("Chasers appear within 2 s"), R.WaitForEnforcers(R.H->ChaserCount))) { return false; }
	TestEqual(TEXT("ChaserCount of them"), R.H->GetEnforcers().Num(), R.H->ChaserCount);
	const float PawnDist = R.Dist();
	for (const AEnforcerShip* E : R.H->GetEnforcers())
	{
		if (!TestNotNull(TEXT("Enforcer"), E)) { continue; }
		TestTrue(TEXT("It is an Enforcer type"), E->GetTrafficType() == ETrafficType::Enforcer);
		TestTrue(FString::Printf(TEXT("Behind the ship (%.0f vs %.0f)"), R.DistOf(E), PawnDist), R.DistOf(E) < PawnDist);
		TestTrue(TEXT("Inside the tube"), R.T->IsInside(E->GetActorLocation()));
	}
	return true;
}

HEAT_TEST(FHtChaseCount, "Test.Enforcer.Chase.TheChaserCountIsATunable")
bool FHtChaseCount::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->ChaserCount = 3;
	R.H->AddHeat(1.f);
	R.WaitForEnforcers(3);
	R.W.Tick(1.f);
	TestEqual(TEXT("Three chasers"), R.H->GetEnforcers().Num(), 3);
	return true;
}

HEAT_TEST(FHtChaseFollow, "Test.Enforcer.Chase.ChasersFollowTheShipAlongTheTunnelAndStayInsideIt")
bool FHtChaseFollow::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("Chasers appear"), R.WaitForEnforcers(1))) { return false; }
	const float Start = R.Dist();
	bool bInside = true;
	float WorstGap = 0.f;
	for (int32 i = 0; i < 12 * 4; ++i)
	{
		R.W.Tick(0.25f);
		for (const AEnforcerShip* E : R.H->GetEnforcers())
		{
			bInside = bInside && R.T->IsInside(E->GetActorLocation());
			if (i >= 16) { WorstGap = FMath::Max(WorstGap, FMath::Abs(R.Dist() - R.DistOf(E))); }   // after 4 s
		}
	}
	TestTrue(FString::Printf(TEXT("The ship flew a good way (set up): %.0f cm"), R.Dist() - Start), R.Dist() - Start > 40000.f);
	TestTrue(TEXT("Enforcers still there after 12 s"), R.H->GetEnforcers().Num() >= 1);
	TestTrue(TEXT("Every Enforcer stayed inside the tube"), bInside);
	TestTrue(FString::Printf(TEXT("They kept up: never more than 150 m from the ship after 4 s (worst %.0f cm)"), WorstGap), WorstGap < 15000.f);
	return true;
}

HEAT_TEST(FHtAuthoredNoChase, "Test.Enforcer.Authored.PatrolEnforcersDoNotChaseBeforeHeatOne")
bool FHtAuthoredNoChase::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	ATrafficObject* Patrol = R.W.Spawn<ATrafficObject>();
	if (!TestNotNull(TEXT("Authored Enforcer"), Patrol)) { return false; }
	const float At = R.Dist() + 6000.f;
	Patrol->InitOnTrack(R.T, ETrafficType::Enforcer, ETunnelLane::Top, At, 0.f);   // static; the ship passes it
	const FVector Where = Patrol->GetActorLocation();
	R.W.Tick(6.f);
	TestTrue(FString::Printf(TEXT("The ship passed it (set up): %.0f vs %.0f"), R.Dist(), At), R.Dist() > At + 5000.f);
	TestTrue(TEXT("It did not move off its spot"), FVector::Dist(Patrol->GetActorLocation(), Where) < 50.f);
	TestEqual(TEXT("Not a chaser"), R.H->GetEnforcers().Num(), 0);
	R.H->AddHeat(0.5f);
	R.W.Tick(2.f);
	TestTrue(TEXT("Still in place at half a star"), FVector::Dist(Patrol->GetActorLocation(), Where) < 50.f);
	return true;
}

// ---------------------------------------------------------------- shoot and ram (heat >= 2)

HEAT_TEST(FHtNoDamageBelowTwo, "Test.Enforcer.Damage.NeverDamageThePlayerBelowTwoStars")
bool FHtNoDamageBelowTwo::RunTest(const FString&)
{
	for (float Heat : { 1.f, 1.5f })
	{
		FHeatRig R(false, false);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.H->AddHeat(Heat);
		if (!TestTrue(TEXT("Chasers appear"), R.WaitForEnforcers(1))) { return false; }
		const FHullTrace Tr = TraceHull(R, 15.f);
		TestTrue(FString::Printf(TEXT("Heat %.1f: the Enforcers were still there"), Heat), R.H->GetEnforcers().Num() >= 1);
		TestEqual(FString::Printf(TEXT("Heat %.1f: no hull lost in 15 s (%d drops)"), Heat, Tr.Drops.Num()), Tr.Drops.Num(), 0);
		TestEqual(TEXT("Hull 100"), R.P->GetHull(), 100.f);
	}
	return true;
}

namespace HeatTest
{
	/** Heat 2 with the given damage tunables; the ship gets hurt by the Enforcers alone. Returns false (after reporting) if no damage came in 25 s. */
	inline bool CheckDamage(FAutomationTestBase& Test, float Shoot, float Ram)
	{
		FHeatRig R(false, false);
		if (!Test.TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.H->ShootDamage = Shoot;
		R.H->RamDamage = Ram;
		R.H->AddHeat(2.f);
		const FHullTrace Tr = TraceHull(R, 25.f);
		Test.TestTrue(FString::Printf(TEXT("Heat 2: the Enforcers hurt the ship within 25 s (%d hits, ended at %.1f s)"), Tr.Drops.Num(), Tr.End), Tr.Drops.Num() >= 1);
		for (int32 i = 0; i < Tr.Drops.Num(); ++i)
		{
			const bool bKnown = FMath::IsNearlyEqual(Tr.Drops[i], Shoot, 0.01f) || FMath::IsNearlyEqual(Tr.Drops[i], Ram, 0.01f);
			Test.TestTrue(FString::Printf(TEXT("Hit %d cost %.2f: a shot (%.0f) or a ram (%.0f), no wall or table damage"), i, Tr.Drops[i], Shoot, Ram), bKnown);
			if (i > 0)
			{
				Test.TestTrue(FString::Printf(TEXT("Hits are at least the invulnerability time apart (%.2f s)"), Tr.Times[i] - Tr.Times[i - 1]),
					Tr.Times[i] - Tr.Times[i - 1] >= R.P->InvulnerabilitySec - 0.05f);
			}
		}
		Test.TestEqual(TEXT("No wall hits muddy the data (set up)"), R.T->GetWallHitCount(), 0);
		return true;
	}
}

HEAT_TEST(FHtDamageDefault, "Test.Enforcer.Damage.AtTwoStarsTheyShootFiveAndRamFifteen")
bool FHtDamageDefault::RunTest(const FString&)
{
	return CheckDamage(*this, 5.f, 15.f);
}

HEAT_TEST(FHtDamageTuned, "Test.Enforcer.Damage.ShotAndRamDamageAreTunables")
bool FHtDamageTuned::RunTest(const FString&)
{
	return CheckDamage(*this, 7.f, 20.f);
}

HEAT_TEST(FHtInvuln, "Test.Enforcer.Damage.AnEnforcerHitStartsTheInvulnerabilityWindow")
bool FHtInvuln::RunTest(const FString&)
{
	FHeatRig R(false, false);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.f);
	float Prev = R.P->GetHull();
	bool bHit = false;
	for (int32 i = 0; i < 25 * 60 && !bHit; ++i)
	{
		R.W.Tick(Frame);
		bHit = R.P->GetHull() < Prev - 0.001f;
	}
	if (!TestTrue(TEXT("An Enforcer hit the ship (set up)"), bHit)) { return false; }
	TestTrue(TEXT("Invulnerable after the hit"), R.P->IsInvulnerable());
	TestFalse(TEXT("A second hit inside the window is refused"), R.P->ApplyHullDamage(30.f));
	return true;
}

// ---------------------------------------------------------------- tractor beam (heat >= 3)

HEAT_TEST(FHtCruiserAtThree, "Test.Enforcer.Tractor.ThreeStarsBringAtLeastOneCruiser")
bool FHtCruiserAtThree::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(3.f);
	R.WaitForEnforcers(1);
	R.W.Tick(1.f);
	TestTrue(TEXT("At least one Cruiser"), R.CountKind(EEnforcerKind::Cruiser) >= 1);
	return true;
}

HEAT_TEST(FHtNoBeamBelowThree, "Test.Enforcer.Tractor.NoBeamBelowThreeStars")
bool FHtNoBeamBelowThree::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.5f);
	R.WaitForEnforcers(1);
	bool bBeam = false;
	for (int32 i = 0; i < 12 * 60; ++i) { R.W.Tick(Frame); bBeam = bBeam || R.H->IsBeamOnPip() || R.H->GetCaptureProgress() > 0.f; }
	TestTrue(TEXT("Enforcers were there (set up)"), R.H->GetEnforcers().Num() >= 1);
	TestFalse(TEXT("No beam and no capture progress at 2.5 stars"), bBeam);
	TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	return true;
}

HEAT_TEST(FHtBeamRange, "Test.Enforcer.Tractor.ACruiserOutOfRangeCannotBeam")
bool FHtBeamRange::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->TractorRangeCm = 10.f;   // nothing is that close
	R.H->AddHeat(3.f);
	bool bBeam = false;
	for (int32 i = 0; i < 10 * 60; ++i) { R.W.Tick(Frame); bBeam = bBeam || R.H->IsBeamOnPip(); }
	TestTrue(TEXT("A Cruiser exists (set up)"), R.CountKind(EEnforcerKind::Cruiser) >= 1);
	TestFalse(TEXT("No beam out of range"), bBeam);
	return true;
}

HEAT_TEST(FHtBeamOn, "Test.Enforcer.Tractor.ACruiserWithinRangeBeamsPipAtThreeStars")
bool FHtBeamOn::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A beam comes on within 12 s"), R.GoToBeam())) { return false; }
	bool bBeaming = false;
	for (const AEnforcerShip* E : R.H->GetEnforcers())
	{
		if (E->IsTractorBeamOn())
		{
			bBeaming = true;
			TestTrue(TEXT("It is a Cruiser"), E->GetKind() == EEnforcerKind::Cruiser);
			TestTrue(FString::Printf(TEXT("Within the beam range (%.0f cm)"), FVector::Dist(E->GetActorLocation(), R.P->GetActorLocation())),
				FVector::Dist(E->GetActorLocation(), R.P->GetActorLocation()) <= R.H->TractorRangeCm + 300.f);
		}
	}
	TestTrue(TEXT("A ship reports its beam on"), bBeaming);
	return true;
}

HEAT_TEST(FHtCapture, "Test.Enforcer.Tractor.ABeamHeldForThreeSecondsIsACapturedFail")
bool FHtCapture::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	TestFalse(TEXT("Not failed the moment the beam comes on"), R.T->IsRunFailed());
	float HeldSec = 0.f;
	bool bProgressChecked = false;
	for (int32 i = 0; i < 6 * 60 && !R.T->IsRunFailed(); ++i)
	{
		R.W.Tick(Frame);
		if (R.H->IsBeamOnPip()) { HeldSec += Frame; }
		if (!bProgressChecked && HeldSec >= 1.5f)
		{
			bProgressChecked = true;
			TestNearlyEqual(TEXT("Halfway after 1.5 s of beam"), R.H->GetCaptureProgress(), 0.5f, 0.15f);
			TestFalse(TEXT("Not failed halfway"), R.T->IsRunFailed());
		}
	}
	if (!TestTrue(TEXT("The run failed (captured)"), R.T->IsRunFailed())) { return false; }
	TestTrue(FString::Printf(TEXT("After about CaptureSec of beam (%.2f s)"), HeldSec), HeldSec >= R.H->CaptureSec - 0.4f && HeldSec <= R.H->CaptureSec + 0.7f);
	TestTrue(TEXT("The track says Captured"), R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	TestTrue(TEXT("The pawn says Captured"), R.P->GetFailReason() == ERunFailReason::Captured);
	TestEqual(TEXT("The fail event fired once"), R.FailCount, 1);
	TestTrue(TEXT("The event carries Captured"), R.LastOutcome.FailReason == ERunFailReason::Captured);
	R.W.Tick(3.f);
	TestEqual(TEXT("Still once"), R.FailCount, 1);
	return true;
}

HEAT_TEST(FHtCaptureTunable, "Test.Enforcer.Tractor.TheCaptureTimeIsATunable")
bool FHtCaptureTunable::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->CaptureSec = 1.f;
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(1.6f);
	TestTrue(TEXT("Captured after about 1 s of beam"), R.T->IsRunFailed() && R.T->GetRunOutcome().FailReason == ERunFailReason::Captured);
	return true;
}

HEAT_TEST(FHtBreakDrain, "Test.Enforcer.Tractor.CaptureProgressDrainsWhenTheBeamBreaksAndNeverCaptures")
bool FHtBreakDrain::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamReacquireDelaySec = 6.f;
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(1.5f);
	const float Before = R.H->GetCaptureProgress();
	TestTrue(FString::Printf(TEXT("Progress built up (%.2f)"), Before), Before > 0.25f && Before < 0.9f);
	R.H->BreakTractorBeams();
	TestFalse(TEXT("No beam on Pip after the break"), R.H->IsBeamOnPip());
	R.W.Tick(0.6f);
	const float Mid = R.H->GetCaptureProgress();
	TestTrue(FString::Printf(TEXT("Progress drains (%.2f -> %.2f)"), Before, Mid), Mid < Before - 0.1f);
	R.W.Tick(R.H->CaptureDrainSec + 0.5f);
	TestEqual(TEXT("Drained to 0"), R.H->GetCaptureProgress(), 0.f);
	TestFalse(TEXT("Beams stay off during the re-acquire delay"), R.H->IsBeamOnPip());
	TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	return true;
}

HEAT_TEST(FHtBeamRestartsAfterBreak, "Test.Enforcer.Tractor.ABrokenBeamCanComeBackAfterTheDelay")
bool FHtBeamRestartsAfterBreak::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamReacquireDelaySec = 1.f;
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.H->BreakTractorBeams();
	R.W.Tick(0.5f);
	TestFalse(TEXT("Still off inside the delay"), R.H->IsBeamOnPip());
	TestTrue(TEXT("Back on within 8 s (heat still 3)"), R.WaitForBeam(8.f));
	return true;
}

HEAT_TEST(FHtRollBreaks, "Test.Enforcer.Tractor.ABarrelRollBreaksTheBeam")
bool FHtRollBreaks::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->BeamReacquireDelaySec = 6.f;
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(1.5f);
	const float Before = R.H->GetCaptureProgress();
	TestTrue(FString::Printf(TEXT("Progress built up (%.2f)"), Before), Before > 0.25f);
	if (!TestTrue(TEXT("The barrel roll started (set up)"), R.BarrelRoll())) { return false; }
	R.W.Tick(0.1f);
	TestFalse(TEXT("The roll broke the beam"), R.H->IsBeamOnPip());
	R.W.Tick(1.f);
	TestTrue(FString::Printf(TEXT("Progress drains after the roll (%.2f -> %.2f)"), Before, R.H->GetCaptureProgress()), R.H->GetCaptureProgress() < Before - 0.1f);
	R.W.Tick(3.f);
	TestFalse(TEXT("Never captured"), R.T->IsRunFailed());
	return true;
}

HEAT_TEST(FHtBeamHeatDrop, "Test.Enforcer.Tractor.NoBeamOnceHeatFallsBelowThree")
bool FHtBeamHeatDrop::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->DecayDelaySec = 0.5f;
	R.H->DecaySecPerStar = 4.f;
	R.H->BeamReacquireDelaySec = 0.1f;
	R.H->AddHeat(3.f);
	R.W.Tick(2.f);   // heat is about 2.6: out of the 3 star level, still 2 stars
	TestTrue(TEXT("Heat fell below 3 but not below 2 (set up)"), R.H->GetHeat() < 2.9f && R.H->GetHeat() > 2.2f);
	bool bBeam = false;
	for (int32 i = 0; i < 3 * 60; ++i) { R.W.Tick(Frame); bBeam = bBeam || R.H->IsBeamOnPip(); }
	TestTrue(TEXT("Enforcers are still chasing (set up)"), R.H->GetEnforcers().Num() >= 1);
	TestFalse(TEXT("No beam on Pip below 3 stars"), bBeam);
	TestFalse(TEXT("Not captured"), R.T->IsRunFailed());
	return true;
}

// ---------------------------------------------------------------- stagger

HEAT_TEST(FHtStagger, "Test.Enforcer.Laser.ABoltStaggersAChaserForHalfASecondAndRaisesHeat")
bool FHtStagger::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	R.WaitForEnforcers(1);
	AEnforcerShip* E = R.H->SpawnEnforcer(EEnforcerKind::Patrol, R.Dist() + 5000.f);
	if (!TestNotNull(TEXT("A chaser in the line of fire"), E)) { return false; }
	TestFalse(TEXT("Not staggered yet"), E->IsStaggered());
	TestTrue(TEXT("Chasing"), E->IsChasing());
	const float HeatBefore = R.H->GetHeat();
	TestTrue(TEXT("One bolt"), R.FireBolts(1));
	if (!TestTrue(TEXT("The bolt hit the chaser (set up)"), R.Bolts.Num() >= 1 && R.Bolts.Last().Target == E)) { return false; }
	TestTrue(TEXT("Staggered"), E->IsStaggered());
	TestTrue(TEXT("Not chasing while staggered"), !E->IsChasing());
	TestTrue(FString::Printf(TEXT("About half a second left (%.2f)"), E->GetStaggerSecondsLeft()),
		E->GetStaggerSecondsLeft() > 0.2f && E->GetStaggerSecondsLeft() <= R.H->StaggerSec + 0.01f);
	TestNearlyEqual(TEXT("Heat +0.5"), R.H->GetHeat(), HeatBefore + R.H->OffenceHeat, 0.001f);
	R.W.Tick(R.H->StaggerSec + 0.3f);
	TestFalse(TEXT("Recovered after the stagger"), E->IsStaggered());
	TestTrue(TEXT("Chasing again"), E->IsChasing());
	TestTrue(TEXT("Still alive"), IsValid(E) && R.H->GetEnforcers().Contains(E));
	return true;
}

HEAT_TEST(FHtStaggerNoStack, "Test.Enforcer.Laser.RepeatedBoltsRestartTheStaggerButNeverStackIt")
bool FHtStaggerNoStack::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	R.WaitForEnforcers(1);
	AEnforcerShip* E = R.H->SpawnEnforcer(EEnforcerKind::Cruiser, R.Dist() + 5000.f);
	if (!TestNotNull(TEXT("A chaser in the line of fire"), E)) { return false; }
	TestTrue(TEXT("Bolt"), R.FireBolts(1));
	R.W.Tick(0.3f);
	TestTrue(TEXT("Bolt again"), R.FireBolts(1));
	if (R.Bolts.Num() >= 2 && R.Bolts.Last().Target == E)
	{
		TestTrue(FString::Printf(TEXT("Never more than one stagger (%.2f)"), E->GetStaggerSecondsLeft()), E->GetStaggerSecondsLeft() <= R.H->StaggerSec + 0.01f);
	}
	return true;
}

// ---------------------------------------------------------------- dropping back and run end

HEAT_TEST(FHtDropBack, "Test.Enforcer.Despawn.WhenHeatReachesZeroTheChasersDropBackAndVanish")
bool FHtDropBack::RunTest(const FString&)
{
	FHeatRig R(true, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->DecayDelaySec = 0.5f;
	R.H->DecaySecPerStar = 1.f;
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("Chasers appear"), R.WaitForEnforcers(1))) { return false; }
	TArray<TWeakObjectPtr<AEnforcerShip>> Seen;
	for (AEnforcerShip* E : R.H->GetEnforcers()) { Seen.Add(E); }
	R.W.Tick(1.f);
	TestEqual(TEXT("Heat reached 0 (set up)"), R.H->GetHeat(), 0.f);
	bool bGone = false;
	for (int32 i = 0; i < 8 * 60 && !bGone; ++i) { R.W.Tick(Frame); bGone = R.H->GetEnforcers().Num() == 0; }
	TestTrue(TEXT("Chasers are gone within 8 s of heat 0"), bGone);
	for (const TWeakObjectPtr<AEnforcerShip>& Ptr : Seen) { TestFalse(TEXT("The actor is destroyed"), Ptr.IsValid()); }
	R.W.Tick(3.f);
	TestEqual(TEXT("None come back at heat 0"), R.H->GetEnforcers().Num(), 0);
	return true;
}

HEAT_TEST(FHtRunEndFail, "Test.Enforcer.Despawn.TheyVanishWhenTheRunFails")
bool FHtRunEndFail::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(2.f);
	if (!TestTrue(TEXT("Chasers appear"), R.WaitForEnforcers(1))) { return false; }
	R.T->FailRun(ERunFailReason::OutOfTime);
	R.W.Tick(1.f);
	TestEqual(TEXT("No Enforcers a second after the fail"), R.H->GetEnforcers().Num(), 0);
	R.W.Tick(3.f);
	TestEqual(TEXT("None respawn although heat is still up"), R.H->GetEnforcers().Num(), 0);
	TestNearlyEqual(TEXT("The heat itself is not wiped (the peak and rating read it)"), R.H->GetHeatPeak(), 2.f, 0.001f);
	return true;
}

HEAT_TEST(FHtRunEndDelivery, "Test.Enforcer.Despawn.TheyVanishWhenTheRunIsDelivered")
bool FHtRunEndDelivery::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.H->AddHeat(1.f);
	if (!TestTrue(TEXT("Chasers appear"), R.WaitForEnforcers(1))) { return false; }
	R.T->NotifyRingCrossed();
	R.W.Tick(1.f);
	TestEqual(TEXT("No Enforcers a second after the delivery"), R.H->GetEnforcers().Num(), 0);
	R.W.Tick(3.f);
	TestEqual(TEXT("None respawn"), R.H->GetEnforcers().Num(), 0);
	return true;
}

HEAT_TEST(FHtCaptureEnds, "Test.Enforcer.Despawn.AfterACaptureNoBeamIsLeft")
bool FHtCaptureEnds::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(5.f);
	if (!TestTrue(TEXT("Captured (set up)"), R.T->IsRunFailed())) { return false; }
	R.W.Tick(1.f);
	TestEqual(TEXT("The Enforcers are gone"), R.H->GetEnforcers().Num(), 0);
	TestFalse(TEXT("No beam"), R.H->IsBeamOnPip());
	return true;
}

// ---------------------------------------------------------------- restart

HEAT_TEST(FHtRestart, "Test.Heat.Restart.RestartRunResetsHeatPeakEnforcersAndCapture")
bool FHtRestart::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(1.f);
	TestTrue(TEXT("Heat, peak, Enforcers and capture are all up (set up)"),
		R.H->GetHeat() > 2.9f && R.H->GetHeatPeak() > 2.9f && R.H->GetEnforcers().Num() > 0 && R.H->GetCaptureProgress() > 0.f);
	R.T->RestartRun();
	TestEqual(TEXT("Heat 0"), R.H->GetHeat(), 0.f);
	TestEqual(TEXT("Stars 0"), R.H->GetHeatStars(), 0);
	TestEqual(TEXT("Peak 0"), R.H->GetHeatPeak(), 0.f);
	TestEqual(TEXT("No Enforcers (immediately)"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("Capture 0"), R.H->GetCaptureProgress(), 0.f);
	TestFalse(TEXT("No beam"), R.H->IsBeamOnPip());
	R.W.Tick(3.f);
	TestEqual(TEXT("Still no Enforcers after 3 s"), R.H->GetEnforcers().Num(), 0);
	TestEqual(TEXT("Still heat 0"), R.H->GetHeat(), 0.f);
	TestFalse(TEXT("Not failed"), R.T->IsRunFailed());
	// The system works again in the new run.
	R.H->AddHeat(1.f);
	TestTrue(TEXT("Chasers spawn again after a retry"), R.WaitForEnforcers(1));
	return true;
}

HEAT_TEST(FHtRestartAfterCapture, "Test.Heat.Restart.RetryAfterACaptureStartsClean")
bool FHtRestartAfterCapture::RunTest(const FString&)
{
	FHeatRig R(false, true);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(5.f);
	if (!TestTrue(TEXT("Captured (set up)"), R.T->IsRunFailed())) { return false; }
	R.T->RestartRun();
	TestFalse(TEXT("The run is not failed"), R.T->IsRunFailed());
	TestEqual(TEXT("Heat 0"), R.H->GetHeat(), 0.f);
	TestEqual(TEXT("Peak 0"), R.H->GetHeatPeak(), 0.f);
	TestEqual(TEXT("Capture 0"), R.H->GetCaptureProgress(), 0.f);
	R.W.Tick(2.f);
	TestFalse(TEXT("Still not failed"), R.T->IsRunFailed());
	return true;
}

// ---------------------------------------------------------------- HUD data

HEAT_TEST(FHtHud, "Test.Hud.Heat.ShowsTheHeatValueStarsAndStageText")
bool FHtHud::RunTest(const FString&)
{
	FHeatRig R(false, true);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Heat 0"), Hud->GetHudData().HeatValue, 0.f);
	TestEqual(TEXT("0 stars"), Hud->GetHudData().HeatStars, 0);
	TestTrue(TEXT("No stage text at 0"), Hud->GetHudData().HeatStageText.IsEmpty());
	TestEqual(TEXT("Label from UI_HUD_HEAT"), Hud->GetHudData().HeatLabel, Ui(TEXT("UI_HUD_HEAT")));
	TestFalse(TEXT("The row exists (not the raw id)"), Hud->GetHudData().HeatLabel.IsEmpty() || Hud->GetHudData().HeatLabel == TEXT("UI_HUD_HEAT"));
	const TCHAR* Ids[3] = { TEXT("UI_HUD_HEAT_1"), TEXT("UI_HUD_HEAT_2"), TEXT("UI_HUD_HEAT_3") };
	R.H->AddHeat(1.5f);
	Hud->UpdateHudData(R.P, nullptr);
	TestNearlyEqual(TEXT("Fractional value 1.5"), Hud->GetHudData().HeatValue, 1.5f, 0.001f);
	TestEqual(TEXT("1 whole star"), Hud->GetHudData().HeatStars, 1);
	TestEqual(TEXT("Stage 1 text"), Hud->GetHudData().HeatStageText, Ui(Ids[0]));
	R.H->AddHeat(0.5f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("2 stars"), Hud->GetHudData().HeatStars, 2);
	TestEqual(TEXT("Stage 2 text"), Hud->GetHudData().HeatStageText, Ui(Ids[1]));
	R.H->AddHeat(5.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("3 stars"), Hud->GetHudData().HeatStars, 3);
	TestEqual(TEXT("Stage 3 text"), Hud->GetHudData().HeatStageText, Ui(Ids[2]));
	for (const TCHAR* Id : Ids) { TestFalse(*FString::Printf(TEXT("%s exists in ui_text.csv"), Id), Ui(Id).IsEmpty() || Ui(Id) == Id); }
	return true;
}

HEAT_TEST(FHtHudCapture, "Test.Hud.Heat.TheCaptureRingFillsWithABeamAndDrainsAfterIt")
bool FHtHudCapture::RunTest(const FString&)
{
	FHeatRig R(false, true);
	ACrustBucketHUD* Hud = R.Valid() ? R.W.Spawn<ACrustBucketHUD>() : nullptr;
	if (!TestTrue(TEXT("Rig"), R.Valid() && Hud)) { return false; }
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("No ring at the start"), Hud->GetHudData().CaptureRingFraction, 0.f);
	TestFalse(TEXT("No beam"), Hud->GetHudData().bCaptureActive);
	TestTrue(TEXT("No warning"), Hud->GetHudData().CaptureWarningText.IsEmpty());
	TestEqual(TEXT("Label from UI_HUD_CAPTURE_RING"), Hud->GetHudData().CaptureLabel, Ui(TEXT("UI_HUD_CAPTURE_RING")));
	TestFalse(TEXT("The label row exists"), Hud->GetHudData().CaptureLabel.IsEmpty() || Hud->GetHudData().CaptureLabel == TEXT("UI_HUD_CAPTURE_RING"));

	R.H->BeamReacquireDelaySec = 6.f;
	if (!TestTrue(TEXT("A beam comes on"), R.GoToBeam())) { return false; }
	R.W.Tick(1.f);
	Hud->UpdateHudData(R.P, nullptr);
	TestTrue(TEXT("Beam active"), Hud->GetHudData().bCaptureActive);
	TestNearlyEqual(TEXT("Ring follows the capture progress"), Hud->GetHudData().CaptureRingFraction, R.H->GetCaptureProgress(), 0.001f);
	TestTrue(TEXT("The ring is partly full"), Hud->GetHudData().CaptureRingFraction > 0.15f && Hud->GetHudData().CaptureRingFraction < 0.9f);
	TestEqual(TEXT("Warning from UI_HUD_CAPTURE_WARNING"), Hud->GetHudData().CaptureWarningText, Ui(TEXT("UI_HUD_CAPTURE_WARNING")));
	TestFalse(TEXT("The warning row exists"), Hud->GetHudData().CaptureWarningText.IsEmpty() || Hud->GetHudData().CaptureWarningText == TEXT("UI_HUD_CAPTURE_WARNING"));
	const float Full = Hud->GetHudData().CaptureRingFraction;

	R.H->BreakTractorBeams();
	R.W.Tick(0.4f);
	Hud->UpdateHudData(R.P, nullptr);
	TestFalse(TEXT("Beam no longer active"), Hud->GetHudData().bCaptureActive);
	TestTrue(TEXT("No warning once it broke"), Hud->GetHudData().CaptureWarningText.IsEmpty());
	TestTrue(FString::Printf(TEXT("The ring drains (%.2f -> %.2f)"), Full, Hud->GetHudData().CaptureRingFraction), Hud->GetHudData().CaptureRingFraction < Full);
	TestNearlyEqual(TEXT("Still follows the progress"), Hud->GetHudData().CaptureRingFraction, R.H->GetCaptureProgress(), 0.001f);
	R.W.Tick(R.H->CaptureDrainSec + 0.5f);
	Hud->UpdateHudData(R.P, nullptr);
	TestEqual(TEXT("Ring empty"), Hud->GetHudData().CaptureRingFraction, 0.f);
	return true;
}
