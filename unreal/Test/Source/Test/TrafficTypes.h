#pragma once

#include "CoreMinimal.h"
#include "TrafficTypes.generated.h"

class ATrafficObject;
class ACrustBucketPawn;

/** The kinds of traffic and obstacles (Design Doc: Traffic and obstacles). */
UENUM(BlueprintType)
enum class ETrafficType : uint8
{
	SmallDebris,
	Civilian,
	MediumAsteroid,
	Cargo,
	LargeAsteroid,
	StarCruiser,
	Enforcer,
};

/** What the laser does to it. Avoid: red stripes, the laser does nothing. */
UENUM(BlueprintType)
enum class ETrafficLaserRule : uint8
{
	Free,
	RaisesHeat,
	Avoid,
};

/** The five lanes of a tunnel: the centre line and four around it (right/left/up/down in the tunnel frame). */
UENUM(BlueprintType)
enum class ETunnelLane : uint8
{
	Centre,
	Left,
	Right,
	Top,
	Bottom,
};

/** The Design Doc table for one type. RadiusCm is the collision sphere (and the greybox size). */
USTRUCT(BlueprintType)
struct TEST_API FTrafficSpec
{
	GENERATED_BODY()

	/** Laser hits to destroy. 0 = cannot be destroyed. */
	UPROPERTY(BlueprintReadOnly) int32 Toughness = 1;
	UPROPERTY(BlueprintReadOnly) float HullDamage = 10.f;
	UPROPERTY(BlueprintReadOnly) ETrafficLaserRule LaserRule = ETrafficLaserRule::Free;
	/** Red-and-white striped: the player must steer around it. */
	UPROPERTY(BlueprintReadOnly) bool bAvoidOnly = false;
	/** Civilian and cargo ships (still raise heat when rammed or shot until the heat removal). */
	UPROPERTY(BlueprintReadOnly) bool bCivilian = false;
	UPROPERTY(BlueprintReadOnly) float RadiusCm = 200.f;
	/** Fraction of cruise speed a collision drops the ship to (T-074): 0.5, debris 0.75. */
	UPROPERTY(BlueprintReadOnly) float CollisionSpeedFraction = 0.5f;
	/** Boost meter a laser kill gives, as a fraction of the full meter (T-074). 0 = none. */
	UPROPERTY(BlueprintReadOnly) float KillBoostRefill = 0.f;
	/** Scrap a destruction drops (round 7). 0 = nothing (indestructible types). */
	UPROPERTY(BlueprintReadOnly) int32 ScrapValue = 0;

	bool IsIndestructible() const { return Toughness <= 0; }
	static FTrafficSpec For(ETrafficType Type);
};

/** Broadcast once per overlap episode when a ship touches a traffic object. */
struct FTrafficCollisionEvent
{
	ETrafficType Type = ETrafficType::SmallDebris;
	float HullDamage = 0.f;
	bool bCivilianHit = false;
	ATrafficObject* Object = nullptr;
	ACrustBucketPawn* Pawn = nullptr;
};

/** One authored traffic object on a tunnel. */
USTRUCT(BlueprintType)
struct TEST_API FTunnelTrafficPlacement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) ETrafficType Type = ETrafficType::SmallDebris;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DistanceCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ETunnelLane Lane = ETunnelLane::Centre;
	/** Signed along the tunnel: > 0 the player's way, < 0 oncoming, 0 static. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedCmPerSec = 0.f;
	/** Drift across the lane, (Right, Up) in the tunnel frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftAmplitudeCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriftPeriodSec = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D DriftDir = FVector2D(1.0, 0.0);
};

/** One authored boost gate on a tunnel. */
USTRUCT(BlueprintType)
struct TEST_API FTunnelGatePlacement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DistanceCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ETunnelLane Lane = ETunnelLane::Centre;
	/** Extra (Right, Up) offset: an off-the-line gate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D OffsetCm = FVector2D::ZeroVector;
};
