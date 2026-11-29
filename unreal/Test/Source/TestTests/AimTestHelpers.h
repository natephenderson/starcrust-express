// T-073 (code task T-074): shared rig and API contract for the M2 round 2 laser risk / reward, reticle nudge and lock-on tests.
// Written before the code exists, so these files do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a
// task note (never weaken a check). Spec: work/T-069/m2_round2_spec.md sections 4 and 5. Design Doc: Traffic and obstacles (collision speed loss), Laser
// (reticle and lock-on, kill refills, cargo cloud), Controls, Camera, HUD. Every number is a tunable (UPROPERTY EditAnywhere), read live.
//
// ===================================================== API (module Test)
// FShipInput (ShipFlightModel.h)
//   FVector2D Reticle = ZeroVector;   // the reticle stick, X right positive, Y UP positive, magnitude clamped to 1 (what the IA_Reticle binding sets, after its dead zone).
//                                     // SetDebugInput(In) with Reticle nudges the reticle with no real input; the debug path does not apply the dead zone.
// FShipFlightModel (ShipFlightModel.h)
//   void OnCollisionSpeedLoss(float CruiseFraction);  // speed = min(speed, TopSpeed * CruiseFraction), never below MinSpeedAfterHazard, NEVER raises speed. Ends Extra Crispy
//                                                     // (hold and ease). Leaves the boost meter, heading and boost lock alone. The ship then accelerates back at Accel as usual.
//                                                     // OnHazardHit (walls: halves the current speed) is UNCHANGED.
//   void AddBoostMeter(float Amount);                 // meter + Amount clamped to 1; Amount <= 0 ignored. Same unlock rule as a Pepperoni Ring or boost gate: if the boost is
//                                                     // locked (Empty / Recharging) and the meter reaches BoostReuseThreshold, it unlocks. Touches nothing else (no speed, no Extra Crispy).
// FTrafficSpec (TrafficTypes.h), filled by For(Type):
//   float CollisionSpeedFraction;  // fraction of CRUISE speed a collision drops the ship to: 0.75 SmallDebris, 0.5 for every other type (civilian, cargo, Enforcer, medium and
//                                  // large asteroid, star cruiser). Default 0.5.
//   float KillBoostRefill;         // boost meter a laser kill gives (fraction of the full meter): SmallDebris 0.04, MediumAsteroid 0.06, Civilian 0.08, Cargo 0.12; 0 for LargeAsteroid
//                                  // and StarCruiser. The Enforcer is 0.5 (T-076); its refill is still not pinned.
// ATrafficObject collision (TrafficObject.cpp): on a collision episode (the same moment OnPlayerCollision fires, not while IsPhasing(), not while the Crust Shield runs) the pawn's flight
//   model gets OnCollisionSpeedLoss(Spec.CollisionSpeedFraction). Once per episode. Hull damage, civilian-hit count and ram heat are exactly as before.
// UStyleDriveComponent: float CargoCloudCharge = 5.f;   // style a cargo cloud gives when flown through; added like AddStyleCharge (NOT a chain event).
// NEW CargoCloud.h: class TEST_API ACargoCloud : public AActor   // ONE actor per cargo kill, spawned at the destroyed cargo ship's location
//   float GetRadiusCm() const;     // the pickup volume: the ship is "in" it when centre distance < radius + ship radius. A flyable size (the tests need <= 3500).
//   bool  IsCollected() const;     // the ship flew through it (it may remove itself after; the tests accept a removed actor as collected)
//   Collecting adds UStyleDriveComponent::CargoCloudCharge ONCE (staying inside, or flying through again, gives nothing more). The cloud lives at least 5 s. A cargo kill is the only
//   spawner (other kills, partial damage and blocked bolts spawn none). RestartRun removes every cloud.
// ACrustBucketPawn (CrustBucketPawn.h)
//   -- REMOVED (the tests probe GetCameraPanDeg and OnCameraRecentred at compile time, and scan the action names for "CameraPan" and "Recentre"): GetCameraPanDeg(),
//      FOnCameraRecentred / OnCameraRecentred, RecentreCamera, the CameraPan* tunables (CameraPanMaxYaw / Up / Down, CameraPanDeadZone, CameraPanEaseSec, CameraPanMouseScale,
//      bCameraPanEnabled), IA_CameraPan and IA_Recentre. The mouse-delta hook (AddMousePan) and CbPan may be kept or renamed for the reticle; the tests do not touch them.
//      The look back stays.
//   Reticle:  UPROPERTY(EditAnywhere) float ReticleConeDeg = 12.f;   // cone half angle (a circular cone around the nose)
//             float ReticleDeadZone = 0.1f;                           // right stick radial dead zone (real input only)
//             float ReticleEaseSec = 0.085f;                          // time constant of the spring back to centre and of the follow (feel, not tested beyond "back in under 0.8 s")
//             float ReticleMouseScale = 0.25f;                        // degrees of reticle per mouse count while RMB is held
//             bool  bReticleNudgeEnabled = true;                      // accessibility: false = the stick and RMB do nothing, bolts fire along the nose (UI_OPT_RETICLE_NUDGE)
//             FVector2D GetReticleOffsetDeg() const;                  // X = yaw (right positive), Y = pitch (up positive), the current reticle offset from the nose in degrees; length <= ReticleConeDeg
//             FVector   GetAimDirection() const;                      // world unit vector: the nose turned by the offset (yaw about the ship's up, pitch about its right). Centred reticle = the nose.
//             A stick push of length s (after the dead zone) targets an offset of length min(s, 1) * ReticleConeDeg in the stick's direction (a monotonic mapping is all the tests rely on:
//             half a stick is between 2 degrees and ReticleConeDeg - 1, and less than a full stick). The mouse, with RMB held, ADDS ReticleMouseScale degrees per count to the offset (clamped
//             to the cone), the offset STAYS where the mouse left it while RMB is held and the mouse is still, and springs back to zero when RMB is released. While RMB is held the mouse does
//             not steer (as the pan was); with RMB up it steers as before. The reticle never steers the ship or moves the camera.
//   Bolts:    FireLaserBolt traces from GetActorLocation() along GetAimDirection() (was the nose). Everything else about bolts (nearest live object, no piercing, range, coil) is unchanged.
//   Lock-on:  UPROPERTY(EditAnywhere) float LockOnSeconds = 0.4f; float LockToleranceDeg = 2.f;   // small: the tests assert 0.5 .. 5
//             bool  IsLockedOn() const;  ATrafficObject* GetLockTarget() const;  // null when not locked
//             float GetLockProgress() const;                // 0..1: 0 with no candidate under the reticle, rises linearly to 1 over LockOnSeconds, 1 while locked
//             float GetSecondsSinceLockLost() const;        // large (1e6) before the first break; set when a lock breaks because the target left the cone or the range (a kill is not pinned)
//             CANDIDATE: the NEAREST live (not destroyed) ATrafficObject within LaserRangeCm whose centre is within LockToleranceDeg of GetAimDirection(). If it is indestructible there is no
//             candidate (a wall in front blocks the lock on what is behind it, as it blocks bolts). Progress counts time with the SAME candidate continuously under the reticle; it resets to 0
//             the moment the candidate changes or disappears. Firing is not needed. At LockOnSeconds the candidate is locked.
//             LOCKED: the lock stays while the target is alive, within LaserRangeCm and within ReticleConeDeg of the NOSE (not of the reticle: the reticle may move away). It breaks when the
//             target dies, goes beyond the range, or leaves the cone. While locked every bolt homes onto the locked target (FLaserBoltEvent::Target == the target, same toughness / heat / kill rules).
//             Restart (ResetForRetry): the lock, the progress and the reticle offset are cleared.
//   Pop timers (large before the first): float GetSecondsSinceBoostRefill() const;  // a kill refilled the meter
//                                        float GetSecondsSinceCargoCloud() const;   // a cargo cloud was collected
//                                        float GetSecondsSinceSpeedLoss() const;    // a collision cost speed
//   Refill:   a laser kill adds FTrafficSpec::KillBoostRefill through Flight.AddBoostMeter (in the frame of the killing bolt). Partial damage, blocked and missed bolts add nothing.
//             The refill during the Recharging lockout works like a boost gate: it adds to the meter, and crossing BoostReuseThreshold (25 percent) unlocks the boost at once.
// FCrustBucketHudData (filled by UpdateHudData(Pawn, Zone)):
//   FVector2D ReticleOffsetDeg;   // the pawn's
//   float LockProgress = 0.f;  bool bLockedOn = false;  ATrafficObject* LockTarget = nullptr;
//   FString LockText;        // UI_HUD_LOCK_ON while progress is in (0, 1) and not locked, UI_HUD_LOCKED while locked, else ""
//   FString LockLostText;    // UI_HUD_LOCK_LOST while GetSecondsSinceLockLost() is under about a second (the tests: set at 0.3 s, clear at 3 s), else ""
//   FString BoostRefillText; // UI_HUD_BOOST_REFILL for about a second after a kill refill (set at 0.3 s, clear at 3 s)
//   FString CargoCloudText;  // UI_HUD_CARGO_CLOUD likewise after a cloud was collected
//   FString SpeedLostText;   // UI_HUD_SPEED_LOST likewise after a collision cost speed
// INPUT: action IA_Reticle (name contains "Reticle"; Axis2D) on Gamepad_Right2D (exclusive, radial dead zone ReticleDeadZone) and RightMouseButton (the mouse delta nudges only while it
//   is held; the button maps to nothing else). MiddleMouseButton is unbound. L3 stays only half of the Level out chord (no Recentre action). No action name contains "Recentre" or "CameraPan".
//
// NOT AUTOMATED (Director to playtest): how the reticle and its spring feel, the lock-on bracket look and the closing animation, the lock tone, bolt homing visuals, the cloud look,
//   the pop text look, whether 12 degrees / 0.4 s / the tolerance feel right, whether the speed loss and the refills make the laser the fast line, sound.

#pragma once

#include "Misc/AutomationTest.h"
#include "TunnelTrack.h"
#include "TrafficTypes.h"
#include "TrafficObject.h"
#include "CrustBucketPawn.h"
#include "CrustBucketHUD.h"
#include "EnforcerComponent.h"
#include "StyleDriveComponent.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"
#include "EngineUtils.h"

#define AIM_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define AIM_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, AIM_FLAGS)

namespace AimTest
{
	constexpr float Frame = 1.f / 60.f;

	inline FString Ui(const TCHAR* Id) { return ACrustBucketHUD::GetUIText(Id); }
	inline float Mag(const FVector2D& V) { return static_cast<float>(V.Size()); }

	/**
	 * A straight 6 km tunnel (along +X, so the tunnel Right is +Y and Up is +Z) with the ship at its start, flying hands off at cruise, harmless, beamless Enforcers (no shot
	 * damage; Enforcers no longer ram, T-076). Input is held in members (Stick, bFire, bBoost, bBrake) so a test can change one thing at a time. No run is started unless a test does.
	 */
	struct FAimRig
	{
		FQaTestWorld W;
		ATunnelTrack* T = nullptr;
		ACrustBucketPawn* P = nullptr;
		UEnforcerComponent* H = nullptr;
		TArray<FLaserBoltEvent> Bolts;
		TArray<FLaserKillEvent> Kills;
		FVector2D Stick = FVector2D::ZeroVector;
		bool bFire = false;
		bool bBoost = false;
		bool bBrake = false;
		float Speed = 0.f;

		explicit FAimRig(float SettleSec = 1.f)
		{
			if (!W.IsReady()) { return; }
			T = W.Spawn<ATunnelTrack>();
			if (!T) { return; }
			TArray<FVector> Pts;
			for (int32 i = 0; i <= 20; ++i) { Pts.Add(FVector(30000.f * i, 0, 0)); }
			T->BuildFromPoints(Pts, 6000.f);
			const FTransform S = T->GetStartTransform();
			P = W.Spawn<ACrustBucketPawn>(S.GetLocation(), S.Rotator());
			if (!P) { return; }
			H = P->EnforcerComp;
			if (!H) { return; }
			H->ShootDamage = 0.f;
			H->BeamChargeSec = 1.0e6f;   // T-092: beamless (a Cruiser would otherwise lock the ship down)
			Apply();
			P->OnLaserBolt.AddLambda([this](const FLaserBoltEvent& E) { Bolts.Add(E); });
			P->OnLaserKill.AddLambda([this](const FLaserKillEvent& E) { Kills.Add(E); });
			W.Tick(SettleSec);
			Speed = P->GetFlightModel().GetSpeed();
		}

		bool Valid() const { return W.IsReady() && T && P && H; }
		float Dist() const { return T->GetClosestDistanceAlongTunnel(P->GetActorLocation()); }

		void Apply() const
		{
			FShipInput In = FlightTest::MakeInput(bBoost);
			In.bBrake = bBrake;
			In.bLaser = bFire;
			In.Reticle = Stick;
			P->SetDebugInput(In);
		}
		void SetStick(const FVector2D& S) { Stick = S; Apply(); }
		/** Ticks Seconds with the current input. */
		void Run(float Seconds) { Apply(); W.Tick(Seconds); }
		/** Fire released for Seconds (the stick stays as it is). */
		void Idle(float Seconds) { bFire = false; Run(Seconds); }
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
		/** Ticks (at most MaxSec) until the ship is back at cruise. */
		bool SettleToCruise(float MaxSec = 10.f)
		{
			Apply();
			for (int32 i = 0; i < FMath::RoundToInt(MaxSec / Frame); ++i)
			{
				if (FMath::IsNearlyEqual(P->GetFlightModel().GetSpeed(), P->GetFlightModel().TopSpeed, 1.f) && !P->IsExtraCrispy()) { break; }
				W.Tick(Frame);
			}
			Speed = P->GetFlightModel().GetSpeed();
			return FMath::IsNearlyEqual(Speed, P->GetFlightModel().TopSpeed, 1.f);
		}

		/** A traffic object AheadCm in front of the ship that moves with it (plus SpeedDelta cm/s), so the gap holds. */
		ATrafficObject* Place(ETrafficType Type, float AheadCm, ETunnelLane Lane = ETunnelLane::Centre, float SpeedDelta = 0.f)
		{
			ATrafficObject* O = W.Spawn<ATrafficObject>();
			if (O) { O->InitOnTrack(T, Type, Lane, Dist() + AheadCm, Speed + SpeedDelta); }
			return O;
		}
		/** A static object (the ship flies into it). */
		ATrafficObject* PlaceStatic(ETrafficType Type, float AheadCm, ETunnelLane Lane = ETunnelLane::Centre)
		{
			ATrafficObject* O = W.Spawn<ATrafficObject>();
			if (O) { O->InitOnTrack(T, Type, Lane, Dist() + AheadCm, 0.f); }
			return O;
		}
		/**
		 * An object in a side lane so that it sits AngleDeg off the nose (centre to centre, as seen from the ship), by setting the track's lane offset to Dist * tan(angle) and placing it Dist
		 * ahead (Dist is 15000 cm, more for small angles so the object clears the ship). Null if no such placement fits in range.
		 */
		ATrafficObject* PlaceAtAngle(ETrafficType Type, float AngleDeg, ETunnelLane Lane = ETunnelLane::Right, float SpeedDelta = 0.f)
		{
			const float Tan = FMath::Tan(FMath::DegreesToRadians(AngleDeg));
			if (Tan < 0.01f) { return nullptr; }
			const float Radius = FTrafficSpec::For(Type).RadiusCm;
			const float Ahead = FMath::Max(15000.f, (Radius + P->GetShipRadius() + 300.f) / Tan);
			if (Ahead > 28000.f) { return nullptr; }
			T->LaneOffsetCm = Ahead * Tan;
			return Place(Type, Ahead, Lane, SpeedDelta);
		}
		/** Angle in degrees between the ship's nose and the direction to an actor. */
		float AngleToDeg(const AActor* A) const { return FlightTest::AngleDeg(P->GetFlightModel().GetForward(), A->GetActorLocation() - P->GetActorLocation()); }
		/** Distance along the tunnel from the ship to an object (the tunnel is straight). */
		float DistTo(const ATrafficObject* O) const { return O->GetDistanceAlongTunnel() - Dist(); }
		int32 Hits(const ATrafficObject* O) const
		{
			int32 N = 0;
			for (const FLaserBoltEvent& E : Bolts) { if (E.Target == O) { ++N; } }
			return N;
		}
		float Meter() const { return P->GetBoostFraction(); }
		float Now() const { return W.World->GetTimeSeconds(); }
		/** The most the meter can have risen on its own (the slow refill) over Seconds. */
		float NaturalRefill(float Seconds) const { return P->GetFlightModel().BoostRefillPerSec * Seconds + 0.003f; }
		/** Holds boost for Seconds (the meter drains 0.125 per second), then lets go and settles back to cruise. */
		bool Drain(float Seconds)
		{
			bBoost = true;
			Run(Seconds);
			bBoost = false;
			return SettleToCruise();
		}
	};
}
