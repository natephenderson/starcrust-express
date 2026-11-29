// T-092 (code task T-093): shared helpers and the API contract for M2 round 7, part B: heat removed, Enforcer encounters, the tractor lockdown, the parry. Spec: work/T-069/m2_round7_spec.md sections 3, 4
// and 5 (with the Director decisions at its end); Design Doc: Enforcers and encounters, Hull and fail states, HUD, Level design rules. Part A (scrap, rating, style meter, controls) is Round7AHelpers.h.
// Written before the code exists: the new and changed tests do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every number is a tunable (UPROPERTY EditAnywhere), read live by the tests. Where an older helper header contradicts this file, THIS FILE WINS.
//
// ===================================================== API (module Test)
//
// NEW FILES: EnforcerComponent.h / .cpp (UEnforcerComponent; the tests read the .cpp), EnforcerEncounter.h / .cpp. DELETED: HeatComponent.h / .cpp.
//
// ---- 3a. HEAT IS GONE (what the tests probe at compile time or by file / exec lookup)
//   DELETE  HeatComponent.h / HeatComponent.cpp (UHeatComponent). The Enforcers move to NEW UEnforcerComponent (EnforcerComponent.h), the pawn member is  UPROPERTY(VisibleAnywhere) TObjectPtr<UEnforcerComponent> EnforcerComp;
//           (public, like WarpDrive; replaces HeatComp). The component is NOT given any of: MaxHeat, OffenceHeat, EnforcerHitHeat, EnforcerKillHeat, DecayDelaySec, DecaySecPerStar, ChaserCount, ArrivalDelaySec,
//           GetHeat / GetHeatStars / GetHeatPeak / AddHeat / SetHeat / GetSecondsSinceOffence, BeamRechargeSec (renamed, see below), GetSecondsSinceBeamDodged.
//   ACrustBucketPawn  REMOVED: HeatComp, the exec CbHeat (CbHurt STAYS), EvadeWindowSec, IsEvading(), GetEvadeSecondsLeft(), OpenEvadeWindow().
//   FTunnelRunOutcome REMOVED: HeatPeak.   FCrustBucketHudData REMOVED: HeatValue, HeatStars, HeatLabel, HeatStageText, SecondsSinceHeatRise, BeamTimeRollText, BeamDodgedText.
//   CrustBucketHUD.cpp no longer mentions UI_HUD_HEAT, UI_HUD_BEAM_TIME_ROLL, UI_HUD_BEAM_DODGED or DrawHeatPanel. (ui_text.csv rows may stay: the Writer owns them.)
//   KEPT (legacy names the tests still use; the Programmer may leave them): ETrafficLaserRule { Free, RaisesHeat, Avoid } and FLaserKillEvent::bRaisesHeat (nothing reads them; no test asserts a heat effect),
//   ERunFailReason::Captured (the enum value stays so the old review pools and the fail screens keep compiling; NOTHING in the game ever calls FailRun(Captured) any more: the tests pin that).
//   Nothing in the world spawns, rewards or penalises anything because of kills, rams or offences: Enforcers come ONLY from an encounter (3b) or from a direct SpawnEnforcer call (tests, console).
//
// ---- 3b. UEnforcerComponent (EnforcerComponent.h; ClassGroup Custom, BlueprintSpawnableComponent; one per pawn)
//   KEPT from the old heat component, unchanged meaning and defaults:  float ShootDamage = 5;  float ShotIntervalSec = 2.5;  float StationAheadMinCm = 6000;  float StationAheadMaxCm = 9000;
//     float StationToleranceCm = 1000;  float RetakeStationSec = 4;  float TractorRangeCm = 12000;  float BeamChargeSec = 3;
//     const TArray<AEnforcerShip*>& GetEnforcers() const;   // live, NOT destroyed ships of EVERY wave, no nulls (a destroyed ship leaves the list at once)
//     AEnforcerShip* SpawnEnforcer(EEnforcerKind Kind, float DistanceAlongTunnelCm);   // THE DIRECT SPAWN (tests and console): one ship at that distance on the centre line, registered. NOT part of any wave.
//     IsBeamCharging(), GetBeamChargeRemainingSec(), GetBeamChargeFraction(), GetChargingEnforcer(), GetSecondsSinceEnforcerDown() (1e6 before the first kill), ResetForRetry().
//   RENAMED: BeamRechargeSec -> float BeamCooldownSec = 6;   AEnforcerShip::GetBeamRechargeRemainingSec() -> GetBeamCooldownRemainingSec().
//   Station keeping, bolts, destructibility (Patrol 6 hits / Cruiser 12), lock-on, no ramming, the Warp's station break and re-take: UNCHANGED (their old tests stay, with the heat set-up removed).
//   Bolts: an Enforcer shoots (every ShotIntervalSec, ShootDamage hull) whenever it is on station, with NO heat condition. While a LOCKDOWN runs nobody shoots (see 4).
//   BEAM CHARGE RULE (changed): a Cruiser starts a charge of BeamChargeSec when it IsOnStation, is within TractorRangeCm of the ship, is not in its cooldown (GetBeamCooldownRemainingSec() == 0), the ship is not
//     locked down and the run is on. Patrols never charge. One charge at a time per Cruiser. No heat condition (the old "3 stars" rule is gone). EXCEPTION: ROADBLOCK cruisers (3c) charge on approach.
//     Cancelled (unchanged): the Cruiser is destroyed, loses its station to a Warp (a fresh full charge starts once it is back on station), the run ends, RestartRun.
//   BEAM FIRE (the charge reaches 0). The beam always CONNECTS (no range check at that moment), and then, in this order of precedence:
//       1. the pawn's parry shield is up (4b)                  -> PERFECT PARRY (the Cruiser is destroyed, the ship is untouched)
//       2. the ship is immune (IsBeamImmune(), 1.5 s after a break free) or already locked down  -> the beam has NO effect on the ship; that Cruiser starts its cooldown.
//       3. otherwise                                             -> LOCKDOWN (4a).
//     The run NEVER fails because a beam fired. Nothing the player does after the fire frame changes which of the three it was.
//   ENCOUNTER BOOKKEEPING (the component runs the waves; the AEnforcerEncounter actors only ask it):
//     float EncounterMaxSec = 25;               // a wave ends this long after it started, or at once when everything in it is destroyed
//     float EncounterWaitMaxSec = 5;            // a trigger that finds a wave running waits this long for it to end, then spawns anyway
//     int32 EncounterSpeedBonusSaucers = 1;     // extra saucers when the ship triggers a wave at >= EncounterSpeedBonusFactor x cruise
//     float EncounterSpeedBonusFactor = 1.2;    // x P->TopSpeed (11000). The speed is GetFlightModel().GetSpeed() on the trigger frame.
//     float StakeoutTellSec = 1;                // stakeout saucers sit parked with their lights on this long before they launch
//     float RoadblockAheadCm = 45000;           // roadblock ships are created this far ahead of the ship
//     float RoadblockChargeRangeCm = 35000;     // roadblock Cruisers start their beam charge when the ship is this close (the charge then ends about as the ship reaches the block)
//     bool  IsWaveActive() const;               // a wave has started and not ended
//     float GetWaveElapsedSec() const;          // game seconds since the ACTIVE wave started (its first ship), 0 when none
//     int32 GetWavesStarted() const;            // waves that have spawned this run (0 after RestartRun)
//     int32 GetWavesPending() const;            // triggered, still waiting for the running wave (0 otherwise)
//     int32 GetWaveShipsLive() const;           // live ships of the ACTIVE wave
//   GetEnforcers() is in CREATION order (a wave's Cruisers first). SpawnEnforcer without a station override takes the next free default station slot (staggered across the tube), exactly as the old chasers did.
//   Waves: ends = every ship of it destroyed (IsWaveActive false within 0.5 s of the last kill) OR GetWaveElapsedSec() >= EncounterMaxSec. At the end every survivor IsLeaving() (it flies off, stops shooting and
//     charging) and is gone from GetEnforcers() within 8 s. A wave started while the run is not on (before StartRun, after a fail or delivery) spawns nothing.
//   RESTART / run end: ResetForRetry (RestartRun) removes every Enforcer, ends every wave (waves started 0, pending 0, not active) and the encounters can trigger again. A fail or a delivery removes the Enforcers
//     within 1 s and a trigger after that spawns nothing.
//
// ---- 3c. AEnforcerEncounter (NEW file EnforcerEncounter.h; the placeable trigger)
//   enum class EEncounterEntry : uint8 { Stakeout, Station, Roadblock, OnRamp };     enum class EEncounterSide : uint8 { Left, Right };   // Right = the tunnel frame's Right
//   USTRUCT(BlueprintType) struct FEnforcerWave { int32 Saucers = 2;  int32 Cruisers = 0;  EEncounterEntry Entry = Stakeout;  EEncounterSide Side = Right;  float SpawnDelaySec = 0.4; }   (all UPROPERTY EditAnywhere)
//   class TEST_API AEnforcerEncounter : public AActor
//     UPROPERTY(EditAnywhere) float DistanceCm;  UPROPERTY(EditAnywhere) FEnforcerWave Wave;      // DistanceCm = where along the tunnel spline it triggers
//     void  InitOnTrack(ATunnelTrack* Track, float InDistanceCm, const FEnforcerWave& InWave);       // test hook, also what BeginPlay of a placed one amounts to (it finds the ATunnelTrack in the world)
//     bool  HasTriggered() const;      // the ship passed it (its distance along the tunnel >= DistanceCm while a run is on). Triggers ONCE per run; RestartRun re-arms it.
//     float GetDistanceCm() const;     // == DistanceCm
//   Trigger: the frame the ship's distance along the tunnel reaches DistanceCm (a teleport past it counts) the wave is requested: if no wave runs it STARTS AT ONCE; if one runs it is PENDING (GetWavesPending()+1)
//     and starts when the running wave ends or EncounterWaitMaxSec after the trigger, whichever is first. Ships: Saucers + Cruisers + (EncounterSpeedBonusSaucers when the speed condition holds). The ships are
//     created one per SpawnDelaySec (the first on the trigger frame), cruisers first, so ship k exists k * SpawnDelaySec after the start. All of them end up in GetEnforcers().
//   AEnforcerShip NEW:  bool IsParked() const;       // sitting in its alcove / station / roadblock, not yet released to take its station
//                       bool IsLightsOn() const;     // the stakeout tell: true while parked in a stakeout
//   ENTRY STYLES (QA-defined; "R" is GetRadiusAt(distance), "radial" = distance from the centre line, "Right" = the component along the tunnel Right; positions are those on the frame a ship is CREATED, measured
//     against the ship: ahead = distance along the tunnel from the ship; the Side picks the sign of Right: Right > 0 for Right, < 0 for Left):
//     STAKEOUT  (saucers) parked on the wall: radial >= 0.6 R, |Right| >= 0.3 R with the side's sign, ahead in (-3000, 15000). IsParked and IsLightsOn from creation for StakeoutTellSec (+-0.2 s), then
//               they launch and slot in: IsOnStation() within 8 s of the launch, inside the station band.
//     STATION   (the "police station": the whole squad, the first ship a Cruiser if there is one) created on the wall on the side: radial >= 0.6 R, side sign, ahead >= 10000. They pull out at once (not parked)
//               and are on station within 10 s of the start.
//     ROADBLOCK cruisers (and the saucers) are created RoadblockAheadCm ahead (+-3000 for the Cruisers), parked and STATIONARY along the tunnel (they do not move with the ship) until the ship comes up to them.
//               The Cruisers sit across the lanes with a gap: no overlap with each other and a free corridor at least 3 ship radii wide across the Right axis between them and the walls. A roadblock Cruiser
//               starts its beam charge as soon as the ship is within RoadblockChargeRangeCm of it (it is NOT on station then: IsOnStation() false); none charges while the ship is farther away.
//     ON-RAMP   the patrol is created beside the ship: |ahead| <= 4000, radial >= 0.5 R, side sign, not overlapping the ship (centre distance > ship radius + its radius); then it merges: IsOnStation() within 10 s.
//
// ---- 4a. LOCKDOWN (UEnforcerComponent, driven by the beam fire in 3b)
//   Tunables: float LockdownDamagePerSec = 0.05 (a FRACTION of max hull per second);  float LockdownEaseSec = 0.5;  float LockdownHoldAheadCm = 6000;  float BreakPerTap = 0.12;  float BreakDecayPerSec = 0.35;
//             float BeamImmunitySec = 1.5;   (BeamCooldownSec 6 above)
//   Queries:  bool IsLockedDown() const;   float GetBreakProgress() const (0..1, the bar);   AEnforcerShip* GetLockdownShip() const (null when not locked);   float GetLockdownSeconds() const (since it began, 0 when not locked);
//             int32 GetLockdownCount() const (this run, 0 after RestartRun);   bool IsBeamImmune() const;   float GetBeamImmunityLeftSec() const;   float GetSecondsSinceBeamBroken() const (1e6 before the first break free;
//             0 on the frame of the break).   AEnforcerShip::IsTractorBeamOn() is true for the locking Cruiser while the lockdown runs.
//   Hooks:    void MashBoostTap();     // what ONE boost press does: while locked, the bar += BreakPerTap; otherwise nothing. The pawn calls it on every RISING EDGE of the boost input (the real button AND a SetDebugInput
//                                      // whose bBoost goes false -> true); a held button is one tap. The tests mostly use the debug input; MashBoostTap is the same thing without the input.
//             void BreakLockdown();    // the break free: used by the bar reaching 1.0, by the Warp, and by tests that need a lockdown to end at a chosen moment. A no-op when not locked.
//   While LOCKED (from the frame the beam connects to the frame it breaks or the ship is wrecked):
//     * NO CONTROL: steering (stick), roll, thrust and the laser do nothing (the ship keeps its heading and lateral position, no bolt is fired, a roll press does not roll), and boost gives NO speed.
//     * SPEED: eases to cruise (P->TopSpeed = 11000) over LockdownEaseSec: from a boost it is at cruise (+-3 percent) 0.5 s later and never rises again while locked. Brake input is ignored too.
//     * THE CRUISER matches the ship and holds LockdownHoldAheadCm (+-600) ahead of it within 1.5 s of the lockdown start, on the centre line side it had (any lateral offset), beam visible (IsTractorBeamOn).
//     * DAMAGE: LockdownDamagePerSec x max hull per second of hull, continuous, and it IGNORES the 1 s post-hit invulnerability (ApplyHullDamage's refusal does not apply to it). It counts in GetHullDamageTaken().
//       Over a 2 s lockdown the hull drops 10 +-1.5 (of 100), also when the ship was hit just before (invulnerable).
//     * THE REST OF THE WAVE HOLDS FIRE: no AEnforcerBolt is fired by any Enforcer while locked (bolts already in flight may land).
//     * MASH: the bar += BreakPerTap per tap, falls BreakDecayPerSec per second (never below 0), BREAKS at >= 1.0. Reference model the tests use (60 Hz, decay first, then the tap): taps every 10 frames (6/s) break
//       at about 2.5 s, every 6 frames (10/s) at about 1.1 s, every 15 frames (4/s) at about 7 s; 3/s and slower NEVER break (the bar settles below 1). A held boost is ONE tap (never breaks).
//       NOTE FOR THE DIRECTOR: the spec says "about 6 taps per second breaks free in about 1.7 s"; with 0.12 per tap and 0.35 decay per second that is about 8 taps per second (6 taps/s = 2.5 s). The tests follow
//       the numbers (per tap, decay, 1.0), not the sentence.
//     * WARP: a banked Warp fired (X, StyleDrive->FireWarp()) breaks the lockdown AND fires the Warp as normal (the charge is spent, IsWarpActive). FireWarp with no charge returns false and the lockdown stays.
//   ON BREAK (mash or Warp): IsLockedDown false, the beam off, GetSecondsSinceBeamBroken() 0, the ship regains control, BeamImmunitySec of immunity starts (a beam that fires inside it has NO effect), the
//     locking Cruiser's cooldown starts: GetBeamCooldownRemainingSec() = BeamCooldownSec (+-0.5), it charges again BeamCooldownSec after the break if still on station (then a new lockdown, outside immunity).
//   WRECK: the hull reaching 0 during a lockdown is the normal wreck: FailRun(BlownUp) once (NOT Captured), the lockdown and the Enforcers are gone afterwards. RestartRun clears the lockdown, the bar, the immunity.
//   The instant capture is gone: an unparried beam never fails the run by itself.
//
// ---- 4b. PARRY (ACrustBucketPawn; the input binding exists since T-091 as OnParryRequested)
//   Tunables: float ParryWindowSec = 0.2;  float ParryCooldownSec = 0.4;  float ParryMissBoostCost = 0.15 (fraction of the meter);  float ParryCueSec = 0.35.
//   Query / hooks:  bool TryParry();    // what Y / R call (OnParryRequested is broadcast by it too): raises the shield; false (nothing happens, no cost) while the window is up or during the cooldown after it
//                   bool IsParryUp() const;  float GetParryWindowLeftSec() const;  float GetParryCooldownLeftSec() const (0 outside the cooldown);  int32 GetPerfectParryCount() const (this run);
//                   float GetSecondsSincePerfectParry() const (1e6 before the first);  float GetSecondsSinceParryMiss() const (1e6 before the first);
//                   void SetBoostFraction(float Value);   // TEST / console hook: the boost meter to Value (0..1); at 0 it is locked out exactly as boosting dry is (EBoostState::Recharging, refill to the reuse threshold)
//   Window: ParryWindowSec from the press, then ParryCooldownSec before another press is accepted. Parry works during a charge, outside one, while locked down (not tested), while the roll runs.
//   PERFECT PARRY = a beam connects while IsParryUp(): the Cruiser is destroyed through the normal kill path (IsDestroyed; it drops GetScrapValue() = 60 scrap as chunks at the wreck; GetSecondsSinceEnforcerDown resets),
//     StyleDrive->DebugPerfectParry's rules apply (+30 x the chain; GetLastEvent PerfectParry; GetChainCount; style / banking as in Round7AHelpers.h), a bullet-time flash (global dilation 0.3 for ParrySlowMoSec
//     = 0.4 s of REAL time, easing back to 1.0 by 0.55 s, honouring bSlowMoEnabled), the pawn's GetPerfectParryCount()++, and NO boost cost, NO lockdown, NO hull damage, no beam on the ship.
//     UStyleDriveComponent NEW tunable: float ParrySlowMoSec = 0.4 (SlowMoScale 0.3 is shared with the perfect dodge).
//   MISTIMED: a window that ends with no beam connect costs ParryMissBoostCost of the meter, taken when the window ENDS (meter -= 0.15, or 0 if it holds less, with the usual lockout when it reaches 0:
//     EBoostState::Recharging, and boost gives no speed until the reuse threshold). GetSecondsSinceParryMiss() resets. A press rejected by the cooldown costs nothing.
//   BOLTS are not affected: a bolt that hits while the shield is up still costs ShootDamage hull, gives no style and no perfect parry (the window then ends as a miss).
//   CUE: HUD data BeamTimeParryText = UI_HUD_BEAM_TIME_PARRY while a beam charges and GetBeamChargeRemainingSec() <= ParryCueSec (and > 0), else "". Pressing on a reaction 0.15-0.25 s later still covers the connect.
//
// ---- 5. HUD DATA (FCrustBucketHudData, filled by UpdateHudData(Pawn, Zone); all texts are GetUIText of the id, "" when not shown; the ids exist in design/ui_text.csv since T-089)
//   FString BeamTimeParryText;                                  // UI_HUD_BEAM_TIME_PARRY, see CUE (REPLACES BeamTimeRollText)
//   bool    bLockdown;      FString LockdownLabel;              // IsLockedDown();  UI_HUD_LOCKDOWN while locked
//   FString MashText;       float BreakFraction;                // UI_HUD_MASH_BOOST while locked;  GetBreakProgress() (0 when not locked)
//   FString OrWarpText;                                         // UI_HUD_OR_WARP while locked AND a Warp is banked (bWarpReady), else ""
//   FString BeamSnappedText;                                    // UI_HUD_BEAM_SNAPPED for about a second after a break free: set from the break (checked at 0.2 s after), "" at 3 s (REPLACES BeamDodgedText)
//   bool    bParryUp;                                           // IsParryUp()
//   FString PerfectParryText;                                   // UI_HUD_PERFECT_PARRY for about a second after a perfect parry: set from the parry (checked 0.2 s of real time after), "" a few seconds later
//   FString ParryMissText;                                      // UI_HUD_PARRY_MISS for about a second after a mistimed parry: set from the moment the window ends (checked 0.5 s after the end), "" at 3 s
//   bBeamCharging, BeamChargeRemainingSec, BeamChargeFraction, BeamChargeShip, BeamChargeLabel, BeamWarningText, EnforcerDownText: unchanged.
//
// ---- 3d. THE CHEDDAR REACH RUN (/Game/Maps/T2_TunnelGreybox, read straight from the level)
//   Exactly four AEnforcerEncounter actors, sorted by DistanceCm at about 20 / 40 / 60 / 80 percent of the track length (+-5 points each), waves (the BASE waves, bonus saucers come at run time):
//     20%: Stakeout, 2 saucers 0 cruisers;  40%: Station, 3 saucers 1 cruiser;  60%: OnRamp, 2 saucers 1 cruiser;  80%: Roadblock, 2 saucers 2 cruisers.
//   Never in the first 10 s of flight at cruise (DistanceCm >= 110000) and the last 150 m are clear: every DistanceCm <= Length - 15000, and the roadblock's ships (DistanceCm + RoadblockAheadCm) lie before Length - 15000.
//   Waves are spaced so one can end (25 s at cruise = 275000 cm) before the next: consecutive DistanceCm differ by >= 15 percent of the length (they do at 20 / 40 / 60 / 80), the tests do not pin more.
//
// ---- AUTOPILOT (CbAuto, ACrustBucketPawn::CbAuto(Mode, Flags))
//   Flag 64 (NEW): "parry beams" - when a beam charge has ParryCueSec x 0.5 or less left the autopilot calls TryParry(). Flag 32 (the roll for the evade window) is REMOVED. Flag 4 (heat-free targets only) is retired.
//   With flag 64 off the autopilot MASHES boost in a lockdown (rising edges on its own input at about 10 taps/s) and fires the Warp if flag 8 and a charge is banked. It fights through or ignores the encounters
//   (it never sits still). Smoke level only: a run with one encounter that includes a Cruiser reaches the ring (bDelivered) in both modes; mashing: GetLockdownCount() >= 1; parry: perfect parries >= 1 and no lockdown.
//
// ===================================================== NOT AUTOMATED (Director to playtest)
//   How the four entry styles LOOK (alcoves and billboards, the station and its SLOW DOWN sign, the roadblock layout, the side tube), the tell lights and sirens, how fair the 25 s waves and the 5 s wait feel, the
//   lockdown (strain, beam look, the 60 m hold, the 5 percent per second, whether mashing feels good and 0.12 / 0.35 are right), the parry bubble and its look, the bullet-time feel, the cue timing on reaction
//   (0.35 s), the "PERFECT PARRY!" read, the HUD layout of the MASH bar, the Cheddar Reach Run encounter pacing, and the autopilot calibration.

#pragma once

#include "EnforcerTestHelpers.h"
#include "Round3Helpers.h"
#include "Round7AHelpers.h"
#include "EnforcerEncounter.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace R7B
{
	using namespace EnfTest;

	// ------------------------------------------------------------ compile-time probes for members that must be gone
	template <class T, class = void> struct THasMaxHeat : std::false_type {};
	template <class T> struct THasMaxHeat<T, std::void_t<decltype(std::declval<T&>().MaxHeat)>> : std::true_type {};
	template <class T, class = void> struct THasOffenceHeat : std::false_type {};
	template <class T> struct THasOffenceHeat<T, std::void_t<decltype(std::declval<T&>().OffenceHeat)>> : std::true_type {};
	template <class T, class = void> struct THasEnforcerKillHeat : std::false_type {};
	template <class T> struct THasEnforcerKillHeat<T, std::void_t<decltype(std::declval<T&>().EnforcerKillHeat)>> : std::true_type {};
	template <class T, class = void> struct THasEnforcerHitHeat : std::false_type {};
	template <class T> struct THasEnforcerHitHeat<T, std::void_t<decltype(std::declval<T&>().EnforcerHitHeat)>> : std::true_type {};
	template <class T, class = void> struct THasDecayDelay : std::false_type {};
	template <class T> struct THasDecayDelay<T, std::void_t<decltype(std::declval<T&>().DecayDelaySec)>> : std::true_type {};
	template <class T, class = void> struct THasChaserCount : std::false_type {};
	template <class T> struct THasChaserCount<T, std::void_t<decltype(std::declval<T&>().ChaserCount)>> : std::true_type {};
	template <class T, class = void> struct THasArrivalDelay : std::false_type {};
	template <class T> struct THasArrivalDelay<T, std::void_t<decltype(std::declval<T&>().ArrivalDelaySec)>> : std::true_type {};
	template <class T, class = void> struct THasGetHeat : std::false_type {};
	template <class T> struct THasGetHeat<T, std::void_t<decltype(std::declval<T&>().GetHeat())>> : std::true_type {};
	template <class T, class = void> struct THasAddHeat : std::false_type {};
	template <class T> struct THasAddHeat<T, std::void_t<decltype(std::declval<T&>().AddHeat(1.f))>> : std::true_type {};
	template <class T, class = void> struct THasBeamRecharge : std::false_type {};
	template <class T> struct THasBeamRecharge<T, std::void_t<decltype(std::declval<T&>().BeamRechargeSec)>> : std::true_type {};
	template <class T, class = void> struct THasSinceDodged : std::false_type {};
	template <class T> struct THasSinceDodged<T, std::void_t<decltype(std::declval<T&>().GetSecondsSinceBeamDodged())>> : std::true_type {};
	template <class T, class = void> struct THasHeatComp : std::false_type {};
	template <class T> struct THasHeatComp<T, std::void_t<decltype(std::declval<T&>().HeatComp)>> : std::true_type {};
	template <class T, class = void> struct THasEvadeWindow : std::false_type {};
	template <class T> struct THasEvadeWindow<T, std::void_t<decltype(std::declval<T&>().EvadeWindowSec)>> : std::true_type {};
	template <class T, class = void> struct THasIsEvading : std::false_type {};
	template <class T> struct THasIsEvading<T, std::void_t<decltype(std::declval<T&>().IsEvading())>> : std::true_type {};
	template <class T, class = void> struct THasOpenEvade : std::false_type {};
	template <class T> struct THasOpenEvade<T, std::void_t<decltype(std::declval<T&>().OpenEvadeWindow())>> : std::true_type {};
	template <class T, class = void> struct THasHeatPeak : std::false_type {};
	template <class T> struct THasHeatPeak<T, std::void_t<decltype(std::declval<T&>().HeatPeak)>> : std::true_type {};
	template <class T, class = void> struct THasHudHeatValue : std::false_type {};
	template <class T> struct THasHudHeatValue<T, std::void_t<decltype(std::declval<T&>().HeatValue)>> : std::true_type {};
	template <class T, class = void> struct THasHudHeatStars : std::false_type {};
	template <class T> struct THasHudHeatStars<T, std::void_t<decltype(std::declval<T&>().HeatStars)>> : std::true_type {};
	template <class T, class = void> struct THasHudHeatLabel : std::false_type {};
	template <class T> struct THasHudHeatLabel<T, std::void_t<decltype(std::declval<T&>().HeatLabel)>> : std::true_type {};
	template <class T, class = void> struct THasHudHeatStage : std::false_type {};
	template <class T> struct THasHudHeatStage<T, std::void_t<decltype(std::declval<T&>().HeatStageText)>> : std::true_type {};
	template <class T, class = void> struct THasHudTimeRoll : std::false_type {};
	template <class T> struct THasHudTimeRoll<T, std::void_t<decltype(std::declval<T&>().BeamTimeRollText)>> : std::true_type {};
	template <class T, class = void> struct THasHudDodged : std::false_type {};
	template <class T> struct THasHudDodged<T, std::void_t<decltype(std::declval<T&>().BeamDodgedText)>> : std::true_type {};

	// ------------------------------------------------------------ encounters
	inline FEnforcerWave MakeWave(int32 Saucers, int32 Cruisers, EEncounterEntry Entry = EEncounterEntry::OnRamp, EEncounterSide Side = EEncounterSide::Right, float DelaySec = 0.f)
	{
		FEnforcerWave W;
		W.Saucers = Saucers;
		W.Cruisers = Cruisers;
		W.Entry = Entry;
		W.Side = Side;
		W.SpawnDelaySec = DelaySec;
		return W;
	}

	/** An encounter AheadCm in front of the ship (distance along the tunnel). */
	inline AEnforcerEncounter* Place(FEnfRig& R, float AheadCm, const FEnforcerWave& Wave)
	{
		AEnforcerEncounter* E = R.W.Spawn<AEnforcerEncounter>();
		if (E) { E->InitOnTrack(R.T, R.Dist() + AheadCm, Wave); }
		return E;
	}

	/** Flies (hands off, cruise) until the encounter has triggered. False if it did not within Max seconds. */
	inline bool FlyIntoTrigger(FEnfRig& R, const AEnforcerEncounter* E, float Max = 20.f)
	{
		for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !E->HasTriggered(); ++i) { R.Run(Frame); }
		return E->HasTriggered();
	}

	/** The ship's Right component of its offset from the centre line at the Enforcer's own distance (the sign is the side). */
	inline float RightOf(const FEnfRig& R, const AActor* A) { return R.Lateral(A).X; }
	inline float RadialOf(const FEnfRig& R, const AActor* A) { return static_cast<float>(R.Lateral(A).Size()); }
	inline float TubeRadiusAt(const FEnfRig& R, const AActor* A) { return R.T->GetRadiusAt(R.DistOf(A)); }

	// ------------------------------------------------------------ lockdown
	/** Mashes boost: one rising edge every 60 / TapsPerSec frames (an integer, so use 2, 3, 4, 5, 6, 10, 12, 15, 20, 30), hands otherwise. Stops early once the lockdown ended. Returns the frames ticked. */
	inline int32 Mash(FEnfRig& R, float TapsPerSec, float Seconds)
	{
		const int32 Period = FMath::Max(2, FMath::RoundToInt(60.f / TapsPerSec));
		const int32 Frames = FMath::RoundToInt(Seconds / Frame);
		int32 i = 0;
		R.P->SetDebugInput(FlightTest::MakeInput(false));
		R.W.Tick(Frame);
		for (; i < Frames && R.H->IsLockedDown() && !R.T->IsRunFailed(); ++i)
		{
			R.P->SetDebugInput(FlightTest::MakeInput((i % Period) == 0));
			R.W.Tick(Frame);
		}
		R.P->SetDebugInput(FlightTest::MakeInput(false));
		return i;
	}

	/** Ticks (hands off) until the ship is locked down. False if not within Max. */
	inline bool WaitForLockdown(FEnfRig& R, float Max = 12.f)
	{
		for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !R.H->IsLockedDown() && !R.T->IsRunFailed(); ++i) { R.Run(Frame); }
		return R.H->IsLockedDown();
	}

	/** A Cruiser pinned on station 70 m ahead with the given charge time, run until the lockdown starts. Returns the Cruiser (null if no lockdown). */
	inline AEnforcerShip* GoToLockdown(FEnfRig& R, float ChargeSec = 1.f)
	{
		R.H->BeamChargeSec = ChargeSec;
		AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 7000.f);
		if (!E || !WaitForLockdown(R, ChargeSec + 6.f)) { return nullptr; }
		return E;
	}

	/** A Cruiser pinned on station, run until its charge has Remaining seconds or less left. Returns the Cruiser (null if not reached). */
	inline AEnforcerShip* GoToRemaining(FEnfRig& R, float Remaining, float ChargeSec = 3.f)
	{
		R.H->BeamChargeSec = ChargeSec;
		AEnforcerShip* E = R.Station(EEnforcerKind::Cruiser, 7000.f);
		if (!E || !R.WaitForCharge(5.f) || !R.WaitForRemaining(Remaining, ChargeSec + 3.f)) { return nullptr; }
		return E;
	}

	/** Seconds the ship takes to reach the speed a boost holds, flying hands off with the boost held. Leaves the boost held. */
	inline void HoldBoost(FEnfRig& R, float Seconds)
	{
		R.bBoost = true;
		R.Run(Seconds);
	}

	/** The reference model of the break free bar (60 Hz, decay first, then the tap), in seconds until it breaks, or -1 if it never does within MaxSec. */
	inline float ModelBreakSec(float TapsPerSec, float PerTap, float DecayPerSec, float MaxSec = 30.f)
	{
		const int32 Period = FMath::Max(2, FMath::RoundToInt(60.f / TapsPerSec));
		float Bar = 0.f;
		for (int32 f = 0; f < FMath::RoundToInt(MaxSec * 60.f); ++f)
		{
			Bar = FMath::Max(0.f, Bar - DecayPerSec / 60.f);
			if ((f % Period) == 0) { Bar += PerTap; }
			if (Bar >= 1.f - 1.0e-4f) { return (f + 1) / 60.f; }
		}
		return -1.f;
	}

	// ------------------------------------------------------------ parry
	/** Presses the parry (the Y / R action's effect). */
	inline bool Parry(FEnfRig& R) { return R.P->TryParry(); }

	/** Max dilation deviation over a window, for the bullet-time checks. */
	inline float Dil(FEnfRig& R) { return UGameplayStatics::GetGlobalTimeDilation(R.W.World); }

	/** True if Path (relative to the project's Source/Test) exists. */
	inline bool SourceFileExists(const TCHAR* Name)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test"), Name));
		return IFileManager::Get().FileExists(*Path);
	}
	inline bool LoadSource(const TCHAR* Name, FString& Out)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test"), Name));
		return FFileHelper::LoadFileToString(Out, *Path);
	}
}
