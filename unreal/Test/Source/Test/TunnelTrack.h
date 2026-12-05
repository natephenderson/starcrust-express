#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DeliveryRules.h"
#include "TrafficTypes.h"
#include "RunTypes.h"
#include "RunScoring.h"
#include "TunnelRegistry.h"
#include "TunnelTrack.generated.h"

class UDeliveryOrder;
class UDynamicMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class ATunnelTrack;
class ATunnelDropRing;
class ATrafficObject;
class ABoostGate;

/** One key of the radius profile: the tube radius at a distance along the centre line (linear between keys, clamped outside). */
USTRUCT(BlueprintType)
struct TEST_API FTunnelRadiusKey
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) float DistanceCm = 0.f;
	UPROPERTY(EditAnywhere) float RadiusCm = 6000.f;
};

/** A point on the centre line with an orthonormal frame. Right is Cross(Up, Forward). */
struct FTunnelFrame
{
	FVector Center = FVector::ZeroVector;
	FVector Forward = FVector::ForwardVector;
	FVector Up = FVector::UpVector;
	FVector Right = FVector::RightVector;
};

/** Result of ATunnelTrack::ResolveWall. */
struct FTunnelWallContact
{
	bool bHit = false;
	FVector Location = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	float ImpactSpeed = 0.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelWallHit, float /*ImpactSpeedCmPerSec*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelDelivered, float /*SecondsRemaining*/);

/**
 * The drop ring at the end of a warp tunnel (placeholder blockout, 40 m across). A ship that flies through the disc (either way) inside RadiusCm
 * while the track has a running order completes that order. Like the Pepperoni Ring it watches every ship by position, so it works in any world.
 */
UCLASS()
class TEST_API ATunnelDropRing : public AActor
{
	GENERATED_BODY()

public:
	ATunnelDropRing();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, Category = "Ring") float RadiusCm = 2000.f;

	bool IsDelivered() const { return bDelivered; }
	void ResetDelivered() { bDelivered = false; LastPositions.Reset(); }
	void SetTrack(ATunnelTrack* InTrack);

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Blockout;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Segments;
	UPROPERTY() TObjectPtr<ATunnelTrack> Track;

	TMap<TWeakObjectPtr<AActor>, FVector> LastPositions;
	bool bDelivered = false;
};

/**
 * A warp tunnel (Design Doc: Tunnels). A tube of circular cross section around a smooth centre line (Catmull-Rom through the control points),
 * 100 to 150 m across, with a transparent greybox shell. It answers where a point is along and inside the tube, keeps ships inside it
 * (a wall hit scrapes along the wall and bounces a little), owns the delivery order for the run and the drop ring at the exit.
 *
 * The track builds itself from the saved ControlPoints and RadiusProfile in OnConstruction (and lazily on the first query), so a level that
 * is not played can be queried. The track ticks after the pawn each frame so no ship ends a frame outside the tube.
 */
UCLASS()
class TEST_API ATunnelTrack : public AActor
{
	GENERATED_BODY()

public:
	ATunnelTrack();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	/** T-149: a stencil 2, custom-depth-only copy of the shell on a separate actor, so vehicles behind the tunnel wall get no ink outline. */
	void SpawnShellOccluder();

	// ---- Building ----
	/** Uniform radius. WorldPoints are the control points of the centre line (at least two). Also spawns the drop ring in a game world. */
	void BuildFromPoints(const TArray<FVector>& WorldPoints, float RadiusCm);
	/** Radius along the length. */
	void BuildFromPoints(const TArray<FVector>& WorldPoints, const TArray<FTunnelRadiusKey>& Profile);
	/** Rebuilds the centre line, shell and ring placement from the saved ControlPoints and RadiusProfile. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Tunnel") void Rebuild();

	/** Saved centre line control points (world space). */
	UPROPERTY(EditAnywhere, Category = "Tunnel") TArray<FVector> ControlPoints;
	/** Saved radius profile. Empty means DefaultRadiusCm everywhere. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") TArray<FTunnelRadiusKey> RadiusProfile;
	/** 120 m across. Must stay within 5000..7500 (Design Doc: 100 to 150 m). */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float DefaultRadiusCm = 6000.f;
	/** Fraction of the into-wall speed that comes back inward after a wall hit. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float WallBounce = 0.3f;
	/** Safe stretch at the junction start (no traffic: later task). */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float SafeStartSeconds = 5.f;
	/** Timer = par + this. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float TimerGraceSec = 15.f;
	/** Cruise speed used for par, timer and the safe stretch. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float CruiseSpeedCmPerSec = 11000.f;
	/** Seconds between counted wall hits; a scrape that keeps touching is one hit. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float WallHitCooldown = 0.3f;
	/** Hull lost to a counted wall hit (Design Doc: Hull and fail states). */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float WallHullDamage = 5.f;
	/** Wall contacts slower than this into the wall are pushed back but not counted as a hit. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") float MinCountedImpactSpeed = 100.f;
	/** T-161 (city): when true the tube clamp acts only on a ship that is inside the tube volume (it entered between the two end planes, well inside the radius) and lets go the moment it leaves through an end. The Understreet in the open city sets it; the M3 tunnels keep the old always-clamp behaviour. */
	UPROPERTY(EditAnywhere, Category = "Tunnel") bool bClampOnlyInsideVolume = false;
	/** Opacity of the translucent shell (material parameter Opacity on M_TunnelShell), 0..1. Must stay readable in bends: at least 0.2. */
	UPROPERTY(EditAnywhere, Category = "Tunnel", meta = (ClampMin = "0.0", ClampMax = "1.0")) float ShellOpacity = 0.25f;
	// ---- Warp tunnel look (T-068, approved concept r2_*; sizes in tube radii R, colours linear). Visual only: no collision, no flight change. ----
	// T-119: the ribs, rails and deck are the imported kit meshes now. Their shapes (rib thickness and depth, rib sides, the outline colour, the strip widths) are baked into the meshes,
	// so those properties are kept only so saved maps and build scripts still load; the colours, glows, RailCount, RibSpacingR, MajorRibEvery and bShowDeck still drive the kit.
	/** One rib every this many R along the centre line. */
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") float RibSpacingR = 0.5f;
	/** Every Nth rib is a major rib. */
	UPROPERTY(EditAnywhere, Category = "Look|Ribs", meta = (ClampMin = "1")) int32 MajorRibEvery = 6;
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") float MinorRibThicknessR = 0.07f;
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") float MinorRibDepthR = 0.06f;
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") float MajorRibThicknessR = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") float MajorRibDepthR = 0.10f;
	/** Box segments around each ring. */
	UPROPERTY(EditAnywhere, Category = "Look|Ribs", meta = (ClampMin = "12", ClampMax = "96")) int32 RibSides = 40;
	/** Emissive multiplier (bloom feed). */
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") float RibGlow = 2.2f;
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") FLinearColor MinorRibColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0x4F, 0xA8));
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") FLinearColor MajorRibColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0x8A, 0x2A));
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") FLinearColor RibCoreColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xF0, 0xC8));
	UPROPERTY(EditAnywhere, Category = "Look|Ribs") FLinearColor RibOutlineColor = FLinearColor::FromSRGBColor(FColor(0x1A, 0x10, 0x20));
	/** Glass shell tint (opacity is ShellOpacity) and the longitudinal rails. */
	UPROPERTY(EditAnywhere, Category = "Look|Shell") FLinearColor ShellTint = FLinearColor::FromSRGBColor(FColor(0x8C, 0x78, 0xE6));
	/** Extra opacity added at grazing angles so the tube silhouette reads. */
	UPROPERTY(EditAnywhere, Category = "Look|Shell") float ShellFresnelBoost = 0.1f;
	/** Brightness of the shell tint (translucent unlit: tint * glow * opacity is added to the sky behind it). */
	UPROPERTY(EditAnywhere, Category = "Look|Shell") float ShellGlow = 0.35f;
	/** Brightness of the longitudinal rails (T-061: a map may dim them; they glare when the ship flies near the wall). */
	UPROPERTY(EditAnywhere, Category = "Look|Shell") float RailGlow = 1.1f;
	UPROPERTY(EditAnywhere, Category = "Look|Shell", meta = (ClampMin = "0")) int32 RailCount = 6;
	UPROPERTY(EditAnywhere, Category = "Look|Shell") float RailWidthR = 0.03f;
	/** Lane deck (visual only): sits DeckDropR below the centre, DeckWidthR wide, 4 lanes. */
	UPROPERTY(EditAnywhere, Category = "Look|Deck") bool bShowDeck = true;
	UPROPERTY(EditAnywhere, Category = "Look|Deck") float DeckDropR = 0.58f;
	UPROPERTY(EditAnywhere, Category = "Look|Deck") float DeckWidthR = 1.62f;
	UPROPERTY(EditAnywhere, Category = "Look|Deck") float DeckEdgeWidthR = 0.14f;
	UPROPERTY(EditAnywhere, Category = "Look|Deck") float DividerWidthR = 0.05f;
	UPROPERTY(EditAnywhere, Category = "Look|Deck") float DashLengthR = 0.75f;
	UPROPERTY(EditAnywhere, Category = "Look|Deck") FLinearColor DeckColor = FLinearColor::FromSRGBColor(FColor(0x3A, 0x1F, 0x5C));
	UPROPERTY(EditAnywhere, Category = "Look|Deck") FLinearColor DeckAltColor = FLinearColor::FromSRGBColor(FColor(0x4A, 0x28, 0x70));
	UPROPERTY(EditAnywhere, Category = "Look|Deck") FLinearColor DeckEdgeColor = FLinearColor::FromSRGBColor(FColor(0x27, 0xE6, 0xD6));
	UPROPERTY(EditAnywhere, Category = "Look|Deck") FLinearColor DeckDividerColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0x4F, 0xA8));
	/** Distance haze: blends toward HazeColor, up to HazeStrength at HazeDistanceR radii from the camera. */
	UPROPERTY(EditAnywhere, Category = "Look|Haze") FLinearColor HazeColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xBE, 0xDC));
	UPROPERTY(EditAnywhere, Category = "Look|Haze", meta = (ClampMin = "0", ClampMax = "1")) float HazeStrength = 0.55f;
	UPROPERTY(EditAnywhere, Category = "Look|Haze") float HazeDistanceR = 40.f;

	/** T-143: the kit is distance-culled per instance (cm from the camera; scaled by r.ViewDistanceScale). Ribs and dashes go first, rails, deck and major ribs last. */
	UPROPERTY(EditAnywhere, Category = "Look|Cull", meta = (ClampMin = "60000", ClampMax = "400000")) float KitCullCm = 200000.f;

	// ---- Rating and reviews (T-060, Design Doc: Rating and reviews) ----
	/** The reviewer of this run (read when StartRun / RestartRun begins it). */
	UPROPERTY(EditAnywhere, Category = "Rating") ECustomerType CustomerType = ECustomerType::None;
	/** M3: the customer of each LAUNCH is rolled from the roster of this tunnel (see FTunnelRegistry) instead of using CustomerType. False = CustomerType is the customer. */
	UPROPERTY(EditAnywhere, Category = "Rating") bool bPickCustomerFromRoster = false;
	/** Sets the fare: Easy 100, Medium 200, Hard 400. */
	UPROPERTY(EditAnywhere, Category = "Rating") ETunnelDifficulty Difficulty = ETunnelDifficulty::Easy;
	/** The scores needed for 2, 3, 4 and 5 stars (ascending). Per tunnel; see docs in work/T-060/handoff.md for how the defaults were chosen. */
	UPROPERTY(EditAnywhere, Category = "Rating") TArray<float> StarThresholds;
	/** The HUD low-time warning shows at or under this many seconds left. */
	UPROPERTY(EditAnywhere, Category = "Rating") float LowTimeWarnSec = 10.f;
	/** Score weights, quirk numbers and tag limits (read live). The defaults are the Design Doc; a tunnel may override them per map. */
	UPROPERTY(EditAnywhere, Category = "Rating") FRunScoreTuning ScoreTuning;

	/** The map starts the delivery order at BeginPlay with DefaultFare. */
	UPROPERTY(EditAnywhere, Category = "Delivery") bool bAutoStartRun = false;
	UPROPERTY(EditAnywhere, Category = "Delivery") int32 DefaultFare = 100;
	/** How far the four outer lanes sit from the centre line (cm). Every lane stays well inside the narrowest tube (50 m). */
	UPROPERTY(EditAnywhere, Category = "Traffic") float LaneOffsetCm = 2800.f;
	/** Authored traffic and obstacles (Design Doc: Level design rules). SpawnPlacements turns them into actors. */
	UPROPERTY(EditAnywhere, Category = "Traffic") TArray<FTunnelTrafficPlacement> TrafficPlacements;
	/** Authored patrol Enforcers (T-061): avoid-only traffic of type Enforcer, placed like TrafficPlacements (the Type field is ignored). Kept apart so
	 *  TrafficPlacements stays the destructible clutter and the rule-tested obstacles. Spawned by SpawnPlacements but not counted in its return value. */
	UPROPERTY(EditAnywhere, Category = "Traffic") TArray<FTunnelTrafficPlacement> PatrolPlacements;
	/** Authored boost gates. */
	UPROPERTY(EditAnywhere, Category = "Traffic") TArray<FTunnelGatePlacement> GatePlacements;
	/** The exit ring (spawned by BuildFromPoints or BeginPlay when missing; the map saves one). */
	UPROPERTY(EditAnywhere, Category = "Delivery") TObjectPtr<ATunnelDropRing> DropRing;

	// ---- Queries ----
	/** Arc length of the centre line (cm). */
	UFUNCTION(BlueprintCallable, Category = "Tunnel") float GetLengthCm() const;
	/** Distance along the centre line of the point nearest to Location, clamped to 0..Length. */
	UFUNCTION(BlueprintCallable, Category = "Tunnel") float GetClosestDistanceAlongTunnel(const FVector& Location) const;
	/** Frame at a distance along the tunnel (clamped). Up is parallel transported, so it stays world up on flat tunnels. */
	FTunnelFrame GetTunnelFrameAt(float DistanceCm) const;
	/** The frame at a distance as vectors (editor scripts: T-121 places the sign kit with it). */
	UFUNCTION(BlueprintCallable, Category = "Tunnel") void GetFrameVectorsAt(float DistanceCm, FVector& Center, FVector& Forward, FVector& Right, FVector& Up) const;
	UFUNCTION(BlueprintCallable, Category = "Tunnel") float GetRadiusAt(float DistanceCm) const;
	/** Radial distance from the centre line is less than the radius minus the margin. The tube continues straight past both ends. */
	bool IsInside(const FVector& Location, float MarginCm = 0.f) const;
	/** Pulls Location radially toward the centre line until it is MarginCm inside the wall (unchanged when already inside). Continuous in Location. */
	FVector ClampInside(const FVector& Location, float MarginCm) const;
	/** T-161: updates the "inside the volume" latch of one ship and returns whether the tube may act on it (always true unless bClampOnlyInsideVolume). T-169: the chase camera uses it too, so the open city's camera is not dragged to a far-away tube. */
	bool ShipIsInTubeVolume(const ACrustBucketPawn* Pawn);
	/** Location at the first frame, facing down the tunnel. */
	UFUNCTION(BlueprintCallable, Category = "Tunnel") FTransform GetStartTransform() const;
	float GetSafeStartLengthCm() const { return SafeStartSeconds * CruiseSpeedCmPerSec; }
	UFUNCTION(BlueprintCallable, Category = "Tunnel") float GetParSeconds() const;
	UFUNCTION(BlueprintCallable, Category = "Tunnel") float GetTimerSeconds() const;

	/**
	 * Pure wall response. Touching means radial distance + ShipRadius > radius. A touching ship is pushed back inside; the velocity along the wall
	 * is kept, the into-wall part is replaced by WallBounce times itself pointing inward. ImpactSpeed is the into-wall speed before (0 if already moving inward).
	 */
	FTunnelWallContact ResolveWall(const FVector& Location, const FVector& Velocity, float ShipRadiusCm) const;

	// ---- Lanes, traffic and gates ----
	/** (Right, Up) offset of the lane in the tunnel frame. Centre is (0,0). */
	FVector2D GetLaneOffsetCm(ETunnelLane Lane, float DistanceCm) const;
	/** Frame.Center + Right * x + Up * y. */
	UFUNCTION(BlueprintCallable, Category = "Tunnel") FVector GetLanePosition(ETunnelLane Lane, float DistanceCm) const;
	/** Clears what it spawned before, then spawns a traffic object per traffic placement (none inside the safe start) and a gate per gate
	 *  placement. Returns the number of traffic actors. Never duplicates. Also runs from BeginPlay when nothing is spawned yet. */
	UFUNCTION(CallInEditor, Category = "Traffic") int32 SpawnPlacements();
	UFUNCTION(CallInEditor, Category = "Traffic") void ClearSpawnedPlacements();
	/** T-143: the streaming window. Traffic and patrol Enforcers spawn when their placement comes within TrafficSpawnAheadCm of the ship and despawn once the ship is TrafficDespawnBehindCm past them. */
	UPROPERTY(EditAnywhere, Category = "Traffic") float TrafficSpawnAheadCm = 100000.f;
	UPROPERTY(EditAnywhere, Category = "Traffic") float TrafficDespawnBehindCm = 10000.f;
	/** Clears traffic and gates, spawns every gate, forgets the used placements, turns the stream on and spawns the first window. Returns the traffic actors spawned. */
	int32 StartTrafficStream(float PlayerDistanceCm = 0.f);
	/** Spawns the never-used placements inside the window around the player and destroys traffic that fell behind it. Returns the number spawned. */
	int32 UpdateTrafficWindow(float PlayerDistanceCm);
	bool IsTrafficStreamOn() const { return bTrafficStream; }
	const TArray<ATrafficObject*>& GetSpawnedTraffic() const { return SpawnedTraffic; }
	const TArray<ABoostGate*>& GetSpawnedGates() const { return SpawnedGates; }

	// ---- Run state ----
	int32 GetWallHitCount() const { return WallHitCount; }
	FOnTunnelWallHit OnWallHit;
	ATunnelDropRing* GetDropRing() const { return DropRing; }
	/** The order card's pick for the NEXT launch: with bPickCustomerFromRoster and a roster, a random roster type (remembered as the pending pick); otherwise CustomerType. */
	ECustomerType RollCustomer();
	/** The pending pick when there is one, else CustomerType. */
	ECustomerType GetOrderCustomer() const;
	/** The customer of the run in progress or the last run. */
	ECustomerType GetRunCustomer() const { return RunCustomer; }
	/** What the order card shows before launch. */
	FOrderCardInfo GetOrderCard() const;
	/** Starts the delivery order with the tunnel's timer (par + grace, plus the Hermit's extra seconds). */
	UDeliveryOrder* StartRun(int32 Fare);
	/** As above with the fare of the tunnel's Difficulty. */
	UDeliveryOrder* StartRun();
	UDeliveryOrder* GetActiveOrder() const { return ActiveOrder; }
	/** A run was started and has not ended (no delivery, no fail yet). */
	bool IsRunOn() const;
	FOnTunnelDelivered OnDelivered;
	const FDeliveryPayout& GetLastPayout() const { return LastPayout; }
	/** Called by the drop ring when a ship flew through it. Completes the running order once. */
	void NotifyRingCrossed();

	// ---- Fail states and retry (T-052) ----
	/** Ends the run as failed, once: the first reason wins. Ignored for None, when the run already ended, and when no run was started. */
	void FailRun(ERunFailReason Reason);
	const FTunnelRunOutcome& GetRunOutcome() const { return RunOutcome; }
	bool IsRunFailed() const { return RunOutcome.bFailed; }
	/** Fires exactly once per failed run, with the final outcome. */
	FOnTunnelRunFailed OnRunFailed;
	/** Instant retry, synchronous: ships back to the start with full hull and meter, a fresh order with the full timer, traffic and gates respawned. */
	void RestartRun();
	/**
	 * The pause menu's Quit: the run ends with no review, no pay, no scrap, no save and no outcome (GetRunOutcome().bFinished stays false). IsRunOn() turns false.
	 * Ignored when no run is on. A later StartRun / RestartRun clears the flag.
	 */
	void AbandonRun();
	bool IsRunAbandoned() const { return bRunAbandoned; }
	/**
	 * The pause menu (T-106): while paused the order timer does not advance (and the game world is paused when it is a real game world).
	 * StartRun / RestartRun / AbandonRun clear it. Does nothing unless a run is on (pausing off always works).
	 */
	void SetRunPaused(bool bPaused);
	bool IsRunPaused() const { return bRunPaused; }
	/** After a delivery (Enter / A on the review card): for now the same as RestartRun. Does nothing before the run ended or after a fail. */
	void ContinueRun();

private:
	struct FSample
	{
		float Dist = 0.f;
		FVector Pos = FVector::ZeroVector;
		FVector Fwd = FVector::ForwardVector;
		FVector Up = FVector::UpVector;
	};
	struct FNearest
	{
		float Dist = 0.f;
		/** Closest point on the (end-extended) centre line and the vector from it to the query point. */
		FVector Closest = FVector::ZeroVector;
		FVector Radial = FVector::ZeroVector;
		/** True when the point lies beyond the first or the last centre-line sample (in the straight extension past an end), so it is not inside the tube's span. */
		bool bBeyondEnds = false;
	};

	void EnsureSampled() const;
	void Resample() const;
	bool FindNearest(const FVector& Location, FNearest& Out) const;
	void RebuildMeshes();
	void EnsureDropRing();
	void PlaceDropRing();
	void UpdateRunWalls(float DeltaSeconds);
	/** Fills RunOutcome for a delivery or a fail: run totals, score, stars, pay, comment and tags; then adds the review and the Cheddar once. */
	void FinishRun(bool bDelivered, ERunFailReason Reason);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UDynamicMeshComponent> Shell;
	/** T-119: the tunnel kit (/Game/Art/M3, built at R = 60 m and scaled by R / 6000): instanced ribs (minor and major), the longitudinal rails, the deck and its lane dashes. Never custom depth: the environment gets no outline. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> RibsMinor;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> RibsMajor;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Rails;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> DeckPieces;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> LaneDashes;
	/** Ships latched inside the tube volume (bClampOnlyInsideVolume). */
	TSet<TWeakObjectPtr<const ACrustBucketPawn>> ShipsInVolume;
	UPROPERTY(Transient) TObjectPtr<UDeliveryOrder> ActiveOrder;

	UPROPERTY(Transient) TArray<ATrafficObject*> SpawnedTraffic;
	UPROPERTY(Transient) TArray<ABoostGate*> SpawnedGates;
	/** T-143: placements spawned in this stream (indices into TrafficPlacements, then PatrolPlacements offset by the traffic count). */
	TSet<int32> UsedPlacements;
	bool bTrafficStream = false;

	mutable TArray<FSample> Samples;
	mutable bool bSampled = false;

	FDeliveryPayout LastPayout;
	int32 WallHitCount = 0;
	float WallCooldownLeft = 0.f;
	FTunnelRunOutcome RunOutcome;
	bool bRunAbandoned = false;
	bool bRunPaused = false;
	/** The last whole second of the order timer that played its tick (the last 10 s). */
	int32 LastTimerTickSec = INT32_MAX;
	int32 RunFare = 0;
	ECustomerType RunCustomer = ECustomerType::None;
	/** The roll the order card made for the next launch (consumed by StartRun). */
	ECustomerType PendingCustomer = ECustomerType::None;
	bool bHasPendingCustomer = false;
	/** Set by RestartRun so its StartRun keeps the run's customer (Retry does not re-roll). */
	bool bKeepRunCustomer = false;
};
