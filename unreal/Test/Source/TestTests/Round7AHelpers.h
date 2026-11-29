// T-090 (code task T-091): shared helpers and the API contract for M2 round 7, part A: scrap, the speed + pizza condition rating, the style meter rework, Blink and Crust Shield removed,
// the new controls. Spec: work/T-069/m2_round7_spec.md sections 1, 2 and 6. Sections 3-5 (heat removal, encounters, lockdown, parry behaviour) are T-092 and are NOT tested here.
// Written before the code exists: the new and changed tests do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every number is a tunable (UPROPERTY EditAnywhere), read live by the tests. Where an older helper header contradicts this file, THIS FILE WINS.
//
// ===================================================== API (module Test)
//
// ---- 1. SCRAP
// FTrafficSpec / ATrafficObject
//   int32 ATrafficObject::GetScrapValue() const;   // what a destruction of THIS object drops. SmallDebris 1, MediumAsteroid 1, Civilian 5, Cargo 15, Enforcer Patrol (the saucer) 25, Enforcer Cruiser 60.
//                                                  // 0 for the indestructible types (LargeAsteroid, StarCruiser). AEnforcerShip::GetKind() tells saucer (Patrol) from Cruiser.
//   Destruction (ATrafficObject::ApplyLaserHit returning true: the one path every kill takes, the laser and later the parry) spawns AScrapChunk actors AT THE WRECK, in the same call.
//   Nothing else spawns scrap (a hit that does not destroy, a blocked bolt, a miss, a collision). A destroyed object never drops twice. A Cargo kill ALSO still spills its ACargoCloud (it stays), but
//   the cloud now gives NO style (ACargoCloud, CargoCloudCharge and the HUD cargo pop text may stay or go; the tests only pin that style does not move).
// NEW FILE ScrapChunk.h
//   class TEST_API AScrapChunk : public AActor          // a glowing chunk. One kill may spawn several chunks.
//     int32 GetValue() const;      // scrap this chunk is worth (>= 1). The values of the chunks one kill spawns SUM to GetScrapValue() (exactly, nothing more, nothing less).
//     bool  IsCollected() const;   // the ship took it (it may remove itself after; the tests accept a removed actor as "collected" or "lost" by what the pawn's counter says)
//     bool  IsLost() const;        // it fell more than ScrapMissBehindCm behind the ship (the tests accept the actor being gone instead)
//   Rules (QA-defined where the spec is silent):
//     * Chunks POP out from the wreck: they end no more than 800 cm from the wreck's centre (the tests keep 1000 cm of margin around the magnet radius and the loss distance).
//       Chunks do not ride with the ship and do not drift along the tunnel by themselves, apart from the pop (a kill far ahead is passed as the ship flies through).
//     * MAGNET: once a chunk is within ScrapMagnetRadiusCm of the ship (centre to centre) it flies to the ship and is collected on arrival; once it has started it is committed (it keeps homing, it is
//       not lost behind the ship afterwards). The pull is fast enough that a chunk that enters the radius 1500 cm to the side of the ship's line is collected before the ship is 3000 cm past it.
//     * LOSS: a chunk that is not being pulled and is more than ScrapMissBehindCm behind the ship (measured along the tunnel) is lost: the counter never gets it.
//     * No chunk is collected twice. Each collected chunk adds its value to the pawn's scrap total.
//     * RestartRun (ATunnelTrack::RestartRun) removes every chunk and zeroes the pawn's scrap.
// ACrustBucketPawn
//     UPROPERTY(EditAnywhere) float ScrapMagnetRadiusCm = 2500.f;   UPROPERTY(EditAnywhere) float ScrapMissBehindCm = 3000.f;
//     int32 GetScrap() const;                       // scrap collected this run (0 at the start; cleared by ResetForRetry)
//     float GetSecondsSinceScrapPickup() const;     // REAL-game seconds since the last chunk was collected; 1e6 before the first (the HUD pop)
// FRunScoreTuning (RunScoring.h)  float ScrapToCheddar = 1.f;    // Cheddar per scrap. The review card shows round(scrap * ScrapToCheddar).
// FTunnelRunOutcome (RunTypes.h)  int32 ScrapCollected = 0;  int32 ScrapCheddar = 0;   // filled at the run's end (delivery AND fail), 0 on a fresh outcome. Scrap is NOT paid in M2:
//                                 // FDriverProfile::GetCheddar() after a run is exactly the payout, scrap adds nothing (selling comes with the M3 Garage). Logged per run (LogTemp; not tested).
// FCrustBucketHudData (UpdateHudData(Pawn, Zone))
//     int32   ScrapCount = 0;        // the pawn's scrap
//     FString ScrapLabel;            // GetUIText("UI_HUD_SCRAP"), always. The id is QA's: the Writer adds it to ui_text.csv (T-089), the test needs text that is not the id.
//     bool    bScrapPop = false;     // true for about a second after a pickup (the tests: true 0.2 s after, false 3 s after), false before the first pickup
//     int32   ReviewScrap = 0;       // the outcome's ScrapCollected, valid while bReviewShown
//     int32   ReviewScrapCheddar = 0;   // the outcome's ScrapCheddar
//     FString ReviewScrapText;       // "Scrap salvaged: N" from GetUIText("UI_REVIEW_SCRAP") with the number in it (the test: contains N as digits and is not the bare id), empty while no review shows
//
// ---- 2. RATING: speed and pizza condition only
// ACrustBucketPawn
//     float GetHullDamageTaken() const;     // total hull the ship LOST this run: the sum of the damage ApplyHullDamage actually applied (refused calls: invulnerable window, Warp, a dead ship, count nothing).
//                                           // The damage that takes the hull to 0 counts what was left. 0 at the start, cleared by ResetForRetry.
//     float GetPizzaCondition() const;      // 1 - GetHullDamageTaken() / GetMaxHull(), clamped to 0..1
// RunScoring.h (all pure, TEST_API)
//   struct FRunScoreTuning { float TimePointsPerSec = 6;  float ConditionPoints = 300;  float ScrapToCheddar = 1;
//                            float CheapskateThresholdScale = 1.2;  float HermitExtraSeconds = 10;  float FastTimeFraction = 0.5;  float JustInTimeSeconds = 5; }
//        REMOVED: PointsPerSecond, PointsPerStyle, PointsPerHull, PointsPerHeatStar, PointsPerCivilian, StylishStyle.
//   struct FRunScoreInput { float SecondsLeft = 0;  float PizzaCondition = 1;  ECustomerType Customer = None; }          // REMOVED: StyleEarned, HullLeft, HeatStars, CiviliansHit
//   struct FRunScoreTerms { float Time = 0;  float Condition = 0;  float Total = 0; }                                    // Total = Time + Condition. REMOVED: Style, Hull, Heat, Civilians
//   FRunScoring::ComputeScore(const FRunScoreInput&, const FRunScoreTuning& = {})   // Time = SecondsLeft * TimePointsPerSec, Condition = clamp(PizzaCondition, 0, 1) * ConditionPoints. ClockWatcher doubles the Time term (unchanged).
//   static float FRunScoring::PizzaCondition(float HullDamageTaken, float MaxHull);   // 1 - taken / max clamped to 0..1; MaxHull <= 0 gives 1
//   static int32 FRunScoring::ComputeStars(float Score, const TArray<float>& Thresholds, ECustomerType Customer, const FRunScoreTuning& = {});
//        // the StyleEarned parameter and the Big Spender "no style" cap are GONE. Everything else as before (4 thresholds for 2..5 stars, score >= threshold earns it, Cheapskate x1.2). A DELIVERY is 1 to 5 stars.
//   static int32 FRunScoring::ScrapToCheddar(int32 Scrap, const FRunScoreTuning& = {});   // RoundToInt(Scrap * Tuning.ScrapToCheddar)
//   REVIEW POOLS (time and condition ONLY; the Writer names the ids in dialogue.csv, the tests never spell them):
//     static int32 FRunScoring::NumTimeBands();      static int32 FRunScoring::NumConditionBands();           // each >= 2
//     static int32 FRunScoring::TimeBand(float SecondsLeft, float TimerSec);     // 0 = worst (nothing left) .. NumTimeBands()-1 = best. Non-decreasing in SecondsLeft (TimerSec fixed), 0 at 0 s, top band at the full timer.
//     static int32 FRunScoring::ConditionBand(float PizzaCondition);            // 0 = worst (0) .. NumConditionBands()-1 = best. Non-decreasing, bottom at 0, top at 1.
//     static TArray<FName> FRunScoring::GetTimePool(int32 Band);                 // dialogue ids, never empty, every id has text (GetCommentText), pools of different bands do not share an id
//     static TArray<FName> FRunScoring::GetConditionPool(int32 Band);            // same
//     A DELIVERED run with ECustomerType::None picks its comment from GetTimePool(TimeBand(left, timer)) U GetConditionPool(ConditionBand(condition)); nothing else (no style, heat, civilian or kill pool).
//     Typed customers (the REV_<TYPE>_<LO|MID|HI>_* pools by star band) are UNCHANGED by this task. Fails are unchanged (REV_<TYPE>_FAIL_*, REV_FAILBOOM / FAILCAP / FAILTIME).
//   struct FRunTagInput { ERunFailReason FailReason = None;  bool bDelivered = false;  float SecondsLeft = 0;  float TimerSec = 0;  float PizzaCondition = 1; }
//        REMOVED: StyleEarned, HullLeft, MaxHull, HeatPeakStars, CiviliansHit.
//   FRunScoring::PickTags: a fail gets exactly its fail tag (as before). A delivery gets 1 to 3 tags, no duplicates, each with UI text, from the time and the pizza condition ONLY: JUST_IN_TIME (SecondsLeft < JustInTimeSeconds)
//        and FAST (SecondsLeft >= FastTimeFraction x TimerSec) are unchanged; the condition tags are the Programmer's / Writer's choice (ui_text.csv now has CLEAN, PRISTINE, DENTED, SOGGY, FOLDED, TOASTY: the tests pin
//        only that a perfect pizza and a ruined one get different tags, and that no style / heat / civilian / fail tag is ever a delivery tag). If none holds the PEPPERONI fallback applies.
// FTunnelRunOutcome: float PizzaCondition = 1;  float HullDamageTaken = 0;  float ScoreTime = 0;  float ScoreCondition = 0;  float Score = 0;   (REMOVED: StyleEarned, CiviliansHit, HeatPeakStars, ScoreStyle, ScoreHull,
//        ScoreHeat, ScoreCivilians. The old HeatPeak float may stay until T-092.) Score = FRunScoring::ComputeScore of the run (time left at the delivery, the pawn's condition). 0 on a fail.
//        A FAIL (out of time, wrecked) is now Stars == 0 ("not delivered"); it still adds a 1-star review to FDriverProfile (unchanged: the profile is not part of this task), pays nothing.
// ATunnelTrack: TArray<float> StarThresholds default (when nobody sets it): 4 values, all > 0, strictly ascending (the Programmer calibrates with the autopilot; the tests do not pin the numbers).
// FCrustBucketHudData: float PizzaCondition = 1;  FString PizzaLabel;   // the pawn's condition, GetUIText("UI_HUD_HULL") (the id stays; the Writer changes its text to "Pizza condition"). HullFraction etc. may stay.
//
// ---- 6. STYLE METER REWORK
// UStyleDriveComponent (StyleDriveComponent.h)
//   NEW: DECLARE_MULTICAST_DELEGATE(FOnWarpFired); FOnWarpFired OnWarpFired;   // once per successful FireWarp, after the charge was spent (replaces OnAbilityFired)
//   REMOVED: enum EStyleAbility, FOnStyleAbilityFired / OnAbilityFired, SelectAbility, CycleSelection, FireSelectedAbility, GetSelectedAbility, IsAbilityOwned, IsAbilityActive, GetActiveAbility, IsShieldActive,
//            IsPhasing as a Blink thing, bPrototypeUnlockAllAbilities, BlinkDistanceCm, BlinkInvulnSec, CrustShieldSec, GateCharge, RollGapCharge, ChainBonus, ChainWindowSec, CargoCloudCharge, NotifyGateFlown,
//            GetBlinkFrom, EStyleEvent::Gate / RollGap, and on the pawn CbStyleSelect (and the Blink / Shield paths of CbStyleFire).
//   Tunables:  float MaxStyle = 100;  float NearMissCharge = 4;  float PerfectDodgeCharge = 20;  float PerfectParryCharge = 30;  float StyleChainWindowSec = 4;  float StyleChainStepBonus = 0.5;
//              float StyleChainMaxMultiplier = 3;  float CollisionStylePenalty = 15;  int32 MaxWarpCharges = 1;   (NearMissDistanceCm 300, PerfectDodgeLookaheadSec etc. unchanged)
//              WarpDistanceCm 80000, WarpJumpSec, WarpSteerLockSec 1 unchanged.
//   Queries:   float GetStyle() const;           // the meter 0..MaxStyle
//              float GetStyleFraction() const;   // GetStyle() / MaxStyle
//              bool  IsStyleFull() const;        // GetStyle() >= MaxStyle: only ever true while a charge is banked and the meter then caps (see BANKING)
//              int32 GetWarpCharges() const;     // 0..MaxWarpCharges, banked Warps
//              bool  HasWarpCharge() const;      // GetWarpCharges() > 0
//              bool  FireWarp();                 // what X / F call. True if it fired: needs a banked charge and no Warp already running. Costs the charge; does NOT touch the meter. Then the Warp behaves exactly as before.
//              bool  IsWarpActive() const;       // the jump runs (was IsAbilityActive); IsSteeringLocked(), GrantsInvulnerability(), IsWarpJumping(), GetActiveProgress() as before
//              void  AddStyleCharge(float Amount);   // test and console hook: a plain gain of Amount (>0; <= 0 ignored), NOT a chain event, goes through BANKING. Counts in GetStyleEarned().
//              void  SetStyle(float Value);          // console hook: the meter to Value, clamped to 0..MaxStyle - 1 for the tests (it never banks; the tests only pass values below 100)
//              float GetStyleEarned() const;     // total GAINED this run (gains only, penalties do not lower it), cleared on a retry. The bank reset does not lower it either.
//              EStyleEvent GetLastEvent() const; // None, NearMiss, PerfectDodge, PerfectParry (new)
//              float GetLastEventCharge() const; // the gain of the last event AFTER the chain multiplier and BEFORE the meter cap / banking (near miss 4, dodge 20 / 30 / 40 ..., parry 30 / 45 ...)
//              int32 GetChainCount() const;      // perfect dodges + perfect parries in the LIVE chain: 0 with no chain, 1 after the first, 2 after a chained second, ... 0 once StyleChainWindowSec ran out or a collision broke it
//              void  DebugPerfectDodge();        // THE HOOK: exactly what a detected perfect dodge does to the METER (gain, chain, event, bank). No slow-mo, no speed burst, no prediction. The real detection
//              void  DebugPerfectParry();        //   (PerfectDodgeTests) calls the same code. DebugPerfectParry is what the parry (T-092) will call for a perfect parry: +30 with the same chain.
//     (Debug hooks work whenever the component is ticking in a world; no run needs to be started.)
//   GAINS:    near miss +4 (the old rule: a live ATrafficObject passed without touching, surface gap <= NearMissDistanceCm, once per object; the roll-through-a-gap bonus is GONE: a near miss while a roll runs is still +4).
//             perfect dodge +20, perfect parry +30. NOTHING ELSE charges the meter: not boost gates, not laser kills, not the cargo cloud, not rolls, not time.
//   CHAIN:    a perfect dodge or perfect parry whose game time is within StyleChainWindowSec of the PREVIOUS perfect dodge or parry (measured between the two events, near misses do not refresh it) is a chain step.
//             steps = GetChainCount() BEFORE the event (0 for the first of a chain). Gain = base * min(1 + StyleChainStepBonus * steps, StyleChainMaxMultiplier). Dodges: 20, 30, 40, 50, 60, 60 ... Parries: 30, 45, 60, 75, 90, 90 ...
//             Dodge then parry: 20 then 45. A near miss is neutral: it is always +4 (no multiplier), does not count as a step and does not break the chain.
//   LOSS:     a collision (one overlap episode, the moment OnPlayerCollision fires) with ANY ATrafficObject, an Enforcer included, costs CollisionStylePenalty (15) from the METER (clamped at 0, banked Warp charges stay) and
//             breaks the chain (GetChainCount() 0). A collision that does not happen (a Warp jump phases through, invulnerable) costs nothing. Tunnel WALL scrapes cost nothing and do not break the chain.
//   BANKING:  when the meter reaches MaxStyle and GetWarpCharges() < MaxWarpCharges: the charge is banked and the meter goes to 0 (the overflow is dropped: 90 + 20 gives a charge and a meter of 0).
//             While a charge is banked (GetWarpCharges() == MaxWarpCharges) the meter keeps filling but caps at MaxStyle, no second charge. Spending the charge (FireWarp) does not touch the meter.
//             (What a capped meter does right after the charge is spent is NOT specified and NOT tested.)
//   RESTART:  ResetForRetry: meter 0, banked charges 0, the Warp ended, the chain cleared, earned 0.
//   Perfect dodge detection (prediction, lookahead, speed burst, slow-mo, cooldown) is UNCHANGED apart from the charge: PerfectDodgeTests.cpp and PerfectDodgePredictionTests.cpp are updated for 20.
// FCrustBucketHudData
//     float StyleFraction;  bool bWarpReady;   // HasWarpCharge()  (REPLACES bStyleReady)
//     int32 WarpCharges;                        // GetWarpCharges()
//     int32 ChainCount;                         // GetChainCount()
//     FString ChainText;                        // "Chain xN" while ChainCount >= 2 (contains N as digits, not the bare id: GetUIText("UI_HUD_CHAIN") formatted), empty otherwise
//     FString StyleLabel;  FString StyleStateText;   // UI_HUD_STYLE; UI_HUD_STYLE_READY while bWarpReady, else UI_HUD_STYLE_CHARGING
//     REMOVED: StyleSelectedName, StyleActiveName, bStyleReady
// ACrustBucketPawn input (action names are matched by a PART of the name, like the other control tests)
//     Warp:  Gamepad X (Gamepad_FaceButton_Left) and keyboard F: an action whose name contains "Warp", press once, no repeat while held, exclusive keys -> StyleDrive->FireWarp().
//     Parry: Gamepad Y (Gamepad_FaceButton_Top) and keyboard R: an action whose name contains "Parry", press once, exclusive keys. ONLY the binding is tested here; what the action DOES is T-092 (until then it may do nothing).
//     Retry: Gamepad Back (Gamepad_Special_Left) and keyboard Backspace; keyboard R is NOT retry any more. Continue (Enter / A after a delivery) and everything else unchanged.
//     GONE: any action whose name contains "StyleSelect" or "StyleAbility", D-pad left / right (free now), keys 1 / 2 / 3 (free now); D-pad down stays Honk, H stays Honk. The Blink and Crust Shield exec commands are gone
//           (the pawn class has no UFUNCTION named CbStyleSelect). CbStyleFire may stay only as a Warp fire.
//
// ===================================================== NOT AUTOMATED (Director to playtest)
//   How scrap looks and sounds (glow, pop, magnet pull, HUD pop), whether 2500 / 3000 cm feel right, what the review card looks like, the pizza-themed damage cues, the soggy / folded pizza lines, whether the 6 / 300
//   weights and the star thresholds feel fair (the Programmer calibrates and reports them), the style meter feel (+4 / +20 / +30, the chain, -15), the "Chain xN" readout, the Warp key labels in the HUD hints, the README.
//   NOT decided by the spec (QA made a call, the Director may overrule): Big Spender / Critic / Hordes / Hermit quirks that read style, hull, heat or civilians are retired (tests deleted; the Clock-Watcher time x2, the Cheapskate
//   x1.2 thresholds and the Hermit +10 s timer are kept); a fail outcome is 0 stars but the profile still logs a 1-star review; the tags STYLISH / NO_FLAIR / RECKLESS are retired.
//   T-092: heat is gone. SpawnSaucer / SpawnCruiser below go through the DIRECT spawn UEnforcerComponent::SpawnEnforcer (Round7BHelpers.h); they are not part of any wave. The rigs (FStyleRig, FAimRig) set BeamChargeSec huge, so a Cruiser spawned here never locks the ship down unless a test sets BeamChargeSec itself.

#pragma once

#include "Misc/AutomationTest.h"
#include "EngineUtils.h"
#include "StyleTestHelpers.h"
#include "RatingTestHelpers.h"
#include "EnforcerShip.h"
#include "ScrapChunk.h"
#include "CargoCloud.h"
#include "InputAction.h"
#include "EnhancedActionKeyMapping.h"
#include "ControlsTestHelpers.h"
#include <type_traits>

namespace R7A
{
	using namespace StyleTest;

	// ------------------------------------------------------------ compile-time probes for members that must be gone
	template <class T, class = void> struct THasBlinkDistance : std::false_type {};
	template <class T> struct THasBlinkDistance<T, std::void_t<decltype(std::declval<T&>().BlinkDistanceCm)>> : std::true_type {};
	template <class T, class = void> struct THasCrustShieldSec : std::false_type {};
	template <class T> struct THasCrustShieldSec<T, std::void_t<decltype(std::declval<T&>().CrustShieldSec)>> : std::true_type {};
	template <class T, class = void> struct THasGateCharge : std::false_type {};
	template <class T> struct THasGateCharge<T, std::void_t<decltype(std::declval<T&>().GateCharge)>> : std::true_type {};
	template <class T, class = void> struct THasRollGapCharge : std::false_type {};
	template <class T> struct THasRollGapCharge<T, std::void_t<decltype(std::declval<T&>().RollGapCharge)>> : std::true_type {};
	template <class T, class = void> struct THasCargoCloudCharge : std::false_type {};
	template <class T> struct THasCargoCloudCharge<T, std::void_t<decltype(std::declval<T&>().CargoCloudCharge)>> : std::true_type {};
	template <class T, class = void> struct THasSelectAbility : std::false_type {};
	template <class T> struct THasSelectAbility<T, std::void_t<decltype(&T::SelectAbility)>> : std::true_type {};
	template <class T, class = void> struct THasCycleSelection : std::false_type {};
	template <class T> struct THasCycleSelection<T, std::void_t<decltype(&T::CycleSelection)>> : std::true_type {};
	template <class T, class = void> struct THasFireSelectedAbility : std::false_type {};
	template <class T> struct THasFireSelectedAbility<T, std::void_t<decltype(&T::FireSelectedAbility)>> : std::true_type {};
	template <class T, class = void> struct THasPointsPerStyle : std::false_type {};
	template <class T> struct THasPointsPerStyle<T, std::void_t<decltype(std::declval<T&>().PointsPerStyle)>> : std::true_type {};
	template <class T, class = void> struct THasPointsPerHeatStar : std::false_type {};
	template <class T> struct THasPointsPerHeatStar<T, std::void_t<decltype(std::declval<T&>().PointsPerHeatStar)>> : std::true_type {};
	template <class T, class = void> struct THasPointsPerCivilian : std::false_type {};
	template <class T> struct THasPointsPerCivilian<T, std::void_t<decltype(std::declval<T&>().PointsPerCivilian)>> : std::true_type {};

	// ------------------------------------------------------------ enforcers: the DIRECT spawn (T-092: no heat; an Enforcer exists only if a test or an encounter spawns it)
	inline AEnforcerShip* SpawnSaucer(FStyleRig& R, float AheadCm) { return R.H->SpawnEnforcer(EEnforcerKind::Patrol, R.Dist() + AheadCm); }
	inline AEnforcerShip* SpawnCruiser(FStyleRig& R, float AheadCm) { return R.H->SpawnEnforcer(EEnforcerKind::Cruiser, R.Dist() + AheadCm); }

	/** Laser hits until the object is destroyed (bounded). True if it is destroyed afterwards. */
	inline bool Kill(ATrafficObject* O)
	{
		for (int32 i = 0; i < 40 && O && !O->IsDestroyed(); ++i) { O->ApplyLaserHit(); }
		return O && O->IsDestroyed();
	}

	// ------------------------------------------------------------ scrap chunks in a world
	/** Sum of the values of every chunk that is still out there (not collected, not lost). */
	inline int32 ChunkValueLive(UWorld* World)
	{
		int32 Sum = 0;
		for (TActorIterator<AScrapChunk> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsCollected() && !It->IsLost()) { Sum += It->GetValue(); }
		}
		return Sum;
	}
	inline int32 ChunkCountLive(UWorld* World)
	{
		int32 N = 0;
		for (TActorIterator<AScrapChunk> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsCollected() && !It->IsLost()) { ++N; }
		}
		return N;
	}

	/** The object destroyed on the spot: returns the scrap value that appeared as live chunks in that same call (0 if it did not die). */
	inline int32 DropOf(FStyleRig& R, ATrafficObject* O)
	{
		const int32 Before = ChunkValueLive(R.W.World);
		if (!Kill(O)) { return -1; }
		return ChunkValueLive(R.W.World) - Before;
	}

	/** A style rig with the ship's lateral position moved so a static object sits LateralCm to the side of the ship's line; the object is Ahead cm in front. */
	inline ATrafficObject* PlaceBesideLine(FStyleRig& R, ETrafficType Type, float AheadCm, float LateralCm)
	{
		ATrafficObject* O = R.Obj(Type, AheadCm);
		if (O) { R.SetLateral(-LateralCm); }   // the object is on the centre line (Y 0); the ship moves to -Lateral, so the object is LateralCm to the ship's right
		return O;
	}

	// ------------------------------------------------------------ style meter helpers
	/** Ticks Seconds of game time on the rig. */
	inline void Wait(FStyleRig& R, float Seconds) { R.W.Tick(Seconds); }

	/** Pops one perfect dodge / parry through the hook and reports the gain. */
	inline float Dodge(FStyleRig& R) { R.S->DebugPerfectDodge(); return R.S->GetLastEventCharge(); }
	inline float Parry(FStyleRig& R) { R.S->DebugPerfectParry(); return R.S->GetLastEventCharge(); }

	/** Banks one Warp charge: fills the meter in one go. */
	inline void BankWarp(FStyleRig& R) { R.S->AddStyleCharge(R.S->MaxStyle); }

	/** Fires the Warp: banks a charge first if there is none. */
	inline bool FireWarp(FStyleRig& R)
	{
		if (!R.S->HasWarpCharge()) { BankWarp(R); }
		return R.S->FireWarp();
	}

	// ------------------------------------------------------------ a delivered run with a ship that can be damaged on purpose
	/** Starts the run, ticks 1 s, applies the damage (a list), ticks Rest seconds and delivers. Returns the outcome. */
	inline FTunnelRunOutcome DeliverAfter(RatingTest::FRunRig& R, float DamageTaken, float RestSec = 1.f)
	{
		R.Start();
		R.W.Tick(1.f);
		if (DamageTaken > 0.f) { R.P->ApplyHullDamage(DamageTaken); }
		R.W.Tick(RestSec);
		return R.Deliver();
	}
}
