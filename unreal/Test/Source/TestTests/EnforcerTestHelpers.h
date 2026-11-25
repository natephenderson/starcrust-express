// T-078 (code task T-079) NOTE: the post-fire ESCAPE WINDOW described below was REMOVED in M2 round 3 (spec work/T-069/m2_round3_spec.md section 4). The beam now decides at the moment it
// fires: an open EVADE window (a barrel roll started, or a style ability fired, within the last 0.5 s) dodges it, otherwise Pip is Captured on that frame. Removed API:
// BeamEscapeWindowSec, IsBeamEscapeWindowOpen, GetBeamEscapeRemainingSec, IsBeamOnPip, FCrustBucketHudData::bBeamEscapeWindow and BeamEscapeText, UI_HUD_BEAM_ESCAPE. The current
// contract is in Round3Helpers.h; the paragraphs below are the T-075 text with those parts historical. Tests use AnyTractorBeamOn() and WaitForFire() instead.
// T-075 (code task T-076): shared rig and API contract for the M2 round 2 Enforcer rework: Enforcers hold station AHEAD of Pip, can be destroyed, no longer ram, and fire a
// telegraphed tractor beam with an escape window. Written before the code exists, so these files do not compile until the Programmer adds the API below. Names are QA's: match
// them, or tell QA in a task note (never weaken a check). Spec: work/T-069/m2_round2_spec.md section 6. Design Doc: Heat and enforcers, Traffic and obstacles, Hull and fail
// states, HUD, Style drive and abilities. Every number is a tunable (UPROPERTY EditAnywhere on UHeatComponent), read live by the tests.
//
// ===================================================== API (module Test)
// UHeatComponent (HeatComponent.h)
//   NEW tunables (defaults in brackets):
//     float StationAheadMinCm = 6000;  float StationAheadMaxCm = 9000;   // an Enforcer holds station this far AHEAD of Pip along the tunnel (60 to 90 m)
//     float StationToleranceCm = 1000;                                   // "on station" = within this of its target distance
//     float RetakeStationSec = 4;                                        // after a Warp broke station-keeping, the Enforcers are back on station about this long after the jump ends
//     float BeamChargeSec = 3;  float BeamEscapeWindowSec = 0.5;  float BeamRechargeSec = 6;
//     float EnforcerHitHeat = 0.1;  float EnforcerKillHeat = 0.5;           // each bolt that hits an Enforcer +0.1 (NOT OffenceHeat); destroying one +0.5 ON TOP of the killing bolt's 0.1 (no double count)
//   KEPT: MaxHeat, OffenceHeat, DecayDelaySec, DecaySecPerStar, ChaserCount, ArrivalDelaySec, ShootDamage (5), ShotIntervalSec (2.5), TractorRangeCm (the beam must be able to reach
//     a Cruiser on station: the tests need TractorRangeCm >= StationAheadMaxCm, so raise it to 9000+ or keep Cruiser stations inside 80 m; the old default of 8000 is not pinned),
//     GetHeat, GetHeatStars, GetHeatPeak, AddHeat, SetHeat, GetEnforcers, SpawnEnforcer, ResetForRetry, GetSecondsSinceOffence.
//     GetEnforcers() holds only live, NOT destroyed ships (a destroyed one leaves the list at once; the actor may stay a moment for its pop).
//   REMOVED (the tests probe these at compile time and fail if they are still there): RamDamage, RamIntervalSec, CaptureSec, CaptureDrainSec, BeamReacquireDelaySec, StaggerSec,
//     GetCaptureProgress().
//   Beam state (the HUD reads these; "the beam" = the telegraphed tractor beam):
//     bool  IsBeamCharging() const;               // some Cruiser is counting down its charge
//     float GetBeamChargeRemainingSec() const;    // seconds until that beam fires (BeamChargeSec at the start, falling to 0); the soonest one if several; 0 when not charging
//     float GetBeamChargeFraction() const;        // 0..1 = 1 - remaining / BeamChargeSec: the countdown ring closing. 0 when not charging
//     AEnforcerShip* GetChargingEnforcer() const; // the Cruiser the ring is drawn over, null when not charging
//     bool  IsBeamEscapeWindowOpen() const;       // the beam has fired and the player has not escaped yet (BeamEscapeWindowSec long)
//     float GetBeamEscapeRemainingSec() const;    // seconds left in the window, 0 when closed
//     bool  IsBeamOnPip() const;                  // == IsBeamEscapeWindowOpen() (the beam is on Pip from the moment it fires until the player escapes or is captured)
//     float GetSecondsSinceBeamDodged() const;    // 1e6 before the first escape of this run; reset to 0 by an escape
//     float GetSecondsSinceEnforcerDown() const;  // 1e6 before the first Enforcer kill of this run; reset to 0 by a kill
//     void  BreakTractorBeams();                  // THE ESCAPE HOOK (barrel roll start, Blink, Warp and now Crust Shield call it): inside the escape window it escapes the beam. Outside the
//                                                 // window it does nothing (it does not cancel a charge, and a roll before the window is no insurance).
//   ResetForRetry also clears all of the above (no charge, no window, both timers back to 1e6, every Enforcer destroyed).
// AEnforcerShip (EnforcerShip.h; still an ATrafficObject)
//   EEnforcerKind GetKind();  IsLeaving();  IsChasing() (true unless leaving);  GetToughness() 6 for Patrol and 12 for Cruiser;  GetHullDamage() (collision) 20 / 40.
//   REMOVED: IsStaggered(), GetStaggerSecondsLeft(), Stagger().
//   NEW:  float GetAheadCm() const;      // signed distance along the tunnel from Pip to this ship, positive = ahead of Pip
//         bool  IsOnStation() const;     // holding station: within StationToleranceCm of its target distance, and not broken by a Warp
//         void  SetStationOverride(float AheadCm, float RightCm, float UpCm);   // TEST HOOK: pins the target station to that distance ahead and that offset from the centre line
//                                                                                // (tunnel Right and Up). The ship holds it exactly like a default station. ClearStationOverride() undoes it.
//         void  ClearStationOverride();
//         bool  IsBeamCharging() const;  float GetBeamChargeRemainingSec() const;  float GetBeamChargeFraction() const;   // this ship's own charge (Cruiser only)
//         float GetBeamRechargeRemainingSec() const;   // after an escape: seconds until it may start charging again (BeamRechargeSec, falling to 0). 0 when ready
//         bool  IsTractorBeamOn() const;               // this ship's beam has fired and the window is open
// AEnforcerBolt (EnforcerShip.h): public, a real actor in the world with travel time (the tests find them with TActorIterator<AEnforcerBolt>). Not hitscan.
// FTrafficSpec::For(ETrafficType::Enforcer) (the authored Enforcer row = the cruiser): Toughness 12, HullDamage 40, ETrafficLaserRule::RaisesHeat, bAvoidOnly FALSE (it can be shot
//   and locked), bCivilian false, KillBoostRefill and CollisionSpeedFraction 0.5 (the refill is NOT pinned). A Patrol AEnforcerShip overrides its own spec to 6 hits and 20 hull.
// FCrustBucketHudData (filled by UpdateHudData(Pawn, Zone)):
//   bool    bBeamCharging;  float BeamChargeRemainingSec;  float BeamChargeFraction;  AEnforcerShip* BeamChargeShip;   // mirrors of the HeatComponent; ship null when not charging
//   FString BeamChargeLabel;     // UI_HUD_BEAM_CHARGING, always
//   FString BeamWarningText;     // UI_HUD_BEAM_INCOMING while bBeamCharging, else ""
//   bool    bBeamEscapeWindow;   // IsBeamEscapeWindowOpen()
//   FString BeamEscapeText;      // UI_HUD_BEAM_ESCAPE while the window is open, else ""
//   FString BeamDodgedText;      // UI_HUD_BEAM_DODGED for about a second after an escape (set at 0.3 s, clear at 3 s), else ""
//   FString EnforcerDownText;    // UI_HUD_ENFORCER_DOWN for about a second after an Enforcer kill (set at 0.3 s, clear at 3 s), else ""
//   REMOVED: CaptureRingFraction, bCaptureActive, CaptureLabel, CaptureWarningText; CrustBucketHUD.cpp no longer mentions UI_HUD_CAPTURE_RING or UI_HUD_CAPTURE_WARNING.
//
// ===================================================== RULES the tests pin down (the ones marked DEFINED are QA's reading of the spec; tell QA if you disagree)
//   STATION: from 1 star the Enforcers arrive from AHEAD of Pip (never behind, never overlapping Pip), match Pip's speed and hold station StationAheadMinCm..StationAheadMaxCm ahead
//     (+- StationToleranceCm), at cruise and at boost. Stations are staggered across the tube: each is clear of Pip's centre line (so a Pip on the centre line never touches one), no two
//     overlap, all inside the tube. They face back at Pip. They shoot backwards: a bolt is an AEnforcerBolt that flies, can be dodged (a Pip that leaves the line before it arrives is
//     not hit) and takes time to arrive (not under 0.1 s here).
//   WARP: a Warp breaks station-keeping at once (IsOnStation false). The Enforcers fall behind (Pip lands about 800 m ahead of them), then catch up PAST Pip's side (staying clear of
//     the ship: no collision, no speed loss) and are back on station between 1 s and RetakeStationSec + 1.5 s after the jump ended. RetakeStationSec is followed (8 gives 4 .. 9.5 s).
//   DESTRUCTIBLE: Patrol 6 hits, Cruiser 12. Every bolt that hits +EnforcerHitHeat (0.1; civilian and cargo offences stay OffenceHeat 0.5); the killing bolt adds EnforcerKillHeat (0.5) more, once, with no double count by OnLaserKill (a Patrol kill = 6 x 0.1 + 0.5 = +1.1, a Cruiser kill = +1.7).
//     Kills raise the enforcer-down pop. Reinforcements: while heat >= 1 star the ChaserCount is refilled (as before), so a kill is replaced after the arrival delay.
//     NO STAGGER (my call: retired; a staggered ship breaks station-keeping and the lock-on homing, and the Design Doc retires it). A bolt does not move the ship.
//     Enforcers are lockable (they are destructible); the lock homes the bolts as for any target.
//   NO RAMMING: nothing an Enforcer does costs hull except bolts (ShootDamage). If Pip collides with one (a test teleports Pip into it) it is the traffic collision: the type's
//     collision HullDamage (20 patrol, 40 cruiser), speed to 50 percent of cruise, once per overlap episode, no heat, no civilian hit.
//   TRACTOR BEAM at 3 whole stars (DEFINED details marked):
//     A Cruiser that IsOnStation and is within TractorRangeCm and not recharging starts a charge of BeamChargeSec. Patrols never charge. One charge per Cruiser.
//     At 0 the beam fires: IsBeamOnPip, the escape window opens for BeamEscapeWindowSec. If the window runs out without an escape: FailRun(Captured) on that frame, once.
//     ESCAPE: any of these in the window frees Pip: a barrel roll that starts (the pawn calls BreakTractorBeams), Blink, Warp, Crust Shield (all through BreakTractorBeams), or
//     DEFINED "already active when it fires": a barrel roll still running, or any style ability still active (IsAbilityActive), at the moment the beam fires, escapes at once.
//     An escape: window closed, no capture, GetSecondsSinceBeamDodged reset, the Cruiser recharges BeamRechargeSec (from the escape) and then charges again from full.
//     NO CHARGE while heat is under 3 whole stars (a charge in progress is cancelled when heat falls below 3 stars), DEFINED: a Cruiser that loses station (Warp) cancels its charge
//     (a fresh full charge starts after it is back on station), destroying the Cruiser cancels the charge and the beam.
//     The run ending (fail or delivery) or RestartRun removes everything.
//
// NOT AUTOMATED (Director to playtest): how the countdown ring and warning read, the beam look and hum, whether 0.5 s is enough to escape by reflex, whether the Enforcer stations feel
//   fair, how the catch-up after a Warp looks (speed of the Enforcers), the bolt visuals and speed feel, siren and radio, whether shooting the incoming bolts is wanted (the Design Doc quote says
//   "shoot them down with a laser"; the criteria say only that the Enforcers can be shot, so bolts are not pinned as shootable).

#pragma once

#include "Misc/AutomationTest.h"
#include "EngineUtils.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "RunTypes.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "HeatComponent.h"
#include "EnforcerShip.h"
#include "StyleDriveComponent.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include <type_traits>

#define ENF_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ENF_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ENF_FLAGS)

namespace EnfTest
{
	constexpr float Frame = 1.f / 60.f;

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }
	inline bool RowExists(const FString& Text, const TCHAR* Id) { return !Text.IsEmpty() && Text != Id; }

	/**
	 * A straight 12 km tunnel (along +X, so the tunnel Right is +Y and Up is +Z) with the ship at its start, flying hands off at cruise, a run started. MaxHeat is raised to 50 so
	 * kills can be counted without the clamp. Decay is off. Harmless (ShootDamage 0) and beamless (BeamChargeSec huge) unless asked, so a test only gets the Enforcer behaviour it is about.
	 */
	struct FEnfRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		UHeatComponent* H = nullptr;
		UStyleDriveComponent* S = nullptr;
		TArray<FLaserBoltEvent> Bolts;
		TArray<FLaserKillEvent> Kills;
		int32 FailCount = 0;
		FTunnelRunOutcome LastOutcome;
		float Speed = 0.f;
		bool bBoost = false;
		bool bFire = false;

		explicit FEnfRig(bool bHarmless = true, bool bBeamless = true)
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 40; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			const FTransform Start = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(Start.GetLocation(), Start.Rotator());
			if (!P) { return; }
			H = P->HeatComp;
			S = P->StyleDrive;
			if (!H || !S) { return; }
			FlightTest::Fly(P);
			H->DecayDelaySec = 1.0e6f;
			H->MaxHeat = 50.f;
			if (bHarmless) { H->ShootDamage = 0.f; }
			if (bBeamless) { H->BeamChargeSec = 1.0e6f; }
			T->StartRun(100);
			T->OnRunFailed.AddLambda([this](const FTunnelRunOutcome& O) { ++FailCount; LastOutcome = O; });
			P->OnLaserBolt.AddLambda([this](const FLaserBoltEvent& E) { Bolts.Add(E); });
			P->OnLaserKill.AddLambda([this](const FLaserKillEvent& E) { Kills.Add(E); });
			W.Tick(1.f);
			Speed = P->GetFlightModel().GetSpeed();
		}

		bool Valid() const { return W.IsReady() && T && P && H && S; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }
		float DistOf(const AActor* A) const { return T->GetClosestDistanceAlongTunnel(A->GetActorLocation()); }
		float AheadOf(const AActor* A) const { return DistOf(A) - Dist(); }
		/** The ship's offset from the centre line at its own distance: X = tunnel Right, Y = tunnel Up. */
		FVector2D Lateral(const AActor* A) const
		{
			const float D = DistOf(A);
			const FTunnelFrame F = T->GetTunnelFrameAt(D);
			const FVector Rel = A->GetActorLocation() - F.Center;
			return FVector2D(FVector::DotProduct(Rel, F.Right), FVector::DotProduct(Rel, F.Up));
		}

		void Apply() const
		{
			FShipInput In = FlightTest::MakeInput(bBoost);
			In.bLaser = bFire;
			P->SetDebugInput(In);
		}
		void Run(float Seconds) { Apply(); W.Tick(Seconds); }
		void Hands() { bBoost = false; bFire = false; Apply(); }

		/** Holds fire frame by frame until exactly N more bolts were fired, then lets go. False if it took more than 10 s. */
		bool FireBolts(int32 N)
		{
			const int32 Target = Bolts.Num() + N;
			bFire = true;
			Apply();
			for (int32 i = 0; i < 600 && Bolts.Num() < Target; ++i) { W.Tick(Frame); }
			bFire = false;
			Apply();
			return Bolts.Num() == Target;
		}

		/**
		 * A chaser pinned to a station (default: dead ahead on the centre line, 50 m, nearer than any default station so the laser reaches it first). Gives heat 1 if there is none and
		 * turns the automatic arrivals off (ChaserCount 0) so the pinned ships are the only ones; at 3 stars the system may still add its own Cruiser if none lives (spawn a Cruiser
		 * first when that matters).
		 */
		AEnforcerShip* Station(EEnforcerKind Kind, float AheadCm = 5000.f, float Right = 0.f, float Up = 0.f)
		{
			H->ChaserCount = 0;
			if (H->GetHeat() < 1.f) { H->AddHeat(1.f - H->GetHeat()); }
			AEnforcerShip* E = H->SpawnEnforcer(Kind, Dist() + AheadCm);
			if (E) { E->SetStationOverride(AheadCm, Right, Up); }
			Apply();
			W.Tick(0.3f);
			return E;
		}

		int32 CountKind(EEnforcerKind Kind) const
		{
			int32 N = 0;
			for (const AEnforcerShip* E : H->GetEnforcers()) { if (E && E->GetKind() == Kind) { ++N; } }
			return N;
		}
		AEnforcerShip* FirstOf(EEnforcerKind Kind) const
		{
			for (AEnforcerShip* E : H->GetEnforcers()) { if (E && E->GetKind() == Kind) { return E; } }
			return nullptr;
		}

		bool WaitForEnforcers(int32 N, float Max = 3.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && H->GetEnforcers().Num() < N; ++i) { W.Tick(Frame); }
			return H->GetEnforcers().Num() >= N;
		}
		/** Ticks until every Enforcer (at least N of them) is on station. */
		bool WaitOnStation(int32 N = 1, float Max = 15.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame); ++i)
			{
				if (H->GetEnforcers().Num() >= N)
				{
					bool bAll = true;
					for (const AEnforcerShip* E : H->GetEnforcers()) { bAll = bAll && E && E->IsOnStation(); }
					if (bAll) { return true; }
				}
				W.Tick(Frame);
			}
			return false;
		}

		/** Heat 3, run until the first Cruiser starts charging (the natural arrival). */
		bool GoToCharge(float Max = 25.f)
		{
			H->AddHeat(3.f);
			return WaitForCharge(Max);
		}
		bool WaitForCharge(float Max = 25.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !H->IsBeamCharging(); ++i) { W.Tick(Frame); }
			return H->IsBeamCharging();
		}
		/** T-078: ticks until the beam has fired (the charge is over) or the run failed. False if neither happens within Max. After it, the outcome is already decided: dodged or Captured. */
		bool WaitForFire(float Max = 8.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && H->IsBeamCharging() && !T->IsRunFailed(); ++i) { W.Tick(Frame); }
			return !H->IsBeamCharging() || T->IsRunFailed();
		}
		/** Ticks until the charge has Remaining seconds or less left (false if the charge ends first). */
		bool WaitForRemaining(float Remaining, float Max = 8.f)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame); ++i)
			{
				if (!H->IsBeamCharging()) { return false; }
				if (H->GetBeamChargeRemainingSec() <= Remaining) { return true; }
				W.Tick(Frame);
			}
			return false;
		}

		/** A barrel roll to the right through the debug input. True while rolling. */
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

		/** T-078: waits until the charge has Remaining seconds or less left, then starts a barrel roll to the right on the next tick (the stick and the button on one frame). True if it is rolling. */
		bool RollWhenRemaining(float Remaining)
		{
			if (!WaitForRemaining(Remaining)) { return false; }
			FShipInput In = FlightTest::MakeInput();
			In.Steer = FVector2D(1.0, 0.0);
			In.bThruster = true;
			P->SetDebugInput(In);
			W.Tick(Frame);
			In.bThruster = false;
			In.Steer = FVector2D::ZeroVector;
			P->SetDebugInput(In);
			return P->GetFlightModel().IsBarrelRolling();
		}

		/** T-078: waits until the charge has Remaining seconds or less left, then fires the style ability (see Style()). True if it fired. */
		bool StyleWhenRemaining(float Remaining, EStyleAbility A)
		{
			return WaitForRemaining(Remaining) && Style(A);
		}

		/** Selects A, fills the meter and fires. Blink goes sideways (steer right) so it never lands on the Cruiser ahead. */
		bool Style(EStyleAbility A)
		{
			S->SelectAbility(A);
			S->AddStyleCharge(S->MaxStyle);
			if (A == EStyleAbility::Blink)
			{
				FShipInput In = FlightTest::MakeInput();
				In.Steer = FVector2D(1.0, 0.0);
				P->SetDebugInput(In);
			}
			const bool bFired = S->FireSelectedAbility();
			P->SetDebugInput(FlightTest::MakeInput());
			return bFired;
		}

		/** The ship flown for Seconds; true if it was captured meanwhile. */
		bool CapturedWithin(float Seconds)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Seconds / Frame) && !T->IsRunFailed(); ++i) { W.Tick(Frame); }
			return T->IsRunFailed() && T->GetRunOutcome().FailReason == ERunFailReason::Captured;
		}
	};

	/** Live Enforcer bolts in the world. */
	inline TArray<AEnforcerBolt*> LiveBolts(UWorld* World)
	{
		TArray<AEnforcerBolt*> Out;
		for (TActorIterator<AEnforcerBolt> It(World); It; ++It) { if (IsValid(*It)) { Out.Add(*It); } }
		return Out;
	}

	// Compile-time probes: true if the type still has the removed API.
	template <class T, class = void> struct THasRamDamage : std::false_type {};
	template <class T> struct THasRamDamage<T, std::void_t<decltype(std::declval<T&>().RamDamage)>> : std::true_type {};
	template <class T, class = void> struct THasRamInterval : std::false_type {};
	template <class T> struct THasRamInterval<T, std::void_t<decltype(std::declval<T&>().RamIntervalSec)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureSec : std::false_type {};
	template <class T> struct THasCaptureSec<T, std::void_t<decltype(std::declval<T&>().CaptureSec)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureDrain : std::false_type {};
	template <class T> struct THasCaptureDrain<T, std::void_t<decltype(std::declval<T&>().CaptureDrainSec)>> : std::true_type {};
	template <class T, class = void> struct THasReacquire : std::false_type {};
	template <class T> struct THasReacquire<T, std::void_t<decltype(std::declval<T&>().BeamReacquireDelaySec)>> : std::true_type {};
	template <class T, class = void> struct THasStaggerSec : std::false_type {};
	template <class T> struct THasStaggerSec<T, std::void_t<decltype(std::declval<T&>().StaggerSec)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureProgress : std::false_type {};
	template <class T> struct THasCaptureProgress<T, std::void_t<decltype(std::declval<T&>().GetCaptureProgress())>> : std::true_type {};
	template <class T, class = void> struct THasIsStaggered : std::false_type {};
	template <class T> struct THasIsStaggered<T, std::void_t<decltype(std::declval<T&>().IsStaggered())>> : std::true_type {};
	template <class T, class = void> struct THasCaptureRingFraction : std::false_type {};
	template <class T> struct THasCaptureRingFraction<T, std::void_t<decltype(std::declval<T&>().CaptureRingFraction)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureActive : std::false_type {};
	template <class T> struct THasCaptureActive<T, std::void_t<decltype(std::declval<T&>().bCaptureActive)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureLabel : std::false_type {};
	template <class T> struct THasCaptureLabel<T, std::void_t<decltype(std::declval<T&>().CaptureLabel)>> : std::true_type {};
	template <class T, class = void> struct THasCaptureWarning : std::false_type {};
	template <class T> struct THasCaptureWarning<T, std::void_t<decltype(std::declval<T&>().CaptureWarningText)>> : std::true_type {};
}
