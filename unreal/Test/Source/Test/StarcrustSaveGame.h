#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ProfileTypes.h"
#include "RunTypes.h"
#include "StarcrustSaveGame.generated.h"

/**
 * The player's profile (Design Doc: Save game (M3)): wallet, Garage, reviews, tunnel records, settings. Pure data and rules: it never touches the disk itself.
 * The active profile (FProfileStore::Get) autosaves after each successful Garage call and SetSettings; a standalone NewObject never does.
 */
UCLASS(BlueprintType)
class TEST_API UStarcrustSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UStarcrustSaveGame();

	static constexpr int32 CurrentVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 SaveVersion = CurrentVersion;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FString CourierName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 Cheddar = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 TotalCheddarEarned = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) int32 ScrapInHold = 0;
	/** Always NumTunnels entries, index = ETunnelId. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FTunnelRecord> Tunnels;
	/** Newest last, at most MaxStoredReviews. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FReviewRecord> Reviews;
	/** Best and worst real review ever (placeholders never count). Undefined until the first real review (bHasBestWorst). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FReviewRecord BestReview;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FReviewRecord WorstReview;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) bool bHasBestWorst = false;
	/** Written at save time next to the history; ignored on load (the rating is recomputed from Reviews). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) float StoredDriverRating = 3.f;
	/** NumUpgrades entries, 0..5, index = EUpgradeId. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<int32> UpgradeLevels;
	/** Includes the five free defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FName> OwnedCosmetics;
	/** NumGroups entries, index = ECosmeticGroup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FName> EquippedCosmetics;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) FStarcrustSettings Settings;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame) TArray<FName> HintsShown;

	/** A new game: default name, all numbers 0, only the Cheddar Reach Run open, 5 placeholder 3-star reviews, the five defaults owned and equipped. */
	void ResetToNewGame();
	/** Copies every saved field from Other (used when a load replaces the active profile). Pads short arrays. */
	void CopyFrom(const UStarcrustSaveGame& Other);

	/** Average of the stars of the last RatingWindow reviews (placeholders included). Never reads StoredDriverRating. */
	float GetDriverRating() const;
	/** Appends (Stars clamped 1..5), drops the oldest beyond MaxStoredReviews, updates best and worst for real reviews. No pay, no counters. */
	void AddReview(const FReviewRecord& R);
	int32 GetTotalBestStars() const;
	bool IsTunnelUnlocked(ETunnelId Tunnel) const;

	/** The one place a finished run reaches the profile. Does nothing for an outcome that is neither delivered nor failed. Does not save (the caller does). */
	FRunApplyResult ApplyRunOutcome(ETunnelId Tunnel, const FTunnelRunOutcome& O);

	// ---- Garage. On the active profile every SUCCESSFUL call autosaves. ----
	int32 GetUpgradeLevel(EUpgradeId Id) const;
	EGarageResult BuyUpgrade(EUpgradeId Id);
	/** Returns the Cheddar gained (ScrapInHold x ScrapToCheddar). */
	int32 SellAllScrap();
	EGarageResult BuyCosmetic(FName Id);
	EGarageResult EquipCosmetic(FName Id);
	bool IsCosmeticOwned(FName Id) const;
	FName GetEquippedCosmetic(ECosmeticGroup Group) const;
	void SetSettings(const FStarcrustSettings& NewSettings);
	/** Makes sure the fixed-size arrays have their entries (after a load of an odd file). */
	void Normalize();
};
