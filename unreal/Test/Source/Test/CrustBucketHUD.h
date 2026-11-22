#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DeliveryRules.h"
#include "CrustBucketHUD.generated.h"

class ACrustBucketPawn;
class ADeliveryDropZone;

/** What the HUD shows this frame. */
struct TEST_API FCrustBucketHudData
{
	bool bHasOrder = false;
	/** Seconds left on the pizza timer; negative once late. */
	float TimerRemainingSec = 0.f;
	EDeliveryTier Tier = EDeliveryTier::Blazing;
	/** Distance from the pawn to the drop zone in metres (cm / 100). */
	float DistanceMeters = 0.f;
	int32 WarpCharges = 0;
	int32 WarpSlots = 0;
	bool bLate = false;
};

/** Canvas HUD: pizza timer, tip tier, destination arrow and distance, warp charges, late stamp and the payout screen. */
UCLASS()
class TEST_API ACrustBucketHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACrustBucketHUD() { PrimaryActorTick.bCanEverTick = false; }
	virtual void DrawHUD() override;

	/** Refreshes the exposed data. Null-safe. Also called from DrawHUD. */
	void UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* Zone);
	const FCrustBucketHudData& GetHudData() const { return Data; }

	void ShowPayout(const FDeliveryPayout& Payout, EDeliveryTier Tier);
	bool IsPayoutShown() const { return bPayoutShown; }
	const FDeliveryPayout& GetLastPayout() const { return LastPayout; }
	EDeliveryTier GetLastPayoutTier() const { return LastPayoutTier; }

	/** Text for a design/ui_text.csv ID. An unknown ID returns the ID itself so a missing string is visible. */
	static FString GetUIText(const FString& Id);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleDelivered(const FDeliveryPayout& Payout, EDeliveryTier Tier);
	ADeliveryDropZone* FindZone();
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentered = false);
	void DrawPlate(float X, float Y, float W, float H, const FLinearColor& Fill);
	void DrawDestinationArrow(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* InZone);
	void DrawStamp(float CenterX, float CenterY);
	void DrawPayoutScreen();
	static FLinearColor TierColor(EDeliveryTier Tier);
	static FString TierText(EDeliveryTier Tier);

	FCrustBucketHudData Data;
	FDeliveryPayout LastPayout;
	EDeliveryTier LastPayoutTier = EDeliveryTier::Lukewarm;
	bool bPayoutShown = false;

	TWeakObjectPtr<ADeliveryDropZone> Zone;
};
