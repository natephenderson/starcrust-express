// T-057 (code task T-058): shared rig and API contract for the style drive and style ability tests.
// Written before the code exists, so these files do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a
// task note (never weaken a check). Design Doc: "Style drive and abilities", Controls table, Boost gates, Heat and enforcers (tractor beams), HUD.
//
// ===================================================== API (module Test)
// NEW FILE StyleDriveComponent.h
//   enum class EStyleAbility : uint8 { Blink = 0, CrustShield = 1, Warp = 2 };   // order = keys 1 / 2 / 3 = D-pad right order
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnStyleAbilityFired, EStyleAbility);
//   class TEST_API UStyleDriveComponent : public UActorComponent               // default subobject of ACrustBucketPawn, one per pawn
//     Tunables (UPROPERTY EditAnywhere, defaults = Design Doc, read live so tests may change them after spawn):
//       float MaxStyle = 100;  float NearMissCharge = 10;  float GateCharge = 15;  float RollGapCharge = 20;
//       float ChainBonus = 5;  float ChainWindowSec = 2;   float NearMissDistanceCm = 300;
//       bool  bPrototypeUnlockAllAbilities = true;   // default ON. Off: only Blink is owned.
//       float BlinkDistanceCm = 6000;  float CrustShieldSec = 4;  float WarpDistanceCm = 80000 (T-071: was 40000);  float WarpSteerLockSec = 1;
//     State and queries:
//       float GetStyle() const;            // 0..MaxStyle. 0 at spawn.
//       float GetStyleFraction() const;    // GetStyle() / MaxStyle
//       bool  IsStyleFull() const;         // GetStyle() >= MaxStyle
//       void  AddStyleCharge(float Amount);// test and console hook: adds Amount, clamped to 0..MaxStyle. It is NOT a charge event: no chain, no near-miss bookkeeping.
//                                          // Amount <= 0 is ignored.
//       EStyleAbility GetSelectedAbility() const;           // Blink at spawn
//       bool  IsAbilityOwned(EStyleAbility A) const;        // all true with bPrototypeUnlockAllAbilities, else only Blink
//       bool  SelectAbility(EStyleAbility A);               // false (selection unchanged) when not owned
//       void  CycleSelection(int32 Direction);              // +1 = D-pad right (Blink -> CrustShield -> Warp -> Blink), -1 = D-pad left. Wraps, skips unowned. Never fails.
//       bool  FireSelectedAbility();                        // what Y / F call. True if it fired. Rules below.
//       bool  IsAbilityActive() const;                      // an ability is running (see durations below)
//       EStyleAbility GetActiveAbility() const;             // valid only while IsAbilityActive()
//       bool  IsSteeringLocked() const;                     // true while the Warp steering lock runs
//       FOnStyleAbilityFired OnAbilityFired;                // broadcast once per successful fire, after the meter was drained
//       void  ResetForRetry();                              // see RESTART
//   ACrustBucketPawn: UPROPERTY(VisibleAnywhere) TObjectPtr<UStyleDriveComponent> StyleDrive;   // public, like HeatComp
//     ResetForRetry (so ATunnelTrack::RestartRun) calls StyleDrive->ResetForRetry().
//   RETIRED by this task (remove from the pawn; the tests no longer mention them): UsePowerUp(), OnUsePowerUpRequested, OnCyclePowerUpRequested, GetInventory(),
//     UPowerUpInventoryComponent, the IA_UsePowerUp / IA_CyclePowerUp actions, and the Warp Charge HUD panel (WarpCharges, WarpSlots, UI_HUD_WARP).
//     NOT retired by this task (M1 map tests still use them, keep them compiling): AWarpPickup, FWarpDriveModel (and the M1 map).
//
// ===================================================== RULES the tests pin down
//   CHARGING (all via real world events; meter 0..100)
//     near miss +10: the ship passes a LIVE ATrafficObject (any type; destroyed objects do not count) without touching it and the gap between the two
//       SURFACES (centre distance - ship radius - object radius) gets to NearMissDistanceCm (3 m) or less. Once per object, however long the ship stays near it.
//       Tested at cruise speed only (the minimum "at speed" is not specified).
//     boost gate +15: flying through an ABoostGate.
//     barrel roll through a gap near a hazard +20: a near-miss pass of a live object WHILE A BARREL ROLL IS RUNNING. It charges RollGapCharge INSTEAD of
//       NearMissCharge (not both).
//     chain: an event that lands within ChainWindowSec (2 s) of the previous event extends the chain. The n-th event of a chain (n = 1 first) charges
//       its base value + ChainBonus * (n - 1). A gap longer than the window starts a new chain at n = 1. Examples: two near misses 10 + 15 = 25, three 10 + 15 + 20 = 45,
//       gate then near miss 15 + 15 = 30.
//     laser kills charge nothing. Clamped at MaxStyle.
//   FIRING: FireSelectedAbility() needs a full meter (IsStyleFull) and no ability running. It drains the meter to 0 at once. Not full, or an ability running:
//     false, nothing changes. Selection can change at any time.
//   DURATIONS: Blink: instant teleport, brief invulnerability (under 1.5 s). Crust Shield: active for CrustShieldSec (4 s). Warp: active while the jump runs
//     (jump length is the Programmer's choice, up to 3 s); IsSteeringLocked for WarpSteerLockSec (1 s) from the fire.
//   BLINK: moves BlinkDistanceCm (60 m) in the direction of the steer input AT THE MOMENT OF FIRING: no steer = the ship's forward; steer (x, y) = the ship's
//     Right * x + Up * y (stick right = pure sideways to the right, stick up = straight up; not forward). Passes through objects (no collision, no hull
//     damage, no heat, even though an object sits in between). Stays inside the tube (ATunnelTrack::ClampInside). Breaks tractor beams
//     (T-078: no longer breaks beams; a style ability opens the 0.5 s evade window, see Round3Helpers.h and EnforcerBeamTests.cpp).
//   CRUST SHIELD: ApplyHullDamage returns false and the hull is untouched for CrustShieldSec. Speed goes to BoostSpeed without draining the boost meter. Ramming
//     a civilian ship still raises heat (OffenceHeat). T-076: breaks a tractor beam in its escape window like the others (it did not before). Afterwards speed returns to cruise and hull damage works.
//   WARP: the ship ends the jump WarpDistanceCm (800 m since T-071, was 400 m) ahead ALONG THE TUNNEL SPLINE (follows the curve), inside the tube, heading roughly along the tunnel
//     (within 35 degrees). Invulnerable from the moment of firing through the jump. Steering is ignored for WarpSteerLockSec, works again afterwards.
//     T-078: opens the 0.5 s evade window (it no longer "breaks" a beam; the beam checks the window when it fires, see EnforcerBeamTests.cpp). (A warp with under 400 m of tunnel left is unspecified and not tested.)
//   RESTART (my choice, ATunnelTrack::RestartRun): the meter goes to 0, the running ability ends at once (no invulnerability, no shield speed, no steering lock,
//     a half-finished Warp does not continue), the chain memory is cleared. The SELECTED ability stays (a preference, not run state).
//   SELECTION: D-pad left / right and keys 1 / 2 / 3. Refused for a locked ability (bPrototypeUnlockAllAbilities off): selection unchanged.
//
// ===================================================== HUD (ACrustBucketHUD, FCrustBucketHudData, filled by UpdateHudData(Pawn, Zone))
//   float   StyleFraction = 0;       // GetStyleFraction()
//   bool    bStyleReady = false;     // IsStyleFull()
//   FString StyleLabel;              // GetUIText("UI_HUD_STYLE"), always
//   FString StyleStateText;          // GetUIText("UI_HUD_STYLE_READY") when bStyleReady, else GetUIText("UI_HUD_STYLE_CHARGING")
//   FString StyleSelectedName;       // GetUIText of UI_ABILITY_BLINK_NAME / UI_ABILITY_CRUST_SHIELD_NAME / UI_ABILITY_WARP_NAME for GetSelectedAbility()
//   FString StyleActiveName;         // same ids for the running ability, "" when none
//   Removed: WarpCharges, WarpSlots (and nothing in CrustBucketHUD.* may mention UI_HUD_WARP any more).
//
// ===================================================== INPUT (action names are matched by a part of the name, like the other control tests)
//   Y / Triangle and F: action containing "StyleAbility" (exclusive keys, press once, no repeat while held) -> StyleDrive->FireSelectedAbility().
//   D-pad left / right, 1, 2, 3: an action containing "StyleSelect" (left = CycleSelection(-1), right = CycleSelection(+1), 1 / 2 / 3 = SelectAbility(Blink / CrustShield / Warp)).
//   Honk: D-pad down and H (action containing "Honk", press once). D-pad right no longer honks.
//   Gone: any action whose name contains "PowerUp" or "Cycle"; X, the mouse wheel and D-pad up are unbound.
//
// NOT AUTOMATED (Director to playtest): how the near miss, gate and roll charges feel and whether 3 m reads as a near miss on screen, the Blink / Shield / Warp
//   look, trails, FOV pop and audio, the HUD bar and flash look, whether the numbers (10 / 15 / 20 / 5, 60 m, 4 s, 400 m) are fun, whether the chain is readable,
//   whether a chasing Enforcer next to the ship should count as a near miss (not specified, not tested), Garage unlocks (later task), the Style capacitor upgrade.

#pragma once

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "BoostGate.h"
#include "RunTypes.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "HeatComponent.h"
#include "StyleDriveComponent.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define STYLE_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define STYLE_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, STYLE_FLAGS)

namespace StyleTest
{
	constexpr float Frame = 1.f / 60.f;
	/** T-071: a distance written for the old 5500 cm/s cruise, scaled to the ship's cruise speed so the TIME between events (chain windows, gaps) is unchanged. */
	inline float D(float OldCm) { return OldCm * FlightTest::CruiseScale(); }
	/** Lateral clearance (surface to surface) used for a clear near miss: well inside 3 m. */
	constexpr float NearGap = 150.f;

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }

	inline const TCHAR* NameId(EStyleAbility A)
	{
		switch (A)
		{
		case EStyleAbility::Blink: return TEXT("UI_ABILITY_BLINK_NAME");
		case EStyleAbility::CrustShield: return TEXT("UI_ABILITY_CRUST_SHIELD_NAME");
		default: return TEXT("UI_ABILITY_WARP_NAME");
		}
	}

	/**
	 * A tunnel with the ship at its start, cruising hands off, harmless Enforcers (no shot damage, no heat decay), a run started.
	 * Straight: 9 km along +X (T-076: long enough for a beam charge and an 800 m Warp after it), so the tunnel Right is +Y and Up is +Z. Curved: a 400 m radius arc (2.5 rad, 1000 m long) turning towards +Y, then straight on.
	 */
	struct FStyleRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		UStyleDriveComponent* S = nullptr;
		UHeatComponent* H = nullptr;
		float Speed = 0.f;

		explicit FStyleRig(float Radius = 6000.f, bool bCurved = false)
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			if (bCurved)
			{
				const float R = 40000.f;
				for (int32 i = 0; i <= 25; ++i)
				{
					const float A = 2.5f * i / 25.f;
					Pts.Add(FVector(R * FMath::Sin(A), R * (1.f - FMath::Cos(A)), 0.f));
				}
				// T-071: "then straight on" (as the comment says): 3 km of straight tunnel after the arc, so the 800 m Warp and the flight after it stay inside the tunnel.
				const FVector End = Pts.Last();
				const FVector Tangent(FMath::Cos(2.5f), FMath::Sin(2.5f), 0.f);
				for (int32 i = 1; i <= 10; ++i) { Pts.Add(End + Tangent * (30000.f * i)); }
			}
			else
			{
				for (int32 i = 0; i <= 30; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			}
			T->BuildFromPoints(Pts, Radius);
			const FTransform Start = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(Start.GetLocation(), Start.Rotator());
			if (!P) { return; }
			S = P->StyleDrive;
			H = P->HeatComp;
			if (!S || !H) { return; }
			FlightTest::Fly(P);
			H->DecayDelaySec = 1.0e6f;
			H->ShootDamage = 0.f;
			T->StartRun(100);
			W.Tick(0.5f);
			Speed = P->GetFlightModel().GetSpeed();
		}

		bool Valid() const { return W.IsReady() && T && P && S && H; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }

		/** A traffic object AheadCm in front of the ship on the lane. Speed 0 = it sits still (the ship flies past it). */
		ATrafficObject* Obj(ETrafficType Type, float AheadCm, float LaneSpeed = 0.f, ETunnelLane Lane = ETunnelLane::Centre)
		{
			ATrafficObject* O = W.Spawn<ATrafficObject>();
			if (O) { O->InitOnTrack(T, Type, Lane, Dist() + AheadCm, LaneSpeed); }
			return O;
		}

		ABoostGate* Gate(float AheadCm)
		{
			ABoostGate* G = W.Spawn<ABoostGate>();
			if (G) { G->InitOnTrack(T, ETunnelLane::Centre, Dist() + AheadCm); }
			return G;
		}

		/** Straight tunnel only: moves the ship sideways onto Y (world), keeping everything else. */
		void SetLateral(float Y)
		{
			FVector L = P->GetActorLocation();
			L.Y = Y;
			P->SetActorLocation(L);
		}

		/** Lateral distance from a centre-lane object at which the SURFACE gap is GapCm. */
		float OffsetForGap(const ATrafficObject* O, float GapCm) const { return P->GetShipRadius() + O->GetCollisionRadius() + GapCm; }

		void Steer(FVector2D Stick)
		{
			FShipInput In = FlightTest::MakeInput();
			In.Steer = Stick;
			P->SetDebugInput(In);
		}

		void Hands() { P->SetDebugInput(FlightTest::MakeInput()); }

		/** Selects A, fills the meter and fires. Returns what FireSelectedAbility returned. */
		bool Fire(EStyleAbility A)
		{
			S->SelectAbility(A);
			S->AddStyleCharge(S->MaxStyle);
			return S->FireSelectedAbility();
		}

		/** Ticks until the ability stops (bounded, 5 s). Returns true if it stopped. */
		bool WaitForAbilityEnd()
		{
			for (int32 i = 0; i < 300 && S->IsAbilityActive(); ++i) { W.Tick(Frame); }
			return !S->IsAbilityActive();
		}

		/** A barrel roll to the right through the debug input (a press of the thruster with the stick right), as the heat tests do. True while rolling. */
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

		/** T-078: heat 3, run until a Cruiser has started charging its telegraphed beam (the beam tests are in EnforcerBeamTests.cpp now; this is what the old GoToBeam became). */
		bool GoToCharge(float Max = 30.f)
		{
			H->AddHeat(3.f);
			for (int32 i = 0; i < FMath::RoundToInt(Max / Frame) && !H->IsBeamCharging() && !T->IsRunFailed(); ++i) { W.Tick(Frame); }
			return H->IsBeamCharging();
		}

		/** The ship's forward angle to the tunnel's forward at the ship's distance, in degrees. */
		float HeadingOffTunnelDeg() const
		{
			const FTunnelFrame F = T->GetTunnelFrameAt(Dist());
			return FlightTest::AngleDeg(P->GetFlightModel().GetForward(), F.Forward);
		}
	};

	/** One static object dead ahead; the ship is moved sideways so it flies past with GapCm between the surfaces. Returns the meter after the pass. */
	inline float FlyPastStatic(FStyleRig& R, ETrafficType Type, float GapCm, float RunSec = 3.5f)
	{
		ATrafficObject* O = R.Obj(Type, 12000.f);
		if (!O) { return -1.f; }
		R.SetLateral(R.OffsetForGap(O, GapCm));
		R.W.Tick(RunSec);   // 120 m at 55 m/s: passed after about 2.2 s
		return R.S->GetStyle();
	}
}
