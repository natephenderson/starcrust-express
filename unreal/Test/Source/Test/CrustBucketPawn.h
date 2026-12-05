#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "ShipFlightModel.h"
#include "RunTypes.h"
#include "TrafficTypes.h"
#include "StyleDriveComponent.h"
#include "CrustBucketPawn.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UStyleDriveComponent;
class UShipLeanComponent;
class UEnforcerComponent;
class ATrafficObject;

DECLARE_MULTICAST_DELEGATE(FOnHonkRequested);
DECLARE_MULTICAST_DELEGATE(FOnPauseRequested);
/** A level out started, from C or from the L3 + R3 chord. */
DECLARE_MULTICAST_DELEGATE(FOnLevelOutRequested);
/** A barrel roll started. Direction: -1 left, +1 right. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBarrelRollStarted, int32);

/** The Parry button was pressed and the shield went up (a press refused by the window or the cooldown is not broadcast). */
DECLARE_MULTICAST_DELEGATE(FOnParryRequested);

/** One laser bolt (T-054). Target is the first live object hit, null when the bolt hit nothing in range. */
struct FLaserBoltEvent
{
	ATrafficObject* Target = nullptr;
	/** Target is indestructible: the bolt sparks off it. */
	bool bBlocked = false;
	/** This bolt destroyed Target. */
	bool bKilled = false;
};
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLaserBolt, const FLaserBoltEvent&);

/** The laser destroyed a traffic object. bRaisesHeat is a legacy name (heat is gone, nothing reads it). */
struct FLaserKillEvent
{
	ETrafficType Type = ETrafficType::SmallDebris;
	bool bRaisesHeat = false;
	ATrafficObject* Object = nullptr;
};
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLaserKill, const FLaserKillEvent&);

/** The Crust Bucket: arcade flight pawn with chase camera. Steer, roll, auto-cruise (brake slows to a drift), LB/RB sharp turn, boost. */
UCLASS()
class TEST_API ACrustBucketPawn : public APawn
{
	GENERATED_BODY()

public:
	ACrustBucketPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	/** True when this pawn's Enhanced Input mapping context is active on its controller's local player. */
	bool IsInputMapped() const;
	/** Adds the mapping context to the controller's local player (builds the input assets first if needed). Returns whether it is active afterwards. */
	bool EnsureInputMapped();

	const FShipFlightModel& GetFlightModel() const { return Flight; }
	EBoostState GetBoostState() const { return Flight.GetBoostState(); }
	/** Boost meter, 0..1. */
	float GetBoostFraction() const { return Flight.GetBoostMeter(); }

	// ---- Test-facing API (no input system needed) ----
	/** Replaces the steering/boost input the pawn flies with (what the input bindings otherwise set). A boost that goes false to true is a press, like the real button. */
	void SetDebugInput(const FShipInput& In);
	/** The input the ship flies with this frame. */
	const FShipInput& GetShipInput() const { return Input; }
	/** A Warp jump is running: steering is ignored and the ship is carried along the tunnel. */
	bool IsWarping() const;
	/** Flying through traffic without a collision (the Warp jump): no hull damage, no ram heat, no style loss. */
	bool IsPhasing() const;
	/** The Warp moves the ship: no sweep. NewOrientation is applied when bSetOrientation. */
	void StyleMoveShip(const FVector& NewLocation, const FQuat& NewOrientation, bool bSetOrientation);
	/** True while the Extra Crispy hold is active (not during the ease-down). */
	bool IsExtraCrispy() const { return Flight.IsExtraCrispy(); }
	/** A Pepperoni Ring was flown through: meter bonus and instant (or extended) Extra Crispy. */
	void NotifyPepperoniRingHit();
	/** Seconds since the last ring hit; large before the first. */
	float GetSecondsSinceLastRingHit() const { return SecondsSinceRingHit; }
	/** True if the last ring hit landed while Extra Crispy was already running (it added to the hold). */
	bool DidLastRingExtend() const { return bLastRingExtended; }
	/** Reports a hazard hit. Ignored while warping (the ship is invulnerable). */
	void NotifyHazardHit();
	/** Radius of the hitbox in cm (shrinks during a barrel roll). The tunnel wall uses it as the ship radius. */
	float GetShipRadius() const;
	/** The filtered speed (cm/s) that drives the camera lag: a low-pass of |velocity| over CameraSpeedSmoothSec. */
	float GetCameraTrailSpeed() const { return CameraTrailSpeed; }
	/** Extra camera trail (cm) and FOV (degrees) from the forward acceleration: positive pulls back while speeding up, negative pushes in while braking. Zero while warping. */
	float GetCameraKickCm() const;
	float GetCameraKickFOV() const;
	/** 0 in open space, 1 in an alley (T-165). */
	float GetAlleyAmount() const { return AlleyAmount; }
	float GetCameraLeadYawDeg() const { return CameraLeadYawDeg; }
	/**
	 * Tunnel wall response (T-048): moves the ship to NewLocation (no sweep) and turns its heading by HeadingVelocityDelta, the change the wall made
	 * to the ship's velocity. The new heading is the direction of (Forward * Speed + Delta); speed, boost and cruise are untouched.
	 */
	void ApplyTunnelWallResponse(const FVector& NewLocation, const FVector& HeadingVelocityDelta);

	// ---- Hull, damage and retry (T-052) ----
	float GetHull() const { return Hull; }
	float GetMaxHull() const { return MaxHull; }
	/** The one entry point for every damage source. False (hull untouched) while invulnerable or warping, for Amount <= 0 and once blown up. */
	bool ApplyHullDamage(float Amount);
	/** Round 7: the hull the ship LOST this run (the damage that actually landed; the hit that wrecks it counts what was left). 0 at the start, cleared by ResetForRetry. */
	float GetHullDamageTaken() const { return HullDamageTaken; }
	/** 1 - GetHullDamageTaken() / GetMaxHull(), clamped to 0..1: the pizza condition the rating reads. */
	float GetPizzaCondition() const;
	/** Seconds since the hull last took damage; 1e6 before the first hit this run (the HUD cue). */
	float GetSecondsSinceHullDamage() const { return SecondsSinceHullDamage; }
	bool IsInvulnerable() const { return InvulnLeft > 0.f; }
	float GetInvulnerabilitySecondsLeft() const { return InvulnLeft; }
	/** False once blown up: input is ignored until a retry. */
	bool IsControllable() const { return !bBlownUp; }
	bool IsBlownUp() const { return bBlownUp; }
	/** The failure of the run in this world (from the tunnel); None while the run is going or without a tunnel. */
	ERunFailReason GetFailReason() const;
	/** Puts the ship back as at a fresh spawn at Start: full hull and meter, nothing running. Called by ATunnelTrack::RestartRun. */
	void ResetForRetry(const FTransform& Start);
	/**
	 * Garage upgrades (Design Doc: Garage upgrades (M3)). Levels = NumUpgrades entries (0..5, clamped; missing ones count as 0), indexed by EUpgradeId.
	 * Sets the pawn tunables and the flight model's copies absolutely (never stacking). Level 0 restores the BASE: the value the pawn had at BeginPlay.
	 * Levels 1..5 use the FMetaTuning table. Hull plating sets MaxHull; the current hull is not touched.
	 */
	void ApplyUpgradeLevels(const TArray<int32>& Levels);
	/** Hull = MaxHull (the start of every run). */
	void RestoreFullHull() { Hull = MaxHull; }
	/** The retry button (Backspace / Back): restarts the tunnel in this world. Does nothing without one. */
	void RequestRetry();
	/** Continue (Enter / A): after a delivery, goes on (for now the same as a retry). Does nothing mid-run or after a fail. */
	void RequestContinue();
	/** Seconds the ship stays invulnerable after a hit. */
	UPROPERTY(EditAnywhere, Category = "Hull") float InvulnerabilitySec = 1.f;
	UPROPERTY(EditAnywhere, Category = "Hull") float MaxHull = 100.f;

	// ---- Scrap (round 7): chunks pop out of every wreck; the ship's magnet pulls them in ----
	/** A chunk within this distance (cm, centre to centre) flies to the ship. TUNE. */
	UPROPERTY(EditAnywhere, Category = "ScrapDrops") float ScrapMagnetRadiusCm = 2500.f;
	/** A chunk more than this far behind the ship (along the tunnel) is lost. TUNE. */
	UPROPERTY(EditAnywhere, Category = "ScrapDrops") float ScrapMissBehindCm = 3000.f;
	/** Scrap collected this run. */
	int32 GetScrap() const { return Scrap; }
	/** REAL game seconds since the last chunk was collected; 1e6 before the first (the HUD pop). */
	float GetSecondsSinceScrapPickup() const { return SecondsSinceScrapPickup; }
	/** A chunk reached the ship. */
	void NotifyScrapCollected(int32 Value);

	// ---- Laser (T-054): hold fire, hitscan along the nose, laser coil overheat ----
	/** Bolts per second while fire is held. */
	UPROPERTY(EditAnywhere, Category = "Laser") float LaserFireRate = 5.f;
	/** Hitscan range from the ship along its nose (cm). */
	UPROPERTY(EditAnywhere, Category = "Laser") float LaserRangeCm = 30000.f;
	/** Continuous fire fills the coil in this long: heat per bolt = 1 / (LaserFireRate * LaserFullSeconds). */
	UPROPERTY(EditAnywhere, Category = "Laser") float LaserFullSeconds = 4.f;
	/** Coil cooling per second while not firing (also while locked out with fire held). */
	UPROPERTY(EditAnywhere, Category = "Laser") float LaserCoolPerSec = 0.25f;
	/** Locked out until the coil cools to this. */
	UPROPERTY(EditAnywhere, Category = "Laser") float LaserResumeFraction = 0.4f;
	/** 0..1, the laser coil. */
	float GetLaserCoil() const { return LaserCoil; }
	/** Locked out: the coil hit full and has not cooled to the resume level yet. */
	bool IsLaserOverheated() const { return bLaserOverheated; }
	/** Civilian and cargo ships destroyed by the laser this run (the offence count the heat reads). */
	int32 GetCivilianKills() const { return CivilianKills; }
	/** Civilian and cargo ships hit or destroyed this run. Not part of the score any more (round 7). */
	int32 GetCiviliansHit() const { return CiviliansHit; }
	/** Called by a traffic object on a civilian collision episode (not while phasing) and by the laser on a civilian kill. */
	void NotifyCivilianHit() { ++CiviliansHit; }
	/** Seconds since the last kill (large before the first), and whether it raised heat. HUD flashes. */
	float GetSecondsSinceLaserKill() const { return SecondsSinceKill; }
	bool DidLastKillRaiseHeat() const { return bLastKillRaisedHeat; }
	/** Broadcast for every bolt, hit or miss. */
	FOnLaserBolt OnLaserBolt;
	/** Broadcast once per destroyed object. The heat system listens to it. */
	FOnLaserKill OnLaserKill;
	/** Holds fire (1) or lets go (0) until the real input changes it (screenshots and playtests). */
	UFUNCTION(Exec) void CbFire(int32 Held);
	/** Spawns a traffic object AheadMeters in front of the ship on the tunnel. Type is the ETrafficType number (0 debris, 1 civilian, 2 medium asteroid, 3 cargo, 4 large asteroid, 5 star cruiser, 6 enforcer); Lane 0 centre, 1 left, 2 right, 3 top, 4 bottom; Speed in cm/s along the tunnel (screenshots and playtests). */
	UFUNCTION(Exec) void CbSpawnTraffic(int32 Type, int32 Lane, float AheadMeters, float Speed);

	// ---- Console commands (used by the screenshot scripts and for playtesting) ----
	/** Sets the style meter to Value (0 to 100; playtest and screenshots). */
	UFUNCTION(Exec) void CbStyle(float Value);
	/** Spawns a debris object AheadMeters in front, with the ship stepped 1.5 m (surface to surface) aside of its line: a near miss (screenshots and playtests). */
	UFUNCTION(Exec) void CbSpawnNearMiss(float AheadMeters);
	/** Banks a Warp charge if there is none and fires the Warp (playtest and screenshots). */
	UFUNCTION(Exec) void CbStyleFire();
	/** Advances the active order's timer by Seconds without moving. */
	UFUNCTION(Exec) void CbSkipTime(float Seconds);
	/** Teleports onto the drop zone (completes the order). */
	UFUNCTION(Exec) void CbToDropZone();
	/** Teleports to just in front of the assigned shop hatch, flying at it (playtest and screenshots). */
	UFUNCTION(Exec) void CbToShop();
	/** Teleports into the current order's customer zone (delivers if the order is picked up). */
	UFUNCTION(Exec) void CbToCustomer();
	/** Presses the thruster with the stick at StickX (-1 left, 0 none, +1 right) for HoldFrames frames (at least 2), like the real button (screenshots and playtests). */
	UFUNCTION(Exec) void CbThruster(float StickX, int32 HoldFrames);
	/** Holds the left stick at (X, Y) until called again with 0 0 (screenshots and playtests; real input overrides it next frame). */
	UFUNCTION(Exec) void CbSteer(float X, float Y);
	/** Holds Boost (1) or releases it (0) until the real input changes it (screenshots and playtests). */
	UFUNCTION(Exec) void CbBoost(int32 Held);
	/** Raises the parry shield like the Parry button (screenshots and playtests). */
	UFUNCTION(Exec) void CbParry();
	/** Holds Brake (1) or releases it (0) until the real input changes it (screenshots and playtests). */
	UFUNCTION(Exec) void CbBrake(int32 Held);
	/** Holds the reticle stick at (X, Y) until called again with 0 0 (screenshots). */
	UFUNCTION(Exec) void CbReticle(float X, float Y);
	/** Applies Amount hull damage (playtest and screenshots). */
	UFUNCTION(Exec) void CbHurt(float Amount);
	/** Debug (T-102 calibration): every Garage upgrade of the active profile to this level (0..5), applied to the ship at once with a full hull. */
	UFUNCTION(Exec) void CbUpgrades(int32 Level);
	/** Teleports to a world position (metres), keeping heading. Screenshot helper. */
	UFUNCTION(Exec) void CbTeleport(float XMeters, float YMeters, float ZMeters);
	/** Moves onto the tunnel's centre line DistanceMeters from the start, facing down the tunnel (playtest and screenshots). */
	UFUNCTION(Exec) void CbToTunnel(float DistanceMeters);
	/** T-161 debug: opens the M4 grey-box city block (/Game/Maps/M4_CityBlock), the start is on the Plorzod's ramp. */
	UFUNCTION(Exec) void CbCity();
	/** Debug (T-161 screenshots): puts the ship at a world position (metres) with a heading (yaw and pitch in degrees, roll 0). */
	UFUNCTION(Exec) void CbPlace(float XMeters, float YMeters, float ZMeters, float YawDeg, float PitchDeg);

	// ---- Headless run simulation (T-061) ----
	/** Autopilot for balance runs. Mode 0 off, 1 flies the centre line, 2 weaves around traffic, 3 weaves and hunts boost gates. Flags (add up):
	 *  1 boost whenever it is ready, 2 laser at every destructible target on the nose, 8 fire the Warp
	 *  when a charge is banked, 64 parry tractor beams (the shield goes up for the last of the countdown), 16 quit the editor when the run ends. Without 64 it mashes boost in a lockdown (about 10 presses a second).
	 *  Logs "T061SIM ..." lines (a time stamp every 50 m and a result at the end). */
	UFUNCTION(Exec) void CbAuto(int32 Mode, int32 Flags);
	/** Debug (T-077 screenshots): while the autopilot flies, takes a HighResShot when the ship passes this many metres along the tunnel. Flag 128 also shoots the review card 1.5 s after the run ends. */
	UFUNCTION(Exec) void CbShotAt(float Meters);
	/** Distance (cm) along the nose to the first live traffic object the laser would hit within range, or AimFarDistanceCm when nothing is in line. */
	float GetAimDistanceCm(bool* bOutOnTarget = nullptr) const;

	/** Visual lean of the ship meshes in degrees (positive = right side lowered). Cosmetic only. */
	float GetVisualLeanDeg() const;

	/** Reticle offset from the nose in degrees: X = yaw (right positive), Y = pitch (up positive). Length <= ReticleConeDeg. */
	FVector2D GetReticleOffsetDeg() const { return ReticleOffset; }
	/** World unit vector the bolts fire along: the nose turned by the reticle offset. */
	FVector GetAimDirection() const;
	bool IsLockedOn() const { return bLocked && LockTargetPtr.IsValid(); }
	ATrafficObject* GetLockTarget() const { return IsLockedOn() ? LockTargetPtr.Get() : nullptr; }
	/** 0 with no candidate under the reticle, rising to 1 over LockOnSeconds, 1 while locked. */
	float GetLockProgress() const;
	float GetSecondsSinceLockLost() const { return SecondsSinceLockLost; }
	float GetSecondsSinceBoostRefill() const { return SecondsSinceBoostRefill; }
	float GetSecondsSinceCargoCloud() const { return SecondsSinceCargoCloud; }
	float GetSecondsSinceSpeedLoss() const { return SecondsSinceSpeedLoss; }
	/** A traffic collision happened: speed drops to CruiseFraction of cruise (not while phasing). */
	void NotifyTrafficSpeedLoss(float CruiseFraction);
	/** The ship flew through a cargo cloud (it no longer gives style). */
	void NotifyCargoCloudCollected();
	// ---- Parry (round 7): Y / R raises a short shield; a tractor beam that connects while it is up is a perfect parry ----
	/** What Y / R call: raises the shield for ParryWindowSec. False (nothing happens, no cost) while the window is up, during the cooldown after it, or once blown up. */
	bool TryParry();
	bool IsParryUp() const { return ParryWindowLeft > 0.f; }
	float GetParryWindowLeftSec() const { return FMath::Max(0.f, ParryWindowLeft); }
	/** Seconds until another press is accepted; 0 outside the cooldown. */
	float GetParryCooldownLeftSec() const { return FMath::Max(0.f, ParryCooldownLeft); }
	int32 GetPerfectParryCount() const { return PerfectParryCount; }
	/** REAL seconds since the last perfect parry (1e6 before the first this run). */
	float GetSecondsSincePerfectParry() const;
	/** Game seconds since a parry window ended without a beam in it (1e6 before the first this run). */
	float GetSecondsSinceParryMiss() const { return SecondsSinceParryMiss; }
	/** The EnforcerComponent reports that a beam connected inside the window: the style reward, the bullet time, the counters. */
	void NotifyPerfectParry();
	/** The lockdown's damage over time: ignores the post-hit invulnerability, counts as damage taken, wrecks the ship at 0 hull. */
	void ApplyLockdownDamage(float Amount);
	/** TEST / console hook: the boost meter to Value (0..1); at 0 it is locked out as boosting dry is. */
	void SetBoostFraction(float Value);
	/** One boost press (a rising edge of the boost input): breaks the lockdown bar up. */
	void NotifyBoostPress();
	/** Seconds since a barrel roll was last refused for lack of boost; 1e6 before the first this run. */
	float GetSecondsSinceNoBoost() const { return SecondsSinceNoBoost; }
	/** A perfect dodge: the speed is raised to at least boost speed (the style drive keeps it there for its burst). */
	void StartSpeedBurst() { Flight.SetSpeedAtLeast(BoostSpeed); }
	/** Bullet time on (1) or off (0) for perfect dodges (the accessibility option UI_OPT_SLOWMO). */
	UFUNCTION(Exec) void CbSlowMo(int32 Enabled);
	/** Flips the reticle stick's Y (1) or restores the default (0) for a pad that reports it upside down. */
	UFUNCTION(Exec) void CbReticleInvertY(int32 Invert);
	/** HUD notice: 2 for about a second after a barrel roll starts, else 0. */
	int32 GetManeuverNotice() const { return SecondsSinceRoll < 1.f ? 2 : 0; }
	/** Mouse movement (counts) while the right mouse button is held; called by the steer mouse mapping's gate modifier. */
	void AddMouseNudge(float Mx, float My);
	/** True while Look back is held (R3 after its delay, or V). */
	bool IsLookingBack() const { return bLookBackKey || bLookBackR3; }

	FOnHonkRequested OnHonkRequested;
	FOnPauseRequested OnPauseRequested;
	FOnLevelOutRequested OnLevelOutRequested;
	FOnBarrelRollStarted OnBarrelRollStarted;
	/** The Parry button (Y / R) was pressed. The input is wired; what the parry does comes in the next task. */
	FOnParryRequested OnParryRequested;

	/** Tunables, copied into the flight model at BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Flight") float TopSpeed = 11000.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float BoostSpeed = 16500.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float Accel = 8000.f;
	/** Deceleration while braking. */
	UPROPERTY(EditAnywhere, Category = "Flight") float BrakeDecel = 8000.f;
	/** Degrees per second that Level Out returns pitch and roll to flat. */
	UPROPERTY(EditAnywhere, Category = "Flight") float LevelOutRate = 120.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float TurnRate = 63.f;
	/** Seconds for the turn rate to ramp from 0 to TurnRate (<= 0 instant). */
	UPROPERTY(EditAnywhere, Category = "Flight") float TurnRampSec = 0.35f;
	/** Time constant (s) of the velocity direction following the nose (<= 0 follows at once). */
	UPROPERTY(EditAnywhere, Category = "Flight") float VelocityLagSec = 0.3f;
	UPROPERTY(EditAnywhere, Category = "Flight") float BoostDrainPerSec = 0.125f;
	UPROPERTY(EditAnywhere, Category = "Flight") float BoostRefillPerSec = 0.05f;
	/** Held thrusters, barrel roll cost and gate speed ramp (T-079), copied into the flight model. */
	UPROPERTY(EditAnywhere, Category = "Thrust") float ThrustSpeed = 4000.f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float ThrustRampInSec = 0.15f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float ThrustEaseOutSec = 0.2f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float ThrustDrainPerSec = 0.2f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float BarrelRollBoostCost = 0.10f;
	/** Boost gate speed ramp (ease-in then ease-out): GateRampSecMin from cruise or faster, GateRampSecMax from the brake drift speed or slower. */
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float GateRampSecMin = 0.3f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float GateRampSecMax = 0.45f;
	/** Barrel roll slide (T-082): degrees toward the nose, and the fraction of the peak slide speed carried into the main velocity at the end. */
	UPROPERTY(EditAnywhere, Category = "Thrust") float BarrelRollForwardAngleDeg = 20.f;
	/** Physical barrel roll (T-086): instant impulse (cm/s), loosened grip time constant and loose time, thrust cone, vertical scale. Copied into the flight model. */
	UPROPERTY(EditAnywhere, Category = "Thrust") float RollImpulse = 7350.f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float RollGripSec = 0.55f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float RollLooseSec = 0.35f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float ThrustConeDeg = 20.f;
	UPROPERTY(EditAnywhere, Category = "Thrust") float RollVerticalScale = 1.f;
	/** Acceleration kick ("pushed back in your seat"): smoothing times, cm and degrees per 10000 cm/s^2 of forward acceleration, and the caps. */
	UPROPERTY(EditAnywhere, Category = "Camera") float CamKickRiseSec = 0.06f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamKickFallSec = 0.45f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamKickCmPer10k = 250.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamKickMaxCm = 400.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamKickFOVPer10k = 3.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamKickFOVMaxDeg = 5.f;
	/** Smoothing time of the camera FOV (s). */
	UPROPERTY(EditAnywhere, Category = "Camera") float FOVSmoothSec = 0.12f;
	/** Low-pass time of the speed that drives the camera lag (s). */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraSpeedSmoothSec = 0.1f;
	/** The parry shield (Design Doc: Enforcers and encounters): window, cooldown after it, the boost meter fraction a mistimed parry costs, and how long before the beam the cue shows. */
	UPROPERTY(EditAnywhere, Category = "Parry") float ParryWindowSec = 0.2f;
	UPROPERTY(EditAnywhere, Category = "Parry") float ParryCooldownSec = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Parry") float ParryMissBoostCost = 0.15f;
	UPROPERTY(EditAnywhere, Category = "Parry") float ParryCueSec = 0.35f;
	/** Accessibility (UI_OPT_SLOWMO): false = a Perfect Dodge or Perfect Parry gives its reward without the time dilation. */
	UPROPERTY(EditAnywhere, Category = "Parry") bool bSlowMoEnabled = true;
	/** Extra Crispy and Pepperoni Ring tunables (Design Doc), copied into the flight model at BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispySpeedFraction = 0.95f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispyHoldSec = 2.5f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispyEaseSec = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispyMaxHoldSec = 6.f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float RingMeterBonus = 0.10f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float RingHoldExtendSec = 1.5f;
	/** Seconds of Extra Crispy a ring or boost gate gives when none is running. */
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float RingHoldSec = 1.5f;
	/** Seconds between hazard hits counted, so scraping a wall is one hit, not 60. */
	UPROPERTY(EditAnywhere, Category = "Flight") float HazardCooldown = 0.3f;

	// ---- World collision (T-163, Design Doc: World collision). The ship's sphere is swept along its movement; the wall rules act wherever the tube clamp does not. All TUNE. ----
	/** Angle between the velocity and the wall SURFACE: below this a touch is a graze (slide), above WallHeadOnMinDeg a head-on, between the two a hit. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallGrazeMaxDeg = 30.f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallHeadOnMinDeg = 70.f;
	/** Fraction of the speed one graze episode (however long the slide) costs. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallGrazeSpeedLoss = 0.125f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallHitSpeedLoss = 0.35f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallHeadOnSpeedLoss = 0.6f;
	/** Hull (and so pizza condition: it is 1 - damage / MaxHull) lost by one hit and one head-on. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallHitHullDamage = 10.f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallHeadOnHullDamage = 25.f;
	/** The graze's small continuous hull cost while it scrapes (hull per second). */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallGrazeHullPerSec = 1.f;
	/** Fairness: a graze episode never costs more than this fraction of MaxHull in total (0.2 = one star of five). */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallGrazeMaxTotalPizzaCost = 0.2f;
	/** A touch whose speed into the wall is below this (cm/s) is a soft touch: the ship just slides, no speed or hull cost. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallSoftTouchSpeedCm = 800.f;
	/** The soft cushion: a repulsion band (cm) near walls that turns a shallow approach into a graze before it touches. An expert option switches it off. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallCushionCm = 400.f;
	UPROPERTY(EditAnywhere, Category = "World Collision") bool bWallCushionEnabled = true;
	/** Inside the band the speed into the wall may be at most (gap - standoff) / this many seconds, so the ship settles at the standoff instead of touching. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallCushionSec = 0.15f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallCushionStandoffCm = 5.f;
	/** No sticking: a ship pressed against a surface this long (s) is pushed out along its normal by WallNoStickPushCm. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallNoStickSec = 1.f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float WallNoStickPushCm = 150.f;
	/** Restricted airspace: X and Y are the horizontal limits, AirspaceMaxCm.Z is the ceiling (the ground is a wall; Min.Z is unused). Past a limit a push-back turns the ship around. */
	UPROPERTY(EditAnywhere, Category = "World Collision") FVector AirspaceMinCm = FVector(-2500000.0, -2500000.0, -10000000.0);
	UPROPERTY(EditAnywhere, Category = "World Collision") FVector AirspaceMaxCm = FVector(2500000.0, 2500000.0, 115000.0);
	/** The push-back turns the ship at most this fast (deg/s), ramping up over AirspaceRampCm past the limit. */
	UPROPERTY(EditAnywhere, Category = "World Collision") float AirspaceTurnDegPerSec = 180.f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float AirspaceRampCm = 2000.f;
	/** Camera shake on a head-on: strength (cm) and time (s). */
	UPROPERTY(EditAnywhere, Category = "World Collision") float HeadOnShakeCm = 25.f;
	UPROPERTY(EditAnywhere, Category = "World Collision") float HeadOnShakeSec = 0.45f;

	/** Camera swings out sideways by this much (cm) at full steer. */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraSwingOut = 150.f;
	/** Distance behind the ship (cm). Applied to the spring arm in the constructor and BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraArmLength = 1100.f;
	/** Camera pitch in degrees (negative looks down, so the view sits slightly ahead of the ship). */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraLookAheadPitch = -6.f;
	/** Camera height above the ship (cm). High enough that the crosshair and a target dead ahead clear the ship's dome (T-061). */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraHeightCm = 420.f;
	/** Camera lag speed at and below cruise; above it the lag speed rises with the ship's speed so the camera trails by about CameraLagMaxCm at most (T-061: boost and Warp left it far behind). */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraLagSpeedBase = 8.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraLagMaxCm = 700.f;
	/** City camera, alley rule (T-165). Side traces from the ship find walls anywhere (no tags). With walls on both sides closer together than AlleyFullWidthCm the camera is fully in "alley mode": the arm is
	AlleyArmShortenCm shorter and the FOV is AlleyFovDeltaDeg different (positive = wider). The effect fades out up to AlleyNoneWidthCm of total width, and blends in and out at AlleyBlendPerSec. */
	UPROPERTY(EditAnywhere, Category = "Camera|Alley") float AlleyTraceCm = 9000.f;
	UPROPERTY(EditAnywhere, Category = "Camera|Alley") float AlleyFullWidthCm = 9000.f;
	UPROPERTY(EditAnywhere, Category = "Camera|Alley") float AlleyNoneWidthCm = 14000.f;
	UPROPERTY(EditAnywhere, Category = "Camera|Alley") float AlleyArmShortenCm = 450.f;
	UPROPERTY(EditAnywhere, Category = "Camera|Alley") float AlleyFovDeltaDeg = 8.f;
	UPROPERTY(EditAnywhere, Category = "Camera|Alley") float AlleyBlendPerSec = 2.5f;
	/** Corner look-ahead (T-165): the camera yaws into the turn by (turn rate of the velocity, deg/s) x CameraLeadSec, up to CameraLeadMaxDeg. CameraLeadSmoothSec smooths the turn rate. 0 for CameraLeadSec turns it off. */
	UPROPERTY(EditAnywhere, Category = "Camera|Lead") float CameraLeadSec = 0.45f;
	UPROPERTY(EditAnywhere, Category = "Camera|Lead") float CameraLeadMaxDeg = 30.f;
	UPROPERTY(EditAnywhere, Category = "Camera|Lead") float CameraLeadSmoothSec = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Camera|Lead") float CameraLeadMinSpeed = 1500.f;
	/** Where the crosshair sits (cm along the nose) when nothing is in line; with a target in line it sits on the target. */
	UPROPERTY(EditAnywhere, Category = "Camera") float AimFarDistanceCm = 10000.f;
	/** Motion blur amount on the camera (the engine default is 0.5). Applied in BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Camera") float MotionBlurAmount = 0.2f;
	/** Reticle (T-074): the right stick, or the mouse with the right button held, nudges where bolts fire, inside a cone around the nose. */
	UPROPERTY(EditAnywhere, Category = "Reticle") float ReticleConeDeg = 12.f;
	UPROPERTY(EditAnywhere, Category = "Reticle") float ReticleDeadZone = 0.1f;
	/** Time constant (s) of the reticle following the stick and springing back. */
	UPROPERTY(EditAnywhere, Category = "Reticle") float ReticleEaseSec = 0.085f;
	/** Degrees of reticle per mouse count while the right mouse button is held. */
	UPROPERTY(EditAnywhere, Category = "Reticle") float ReticleMouseScale = 0.25f;
	/** Accessibility: false switches the nudge off (UI_OPT_RETICLE_NUDGE); bolts then fire along the nose. */
	UPROPERTY(EditAnywhere, Category = "Reticle") bool bReticleNudgeEnabled = true;
	/** If a particular pad reports the right stick Y upside down (stick up arrives as negative), set this (console: CbReticleInvertY 1) to flip the stick's Y. Default off: the pad Y is flipped by default (T-086), this flips it back. */
	UPROPERTY(EditAnywhere, Category = "Reticle") bool bReticleInvertY = false;
	/** Seconds the reticle must hover over a destructible target to lock it. */
	UPROPERTY(EditAnywhere, Category = "Reticle") float LockOnSeconds = 0.4f;
	/** Angle (deg) around the aim direction inside which an object counts as under the reticle. */
	UPROPERTY(EditAnywhere, Category = "Reticle") float LockToleranceDeg = 2.f;

	/** L3 and R3 each wait this long (s, measured from the first press) for the other one before acting alone. TUNE. */
	UPROPERTY(EditAnywhere, Category = "Input") float ChordWindowSec = 0.15f;
	/** Multiplier on mouse delta for steering. */
	UPROPERTY(EditAnywhere, Category = "Input") float MouseSteerScale = 0.15f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Collision;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SaucerMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> DomeMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> TopperMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> PilotMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> SpringArm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	/** The style drive: meter, near miss and chain charging, and the banked Warp. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStyleDriveComponent> StyleDrive;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UShipLeanComponent> Lean;
	/** The Enforcers: encounter waves, the tractor beam, the lockdown (round 7). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UEnforcerComponent> EnforcerComp;
	/** Placeholder warp trail: a long stretched mesh behind the ship, visible only while warping. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> WarpTrail;
	/** Placeholder Extra Crispy flame trail: a long stretched mesh behind the ship, shown during the hold and shrinking through the ease. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CrispyTrail;
	/** Placeholder barrel roll streak: a stretched cube trailing on the side the ship came from, visible during the roll. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RollStreak;
	/** FOV added at the middle of a warp (FOV pop). */
	UPROPERTY(EditAnywhere, Category = "Warp") float WarpFOVPop = 25.f;

protected:
	virtual void BeginPlay() override;

private:
	void BuildInputAssets();
	void TickAutopilot(float DeltaSeconds);
	int32 AutoMode = 0;
	int32 AutoFlags = 0;
	float AutoTime = 0.f;
	float AutoNextLogCm = 0.f;
	float AutoLastHull = 100.f;
	FVector2D AutoOffset = FVector2D::ZeroVector;
	float AutoMaxWallFrac = 0.f;   // (distance from the centre line + ship radius) / tunnel radius, worst so far (T-077 wall clearance in bends)
	float AutoMaxWallD = 0.f;
	TArray<float> AutoShotAtCm;
	float AutoCardTime = 0.f;
	bool AutoCardShot = false;
	/** Seconds the autopilot has been mashing boost in the current lockdown (its taps are spaced by this). */
	float AutoMashTime = 0.f;
	bool AutoMashHigh = false;
	/** The first frames after spawn (and after a retry) the camera snaps to the ship instead of swinging in from wherever the arm was (T-061). */
	int32 LagWarmupFrames = 0;
	void SnapCameraLag();
	FVector LastLagLoc = FVector::ZeroVector;
	bool bHaveLagLoc = false;
	float CameraTrailSpeed = 11000.f;
	float AlleyAmount = 0.f;          // 0 open, 1 full alley (smoothed)
	float CameraLeadYawDeg = 0.f;     // current look-ahead yaw (smoothed)
	float LeadRateDegSec = 0.f;       // filtered turn rate of the velocity
	FVector LeadPrevVelDir = FVector::ZeroVector;
	void UpdateAlleyAmount(float DeltaSeconds);
	void UpdateCameraLead(float DeltaSeconds);
	float KickAccel = 0.f;
	float KickLastSpeed = 11000.f;
	float KickValue(float PerTenK, float MaxValue) const;
	void TickLaser(float DeltaSeconds, bool bWantFire);
	void FireLaserBolt();
	void SpawnLaserFx(const FVector& WorldPos, float StartScale, float EndScale, float Life, const FLinearColor& Colour, const FVector& WorldVel = FVector::ZeroVector, bool bCube = false, bool bWorldSpace = false);
	void TickLaserFx(float DeltaSeconds);
	void ClearLaserFx();
	void ApplyFlightTunables();
	void BlowUp();
	void SetShipVisible(bool bVisible);
	void TickBurst(float DeltaSeconds);
	void TickParry(float DeltaSeconds);
	/** Greybox look of the Warp: the streak. */
	void TickStyleFx(float DeltaSeconds);
	void ClearStyleFx();
	void ClearBurst();
	void OnSteer(const FInputActionValue& Value);
	void OnRoll(const FInputActionValue& Value);
	void OnReticleInput(const FInputActionValue& Value);
	/** Requests a level out (from C or the L3 + R3 chord): latches it in the flight model and tells listeners. */
	void RequestLevelOut();
	/** Reads L3 and R3 and runs the chord timing: alone after the window = Look back (L3 alone does nothing), together inside it = Level out. */
	void UpdateChord(float DeltaSeconds);
	/** Nudge the reticle from the stick or the right mouse button and ease it back to centre. */
	void UpdateReticle(float DeltaSeconds);
	/** Builds, holds and breaks the lock. */
	void UpdateLock(float DeltaSeconds);
	void ClearLock(bool bLost);
	/** Aims the spring arm: the ship's orientation without the barrel roll's spin (the look back turns it round). */
	void UpdateCameraAim();

	struct FChordClick
	{
		bool bDown = false;
		/** Pressed and still waiting out the window for the other click. */
		bool bPending = false;
		float Held = 0.f;
	};
	FChordClick ChordL3;
	FChordClick ChordR3;
	bool bLookBackR3 = false;
	bool bLookBackKey = false;
	FVector2D ReticleOffset = FVector2D::ZeroVector;
	TWeakObjectPtr<ATrafficObject> LockTargetPtr;
	/** The object under the reticle that the lock is building on. */
	TWeakObjectPtr<ATrafficObject> CandidatePtr;
	float LockBuildSec = 0.f;
	bool bLocked = false;
	float SecondsSinceLockLost = 1.0e6f;
	float SecondsSinceBoostRefill = 1.0e6f;
	float SecondsSinceCargoCloud = 1.0e6f;
	float SecondsSinceSpeedLoss = 1.0e6f;
	float SecondsSinceScrapPickup = 1.0e6f;
	int32 Scrap = 0;
	/** The tunables the Garage upgrades change, as the pawn had them at BeginPlay (level 0). */
	struct FUpgradeBase
	{
		float TopSpeed = 0.f, BoostSpeed = 0.f, BoostDrain = 0.f, BoostRefill = 0.f, TurnRate = 0.f, VelocityLag = 0.f, BrakeDecel = 0.f;
		float MaxHull = 0.f, LaserFullSeconds = 0.f, LaserCool = 0.f, MagnetRadius = 0.f, MissBehind = 0.f;
	};
	FUpgradeBase UpgradeBase;
	/** What the last ApplyUpgradeLevels wrote: a tunable that differs from it was changed from outside, and that value becomes the new level 0. */
	FUpgradeBase UpgradeApplied;
	bool bUpgradeApplied = false;
	bool bUpgradeBaseCaptured = false;
	void CaptureUpgradeBase();
	float HullDamageTaken = 0.f;
	float SecondsSinceHullDamage = 1.0e6f;
	/** One frame left of a CbThruster press. */
	int32 DebugThrusterFrames = 0;
	FVector2D MousePanPending = FVector2D::ZeroVector;
	float BaseCollisionRadius = 160.f;
	int32 SeenRollCount = 0;
	int32 SeenRefusedCount = 0;
	float ParryWindowLeft = 0.f;
	float ParryCooldownLeft = 0.f;
	bool bParryConnected = false;
	int32 PerfectParryCount = 0;
	bool bHadPerfectParry = false;
	double LastPerfectParryReal = 0.0;
	float SecondsSinceParryMiss = 1.0e6f;
	float SecondsSinceNoBoost = 1.0e6f;
	float SecondsSinceRoll = 1.0e6f;

	FShipFlightModel Flight;
	FShipInput Input;
	float HazardCooldownLeft = 0.f;
	// World collision state (T-163).
	/** 0 none, 1 graze, 2 hit, 3 head-on: the worst contact of the current episode (an episode ends 0.3 s after the last contact). */
	int32 WallEpisodeKind = 0;
	float WallEpisodeIdleSec = 1.0e6f;
	float WallGrazeHullTotal = 0.f;
	float WallStuckSec = 0.f;
	float WallSparkCooldown = 0.f;
	float ShakeLeftSec = 0.f;
	/** Runs the airspace push-back, the cushion and the swept move for one frame. */
	void TickWorldCollision(float DeltaSeconds);
	void ApplyAirspace(float DeltaSeconds);
	/** Sphere probe of Radius at the ship: true when it overlaps a blocking surface; Normal points out of the surface, Depth is how far the probe sphere sinks in. */
	bool ProbeWalls(float Radius, FVector& Normal, float& Depth) const;
	/** One contact of Kind (1 graze, 2 hit, 3 head-on) at Point: speed, hull, sparks, shake; once per episode, a worse kind upgrades it. */
	void RegisterWallContact(int32 Kind, const FVector& Point, const FVector& Normal, float DeltaSeconds);
	void ApplyWallHull(float Amount, bool bContinuous);
	void SpawnWallSparks(const FVector& Point, const FVector& Normal, int32 Count, float Speed);
	float Hull = 100.f;
	float InvulnLeft = 0.f;
	bool bBlownUp = false;
	/** The greybox pop: pieces flying out of the wreck, and a flash. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> BurstParts;
	TArray<FVector> BurstVelocity;
	float BurstAge = 0.f;
	float SecondsSinceRingHit = 1.0e6f;
	bool bLastRingExtended = false;

	float LaserCoil = 0.f;
	bool bLaserOverheated = false;
	/** Seconds until the next bolt may fire; may dip one frame below zero so the average rate holds. */
	float LaserCooldown = 0.f;
	int32 CivilianKills = 0;
	int32 CiviliansHit = 0;
	float SecondsSinceKill = 1.0e6f;
	bool bLastKillRaisedHeat = false;
	/** The bolt line from the topper (greybox) and its local-space end. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> LaserBeam;
	FVector BeamEndLocal = FVector::ZeroVector;
	float BeamAge = 1.0e6f;
	struct FLaserFx
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		FVector LocalVel = FVector::ZeroVector;
		float StartScale = 1.f;
		float EndScale = 1.f;
		float Age = 0.f;
		float Life = 0.2f;
	};
	TArray<FLaserFx> LaserFx;
	float SeenSinceFire = 1.0e6f;

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SteerAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> RollAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> BoostAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> BrakeAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SharpTurnLeftAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SharpTurnRightAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> WarpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ParryAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LevelOutAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ThrusterAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ReticleAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookBackAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> HonkAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PauseAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> RetryAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ContinueAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LaserAction;
};
