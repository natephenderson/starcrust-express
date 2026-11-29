#pragma once

#include "CoreMinimal.h"
#include "ProfileTypes.h"

/** Every number of the M3 meta rules (Design Doc: Garage upgrades, Starter cosmetics, Progression). All TUNE. Defaults are the doc. */
struct TEST_API FMetaTuning
{
	/** Price of buying level 1..5 of any upgrade. */
	int32 UpgradePrices[5] = { 150, 300, 600, 1200, 2400 };
	/** Total best stars needed per tunnel. */
	int32 UnlockStars[MetaCounts::NumTunnels] = { 0, 2, 6 };
	/** Total Cheddar earned for rank 1..4. */
	int32 RankThresholds[4] = { 300, 1000, 2500, 6000 };

	// Upgrade table: value at level L = Base + Step x L. Level 0 is the pawn's own BeginPlay value (see ACrustBucketPawn::ApplyUpgradeLevels).
	float EngineTopSpeedBase = 11000.f, EngineTopSpeedStep = 440.f;
	/** BoostSpeed is this x the TopSpeed of the level. */
	float BoostSpeedPerTopSpeed = 1.5f;
	float BoostDrainBase = 0.125f, BoostDrainStep = -0.0075f;
	float BoostRefillBase = 0.05f, BoostRefillStep = 0.005f;
	float TurnRateBase = 63.f, TurnRateStep = 3.f;
	float VelocityLagBase = 0.30f, VelocityLagStep = -0.02f;
	float BrakeDecelBase = 8000.f, BrakeDecelStep = 800.f;
	float MaxHullBase = 100.f, MaxHullStep = 10.f;
	float LaserFullSecondsBase = 4.f, LaserFullSecondsStep = 0.4f;
	float LaserCoolBase = 0.25f, LaserCoolStep = 0.03f;
	float ScrapMagnetRadiusBase = 2500.f, ScrapMagnetRadiusStep = 500.f;
	float ScrapMissBehindBase = 3000.f, ScrapMissBehindStep = 300.f;

	/** Big Spender: tip multiplier at 5 stars, and the stars under which the tip is 0. */
	float BigSpenderTipMultiplier = 2.f;
	int32 BigSpenderNoTipBelowStars = 4;
	/** Rating multiplier = RatingMultMin + RatingMultPerStar x (clamped rating - 1). */
	float RatingMultMin = 0.6f;
	float RatingMultPerStar = 0.2f;
};

/** Pure rules of the meta game: prices, catalogue, unlocks, ranks (no world, no disk). */
struct TEST_API FMetaRules
{
	static constexpr int32 MaxUpgradeLevel = 5;
	static constexpr int32 RatingWindow = 20;
	static constexpr int32 RatingStartPlaceholders = 5;
	static constexpr int32 MaxStoredReviews = 100;

	static FMetaTuning& GetTuning();

	/** Price of buying level 1..5; any other level 0. */
	static int32 UpgradePrice(int32 TargetLevel);
	/** The 12 priced items in the doc's table order. The five free defaults are not in it. */
	static const TArray<FCosmeticDef>& GetCosmeticCatalogue();
	/** Catalogue items and the five defaults (price 0). False for unknown ids. */
	static bool FindCosmetic(FName Id, FCosmeticDef& Out);
	static FName GetDefaultCosmetic(ECosmeticGroup Group);
	static int32 UnlockStarsNeeded(ETunnelId Tunnel);
	static ETunnelId TunnelFor(ETunnelDifficulty D);
	/** 0 Trainee, 1 Courier, 2 Senior Courier, 3 Shift Lead, 4 Employee of the Month. */
	static int32 RankFor(int32 TotalCheddarEarned);
};
