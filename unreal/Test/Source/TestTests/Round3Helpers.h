// T-092 (round 7) NOTE: the evade window, EvadeWindowSec / IsEvading, BeamTimeRollText, GetSecondsSinceBeamDodged, BeamRechargeSec (now BeamCooldownSec) and the Captured game over are GONE and heat with them; the
// parts of this contract about them are HISTORY. The current beam / lockdown / parry contract is Round7BHelpers.h. The FDilationGuard, AnyTractorBeamOn and the compile probes below are still used.
//
// T-078 (code task T-079): shared helpers and the API contract for M2 round 3 (Nate's T-069 build 2 playtest). Spec: work/T-069/m2_round3_spec.md sections 1-6.
// Written before the code exists: the new test files do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note
// (never weaken a check). Every number is a tunable, read live by the tests. Design Doc: Controls, Boost, Extra Crispy and gates, Tractor beam, Style drive, HUD.
//
// T-081 (round 4) NOTE: the thruster API below is SUPERSEDED where Round4Helpers.h says so: X / Left Alt (bThrusterDown) are gone, the stick on the press picks roll / thrust up / thrust down /
// nothing, and EvadeWindowSec is 0.3. GateSpeedRampSec is replaced by GateRampSecMin / GateRampSecMax. PerfectDodgeGapCm and PerfectDodgeGraceSec are gone. Read Round4Helpers.h first.
//
// ===================================================== API (module Test)
// FShipInput (ShipFlightModel.h)
//   NEW  bool bThrusterDown = false;   // X / Left Alt held. bThruster (A / Space) keeps its meaning and decides ON THE PRESS: a sideways stick = barrel roll,
//                                      // anything else = thrust UP for as long as the button stays held.
// FShipFlightModel
//   NEW tunables:  float ThrustSpeed = 4000;  float ThrustRampInSec = 0.15;  float ThrustEaseOutSec = 0.2;  float ThrustDrainPerSec = 0.2;
//                  float BarrelRollBoostCost = 0.10;   // fraction of the whole meter, taken when a roll starts
//                  float GateSpeedRampSec = 0.5;       // boost gate / Pepperoni Ring: speed eases to BoostSpeed over this long (<= 0: the old snap)
//   NEW queries:   float GetThrustSpeed() const;       // signed cm/s along the SHIP'S up axis (up positive). 0 when not thrusting and eased out
//                  int32 GetRollRefusedCount() const;  // presses that asked for a roll but found less than BarrelRollBoostCost in the meter
//   CHANGED:       GetManeuverVelocity() includes the thrust (UpAxis * GetThrustSpeed()) on top of a roll's slide; GetVelocity() therefore includes it too.
//   Thrust rules (DEFINED by QA where the spec is silent; tell QA if you disagree):
//     * The maneuver is chosen on the press frame (false -> true of bThruster), as for the roll: a sideways stick (past ThrusterDirectionThreshold AND larger
//       than the vertical push, the existing rule) = barrel roll; EVERYTHING ELSE (no stick, a weak push, stick up, stick down, a mostly vertical diagonal) = thrust up.
//       A press that asked for a roll never thrusts (not when it rolls, not when it is refused for the cooldown or for the boost cost), however long the button is held.
//       A press while a roll is spinning is ignored (no roll, no thrust). A press during the roll COOLDOWN with no direction thrusts normally.
//       The stick is not read again while the button stays held (pushing it later changes nothing).
//     * Thrust target = +ThrustSpeed while up is held, -ThrustSpeed while bThrusterDown is held, 0 when both or neither. The speed ramps toward the target (about
//       ThrustRampInSec from 0 to full, about ThrustEaseOutSec from full to 0), never overshoots and never exceeds ThrustSpeed.
//     * Allowed only with meter > 0 and no run-dry lockout (EBoostState Empty or Recharging means NO thrust: the target is 0). Thrust drains ThrustDrainPerSec per
//       second of held-and-allowed thrust (up OR down; up + down together: no drain), from the first frame. The meter does not refill while thrusting.
//       Emptying the meter by thrust locks it exactly like boosting dry (EBoostState Empty / Recharging, boost and thrust refused until the meter is back to
//       BoostReuseThreshold). Thrust and boost held together: NOT specified, NOT tested.
//     * Roll cost: a press that rolls takes BarrelRollBoostCost from the meter in that same Step. A roll needs meter >= BarrelRollBoostCost. The run-dry lockout does
//       NOT block a roll that the meter can pay for. A roll that takes the meter to 0 locks it. A refused press: no roll, no cooldown, no cost, GetRollRefusedCount()++.
//     * Gate ramp: OnPepperoniRingHit() (rings and boost gates) starts Extra Crispy, the +RingMeterBonus and the hold timer AT ONCE as before, but Speed does NOT jump:
//       it eases (ease-out: fast first, gentle finish) from the speed it had to BoostSpeed over GateSpeedRampSec. A ship already at or above BoostSpeed does not change.
//       The hold counts from the hit, not from the end of the ramp. A hit during the ease-down of a previous hold starts a fresh hold and a fresh ramp from the current speed.
// ACrustBucketPawn
//   NEW tunables (copied into the flight model, like the others, at BeginPlay): ThrustSpeed, ThrustRampInSec, ThrustEaseOutSec, ThrustDrainPerSec, BarrelRollBoostCost, GateSpeedRampSec
//   NEW:  float EvadeWindowSec = 0.5;      // tunable, read LIVE (the tests change it after the pawn is spawned)
//         bool  IsEvading() const;         // the evade window is open
//         float GetEvadeSecondsLeft() const;   // 0 when closed
//         float GetSecondsSinceNoBoost() const;   // 1e6 before the first refusal this run; 0 on the frame a roll is refused for boost
//         bool  bSlowMoEnabled = true;     // accessibility (UI_OPT_SLOWMO): false = Perfect Dodge gives its reward without time dilation
//   Evade window: opens (or restarts) EvadeWindowSec from the moment a barrel roll STARTS (a refused press does not) or any style ability fires (Blink, Crust Shield, Warp).
//     It does not follow the roll or the ability: it closes EvadeWindowSec after activation even while the roll (0.6 s) or the shield (4 s) is still running.
//     Thrust, boost and braking do not open it. Collisions, Enforcer bolts and walls IGNORE it (ApplyHullDamage works as usual). RestartRun closes it.
//   Input: A and Space = IA_Thruster (exclusive, name has no "Down"); X (Gamepad_FaceButton_Left) and Left Alt = an action whose name contains "ThrusterDown" (exclusive).
//     Left Alt was free (checked in the pawn mapping). Held = FShipInput::bThrusterDown.
//   RestartRun (ResetForRetry): closes the evade window, zeroes the thrust state (speed 0, no held thrust input), clears the no-boost timer.
// UEnforcerComponent
//   REMOVED (the tests probe these at compile time and fail if they are still there): BeamEscapeWindowSec, IsBeamEscapeWindowOpen(), GetBeamEscapeRemainingSec(), IsBeamOnPip().
//   Kept: BeamChargeSec (3), BeamRechargeSec (6), IsBeamCharging, GetBeamChargeRemainingSec, GetBeamChargeFraction, GetChargingEnforcer, GetSecondsSinceBeamDodged, BreakTractorBeams (may
//   stay or go: no test calls it).
//   Beam fire (the charge reaches 0): pawn evading -> dodged (SecondsSinceBeamDodged = 0, the Cruiser's beam is off, it recharges BeamRechargeSec, then charges again from full);
//   not evading -> ATunnelTrack::FailRun(Captured) on that same frame, once. Nothing the player does AFTER the fire frame matters. Destroying the Cruiser during the charge cancels it (unchanged).
// FCrustBucketHudData (UpdateHudData)
//   REMOVED: bBeamEscapeWindow, BeamEscapeText (UI_HUD_BEAM_ESCAPE is retired; CrustBucketHUD.cpp no longer mentions it).
//   NEW:  FString BeamTimeRollText;   // UI_HUD_BEAM_TIME_ROLL while a beam charges and 0 < remaining <= EvadeWindowSec (the last half second), else "".
//                                      // (Not shown with 1 s or more left. Between 0.5 and 1 s: not specified, not tested.)
//         FString NoBoostText;        // UI_HUD_NO_BOOST from the frame a roll is refused for boost until about 1 s later: set at 0.1 s, empty at 3 s. Else "".
//         FString PerfectDodgeText;   // UI_HUD_PERFECT_DODGE for about a second after a Perfect Dodge: set at 0.1 s, empty at 3 s. Else "".
// UStyleDriveComponent (Perfect Dodge; all tunables read live)
//   NEW tunables: float PerfectDodgeGapCm = 150;  float PerfectDodgeCharge = 40;  float PerfectDodgeGraceSec = 0.2;  float PerfectDodgeSpeedSec = 1.0;
//                 float SlowMoScale = 0.3;  float SlowMoSec = 0.6;  float SlowMoEaseSec = 0.15;  float PerfectDodgeCooldownSec = 2.0;
//   NEW queries:  int32 GetPerfectDodgeCount() const;            // this run
//                 float GetSecondsSincePerfectDodge() const;     // 1e6 before the first
//                 float GetPerfectDodgeCooldownLeftSec() const;  // REAL time, 0 when ready
//                 bool  IsPerfectDodgeBurstActive() const;       // the 1 s speed burst runs
//   NEW enum value EStyleEvent::PerfectDodge (GetLastEvent()), GetLastEventCharge() == the style it gave.
//   Rules:
//     TRIGGER: a live ATrafficObject (the existing near-miss rules: not destroyed, passed without touching it, once per object) whose surface gap (centre distance - ship radius -
//       object radius) got to PerfectDodgeGapCm or less on a frame where a barrel roll is spinning, OR a thruster button (A/Space no-direction up, X/Left Alt down) is held, OR one of
//       those ended less than PerfectDodgeGraceSec ago. Judged when the pass is judged (the object is behind the ship or the gap is back over NearMissDistanceCm).
//       It REPLACES the near miss / roll-gap charge for that object (one event, never two). Not on cooldown (see below). Without a roll or thrust it is a plain near miss.
//       A gap over PerfectDodgeGapCm is the old rule: roll = RollGapCharge, plain = NearMissCharge. NearMissDistanceCm stays 300.
//     REWARD: PerfectDodgeCharge (40) style as a CHAIN EVENT at base 40 (the n-th event of a chain gives 40 + ChainBonus * (n - 1)); EStyleEvent::PerfectDodge; speed set to at least
//       BoostSpeed for PerfectDodgeSpeedSec of GAME time with NO meter drain from the burst itself; the HUD pop; bullet time unless pawn bSlowMoEnabled is false.
//     BULLET TIME: UGameplayStatics::GetGlobalTimeDilation(World) = SlowMoScale for SlowMoSec of REAL time (UWorld::GetRealTimeSeconds(), which the tests' manual World->Tick(LEVELTICK_All, 1/60)
//       advances by the undilated 1/60), easing back to exactly 1.0 over the last SlowMoEaseSec. Game-time timers (Extra Crispy hold, the burst, the delivery timer) run slowed.
//     COOLDOWN: PerfectDodgeCooldownSec of REAL time from a perfect dodge to the next one. A pass that qualifies inside the cooldown is a plain near miss (or roll gap).
//     RESTART: ResetForRetry (RestartRun) clears the cooldown, the burst, the count, the pop timer and sets the global dilation back to 1.0 at once.
//
// ===================================================== NOT AUTOMATED (Director to playtest)
//   How the thrust feels (ramp, 4000 cm/s, the drain), whether 0.5 s of evade is fair for the beam, the "Roll... NOW!" prompt look, the no-boost flash look, how bullet time looks and
//   sounds, whether 150 cm is a good perfect-dodge gap at 11000 cm/s, the speed burst feel, the Bullet Time option menu, Left Alt as a key. A Perfect Dodge past an ENFORCER (spec 6 lists them;
//   the existing near miss code skips Enforcers and a station-keeping Enforcer is never passed, so there is nothing deterministic to fly past). Thrust together with boost.
//   Whether a real DualSense reports the right stick's Y the same way as the test input (the reticle Y bug, see ReticleYTests.cpp).

#pragma once

#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/WorldSettings.h"
#include "ShipFlightModel.h"
#include "FlightTestHelpers.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "EnforcerComponent.h"
#include "StyleDriveComponent.h"
#include "EnforcerShip.h"
#include "WorldTestHelpers.h"
#include <type_traits>

#define R3_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define R3_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, R3_FLAGS)

namespace R3
{
	using FlightTest::Dt;   // 1/60 s

	inline FString UiText(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }
	inline bool HasRow(const FString& Text, const TCHAR* Id) { return !Text.IsEmpty() && Text != Id; }
	inline bool Near(float A, float B, float Tol) { return FMath::Abs(A - B) <= Tol; }

	// ------------------------------------------------------------ flight model helpers

	/** T-081 (round 4): a thruster input: A/Space held (bHeld), the stick at Steer (read on the press: sideways = roll, vertical = thrust, neutral = nothing; while thrusting stick Y is the direction). */
	inline FShipInput Thr(bool bHeld, FVector2D Steer = FVector2D::ZeroVector)
	{
		FShipInput In;
		In.bThruster = bHeld;
		In.Steer = Steer;
		return In;
	}

	/** A held and the stick held up / down: thrust up / down (T-081). */
	inline FShipInput ThrUp() { return Thr(true, FVector2D(0.0, 1.0)); }
	inline FShipInput ThrDown() { return Thr(true, FVector2D(0.0, -1.0)); }
	/** ThrDown() when bDown, else ThrUp(). */
	inline FShipInput ThrDir(bool bDown) { return bDown ? ThrDown() : ThrUp(); }

	inline FShipFlightModel Fresh()
	{
		FShipFlightModel M;
		FlightTest::Settle(M);
		return M;
	}

	/** Boosts until the meter is at or below Target (bounded). Stops at the first frame under it, then lets the boost go. Leaves the ship at whatever speed that gave. */
	inline void DrainTo(FShipFlightModel& M, float Target)
	{
		for (int32 i = 0; i < 60 * 12 && M.GetBoostMeter() > Target; ++i) { M.Step(Dt, FlightTest::MakeInput(true)); }
	}

	/** Boosts the meter dry (locked out). Returns false if it never ran dry. */
	inline bool RunDry(FShipFlightModel& M)
	{
		for (int32 i = 0; i < 60 * 12 && M.GetBoostMeter() > 0.f; ++i) { M.Step(Dt, FlightTest::MakeInput(true)); }
		return M.GetBoostMeter() <= 0.f;
	}

	inline float UpAxisVel(const FShipFlightModel& M) { return static_cast<float>(FVector::DotProduct(M.GetManeuverVelocity(), M.GetOrientation().GetUpVector())); }

	/** Steps Seconds of frames with the same input. */
	inline void StepFor(FShipFlightModel& M, float Seconds, const FShipInput& In)
	{
		const int32 N = FMath::RoundToInt(Seconds / Dt);
		for (int32 i = 0; i < N; ++i) { M.Step(Dt, In); }
	}

	// ------------------------------------------------------------ world helpers

	/** Resets the world's global time dilation on scope exit. Declare it AFTER the rig so it runs before the world goes (tests that dilate time must never leave it slowed). */
	struct FDilationGuard
	{
		UWorld* World;
		explicit FDilationGuard(UWorld* InWorld) : World(InWorld) {}
		~FDilationGuard() { if (World) { UGameplayStatics::SetGlobalTimeDilation(World, 1.f); } }
	};

	inline float Dilation(UWorld* World) { return UGameplayStatics::GetGlobalTimeDilation(World); }

	/** Any Enforcer's tractor beam is on (replaces the removed UEnforcerComponent::IsBeamOnPip for "no beam" checks). */
	inline bool AnyTractorBeamOn(const UEnforcerComponent* H)
	{
		for (const AEnforcerShip* E : H->GetEnforcers()) { if (E && E->IsTractorBeamOn()) { return true; } }
		return false;
	}

	// Compile-time probes: true if the type still has the removed API.
	template <class T, class = void> struct THasEscapeSec : std::false_type {};
	template <class T> struct THasEscapeSec<T, std::void_t<decltype(std::declval<T&>().BeamEscapeWindowSec)>> : std::true_type {};
	template <class T, class = void> struct THasEscapeOpen : std::false_type {};
	template <class T> struct THasEscapeOpen<T, std::void_t<decltype(std::declval<T&>().IsBeamEscapeWindowOpen())>> : std::true_type {};
	template <class T, class = void> struct THasEscapeRemaining : std::false_type {};
	template <class T> struct THasEscapeRemaining<T, std::void_t<decltype(std::declval<T&>().GetBeamEscapeRemainingSec())>> : std::true_type {};
	template <class T, class = void> struct THasBeamOnPip : std::false_type {};
	template <class T> struct THasBeamOnPip<T, std::void_t<decltype(std::declval<T&>().IsBeamOnPip())>> : std::true_type {};
	template <class T, class = void> struct THasHudEscapeFlag : std::false_type {};
	template <class T> struct THasHudEscapeFlag<T, std::void_t<decltype(std::declval<T&>().bBeamEscapeWindow)>> : std::true_type {};
	template <class T, class = void> struct THasHudEscapeText : std::false_type {};
	template <class T> struct THasHudEscapeText<T, std::void_t<decltype(std::declval<T&>().BeamEscapeText)>> : std::true_type {};
}
