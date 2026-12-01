#pragma once

#include "CoreMinimal.h"
#include "ProfileTypes.h"
#include "RunEnums.h"
#include "RunTypes.h"
#include "TunnelRegistry.h"

class ATunnelTrack;

/**
 * The menu flow layer (T-106; Design Doc: Screens and flow (M3)). Plain C++, no world, no widgets: the UMG screens read the view models below and call the actions.
 * It reads and writes only the active profile (FProfileStore) and the bound ATunnelTrack. Contract and tests: TestTests/M3MenuHelpers.h.
 * Every user-facing string is a ui_text.csv id handed out by these views; this layer owns no text.
 */
enum class EMenuScreen : uint8 { Title, NamePrompt, RouteMap, OrderCard, Countdown, Tunnel, ReviewCard, Payout, FailScreen, Garage, Profile, Pause, Options };
enum class EMenuConfirm : uint8 { None, EraseSave, QuitGame, QuitRun, BuyUpgrade, BuyCosmetic };
enum class EGarageTab : uint8 { Upgrades, PaintAndParts, SellScrap };
enum class ETitleButton : uint8 { Continue, StartGame, NewGame, Options, Quit };
enum class EPauseButton : uint8 { Resume, Retry, Options, QuitToRouteMap };
enum class EMenuOption : uint8 { MusicVolume, EffectsVolume, InvertY, ReticleNudge, BulletTime, ReduceShake, ReduceBlur, GraphicsPreset, VSync, FrameCap, PerfOverlay };
enum class EPayoutLine : uint8 { Fare, Tip, Multiplier, Total, Scrap, RatingUp, RatingDown, NewBest };
enum class ECosmeticState : uint8 { Buy, Owned, Equipped };

struct TEST_API FMenuToast { FName UiId; /** The ui_text.csv id of the item name for the {Item} placeholder (NAME_None when the toast has none). */ FName ArgUiId; };

struct TEST_API FHeaderView
{
	FString CourierName;
	FName RankUiId;
	int32 Cheddar = 0;
	int32 Scrap = 0;
	float Rating = 0.f;
	int32 TotalStars = 0;
};

struct TEST_API FRouteCardView
{
	int32 Index = 0;
	ETunnelId Id = ETunnelId::CheddarReachRun;
	bool bComingSoon = false;
	FName NameUiId, DescUiId, JunctionUiId;
	ETunnelDifficulty Difficulty = ETunnelDifficulty::Easy;
	int32 Fare = 0;
	bool bLocked = false;
	int32 NeedStars = 0;
	int32 HaveStars = 0;
	int32 BestStars = 0;
	float BestTimeSec = 0.f;
	/** Unlocked, playable and never delivered. */
	bool bNew = false;
	/** Unlocked and not Coming Soon. */
	bool bCanOpen = false;
};

struct TEST_API FPayoutLineView
{
	EPayoutLine Kind = EPayoutLine::Fare;
	FName LabelUiId;
	float Value = 0.f;
};

struct TEST_API FPayoutView
{
	TArray<FPayoutLineView> Lines;
	TArray<ETunnelId> NewlyUnlocked;
	int32 WalletCheddar = 0;
	float RatingNow = 0.f;
};

struct TEST_API FFailView
{
	FName TitleUiId, SubUiId;
	int32 Stars = 1;
	int32 ScrapKept = 0;
};

struct TEST_API FUpgradeRowView
{
	EUpgradeId Id = EUpgradeId::Engine;
	FName NameUiId, EffectUiId;
	int32 Level = 0;
	int32 MaxLevel = 5;
	bool bMaxed = false;
	int32 NextPrice = 0;
	bool bCanBuy = false;
	int32 NeedMore = 0;
};

struct TEST_API FItemRowView
{
	FName Id;
	ECosmeticGroup Group = ECosmeticGroup::Paint;
	int32 Price = 0;
	ECosmeticState State = ECosmeticState::Buy;
	bool bCanBuy = false;
	int32 NeedMore = 0;
};

struct TEST_API FSellView
{
	int32 Scrap = 0;
	int32 Value = 0;
	bool bEmpty = true;
	bool bHasResult = false;
	int32 SoldScrap = 0;
	int32 SoldCheddar = 0;
};

struct TEST_API FProfileView
{
	FString Name;
	FName RankUiId;
	float Rating = 0.f;
	int32 Trend = 0;
	TArray<FReviewRecord> Recent;
	bool bHasBestWorst = false;
	FReviewRecord Best, Worst;
	TArray<FTunnelRecord> Tunnels;
	int32 TotalEarned = 0;
	int32 NextRankNeed = 0;
	bool bTopRated = false;
	bool bHrHat = false;
};

namespace M3MenuConst
{
	/** The title map: the project's GameDefaultMap and the home of the menu screens. */
	TEST_API extern const TCHAR* const TitleMapPath;
}

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMenuOpenMap, const FString& /*PackagePath*/);

class TEST_API FMenuFlow
{
public:
	FMenuFlow();
	~FMenuFlow();
	FMenuFlow(const FMenuFlow&) = delete;
	FMenuFlow& operator=(const FMenuFlow&) = delete;

	/** The widget layer binds this to OpenLevel. Fired for Launch (the tunnel's map) and for leaving the tunnel map to the menu (the title map). Never for Retry, Pause, Resume or a move between menu screens. */
	FOnMenuOpenMap OnOpenMap;
	/** Fired when Quit is confirmed on the Title. */
	FSimpleMulticastDelegate OnQuitGame;
	bool WantsQuit() const { return bWantsQuit; }

	// ---- state
	EMenuScreen GetScreen() const { return Screen; }
	EMenuConfirm GetConfirm() const { return OpenConfirm; }
	EGarageTab GetGarageTab() const { return GarageTab; }
	/** B / Esc / Backspace. True if it did something (see the back table in M3MenuHelpers.h). */
	bool Back();
	/** Answers the open confirm dialog. False when none is open. */
	bool Confirm(bool bYes);
	/** What the open BuyUpgrade / BuyCosmetic dialog is about. */
	EUpgradeId GetPendingUpgrade() const { return PendingUpgrade; }
	FName GetPendingCosmetic() const { return PendingCosmetic; }
	/** The ui_text.csv id of an upgrade's or a cosmetic's name. */
	static FName UpgradeNameUiId(EUpgradeId Id);
	static FName CosmeticNameUiId(FName Id);
	const TArray<FMenuToast>& GetToasts() const { return Toasts; }
	void ClearToasts() { Toasts.Reset(); }
	/** NAME_None, or UI_SAVE_NONE / UI_SAVE_CORRUPT / UI_SAVE_NEWER after a Continue that did not load. */
	FName GetTitleMessageId() const { return TitleMessage; }

	// ---- Title
	TArray<ETitleButton> GetTitleButtons() const;
	bool Continue();
	bool StartGame();
	bool NewGame(bool bConfirmed);
	bool SubmitName(const FString& Name);
	bool QuitGame(bool bConfirmed);
	/** Title, Route map and Pause only. Back returns to where it was opened. */
	bool OpenOptions();

	// ---- Route map and Order card
	FHeaderView GetHeader() const;
	TArray<FRouteCardView> GetRouteCards() const;
	int32 GetRouteFocus() const { return RouteFocus; }
	bool SelectCard(int32 Index);
	/** CustomerRoll01 in 0..1 is FTunnelRegistry::PickCustomer's roll; negative = random. */
	bool SelectTunnel(ETunnelId Id, float CustomerRoll01 = -1.f);
	FOrderCardInfo GetOrderCard() const { return Card; }
	bool Launch();

	// ---- The run. The flow never starts the run (the existing order flow / countdown does).
	/** Binds the track of the tunnel map; the flow also follows its delivery / fail by itself (it calls NotifyRunFinished). */
	void BindRun(ATunnelTrack* InTrack);
	bool NotifyCountdownFinished();
	/** The countdown host calls it for N = 3, 2, 1 (beep) and 0 (GO). True (and plays the cue) only on the Countdown screen. */
	bool NotifyCountdownStep(int32 N);
	/** Reads the bound track's outcome: delivered -> ReviewCard, failed -> FailScreen. Idempotent. */
	bool NotifyRunFinished();
	/** ReviewCard -> Payout -> Route map (opens the title map). */
	bool Advance();
	bool Pause();
	bool Resume();
	bool IsRunPaused() const { return bPaused; }
	/** Pause or Fail screen: restarts the run at once (track RestartRun), no map open. */
	bool Retry();
	bool QuitToRouteMap(bool bConfirmed);
	/** The Fail screen's Route Map button. */
	bool ToRouteMap();
	TArray<EPauseButton> GetPauseButtons() const;
	FPayoutView GetPayoutView() const;
	FFailView GetFailView() const;

	// ---- Garage and Profile (Route map only). Every success goes through the profile API and autosaves once.
	bool OpenGarage();
	bool SetGarageTab(EGarageTab Tab);
	TArray<FUpgradeRowView> GetUpgradeRows() const;
	TArray<FItemRowView> GetItemRows(ECosmeticGroup Group) const;
	FSellView GetSellView() const;
	bool BuyUpgrade(EUpgradeId Id);
	bool BuyCosmetic(FName Id);
	bool Equip(FName Id);
	int32 SellScrap();
	bool OpenProfile();
	FProfileView GetProfileView() const;
	bool RenameCourier(const FString& Name);

	// ---- Options
	float GetOption(EMenuOption O) const;
	/** bCommit = false (a slider drag): applied in memory at once, nothing is written; CommitOption (the release) writes once. */
	bool SetOption(EMenuOption O, float Value, bool bCommit = true);
	/** Options screen only. Saves once (one Saved toast) when a value was staged with bCommit = false; nothing pending saves nothing. */
	bool CommitOption(EMenuOption O);
	/** Bullet Time, Reticle Nudge and Invert Y onto the pawn (run start and whenever the options change). */
	static void ApplySettingsToPawn(class ACrustBucketPawn& Pawn, const FStarcrustSettings& S);

private:
	struct FSaveSync;

	void AddToast(FName Id, FName Arg = NAME_None) { Toasts.Add({ Id, Arg }); }
	/** Raises the Saved toast when the profile store saved since the last look. */
	void SyncSaves();
	void OpenMap(const FString& Path) { OnOpenMap.Broadcast(Path); }
	bool Idle() const { return OpenConfirm == EMenuConfirm::None; }
	/** Every screen change goes through here: it reports the new screen to the audio layer. */
	void GoTo(EMenuScreen Next);
	bool BackImpl();
	void DoRetry();
	void DoQuitRun();
	void DoEraseSave();
	void ResetKeepingSettings();
	bool RunTrackOn() const;
	void UnbindRun();

	EMenuScreen Screen = EMenuScreen::Title;
	EMenuConfirm OpenConfirm = EMenuConfirm::None;
	EGarageTab GarageTab = EGarageTab::Upgrades;
	EMenuScreen OptionsReturn = EMenuScreen::Title;
	TArray<FMenuToast> Toasts;
	FName TitleMessage;
	bool bWantsQuit = false;
	bool bPaused = false;
	int32 LastSaveCount = 0;
	bool bOptionPending = false;

	FOrderCardInfo Card;
	int32 RouteFocus = 0;
	bool bUnlockedAtLaunch[MetaCounts::NumTunnels] = { true, false, false };

	EUpgradeId PendingUpgrade = EUpgradeId::Engine;
	FName PendingCosmetic;
	FSellView LastSale;

	TWeakObjectPtr<ATunnelTrack> Track;
	FDelegateHandle DeliveredHandle, FailedHandle;
};
