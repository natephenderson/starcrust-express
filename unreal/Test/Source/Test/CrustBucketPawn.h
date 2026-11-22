#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "ShipFlightModel.h"
#include "CrustBucketPawn.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UWarpDriveComponent;
class UPowerUpInventoryComponent;

DECLARE_MULTICAST_DELEGATE(FOnUsePowerUpRequested);

/** The Crust Bucket: arcade flight pawn with chase camera. Always flies forward; steer, roll, boost, airbrake. */
UCLASS()
class TEST_API ACrustBucketPawn : public APawn
{
	GENERATED_BODY()

public:
	ACrustBucketPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	const FShipFlightModel& GetFlightModel() const { return Flight; }
	EBoostState GetBoostState() const { return Flight.GetBoostState(); }
	/** Boost meter, 0..1. */
	float GetBoostFraction() const { return Flight.GetBoostMeter(); }

	// ---- Test-facing API (no input system needed) ----
	/** Use the held power-up (the Warp Drive). Returns true if it fired. Also broadcasts OnUsePowerUpRequested. */
	bool UsePowerUp();
	UWarpDriveComponent* GetWarpDrive() const { return WarpDrive; }
	UPowerUpInventoryComponent* GetInventory() const { return Inventory; }
	/** Replaces the steering/boost input the pawn flies with (what the input bindings otherwise set). */
	void SetDebugInput(const FShipInput& In) { Input = In; }
	bool IsWarping() const;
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

	// ---- Console commands (used by the screenshot scripts and for playtesting) ----
	/** Adds one Warp Drive charge. */
	UFUNCTION(Exec) void CbGiveWarp();
	/** Uses the held power-up. */
	UFUNCTION(Exec) void CbWarp();
	/** Advances the active order's timer by Seconds without moving. */
	UFUNCTION(Exec) void CbSkipTime(float Seconds);
	/** Teleports onto the drop zone (completes the order). */
	UFUNCTION(Exec) void CbToDropZone();
	/** Teleports to just in front of the assigned shop hatch, flying at it (playtest and screenshots). */
	UFUNCTION(Exec) void CbToShop();
	/** Teleports into the current order's customer zone (delivers if the order is picked up). */
	UFUNCTION(Exec) void CbToCustomer();
	/** Teleports to a world position (metres), keeping heading. Screenshot helper. */
	UFUNCTION(Exec) void CbTeleport(float XMeters, float YMeters, float ZMeters);

	/** Fired when the Use Power-up button is pressed (T-011 hooks in here). */
	FOnUsePowerUpRequested OnUsePowerUpRequested;

	/** Tunables, copied into the flight model at BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Flight") float CruiseSpeed = 3000.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float BoostSpeed = 5500.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float AirbrakeSpeed = 1500.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float Accel = 4000.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float MaxPitchDeg = 70.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float AutoLevelRate = 65.f;
	/** Degrees per second that Level Out returns pitch and roll to flat. */
	UPROPERTY(EditAnywhere, Category = "Flight") float LevelOutRate = 120.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float TurnRate = 90.f;
	UPROPERTY(EditAnywhere, Category = "Flight") float BoostDrainPerSec = 0.25f;
	UPROPERTY(EditAnywhere, Category = "Flight") float BoostRefillPerSec = 0.10f;
	/** Extra Crispy and Pepperoni Ring tunables (Design Doc), copied into the flight model at BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispySpeedFraction = 0.95f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispyHoldSec = 2.5f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispyEaseSec = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float ExtraCrispyMaxHoldSec = 6.f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float RingMeterBonus = 0.10f;
	UPROPERTY(EditAnywhere, Category = "Extra Crispy") float RingHoldExtendSec = 2.5f;
	/** Seconds between hazard hits counted, so scraping a wall is one hit, not 60. */
	UPROPERTY(EditAnywhere, Category = "Flight") float HazardCooldown = 0.3f;
	/** Camera swings out sideways by this much (cm) at full steer. */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraSwingOut = 150.f;
	/** Distance behind the ship (cm). Applied to the spring arm in the constructor and BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraArmLength = 1100.f;
	/** Camera pitch in degrees (negative looks down, so the view sits slightly ahead of the ship). */
	UPROPERTY(EditAnywhere, Category = "Camera") float CameraLookAheadPitch = -6.f;
	/** Multiplier on mouse delta for steering. */
	UPROPERTY(EditAnywhere, Category = "Input") float MouseSteerScale = 0.15f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Collision;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SaucerMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> DomeMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> TopperMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> PilotMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> SpringArm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UWarpDriveComponent> WarpDrive;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPowerUpInventoryComponent> Inventory;
	/** Placeholder warp trail: a long stretched mesh behind the ship, visible only while warping. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> WarpTrail;
	/** Placeholder Extra Crispy flame trail: a long stretched mesh behind the ship, shown during the hold and shrinking through the ease. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CrispyTrail;
	/** FOV added at the middle of a warp (FOV pop). */
	UPROPERTY(EditAnywhere, Category = "Warp") float WarpFOVPop = 25.f;

protected:
	virtual void BeginPlay() override;

private:
	void BuildInputAssets();
	void OnSteer(const FInputActionValue& Value);
	void OnRoll(const FInputActionValue& Value);

	FShipFlightModel Flight;
	FShipInput Input;
	float HazardCooldownLeft = 0.f;
	float SecondsSinceRingHit = 1.0e6f;
	bool bLastRingExtended = false;

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SteerAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> RollAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> BoostAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> AirbrakeAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> UsePowerUpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LevelOutAction;
};
