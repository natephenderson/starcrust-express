#pragma once

#include "CoreMinimal.h"
#include "RunEnums.h"
#include "ProfileTypes.generated.h"

/** The three M3 tunnels (Design Doc: Progression). A tunnel's Difficulty picks its fare and its save record (FMetaRules::TunnelFor). */
UENUM(BlueprintType)
enum class ETunnelId : uint8
{
	CheddarReachRun,
	SauceNebulaBypass,
	PepperoniRingsLoop
};

/** The 7 Garage upgrades (Design Doc: Garage upgrades (M3)). */
UENUM(BlueprintType)
enum class EUpgradeId : uint8
{
	Engine,
	BoostTank,
	Steering,
	Brakes,
	HullPlating,
	LaserCoil,
	ScrapMagnet
};

UENUM(BlueprintType)
enum class ECosmeticGroup : uint8
{
	Paint,
	Decal,
	Trail,
	Topper,
	LaserColour
};

UENUM(BlueprintType)
enum class EGarageResult : uint8
{
	Ok,
	NotEnoughCheddar,
	MaxLevel,
	AlreadyOwned,
	NotOwned,
	UnknownItem
};

UENUM(BlueprintType)
enum class ELoadResult : uint8
{
	Ok,
	NoSave,
	Corrupt,
	NewerVersion
};

namespace MetaCounts
{
	constexpr int32 NumTunnels = 3;
	constexpr int32 NumUpgrades = 7;
	constexpr int32 NumGroups = 5;
}

/** One review in the history (Design Doc: Save game (M3)). */
USTRUCT(BlueprintType)
struct TEST_API FReviewRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) ETunnelId Tunnel = ETunnelId::CheddarReachRun;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) ECustomerType Customer = ECustomerType::None;
	/** 1 to 5 (a fail is 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Stars = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float TimeLeftSec = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float PizzaCondition = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FName> CommentIds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FName> TagIds;
	/** One of the 5 starting 3-star reviews: counts in the rating window, never as best or worst. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bPlaceholder = false;
};

USTRUCT(BlueprintType)
struct TEST_API FTunnelRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bUnlocked = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 BestStars = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float BestScore = 0.f;
	/** The fastest delivered run, in seconds; 0 = none yet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float BestTimeSec = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Deliveries = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Fails = 0;
};

/** T-143: the Graphics presets of the Options screen (the engine already has EGraphicsPreset). */
UENUM(BlueprintType)
enum class EGfxPreset : uint8
{
	Low,
	Medium,
	High,
	Ultra
};

USTRUCT(BlueprintType)
struct TEST_API FStarcrustSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float MusicVolume = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float EffectsVolume = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bInvertY = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bReticleNudge = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bBulletTime = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bReduceShake = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bReduceBlur = false;
	/** T-143: Graphics quality preset (High is the shipped look). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) EGfxPreset GraphicsPreset = EGfxPreset::High;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bVSync = false;
	/** Frame rate cap in fps; 0 = no cap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 FrameCapFps = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bShowPerfOverlay = false;
};

USTRUCT(BlueprintType)
struct TEST_API FCosmeticDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) ECosmeticGroup Group = ECosmeticGroup::Paint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Price = 0;
};

/** What a finished run did to the profile. */
USTRUCT(BlueprintType)
struct TEST_API FRunApplyResult
{
	GENERATED_BODY()

	/** A delivery whose stars or time beat the saved best (the first delivery of a tunnel counts). */
	UPROPERTY(BlueprintReadWrite) bool bNewBest = false;
	UPROPERTY(BlueprintReadWrite) TArray<ETunnelId> NewlyUnlocked;
};
