// T-105 (code task T-106): shared helpers and the API contract for the M3 menu FLOW LAYER (the C++ the UMG widgets sit on).
// Spec: design/design_doc.md "Screens and flow (M3)", "Payout and driver rating (M3)" (payout screen), "Currency and the Garage" (Garage screens), "Save game (M3)", "Progression".
// Written before the code exists: the M3Menu*Tests.cpp files do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Every test is headless: no UMG, no level travel. The widgets (built in the editor) only read the view models and call the actions below.
//
// ===================================================== FILES (module Test, all TEST_API)
//   Source/Test/MenuFlow.h / MenuFlow.cpp           struct/class FMenuFlow (plain C++, NOT a UObject: tests do `FMenuFlow Flow;`). The widget layer owns one (e.g. in a UGameInstanceSubsystem).
//   Any other menu C++ (widget base classes, subsystem) must be named Source/Test/Menu*.h/.cpp or *Widget*.cpp/.h: the "no literal strings" scan reads those files.
//
// ===================================================== CONSTANTS
//   M3Menu::TitleMap  = "/Game/Maps/M3_Title"   the title map. It is the project's GameDefaultMap (Config/DefaultEngine.ini) and the map the menu screens (Title .. Profile, Options) live in.
//                                               The tunnel screens (Countdown, Tunnel, ReviewCard, FailScreen, Pause) live in the tunnel's own map.
//   Widget blueprints that must exist (Content/UI/): WBP_Title, WBP_NamePrompt, WBP_RouteMap, WBP_OrderCard, WBP_Payout, WBP_Garage, WBP_Profile, WBP_Pause, WBP_Options, WBP_Confirm, WBP_Toast.
//   (The Review card and the Fail screen stay HUD-drawn as today; the Countdown is the existing Auto-Plorzod one.)
//
// ===================================================== API
//   enum class EMenuScreen   : uint8 { Title, NamePrompt, RouteMap, OrderCard, Countdown, Tunnel, ReviewCard, Payout, FailScreen, Garage, Profile, Pause, Options };
//   enum class EMenuConfirm  : uint8 { None, EraseSave, QuitGame, QuitRun, BuyUpgrade, BuyCosmetic };      // the one open confirm dialog
//   enum class EGarageTab    : uint8 { Upgrades, PaintAndParts, SellScrap };
//   enum class ETitleButton  : uint8 { Continue, StartGame, NewGame, Options, Quit };
//   enum class EPauseButton  : uint8 { Resume, Retry, Options, QuitToRouteMap };                           // no Quit Game, no Garage, no Profile in the pause menu
//   enum class EMenuOption   : uint8 { MusicVolume, EffectsVolume, InvertY, ReticleNudge, BulletTime, ReduceShake, ReduceBlur };
//   enum class EPayoutLine   : uint8 { Fare, Tip, Multiplier, Total, Scrap, RatingUp, RatingDown, NewBest };
//   enum class ECosmeticState: uint8 { Buy, Owned, Equipped };
//
//   struct FMenuToast        { FName UiId; };                       // "UI_SAVE_SAVED", "UI_SAVE_LOADED", "UI_MENU_GARAGE_BOUGHT", "UI_MENU_GARAGE_EQUIPPED_TOAST"
//   struct FHeaderView       { FString CourierName; FName RankUiId /* UI_RANK_TRAINEE, _COURIER, _SENIOR, _SHIFT_LEAD, _EMPLOYEE */; int32 Cheddar; int32 Scrap; float Rating; int32 TotalStars; };
//   struct FRouteCardView    { int32 Index; ETunnelId Id; bool bComingSoon; FName NameUiId, DescUiId, JunctionUiId; ETunnelDifficulty Difficulty; int32 Fare;
//                              bool bLocked; int32 NeedStars; int32 HaveStars;   // locked card text: "Locked: needs {Need} total stars (you have {Have})"
//                              int32 BestStars; float BestTimeSec; bool bNew /* unlocked, playable and never delivered */; bool bCanOpen; };   // bCanOpen = unlocked and not Coming Soon
//   struct FPayoutLineView   { EPayoutLine Kind; FName LabelUiId; float Value; };
//   struct FPayoutView       { TArray<FPayoutLineView> Lines; TArray<ETunnelId> NewlyUnlocked; int32 WalletCheddar; float RatingNow; };
//   struct FFailView         { FName TitleUiId /* UI_FAIL_TITLE_BOOM | UI_FAIL_TITLE_TIME */; FName SubUiId /* UI_FAIL_SUB_BOOM | UI_FAIL_SUB_TIME */; int32 Stars /* 1: the review it counts as */; int32 ScrapKept; };
//   struct FUpgradeRowView   { EUpgradeId Id; FName NameUiId /* UI_UPGRADE_ENGINE, _BOOST, _STEERING, _BRAKES, _HULL, _LASER_COIL, _SCRAP_MAGNET */; FName EffectUiId /* NameUiId + "_EFFECT"; NAME_None when maxed */;
//                              int32 Level; int32 MaxLevel; bool bMaxed; int32 NextPrice /* 0 when maxed */; bool bCanBuy /* false = the Buy button is greyed */; int32 NeedMore /* price - Cheddar, 0 if affordable or maxed */; };
//   struct FItemRowView      { FName Id; ECosmeticGroup Group; int32 Price; ECosmeticState State; bool bCanBuy /* State Buy and affordable */; int32 NeedMore; };
//   struct FSellView         { int32 Scrap; int32 Value; bool bEmpty; bool bHasResult; int32 SoldScrap; int32 SoldCheddar; };   // the result of the LAST sale this session
//   struct FProfileView      { FString Name; FName RankUiId; float Rating; int32 Trend /* -1 / 0 / +1: sign of (rating now - rating before the newest review); 0 with no real review */;
//                              TArray<FReviewRecord> Recent /* newest FIRST, at most 20 (RatingWindow), placeholders included */; bool bHasBestWorst; FReviewRecord Best, Worst;
//                              TArray<FTunnelRecord> Tunnels /* 3 */; int32 TotalEarned; int32 NextRankNeed /* Cheddar to the next rank, 0 at the top */; bool bTopRated /* rating >= 4.5 */; bool bHrHat /* rating < 2.0 */; };
//
//   DECLARE_MULTICAST_DELEGATE_OneParam(FOnMenuOpenMap, const FString& /*PackagePath*/);
//   class FMenuFlow {
//     FMenuFlow();                                  // starts on Title. Reads and writes ONLY the active profile (FProfileStore) and the disk through it. No world, no widgets.
//     FOnMenuOpenMap OnOpenMap;                     // the widget layer binds this to OpenLevel. Fired for: Launch (the tunnel's MapPath), and for leaving the tunnel map to the menu (Quit Run, Fail Route Map, Payout Continue): M3Menu::TitleMap.
//                                                   // NEVER fired for Retry, Pause, Resume, or any move between two menu screens.
//     FSimpleMulticastDelegate OnQuitGame;          // fired when Quit is confirmed on the Title.
//     bool WantsQuit() const;
//
//     // ---- state
//     EMenuScreen GetScreen() const;   EMenuConfirm GetConfirm() const;   EGarageTab GetGarageTab() const;
//     bool Back();                                  // B / Esc / Backspace. True if it did something. See "BACK TABLE".
//     bool Confirm(bool bYes);                      // answers the open confirm dialog (any kind). False when none is open. Yes runs the action; No / Back just closes it. Nothing else changes on No.
//     const TArray<FMenuToast>& GetToasts() const;  void ClearToasts();
//     FName GetTitleMessageId() const;              // NAME_None, or UI_SAVE_NONE / UI_SAVE_CORRUPT / UI_SAVE_NEWER after a Continue that did not load. Cleared by the next successful Continue / StartGame.
//
//     // ---- Title
//     TArray<ETitleButton> GetTitleButtons() const; // in this order, only the shown ones: Continue (ONLY when FProfileStore::HasSave()), StartGame (no save) XOR NewGame (a save exists), Options, Quit.
//     bool Continue();                              // Title only. LoadActive: Ok -> RouteMap + toast UI_SAVE_LOADED. NoSave / Corrupt / NewerVersion: stay on Title, message id set, return false. (Corrupt: the store already renamed the file to a .bak.)
//     bool StartGame();                             // Title with NO save -> NamePrompt. False (and no change) when a save exists.
//     bool NewGame(bool bConfirmed);                // Title. No save: -> NamePrompt (no dialog). Save exists: bConfirmed false opens the EraseSave dialog (nothing erased); bConfirmed true erases (deletes the save file, ResetActive) -> NamePrompt.
//                                                   //   Confirm(true) on the EraseSave dialog is the same as NewGame(true); Confirm(false) just closes it.
//     bool SubmitName(const FString& Name);         // NamePrompt only. Starts a NEW GAME: ResetActive, CourierName = Name (empty or blank -> "Pip Calzoni"), written to disk at once (FProfileStore::SaveActive), -> RouteMap.
//     bool QuitGame(bool bConfirmed);               // Title. false opens the QuitGame dialog; true (or Confirm(true)) fires OnQuitGame and sets WantsQuit.
//     bool OpenOptions();                           // Title, RouteMap and Pause only. Pushes Options; Back returns to where it was opened.
//
//     // ---- Route map and Order card
//     FHeaderView GetHeader() const;                // the wallet header every menu screen shows (live: reads the active profile)
//     TArray<FRouteCardView> GetRouteCards() const; // 4 cards in FTunnelRegistry::GetAll() order; the 4th is Coming Soon
//     int32 GetRouteFocus() const;                  // index of the card the Route map opens on: the tunnel that just unlocked, else the tunnel last launched, else 0
//     bool SelectCard(int32 Index);                 // RouteMap only. Locked or Coming Soon or out of range: false, nothing changes. Otherwise -> OrderCard (same as SelectTunnel).
//     bool SelectTunnel(ETunnelId Id, float CustomerRoll01 = -1.f);   // CustomerRoll01 in 0..1 is FTunnelRegistry::PickCustomer's roll; negative = random. Locked: false.
//     FOrderCardInfo GetOrderCard() const;          // the selected tunnel's card: Customer (the pick, kept until the next SelectTunnel), CustomerUiId, QuirkUiId (FTunnelRegistry::QuirkUiId), Fare. TimerSec may be 0 (not needed).
//     bool Launch();                                // OrderCard only -> Countdown, fires OnOpenMap(MapPath of the tunnel). Snapshots the unlock flags (for the payout's "Route Unlocked"). Else false.
//
//     // ---- The run (the tunnel's own map). BindRun gives the flow the ATunnelTrack of the run; the flow NEVER starts the run (the existing order flow / countdown does).
//     void BindRun(ATunnelTrack* Track);
//     bool NotifyCountdownFinished();               // Countdown -> Tunnel.
//     bool NotifyRunFinished();                     // reads the bound track's outcome (call it once the run ended): delivered -> ReviewCard; failed -> FailScreen. IDEMPOTENT. The profile was already updated and saved by FinishRun.
//                                                   //   On a delivery or fail it also raises the "Saved" toast if the save count went up (see TOASTS).
//     bool Advance();                               // ReviewCard -> Payout -> RouteMap (fires OnOpenMap(TitleMap), the route map opens on the new tunnel if one unlocked). Nothing on a fail.
//     bool Pause();                                 // Tunnel only (run on, not finished) -> Pause. Freezes the run: ticking the world does not advance the order timer (GetActiveOrder()->GetRemaining()).
//     bool Resume();                                // Pause -> Tunnel, the timer runs again.
//     bool IsRunPaused() const;
//     bool Retry();                                 // Pause or FailScreen (and Back on the Tunnel / FailScreen: see BACK TABLE) -> track->RestartRun() synchronously, screen Tunnel, unpaused, same customer, NO OnOpenMap (no loading screen).
//     bool QuitToRouteMap(bool bConfirmed);         // Pause only. false opens the QuitRun dialog; true (or Confirm(true)) -> track->AbandonRun(), unpaused, RouteMap, OnOpenMap(TitleMap). No review, no pay, no scrap, no save.
//     bool ToRouteMap();                            // FailScreen's "Route Map" button -> RouteMap, OnOpenMap(TitleMap). No confirm.
//     TArray<EPauseButton> GetPauseButtons() const; // Resume, Retry, Options, QuitToRouteMap (in this order)
//     FPayoutView GetPayoutView() const;            // on Payout (and ReviewCard): the lines IN REVEAL ORDER, only the ones that apply:
//                                                   //   Fare (UI_PAYOUT_FARE, outcome.Fare), Tip (UI_PAYOUT_TIP, outcome.Tip), Multiplier (UI_PAYOUT_MULTIPLIER, outcome.PayMultiplier), Total (UI_PAYOUT_TOTAL, outcome.Payout),
//                                                   //   Scrap (UI_PAYOUT_SCRAP, outcome.ScrapCollected; always shown, also at 0),
//                                                   //   RatingUp (UI_REVIEW_RATING_UP) if RatingAfter > RatingBefore, RatingDown (UI_REVIEW_RATING_DOWN) if it is lower, neither when equal (Value = RatingAfter),
//                                                   //   NewBest (UI_PAYOUT_NEW_BEST) if outcome.bNewBest. Empty Lines on a fail. NewlyUnlocked: tunnels unlocked since Launch.
//     FFailView GetFailView() const;
//
//     // ---- Garage (RouteMap only: OpenGarage fails from anywhere else). Every success goes through the profile API (UStarcrustSaveGame::BuyUpgrade ... ), which autosaves: exactly ONE save per action.
//     bool OpenGarage();    bool SetGarageTab(EGarageTab Tab);          // SetGarageTab only on the Garage screen. Opening starts on Upgrades.
//     TArray<FUpgradeRowView> GetUpgradeRows() const;                   // 7 rows, EUpgradeId order
//     TArray<FItemRowView> GetItemRows(ECosmeticGroup Group) const;     // the group's free default FIRST (price 0, Owned or Equipped), then the catalogue items of the group in table order
//     FSellView GetSellView() const;
//     bool BuyUpgrade(EUpgradeId Id);               // opens the BuyUpgrade confirm; false (no dialog) when maxed or not enough Cheddar. NOTHING is spent until Confirm(true), which calls profile.BuyUpgrade, saves once, raises toast UI_MENU_GARAGE_BOUGHT.
//     bool BuyCosmetic(FName Id);                   // same, with the BuyCosmetic dialog; false when owned, unknown, a free default, or not enough Cheddar. Confirm(true): profile.BuyCosmetic (owned AND equipped), toast UI_MENU_GARAGE_BOUGHT.
//     bool Equip(FName Id);                         // no dialog: profile.EquipCosmetic. False (nothing changes, no save) when not owned / unknown. Toast UI_MENU_GARAGE_EQUIPPED_TOAST.
//     int32 SellScrap();                            // no dialog: profile.SellAllScrap(); returns the Cheddar gained; 0 and NO save when the hold is empty.
//     bool OpenProfile();                           // RouteMap only.
//     FProfileView GetProfileView() const;
//     bool RenameCourier(const FString& Name);     // Profile only. Blank -> false, unchanged. Otherwise sets the name and writes the save (one save).
//
//     // ---- Options (any time the Options screen is open: the same screen from Title, RouteMap and Pause)
//     float GetOption(EMenuOption O) const;         // bools read 0 / 1
//     bool SetOption(EMenuOption O, float Value);   // only on the Options screen. Volumes clamp to 0..1; bools are Value >= 0.5. Goes through profile.SetSettings (autosaves once). Same value again: true, no save needed.
//   };
//
// BACK TABLE (Back() on each screen; "ignored" = returns false, screen unchanged):
//   Title ignored | NamePrompt -> Title | RouteMap -> Title | OrderCard -> RouteMap | Garage -> RouteMap | Profile -> RouteMap | Options -> the screen it was opened from
//   Countdown ignored | Tunnel -> Retry (Back / Backspace restarts at once) | Pause -> Resume | ReviewCard ignored | Payout ignored | FailScreen -> Retry
//   An open confirm dialog is closed first (Back = Confirm(false)); the screen under it is unchanged.
//
// TOASTS: the flow keeps the profile store's GetSaveCount() it last saw. After any flow action (and NotifyRunFinished) in which the count went up, it appends {UI_SAVE_SAVED}. Continue success appends {UI_SAVE_LOADED}.
//   A refused action (no save) adds nothing.
//
// NEEDS FROM THE EXISTING CODE (the Programmer adds them if missing): ATunnelTrack: nothing new (StartRun, RestartRun, AbandonRun, GetActiveOrder, GetRunOutcome exist); pausing must make the world tick not
//   advance the order timer. How is the Programmer's choice (SetGamePaused plus the track ignoring ticks, or a flag on the track); the test observes GetActiveOrder()->GetRemaining().
// UI ids: every user-facing string comes from design/ui_text.csv by id (Design Doc). The widgets get ids from the views above.
//
// NOT AUTOMATED: that the widget blueprints show the right controls and work with a gamepad (D-pad, A / B); the look and feel of the Title, the Peppy sign flicker, the cash-register cue and the balance count-down,
//   the Garage ship preview, the slide-in of the Saved toast, the disk icon; the real level load on Launch (time under 3 s for a REAL Retry is only checked as "synchronous, no map open, under 3 s of wall time").

#pragma once

#include "M3Helpers.h"
#include "MenuFlow.h"
#include "TunnelRegistry.h"
#include "Misc/PackageName.h"

namespace M3Menu
{
	using namespace M3;

	inline const TCHAR* TitleMap() { return TEXT("/Game/Maps/M3_Title"); }

	inline const TArray<const TCHAR*>& WidgetNames()
	{
		static const TArray<const TCHAR*> N = { TEXT("WBP_Title"), TEXT("WBP_NamePrompt"), TEXT("WBP_RouteMap"), TEXT("WBP_OrderCard"), TEXT("WBP_Payout"), TEXT("WBP_Garage"),
			TEXT("WBP_Profile"), TEXT("WBP_Pause"), TEXT("WBP_Options"), TEXT("WBP_Confirm"), TEXT("WBP_Toast") };
		return N;
	}

	inline bool HasToast(const FMenuFlow& F, FName Id)
	{
		for (const FMenuToast& T : F.GetToasts()) { if (T.UiId == Id) { return true; } }
		return false;
	}

	/** Title -> Start Game -> default name -> Route map, on a clean slot (no save file). */
	inline bool ToRoute(FMenuFlow& F)
	{
		return F.StartGame() && F.SubmitName(TEXT("")) && F.GetScreen() == EMenuScreen::RouteMap;
	}

	inline int32 Idx(ETunnelId Id) { return static_cast<int32>(Id); }

	inline bool HasButton(const TArray<ETitleButton>& B, ETitleButton X) { return B.Contains(X); }

	/** The kind list of a payout, for order checks. */
	inline TArray<EPayoutLine> Kinds(const FPayoutView& V)
	{
		TArray<EPayoutLine> K;
		for (const FPayoutLineView& L : V.Lines) { K.Add(L.Kind); }
		return K;
	}

	inline const FPayoutLineView* FindLine(const FPayoutView& V, EPayoutLine K)
	{
		for (const FPayoutLineView& L : V.Lines) { if (L.Kind == K) { return &L; } }
		return nullptr;
	}

	/** A flow on a QA slot with a run rig (an Easy / Cheddar Reach Run track bound to it). */
	struct FFlowRig
	{
		FMetaRig M;
		FMenuFlow Flow;
		FString OpenedMap;
		int32 MapOpens = 0;

		explicit FFlowRig(ECustomerType Customer = ECustomerType::None) : M(ETunnelDifficulty::Easy, Customer)
		{
			Flow.BindRun(M.R.T);
			Flow.OnOpenMap.AddLambda([this](const FString& P) { OpenedMap = P; ++MapOpens; });
		}
		bool Valid() const { return M.Valid(); }
		UStarcrustSaveGame& P() { return FProfileStore::Get(); }

		/** Title ... Launch, run started, countdown finished: the flow is on the Tunnel screen. */
		bool ToTunnel(float Roll = 0.f)
		{
			if (!ToRoute(Flow)) { return false; }
			if (!Flow.SelectTunnel(ETunnelId::CheddarReachRun, Roll) || !Flow.Launch()) { return false; }
			M.R.Start();
			return Flow.NotifyCountdownFinished() && Flow.GetScreen() == EMenuScreen::Tunnel;
		}

		/** From the Tunnel screen: fly Seconds, deliver at exactly Stars stars, tell the flow. */
		void Deliver(int32 Stars, float Seconds = 1.f)
		{
			M.R.T->StarThresholds = ThresholdsFor(Stars);
			M.R.W.Tick(Seconds);
			M.R.Deliver();
			Flow.NotifyRunFinished();
		}

		/** From the Route map: order card, launch, start, countdown done. */
		bool LaunchAgain(ETunnelId Id = ETunnelId::CheddarReachRun)
		{
			if (!Flow.SelectTunnel(Id, 0.f) || !Flow.Launch()) { return false; }
			M.R.Start();
			return Flow.NotifyCountdownFinished();
		}
	};
}

#define MENU_TEST(Class, Name) M3_TEST(Class, Name)
