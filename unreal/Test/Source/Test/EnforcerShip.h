#pragma once

#include "CoreMinimal.h"
#include "TrafficObject.h"
#include "EnforcerShip.generated.h"

class UEnforcerComponent;
class ATunnelTrack;
class ACrustBucketPawn;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UDynamicMeshComponent;
class UPrimitiveComponent;

/** The two Enforcer ships (Look reference: art/reference/enforcer): the small red-and-white saucer and the big hazard-stripe cruiser. */
UENUM(BlueprintType)
enum class EEnforcerKind : uint8
{
	Patrol,
	Cruiser,
};

/**
 * One Enforcer bolt (greybox): a glowing orb fired backwards at where the ship will be if it keeps flying straight down the tunnel. It has travel time, so a ship that
 * leaves the line in time is not hit. It hits once and is gone; it is removed once it has flown past the ship.
 */
UCLASS()
class TEST_API AEnforcerBolt : public AActor
{
	GENERATED_BODY()

public:
	AEnforcerBolt();
	virtual void Tick(float DeltaSeconds) override;
	void Launch(ACrustBucketPawn* InTarget, const FVector& Velocity, float InDamage);

private:
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Core;
	TWeakObjectPtr<ACrustBucketPawn> Target;
	FVector Vel = FVector::ZeroVector;
	float Damage = 0.f;
	float Age = 0.f;
};

/**
 * An Enforcer (T-056, reworked in T-076). A traffic object of type Enforcer, but it rides the tunnel instead of a lane. It arrives from AHEAD of the ship, matches its speed
 * and holds station 60 to 90 m in front (staggered across the tube), facing back at the ship. From 2 stars it shoots bolts backwards. It can be shot down (a Patrol saucer
 * takes 6 hits, a Cruiser 12) and locked on; it never rams. A Cruiser also charges the telegraphed tractor beam once it is on station (the EnforcerComponent drives the timers).
 * A Warp breaks the station: the Enforcers fall behind, then catch up and re-take it. Round 7: it can start parked (a stakeout alcove or a roadblock) and is released later.
 */
UCLASS()
class TEST_API AEnforcerShip : public ATrafficObject
{
	GENERATED_BODY()

public:
	AEnforcerShip();
	virtual void Tick(float DeltaSeconds) override;

	/** Places the Enforcer at DistanceCm along the tunnel. Slot picks its station (how far ahead, where across the tube). */
	void InitChaser(UEnforcerComponent* InOwner, ATunnelTrack* InTrack, ACrustBucketPawn* InPawn, EEnforcerKind InKind, float InDistCm, int32 InSlot);

	EEnforcerKind GetKind() const { return Kind; }
	/** Saucer 25, Cruiser 60. */
	virtual int32 GetScrapValue() const override { return Kind == EEnforcerKind::Patrol ? 25 : 60; }
	int32 GetSlot() const { return Slot; }
	/** True unless it is leaving. */
	bool IsChasing() const { return !bLeaving; }
	bool IsLeaving() const { return bLeaving; }
	bool IsLeaveDone() const { return bLeaving && LeaveLeft <= 0.f; }
	/** The wave is over: it flies off ahead and goes. */
	void BeginLeaving();

	// ---- Entry styles (round 7): parked in an alcove or at a roadblock, released later ----
	/** Starts at that distance and offset from the centre line (Right, Up) and flies to its station from there. */
	void StartAt(float DistCm, float Right, float Up);
	/** Parks stationary along the tunnel at that distance and offset. TellSec > 0: lights on and released after that long (a stakeout); 0: stays until Release() (a roadblock). */
	void ParkAt(float DistCm, float Right, float Up, float TellSec, bool bInRoadblock);
	/** Leaves the park and takes its station. */
	void Release();
	bool IsParked() const { return bParked; }
	/** The stakeout tell: true while parked in a stakeout. */
	bool IsLightsOn() const { return bParked && bTellLights; }
	bool IsRoadblock() const { return bRoadblock; }
	/** A Cruiser may keep a running charge: on station, or part of a roadblock that was not broken by a Warp. */
	bool CanHoldCharge() const { return IsOnStation() || (bRoadblock && !bBroken && !bLeaving && !bDestroyed); }
	/** Destroys it at once through the normal path (scrap drops, pop). A perfect parry. */
	void DestroyNow();

	// ---- Station ----
	/** Signed distance along the tunnel from the ship to this Enforcer; positive = ahead. */
	float GetAheadCm() const;
	/** Holding station: within the tolerance of its target distance and not broken by a Warp. */
	bool IsOnStation() const;
	/** TEST HOOK: pins the station to AheadCm in front and that offset from the centre line (tunnel Right and Up). The ship snaps there and holds it like a default station. */
	void SetStationOverride(float AheadCm, float RightCm, float UpCm);
	void ClearStationOverride();
	/** How far ahead the station of that slot is (cm). Slots are spread over the band so no two sit side by side. */
	static float StationAheadFor(int32 InSlot, float MinCm, float MaxCm);

	// ---- Tractor beam (Cruiser only; the EnforcerComponent drives these) ----
	bool IsBeamCharging() const { return bCharging; }
	float GetBeamChargeRemainingSec() const { return bCharging ? FMath::Max(0.f, ChargeLeft) : 0.f; }
	float GetBeamChargeFraction() const { return bCharging && ChargeTotal > 0.f ? FMath::Clamp(1.f - ChargeLeft / ChargeTotal, 0.f, 1.f) : 0.f; }
	float GetBeamCooldownRemainingSec() const { return FMath::Max(0.f, CooldownLeft); }
	bool IsTractorBeamOn() const { return bBeamOn; }
	/** Width of the tractor beam (cm): about the ship's width, so the camera is not inside it (T-061). */
	UPROPERTY(EditAnywhere, Category = "Beam") float BeamWidthCm = 320.f;
	/** World position the tractor beam starts from: the dish on the Cruiser's nose (T-117: (0, 10.9, 0) m in the mesh's own units, scaled and turned with the ship). A Patrol has no dish: the actor location. */
	FVector GetBeamOriginWorld() const;
	void BeginBeamCharge(float Seconds);
	void CancelBeamCharge();
	void BeginCooldown(float Seconds);
	void TickBeamTimers(float DeltaSeconds);
	void SetTractorBeam(bool bOn);

	static constexpr float PatrolRadiusCm = 450.f;
	static constexpr float CruiserRadiusCm = 950.f;

private:
	void BuildEnforcerLook();
	void TickLook(float DeltaSeconds);
	void Place(float InDistCm, float X, float Y);
	void TickMotion(float DeltaSeconds);
	void Fire();
	/** The station this ship aims for: distance ahead and the offset from the centre line. */
	void GetStation(float& OutAhead, float& OutRight, float& OutUp) const;
	/** Turns a flashing light slot on (its colour glows) or off (dark). */
	static void SetLight(UMaterialInstanceDynamic* Light, const FLinearColor& Colour, bool bOn);

	TWeakObjectPtr<UEnforcerComponent> Owner;
	TWeakObjectPtr<ATunnelTrack> TrackPtr;
	TWeakObjectPtr<ACrustBucketPawn> PawnPtr;
	EEnforcerKind Kind = EEnforcerKind::Patrol;
	int32 Slot = 0;
	float Dist = 0.f;
	float LatX = 0.f;
	float LatY = 0.f;
	bool bLeaving = false;
	float LeaveLeft = 3.f;
	float ShotLeft = 1.5f;

	// Parked (stakeout alcove, roadblock).
	bool bParked = false;
	bool bTellLights = false;
	bool bRoadblock = false;
	float ParkTellLeft = 0.f;
	float ParkRight = 0.f;
	float ParkUp = 0.f;

	// Station keeping.
	bool bOverride = false;
	float OverrideAhead = 0.f;
	float OverrideRight = 0.f;
	float OverrideUp = 0.f;
	/** A Warp broke the station: it is catching up. */
	bool bBroken = false;
	/** Seconds still left to re-take the station, counted from the end of the jump. */
	float RetakeLeft = 0.f;
	/** The ship's speed before the Warp: the Enforcer keeps flying at it during the jump. */
	float HeldSpeed = 0.f;

	// Beam.
	bool bCharging = false;
	float ChargeLeft = 0.f;
	float ChargeTotal = 0.f;
	float CooldownLeft = 0.f;
	bool bBeamOn = false;
	bool bWasDestroyed = false;

	/** The imported ship (SM_Enforcer_Patrol / SM_Enforcer_Cruiser). Its flashing red and blue light slots and the Cruiser's dish glow slot have their own dynamic instances. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LightA;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LightB;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DishGlow;
	/** The fired beam (the engine cylinder, shown only while the beam is on). */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> BeamMesh;
	/** The thin aiming line while the beam charges: a 100 x 100 unit prism built in code (a dynamic mesh, so the vehicle shows no engine shape while it only charges). */
	UPROPERTY(Transient) TObjectPtr<UDynamicMeshComponent> AimLine;
};
