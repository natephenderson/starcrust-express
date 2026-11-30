// T-099 (code task T-100): shared helpers and the API contract for M3 meta systems: payout, driver rating, banked scrap, Garage upgrades and cosmetics, the save game, unlock rules.
// Spec: design/design_doc.md sections "Currency and the Garage", "Garage upgrades (M3)", "Starter cosmetics (M3)", "Payout and driver rating (M3)", "Save game (M3)", "Progression".
// Written before the code exists: these tests do not compile until the Programmer adds the API below. Names are QA's: match them, or tell QA in a task note (never weaken a check).
// Where an older helper header or an existing test contradicts this file, THIS FILE WINS (QA updates the old tests: fares 40/70/110, see "CHANGED BEHAVIOUR" below).
// No menus, no UMG: every test is headless. Menus come in a later task.
//
// ===================================================== API (module Test)
//
// NEW FILES (all TEST_API): ProfileTypes.h, StarcrustSaveGame.h/.cpp, MetaRules.h/.cpp, ProfileStore.h/.cpp.
//
// ---- 1. ProfileTypes.h  (UENUMs / USTRUCTs so the save game can hold them)
//   UENUM enum class ETunnelId : uint8 { CheddarReachRun, SauceNebulaBypass, PepperoniRingsLoop };      NumTunnels = 3
//   UENUM enum class EUpgradeId : uint8 { Engine, BoostTank, Steering, Brakes, HullPlating, LaserCoil, ScrapMagnet };   NumUpgrades = 7
//   UENUM enum class ECosmeticGroup : uint8 { Paint, Decal, Trail, Topper, LaserColour };                NumGroups = 5
//   UENUM enum class EGarageResult : uint8 { Ok, NotEnoughCheddar, MaxLevel, AlreadyOwned, NotOwned, UnknownItem };
//   UENUM enum class ELoadResult : uint8 { Ok, NoSave, Corrupt, NewerVersion };
//   USTRUCT FReviewRecord      { ETunnelId Tunnel;  ECustomerType Customer;  int32 Stars (1..5);  float TimeLeftSec;  float PizzaCondition;  TArray<FName> CommentIds;  TArray<FName> TagIds;  bool bPlaceholder = false; }
//   USTRUCT FTunnelRecord      { bool bUnlocked;  int32 BestStars;  float BestScore;  float BestTimeSec /* fastest DELIVERED run, seconds; 0 = none yet */;  int32 Deliveries;  int32 Fails; }
//   USTRUCT FStarcrustSettings { float MusicVolume = 1;  float EffectsVolume = 1;  bool bInvertY, bReticleNudge, bBulletTime, bReduceShake, bReduceBlur; }   (T-108: bReticleNudge and bBulletTime are TRUE by default, matching the pawn; the other three switches are false)
//   USTRUCT FCosmeticDef       { FName Id;  ECosmeticGroup Group;  int32 Price; }
//   USTRUCT FRunApplyResult    { bool bNewBest;  TArray<ETunnelId> NewlyUnlocked; }   // bNewBest: a delivery whose stars OR time beat the saved best (the first delivery of a tunnel counts)
//
// ---- 2. MetaRules.h  (struct FMetaRules, pure statics, no world)
//   static constexpr int32 MaxUpgradeLevel = 5, RatingWindow = 20, RatingStartPlaceholders = 5, MaxStoredReviews = 100;
//   static int32  UpgradePrice(int32 TargetLevel);              // price of buying level 1..5: 150 / 300 / 600 / 1200 / 2400. Any other level: 0.
//   static const TArray<FCosmeticDef>& GetCosmeticCatalogue();  // the 12 priced items, in the doc's table order. The five free defaults are NOT in it.
//   static bool   FindCosmetic(FName Id, FCosmeticDef& Out);    // catalogue items AND the five defaults (price 0). False for unknown ids.
//   static FName  GetDefaultCosmetic(ECosmeticGroup Group);     // Paint_PlorzodOrange, Decal_None, Trail_Standard, Topper_Plorzod, Laser_Red
//   static int32  UnlockStarsNeeded(ETunnelId Tunnel);          // total best stars: Cheddar Reach Run 0, Sauce Nebula Bypass 2, Pepperoni Rings Loop 6
//   static ETunnelId TunnelFor(ETunnelDifficulty D);            // Easy -> CheddarReachRun, Medium -> SauceNebulaBypass, Hard -> PepperoniRingsLoop (a tunnel's Difficulty picks its fare AND its save record)
//   static int32  RankFor(int32 TotalCheddarEarned);            // 0 Trainee, 1 Courier (300), 2 Senior Courier (1000), 3 Shift Lead (2500), 4 Employee of the Month (6000)
//   Cosmetic ids (QA's; the Programmer matches them):
//     Paint:        Tomato Red Paint_TomatoRed 100 | Cheese Wedge Paint_CheeseWedge 200 | Hot Flames Paint_HotFlames 450 | Gold Crust Paint_GoldCrust 1500
//     Decal:        How's My Driving? Decal_HowsMyDriving 120 | Peppy Mascot Decal_PeppyMascot 250
//     Trail:        Melted Cheese Trail_MeltedCheese 300 | Confetti Trail_Confetti 600
//     Topper:       Spinning Slice Topper_SpinningSlice 350 | Neon OPEN 24 HOURS Topper_NeonOpen24 900
//     Laser colour: Basil Green Laser_BasilGreen 150 | Rainbow Zap Laser_RainbowZap 1000
// FRunScoring (RunScoring.h) CHANGED / NEW:
//   FareFor(ETunnelDifficulty): Easy 40, Medium 70, Hard 110 (was 100/200/400).
//   static FRunPay ComputePay(int32 Fare, int32 Stars, float Rating, ECustomerType Customer);   // NEW overload; the 3-argument one stays and means ECustomerType::None.
//       Tip = round(Fare x TipShare(Stars)); Big Spender: Stars == 5 -> tip x 2; Stars < 4 -> tip 0; 4 stars unchanged. The doubling is applied to the tip BEFORE the rating multiplier.
//       Total = round((Fare + Tip) x RatingMultiplier(Rating)). RatingMultiplier = 0.6 + 0.2 x (Clamp(Rating, 1, 5) - 1) (computed from the UNROUNDED rating). Every other customer pays as None.
//
// ---- 3. UStarcrustSaveGame : USaveGame   (StarcrustSaveGame.h). The profile. Pure data + rules, NO disk access. NewObject<UStarcrustSaveGame>() gives a standalone one that never autosaves.
//   static constexpr int32 CurrentVersion = 1;
//   UPROPERTY fields (public, EditAnywhere):
//     int32 SaveVersion = CurrentVersion;
//     FString CourierName = "Pip Calzoni";   int32 Cheddar = 0;   int32 TotalCheddarEarned = 0;   int32 ScrapInHold = 0;
//     TArray<FTunnelRecord> Tunnels;      // always NumTunnels entries, index = (int32)ETunnelId
//     TArray<FReviewRecord> Reviews;      // newest LAST, at most MaxStoredReviews (the oldest drop off)
//     FReviewRecord BestReview, WorstReview;   // best / worst real review ever (placeholders never count); undefined until the first real review
//     float StoredDriverRating = 3.f;    // written at save time next to the history; ignored on load (the rating is recomputed from Reviews)
//     TArray<int32> UpgradeLevels;        // NumUpgrades entries, 0..5, index = (int32)EUpgradeId
//     TArray<FName> OwnedCosmetics;       // includes the five defaults
//     TArray<FName> EquippedCosmetics;    // NumGroups entries, index = (int32)ECosmeticGroup
//     FStarcrustSettings Settings;        TArray<FName> HintsShown;
//   void ResetToNewGame();                 // CourierName default, all numbers 0, SaveVersion = CurrentVersion, only the Cheddar Reach Run unlocked (records otherwise zero), 5 placeholder reviews (3 stars, bPlaceholder),
//                                          // upgrades all 0, the five defaults owned AND equipped, default Settings, no hints. A NewObject is already in this state (the constructor calls it).
//   float GetDriverRating() const;         // average of the stars of the last RatingWindow reviews in Reviews (placeholders included). Never reads StoredDriverRating.
//   void  AddReview(const FReviewRecord& R);   // appends (Stars clamped 1..5), drops the oldest beyond MaxStoredReviews, updates BestReview / WorstReview for non-placeholders. No pay, no counters.
//   int32 GetTotalBestStars() const;       // sum of BestStars over the tunnels
//   bool  IsTunnelUnlocked(ETunnelId) const;   // the saved flag. Once true it stays true.
//   FRunApplyResult ApplyRunOutcome(ETunnelId Tunnel, const FTunnelRunOutcome& O);
//       THE ONE PLACE a finished run reaches the profile (ATunnelTrack::FinishRun calls it on the active profile). Rules:
//         DELIVERY (O.bDelivered): Cheddar += O.Payout and TotalCheddarEarned += O.Payout; ScrapInHold += O.ScrapCollected; a review is added (Customer = O.CustomerType, Stars = O.Stars, TimeLeftSec = O.SecondsRemaining, PizzaCondition, CommentIds = {O.CommentId}, TagIds = O.Tags);
//           record: Deliveries++, BestStars = max, BestScore = max(O.Score), BestTimeSec = the smallest O.ElapsedSec over delivered runs (0 = none yet),
//           bNewBest = Stars > the old BestStars OR ElapsedSec < the old BestTimeSec (or none yet).
//         FAIL (O.bFailed): NO Cheddar, ScrapInHold += O.ScrapCollected (the pod ejects with the hold), a 1-star review is added (whatever O.Stars says: a fail is Stars 0 on the card but counts 1), record Fails++, bests untouched.
//         Then the unlock rules run (below): a tunnel whose UnlockStarsNeeded <= GetTotalBestStars() becomes unlocked; the newly unlocked ones are reported.
//       Does nothing for an outcome that is neither delivered nor failed.
//   --- Garage (pure, no autosave on a standalone object; on the ACTIVE profile (section 5) each SUCCESSFUL call autosaves)
//   int32 GetUpgradeLevel(EUpgradeId) const;
//   EGarageResult BuyUpgrade(EUpgradeId);  // next level = level + 1; MaxLevel at 5; NotEnoughCheddar when Cheddar < price. Ok: Cheddar -= price, level + 1. A refusal changes NOTHING. Spending never lowers TotalCheddarEarned.
//   int32 SellAllScrap();                  // returns the Cheddar gained: ScrapInHold x 1 (FRunScoring::ScrapToCheddar with default tuning); Cheddar and TotalCheddarEarned += it; ScrapInHold = 0. 0 and no change when the hold is empty.
//   EGarageResult BuyCosmetic(FName Id);   // UnknownItem for ids outside the catalogue (the defaults are not for sale: UnknownItem); AlreadyOwned; NotEnoughCheddar. Ok: Cheddar -= price, owned, AND equipped at once (replaces its group's item).
//   EGarageResult EquipCosmetic(FName Id); // NotOwned / UnknownItem refused (nothing changes). Ok: that item becomes the group's equipped one (defaults can be equipped again). Other groups are untouched.
//   bool  IsCosmeticOwned(FName) const;    FName GetEquippedCosmetic(ECosmeticGroup) const;
//   void  SetSettings(const FStarcrustSettings&);   // an Options change: autosaves on the active profile
//
// ---- 4. FTunnelRunOutcome (RunTypes.h) NEW field:  float ElapsedSec = 0;   // filled on a delivery: the tunnel timer minus SecondsRemaining. The tunnel's save record keeps the smallest.
//
// ---- 5. ProfileStore.h  (struct FProfileStore, all static; the one place that touches the disk)
//   static UStarcrustSaveGame& Get();              // the ACTIVE profile (rooted, created as a new game on first use). The run code and the Garage read and write this one. Its mutating calls autosave (below).
//   static void   ResetActive();                   // the active profile becomes a new game (ResetToNewGame) IN MEMORY: no disk access, no autosave.
//   static FString GetSlotName();  static void SetSlotName(const FString&);   // default "Slot0" (the doc's "slot 0"). While GIsAutomationTesting the default is "Slot0_Automation", so a test run never touches the player's save.
//   static FString GetSavePath(const FString& Slot);   // FPaths::ProjectSavedDir() / "SaveGames" / <Slot> + ".sav", as UGameplayStatics::SaveGameToSlot writes it (so QA can also read it with the engine API)
//   static bool   HasSave();                       // a file exists at the current slot's path
//   static bool   SaveActive();                    // synchronous write of Get() to the slot: stamps SaveVersion = CurrentVersion, StoredDriverRating = GetDriverRating(), writes to a temp file and swaps it in (no *.tmp is left behind). True on success.
//   static ELoadResult LoadActive();               // Ok: the file replaces the active profile (StoredDriverRating ignored, never trusted). NoSave: nothing changes. NewerVersion (file SaveVersion > CurrentVersion): the file is NOT touched, renamed or
//                                                  // deleted and the active profile is unchanged. Corrupt (the file cannot be read as a save): the file is RENAMED to "<Slot>*.bak" in the same folder (first part of the name = the slot,
//                                                  // extension .bak, bytes unchanged), nothing is deleted, no file is left at the slot path. The active profile is left unchanged.
//   static int32  GetSaveCount();                  // successful writes since the process started (the tests compare deltas)
//   static void   FlushSaves();                    // blocks until every queued write finished (the Fail screen may save in the background; the tests call this before they look)
//   AUTOSAVE (on the active profile, after the change is applied): ATunnelTrack::FinishRun for a delivery (right when the payout is applied, before ContinueRun) and for a fail; every SUCCESSFUL Garage call above; SetSettings.
//   NOT saved: a refused Garage call, ResetActive, AbandonRun, a run in progress.
//   FDriverProfile (RunScoring.h) stays as a THIN FACADE over the active profile so the older tests keep compiling: Reset() = FProfileStore::ResetActive(); GetRating() = Get().GetDriverRating(); GetCheddar() = Get().Cheddar;
//   AddCheddar(n) = Get().Cheddar += n (and TotalCheddarEarned); AddReview(stars) = Get().AddReview of a plain review with those stars; GetReviewStars() = the stars of the last RatingWindow reviews, oldest first.
//
// ---- 6. THE RUN (ATunnelTrack, ACrustBucketPawn)
//   ATunnelTrack::FinishRun asks the pawn for the scrap, builds the outcome as today (the Pay uses O.RatingBefore, the rating BEFORE this review; Fare = FRunScoring::FareFor(Difficulty); the customer's tip rule via the new ComputePay),
//     then calls FProfileStore::Get().ApplyRunOutcome(FMetaRules::TunnelFor(Difficulty), O) and autosaves. The pawn's per-run scrap counter is unchanged (GetScrap(), zeroed by RestartRun); the HOLD lives in the profile.
//   void ATunnelTrack::AbandonRun();    bool ATunnelTrack::IsRunAbandoned() const;   // the pause menu's Quit: the run ends with NO review, NO pay, NO scrap, NO save and NO outcome (GetRunOutcome().bFinished stays false;
//                                       // IsRunOn() false; IsRunAbandoned() true). A later StartRun / RestartRun clears the flag. Ignored when no run is on.
//   void ACrustBucketPawn::ApplyUpgradeLevels(const TArray<int32>& Levels);   // Levels = NumUpgrades entries (0..5, clamped; a short array counts the missing ones as 0). Sets the pawn tunables from the table in the doc (Garage upgrades (M3)) AND the flight model's
//                                       // copies, absolutely (never stacking: applying 5 then 0 gives the base again). Level 0 of an upgrade restores the BASE of its tunables: the values the pawn had at BeginPlay (so a test's own
//                                       // overrides, e.g. SpawnAndPossess's VelocityLagSec = 0, stay). Level 1..5: the table's value. BoostSpeed is 1.5 x the TopSpeed of that level.
//                                       // Hull plating also sets MaxHull; the CURRENT hull is NOT touched by this call.
//   ATunnelTrack::StartRun and RestartRun call ApplyUpgradeLevels(FProfileStore::Get().UpgradeLevels) on the player's pawn(s) before the first frame, and set Hull = MaxHull (full hull at the start of every run, retry included).
//     Changing the profile during a run changes nothing until the next StartRun / RestartRun.
//   Pizza condition = 1 - HullDamageTaken / MaxHull with the UPGRADED MaxHull (unchanged formula, GetPizzaCondition()).
//
// CHANGED BEHAVIOUR vs the M2 tests (QA already updated them in this task): fares 40/70/110 (RatingRulesTests FPayFare, RatingRunTests FRunOneStarDelivery / FRunPayStars / FRunPayRatingBefore / FRunPayFare).
// ScrapTests "Scrap is not paid yet: the Cheddar total is just the payout" still holds: scrap goes to the HOLD, Cheddar gets only the pay.
//
// NOT AUTOMATED: the "Saved" toast and disk icon, the menus, the Garage preview, the cash-register cue, the Title's corrupt / newer messages (UI_SAVE_CORRUPT, UI_SAVE_NEWER), that a crash mid-write keeps the old save
//   (only "no .tmp left, the file loads" is checked), the async Fail-screen write timing.

#pragma once

#include "RatingTestHelpers.h"
#include "ProfileTypes.h"
#include "StarcrustSaveGame.h"
#include "MetaRules.h"
#include "ProfileStore.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"

#define M3_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define M3_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M3_FLAGS)

namespace M3
{
	using namespace RatingTest;

	inline const TCHAR* TestSlot() { return TEXT("QaM3Slot"); }

	/** Points the store at a QA-only slot, deletes every file of it on entry and exit, and resets the active profile to a new game. */
	struct FSlotScope
	{
		FString OldSlot;
		FSlotScope()
		{
			OldSlot = FProfileStore::GetSlotName();
			FProfileStore::SetSlotName(TestSlot());
			Clean();
			FProfileStore::ResetActive();
		}
		~FSlotScope()
		{
			FProfileStore::FlushSaves();
			Clean();
			FProfileStore::SetSlotName(OldSlot);
			FProfileStore::ResetActive();
		}
		static FString Dir() { return FPaths::GetPath(FProfileStore::GetSavePath(TestSlot())); }
		/** Every file of the QA slot: <slot>*.* in the SaveGames folder. */
		static TArray<FString> Files()
		{
			TArray<FString> Out;
			IFileManager::Get().FindFiles(Out, *(Dir() / FString(TestSlot()) + TEXT("*")), true, false);
			return Out;
		}
		static void Clean()
		{
			for (const FString& F : Files()) { IFileManager::Get().Delete(*(Dir() / F), false, true, true); }
		}
		FSlotScope(const FSlotScope&) = delete;
		FSlotScope& operator=(const FSlotScope&) = delete;
	};

	inline FReviewRecord Review(int32 Stars, ETunnelId Tunnel = ETunnelId::CheddarReachRun)
	{
		FReviewRecord R;
		R.Tunnel = Tunnel;
		R.Stars = Stars;
		R.TimeLeftSec = 10.f;
		R.PizzaCondition = 1.f;
		return R;
	}

	inline void AddReviews(UStarcrustSaveGame& P, int32 Count, int32 Stars)
	{
		for (int32 i = 0; i < Count; ++i) { P.AddReview(Review(Stars)); }
	}

	/** A delivered outcome built by hand (no world). */
	inline FTunnelRunOutcome Delivered(int32 Stars, int32 Payout, int32 Scrap, float Score = 100.f, float SecondsRemaining = 10.f, float ElapsedSec = 30.f)
	{
		FTunnelRunOutcome O;
		O.bFinished = true; O.bDelivered = true; O.bFailed = false;
		O.Stars = Stars; O.Payout = Payout; O.ScrapCollected = Scrap; O.ScrapCheddar = Scrap;
		O.Score = Score; O.SecondsRemaining = SecondsRemaining; O.ElapsedSec = ElapsedSec;
		O.PizzaCondition = 1.f;
		return O;
	}

	/** A failed outcome built by hand: Stars 0 (not delivered), no pay. */
	inline FTunnelRunOutcome Failed(int32 Scrap, ERunFailReason Why = ERunFailReason::BlownUp)
	{
		FTunnelRunOutcome O;
		O.bFinished = true; O.bFailed = true; O.bDelivered = false; O.FailReason = Why;
		O.Stars = 0; O.ScrapCollected = Scrap; O.ScrapCheddar = Scrap;
		return O;
	}

	/** Thresholds that make a positive score land on exactly N stars (as in RatingRunTests). */
	inline TArray<float> ThresholdsFor(int32 Stars)
	{
		const float Big = 1.0e7f;
		TArray<float> T;
		for (int32 i = 2; i <= 5; ++i) { T.Add(i <= Stars ? 0.f : Big); }
		return T;
	}

	/** The QA slot, a new-game active profile, and a straight tunnel with the ship at the start. The run is NOT started. */
	struct FMetaRig
	{
		FSlotScope Slot;
		FRunRig R;
		FMetaRig(ETunnelDifficulty Diff = ETunnelDifficulty::Easy, ECustomerType Customer = ECustomerType::None) : R(Customer, 120000.f, Diff) {}
		bool Valid() const { return R.Valid(); }
		UStarcrustSaveGame& Profile() { return FProfileStore::Get(); }
		/** Starts the run, flies 1 s and delivers at exactly Stars stars (thresholds forced). */
		const FTunnelRunOutcome& DeliverAt(int32 Stars)
		{
			R.T->StarThresholds = ThresholdsFor(Stars);
			R.Start();
			R.W.Tick(1.f);
			return R.Deliver();
		}
	};

	inline bool Near(float A, float B, float Tol = 0.0001f) { return FMath::Abs(A - B) <= Tol; }
}
