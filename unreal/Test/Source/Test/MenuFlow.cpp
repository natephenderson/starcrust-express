#include "MenuFlow.h"
#include "GraphicsSettings.h"
#include "CrustBucketPawn.h"
#include "DeliveryOrder.h"
#include "MetaRules.h"
#include "ProfileStore.h"
#include "RunScoring.h"
#include "StarcrustAudio.h"
#include "StarcrustSaveGame.h"
#include "TunnelTrack.h"
#include "HAL/FileManager.h"

const TCHAR* const M3MenuConst::TitleMapPath = TEXT("/Game/Maps/M3_Title");

namespace
{
	/** Rank ids in FMetaRules::RankFor order. */
	FName RankId(int32 Rank)
	{
		static const TCHAR* const Ids[5] = { TEXT("UI_RANK_TRAINEE"), TEXT("UI_RANK_COURIER"), TEXT("UI_RANK_SENIOR"), TEXT("UI_RANK_SHIFT_LEAD"), TEXT("UI_RANK_EMPLOYEE") };
		return FName(Ids[FMath::Clamp(Rank, 0, 4)]);
	}

	const TCHAR* UpgradeNameId(EUpgradeId Id)
	{
		static const TCHAR* const Ids[MetaCounts::NumUpgrades] = { TEXT("UI_UPGRADE_ENGINE"), TEXT("UI_UPGRADE_BOOST"), TEXT("UI_UPGRADE_STEERING"), TEXT("UI_UPGRADE_BRAKES"),
			TEXT("UI_UPGRADE_HULL"), TEXT("UI_UPGRADE_LASER_COIL"), TEXT("UI_UPGRADE_SCRAP_MAGNET") };
		return Ids[FMath::Clamp(static_cast<int32>(Id), 0, MetaCounts::NumUpgrades - 1)];
	}

	int32 TunnelIndex(ETunnelId Id) { return FMath::Clamp(static_cast<int32>(Id), 0, MetaCounts::NumTunnels - 1); }

	float RatingOf(const TArray<FReviewRecord>& Reviews, int32 Count)
	{
		const int32 From = FMath::Max(0, Count - FMetaRules::RatingWindow);
		float Sum = 0.f;
		for (int32 i = From; i < Count; ++i) { Sum += static_cast<float>(Reviews[i].Stars); }
		return Count > From ? Sum / static_cast<float>(Count - From) : 0.f;
	}
}

/** Raises the Saved toast (if the store saved) when an action ends, whatever the exit path. */
struct FMenuFlow::FSaveSync
{
	FMenuFlow& F;
	explicit FSaveSync(FMenuFlow& InF) : F(InF) {}
	~FSaveSync() { F.SyncSaves(); }
};

FMenuFlow::FMenuFlow()
{
	LastSaveCount = FProfileStore::GetSaveCount();
	Card.Fare = FRunScoring::FareFor(ETunnelDifficulty::Easy);
	FStarcrustAudio::OnScreen(Screen, Card.Tunnel);
}

FMenuFlow::~FMenuFlow()
{
	UnbindRun();
}

void FMenuFlow::GoTo(EMenuScreen Next)
{
	Screen = Next;
	// The Options screen opened from the pause menu leaves the music alone (the run's loop keeps playing, ducked).
	if (Next == EMenuScreen::Options && OptionsReturn == EMenuScreen::Pause) { return; }
	FStarcrustAudio::OnScreen(Next, Card.Tunnel);
}

void FMenuFlow::SyncSaves()
{
	const int32 Count = FProfileStore::GetSaveCount();
	if (Count > LastSaveCount) { AddToast(FName(TEXT("UI_SAVE_SAVED"))); }
	LastSaveCount = Count;
}

// ------------------------------------------------------------------------------------------------ back and confirm

bool FMenuFlow::Back()
{
	const bool bDone = BackImpl();
	if (bDone) { FStarcrustAudio::PlaySfx(FName(TEXT("SFX_UI_BACK"))); }
	return bDone;
}

bool FMenuFlow::BackImpl()
{
	FSaveSync Sync(*this);
	if (OpenConfirm != EMenuConfirm::None) { return Confirm(false); }
	switch (Screen)
	{
	case EMenuScreen::NamePrompt:
	case EMenuScreen::RouteMap:
		GoTo(EMenuScreen::Title);
		return true;
	case EMenuScreen::OrderCard:
	case EMenuScreen::Garage:
	case EMenuScreen::Profile:
		GoTo(EMenuScreen::RouteMap);
		return true;
	case EMenuScreen::Options:
		GoTo(OptionsReturn);
		return true;
	case EMenuScreen::Pause:
		return Resume();
	case EMenuScreen::Tunnel:
	case EMenuScreen::FailScreen:
		if (!Track.IsValid()) { return false; }
		DoRetry();
		return true;
	default:
		return false;
	}
}

bool FMenuFlow::Confirm(bool bYes)
{
	FSaveSync Sync(*this);
	const EMenuConfirm Kind = OpenConfirm;
	if (Kind == EMenuConfirm::None) { return false; }
	OpenConfirm = EMenuConfirm::None;
	if (!bYes) { return true; }
	switch (Kind)
	{
	case EMenuConfirm::EraseSave:
		DoEraseSave();
		break;
	case EMenuConfirm::QuitGame:
		bWantsQuit = true;
		OnQuitGame.Broadcast();
		break;
	case EMenuConfirm::QuitRun:
		DoQuitRun();
		break;
	case EMenuConfirm::BuyUpgrade:
		if (FProfileStore::Get().BuyUpgrade(PendingUpgrade) == EGarageResult::Ok) { FStarcrustAudio::PlaySfx(FName(TEXT("SFX_UI_BUY"))); AddToast(FName(TEXT("UI_MENU_GARAGE_BOUGHT")), UpgradeNameUiId(PendingUpgrade)); }
		break;
	case EMenuConfirm::BuyCosmetic:
		if (FProfileStore::Get().BuyCosmetic(PendingCosmetic) == EGarageResult::Ok) { FStarcrustAudio::PlaySfx(FName(TEXT("SFX_UI_BUY"))); AddToast(FName(TEXT("UI_MENU_GARAGE_BOUGHT")), CosmeticNameUiId(PendingCosmetic)); }
		break;
	default:
		break;
	}
	return true;
}

// ------------------------------------------------------------------------------------------------ Title

TArray<ETitleButton> FMenuFlow::GetTitleButtons() const
{
	TArray<ETitleButton> B;
	const bool bSave = FProfileStore::HasSave();
	if (bSave) { B.Add(ETitleButton::Continue); }
	B.Add(bSave ? ETitleButton::NewGame : ETitleButton::StartGame);
	B.Add(ETitleButton::Options);
	B.Add(ETitleButton::Quit);
	return B;
}

bool FMenuFlow::Continue()
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Title || !Idle()) { return false; }
	switch (FProfileStore::LoadActive())
	{
	case ELoadResult::Ok:
		TitleMessage = NAME_None;
		RouteFocus = 0;
		GoTo(EMenuScreen::RouteMap);
		AddToast(FName(TEXT("UI_SAVE_LOADED")));
		return true;
	case ELoadResult::NoSave:
		TitleMessage = FName(TEXT("UI_SAVE_NONE"));
		return false;
	case ELoadResult::Corrupt:
		TitleMessage = FName(TEXT("UI_SAVE_CORRUPT"));
		return false;
	case ELoadResult::NewerVersion:
		TitleMessage = FName(TEXT("UI_SAVE_NEWER"));
		return false;
	}
	return false;
}

bool FMenuFlow::StartGame()
{
	if (Screen != EMenuScreen::Title || !Idle() || FProfileStore::HasSave()) { return false; }
	TitleMessage = NAME_None;
	GoTo(EMenuScreen::NamePrompt);
	return true;
}

void FMenuFlow::DoEraseSave()
{
	IFileManager::Get().Delete(*FProfileStore::GetSavePath(FProfileStore::GetSlotName()), false, true, true);
	ResetKeepingSettings();
	TitleMessage = NAME_None;
	GoTo(EMenuScreen::NamePrompt);
}

void FMenuFlow::ResetKeepingSettings()
{
	// Options chosen on the Title before a game exists belong to the player, not to the old game.
	const FStarcrustSettings Settings = FProfileStore::Get().Settings;
	FProfileStore::ResetActive();
	FProfileStore::Get().Settings = Settings;
}

bool FMenuFlow::NewGame(bool bConfirmed)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Title || !Idle()) { return false; }
	if (!FProfileStore::HasSave())
	{
		TitleMessage = NAME_None;
		GoTo(EMenuScreen::NamePrompt);
		return true;
	}
	if (!bConfirmed)
	{
		OpenConfirm = EMenuConfirm::EraseSave;
		return true;
	}
	DoEraseSave();
	return true;
}

bool FMenuFlow::SubmitName(const FString& Name)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::NamePrompt || !Idle()) { return false; }
	ResetKeepingSettings();
	const FString Trimmed = Name.TrimStartAndEnd();
	if (!Trimmed.IsEmpty()) { FProfileStore::Get().CourierName = Trimmed; }
	FProfileStore::SaveActive();
	RouteFocus = 0;
	GoTo(EMenuScreen::RouteMap);
	return true;
}

bool FMenuFlow::QuitGame(bool bConfirmed)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Title || !Idle()) { return false; }
	if (!bConfirmed)
	{
		OpenConfirm = EMenuConfirm::QuitGame;
		return true;
	}
	bWantsQuit = true;
	OnQuitGame.Broadcast();
	return true;
}

bool FMenuFlow::OpenOptions()
{
	if (!Idle() || (Screen != EMenuScreen::Title && Screen != EMenuScreen::RouteMap && Screen != EMenuScreen::Pause)) { return false; }
	OptionsReturn = Screen;
	GoTo(EMenuScreen::Options);
	return true;
}

// ------------------------------------------------------------------------------------------------ Route map and Order card

FHeaderView FMenuFlow::GetHeader() const
{
	const UStarcrustSaveGame& P = FProfileStore::Get();
	FHeaderView H;
	H.CourierName = P.CourierName;
	H.RankUiId = RankId(FMetaRules::RankFor(P.TotalCheddarEarned));
	H.Cheddar = P.Cheddar;
	H.Scrap = P.ScrapInHold;
	H.Rating = P.GetDriverRating();
	H.TotalStars = P.GetTotalBestStars();
	return H;
}

TArray<FRouteCardView> FMenuFlow::GetRouteCards() const
{
	const UStarcrustSaveGame& P = FProfileStore::Get();
	const int32 HaveStars = P.GetTotalBestStars();
	TArray<FRouteCardView> Cards;
	const TArray<FTunnelInfo>& All = FTunnelRegistry::GetAll();
	for (int32 i = 0; i < All.Num(); ++i)
	{
		const FTunnelInfo& Info = All[i];
		FRouteCardView C;
		C.Index = i;
		C.Id = Info.Id;
		C.bComingSoon = Info.bComingSoon;
		C.NameUiId = Info.NameUiId;
		C.DescUiId = Info.DescUiId;
		C.JunctionUiId = Info.JunctionUiId;
		C.Difficulty = Info.Difficulty;
		C.Fare = Info.Fare;
		C.HaveStars = HaveStars;
		if (!Info.bComingSoon && P.Tunnels.IsValidIndex(static_cast<int32>(Info.Id)))
		{
			const FTunnelRecord& Rec = P.Tunnels[static_cast<int32>(Info.Id)];
			C.bLocked = !P.IsTunnelUnlocked(Info.Id);
			C.NeedStars = Info.UnlockStars;
			C.BestStars = Rec.BestStars;
			C.BestTimeSec = Rec.BestTimeSec;
			C.bNew = !C.bLocked && Rec.Deliveries == 0;
			C.bCanOpen = !C.bLocked;
		}
		Cards.Add(C);
	}
	return Cards;
}

bool FMenuFlow::SelectCard(int32 Index)
{
	if (Screen != EMenuScreen::RouteMap || !Idle()) { return false; }
	const TArray<FRouteCardView> Cards = GetRouteCards();
	if (!Cards.IsValidIndex(Index) || !Cards[Index].bCanOpen) { return false; }
	return SelectTunnel(Cards[Index].Id);
}

bool FMenuFlow::SelectTunnel(ETunnelId Id, float CustomerRoll01)
{
	if (Screen != EMenuScreen::RouteMap || !Idle()) { return false; }
	const FTunnelInfo* Info = FTunnelRegistry::Find(Id);
	if (!Info || !FProfileStore::Get().IsTunnelUnlocked(Id)) { return false; }
	Card = FOrderCardInfo();
	Card.Tunnel = Id;
	Card.Customer = FTunnelRegistry::PickCustomer(Id, CustomerRoll01 < 0.f ? FMath::FRand() : CustomerRoll01);
	Card.CustomerUiId = FName(FRunScoring::CustomerUiId(Card.Customer));
	Card.QuirkUiId = FTunnelRegistry::QuirkUiId(Card.Customer);
	Card.Fare = Info->Fare;
	GoTo(EMenuScreen::OrderCard);
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_UI_SELECT")));
	return true;
}

bool FMenuFlow::Launch()
{
	if (Screen != EMenuScreen::OrderCard || !Idle()) { return false; }
	const FTunnelInfo* Info = FTunnelRegistry::Find(Card.Tunnel);
	if (!Info) { return false; }
	const UStarcrustSaveGame& P = FProfileStore::Get();
	for (int32 i = 0; i < MetaCounts::NumTunnels; ++i) { bUnlockedAtLaunch[i] = P.IsTunnelUnlocked(static_cast<ETunnelId>(i)); }
	RouteFocus = TunnelIndex(Card.Tunnel);
	GoTo(EMenuScreen::Countdown);
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_UI_CONFIRM")));
	OpenMap(Info->MapPath);
	return true;
}

// ------------------------------------------------------------------------------------------------ the run

void FMenuFlow::UnbindRun()
{
	if (ATunnelTrack* T = Track.Get())
	{
		T->OnDelivered.Remove(DeliveredHandle);
		T->OnRunFailed.Remove(FailedHandle);
	}
	DeliveredHandle.Reset();
	FailedHandle.Reset();
	Track.Reset();
}

void FMenuFlow::BindRun(ATunnelTrack* InTrack)
{
	if (Track.Get() == InTrack) { return; }
	UnbindRun();
	Track = InTrack;
	if (!InTrack) { return; }
	DeliveredHandle = InTrack->OnDelivered.AddLambda([this](float) { NotifyRunFinished(); });
	FailedHandle = InTrack->OnRunFailed.AddLambda([this](const FTunnelRunOutcome&) { NotifyRunFinished(); });
}

bool FMenuFlow::RunTrackOn() const
{
	const ATunnelTrack* T = Track.Get();
	return T && T->IsRunOn();
}

bool FMenuFlow::NotifyCountdownFinished()
{
	if (Screen != EMenuScreen::Countdown) { return false; }
	GoTo(EMenuScreen::Tunnel);
	return true;
}

bool FMenuFlow::NotifyCountdownStep(int32 N)
{
	if (Screen != EMenuScreen::Countdown || N < 0) { return false; }
	FStarcrustAudio::PlaySfx(FName(N > 0 ? TEXT("SFX_COUNTDOWN_BEEP") : TEXT("SFX_COUNTDOWN_GO")));
	return true;
}

bool FMenuFlow::NotifyRunFinished()
{
	FSaveSync Sync(*this);
	const ATunnelTrack* T = Track.Get();
	if (!T || (Screen != EMenuScreen::Tunnel && Screen != EMenuScreen::Countdown)) { return false; }
	const FTunnelRunOutcome& O = T->GetRunOutcome();
	if (!O.bFinished) { return false; }
	bPaused = false;
	OpenConfirm = EMenuConfirm::None;
	GoTo(O.bDelivered ? EMenuScreen::ReviewCard : EMenuScreen::FailScreen);
	return true;
}

bool FMenuFlow::Advance()
{
	if (!Idle()) { return false; }
	if (Screen == EMenuScreen::ReviewCard)
	{
		GoTo(EMenuScreen::Payout);
		return true;
	}
	if (Screen != EMenuScreen::Payout) { return false; }
	const FPayoutView V = GetPayoutView();
	if (V.NewlyUnlocked.Num() > 0) { RouteFocus = TunnelIndex(V.NewlyUnlocked[0]); }
	GoTo(EMenuScreen::RouteMap);
	OpenMap(M3MenuConst::TitleMapPath);
	return true;
}

bool FMenuFlow::Pause()
{
	if (Screen != EMenuScreen::Tunnel || !Idle() || !RunTrackOn()) { return false; }
	Track->SetRunPaused(true);
	bPaused = true;
	GoTo(EMenuScreen::Pause);
	return true;
}

bool FMenuFlow::Resume()
{
	if (Screen != EMenuScreen::Pause || !Idle()) { return false; }
	if (ATunnelTrack* T = Track.Get()) { T->SetRunPaused(false); }
	bPaused = false;
	GoTo(EMenuScreen::Tunnel);
	return true;
}

void FMenuFlow::DoRetry()
{
	OpenConfirm = EMenuConfirm::None;
	bPaused = false;
	if (ATunnelTrack* T = Track.Get())
	{
		T->SetRunPaused(false);
		T->RestartRun();
	}
	GoTo(EMenuScreen::Tunnel);
}

bool FMenuFlow::Retry()
{
	FSaveSync Sync(*this);
	if ((Screen != EMenuScreen::Pause && Screen != EMenuScreen::FailScreen) || !Idle() || !Track.IsValid()) { return false; }
	DoRetry();
	return true;
}

void FMenuFlow::DoQuitRun()
{
	bPaused = false;
	if (ATunnelTrack* T = Track.Get())
	{
		T->SetRunPaused(false);
		T->AbandonRun();
	}
	GoTo(EMenuScreen::RouteMap);
	OpenMap(M3MenuConst::TitleMapPath);
}

bool FMenuFlow::QuitToRouteMap(bool bConfirmed)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Pause || !Idle()) { return false; }
	if (!bConfirmed)
	{
		OpenConfirm = EMenuConfirm::QuitRun;
		return true;
	}
	DoQuitRun();
	return true;
}

bool FMenuFlow::ToRouteMap()
{
	if (Screen != EMenuScreen::FailScreen || !Idle()) { return false; }
	GoTo(EMenuScreen::RouteMap);
	OpenMap(M3MenuConst::TitleMapPath);
	return true;
}

TArray<EPauseButton> FMenuFlow::GetPauseButtons() const
{
	return { EPauseButton::Resume, EPauseButton::Retry, EPauseButton::Options, EPauseButton::QuitToRouteMap };
}

FPayoutView FMenuFlow::GetPayoutView() const
{
	FPayoutView V;
	const UStarcrustSaveGame& P = FProfileStore::Get();
	V.WalletCheddar = P.Cheddar;
	V.RatingNow = P.GetDriverRating();
	for (int32 i = 0; i < MetaCounts::NumTunnels; ++i)
	{
		if (P.IsTunnelUnlocked(static_cast<ETunnelId>(i)) && !bUnlockedAtLaunch[i]) { V.NewlyUnlocked.Add(static_cast<ETunnelId>(i)); }
	}
	const ATunnelTrack* T = Track.Get();
	if (!T || !T->GetRunOutcome().bDelivered) { return V; }
	const FTunnelRunOutcome& O = T->GetRunOutcome();
	auto Add = [&V](EPayoutLine Kind, const TCHAR* Label, float Value) { V.Lines.Add({ Kind, FName(Label), Value }); };
	Add(EPayoutLine::Fare, TEXT("UI_PAYOUT_FARE"), static_cast<float>(O.Fare));
	Add(EPayoutLine::Tip, TEXT("UI_PAYOUT_TIP"), static_cast<float>(O.Tip));
	Add(EPayoutLine::Multiplier, TEXT("UI_PAYOUT_MULTIPLIER"), O.PayMultiplier);
	Add(EPayoutLine::Total, TEXT("UI_PAYOUT_TOTAL"), static_cast<float>(O.Payout));
	Add(EPayoutLine::Scrap, TEXT("UI_PAYOUT_SCRAP"), static_cast<float>(O.ScrapCollected));
	if (O.RatingAfter > O.RatingBefore) { Add(EPayoutLine::RatingUp, TEXT("UI_REVIEW_RATING_UP"), O.RatingAfter); }
	else if (O.RatingAfter < O.RatingBefore) { Add(EPayoutLine::RatingDown, TEXT("UI_REVIEW_RATING_DOWN"), O.RatingAfter); }
	if (O.bNewBest) { Add(EPayoutLine::NewBest, TEXT("UI_PAYOUT_NEW_BEST"), 0.f); }
	return V;
}

FFailView FMenuFlow::GetFailView() const
{
	FFailView V;
	const ATunnelTrack* T = Track.Get();
	const FTunnelRunOutcome* O = T ? &T->GetRunOutcome() : nullptr;
	const bool bTime = O && O->FailReason == ERunFailReason::OutOfTime;
	V.TitleUiId = FName(bTime ? TEXT("UI_FAIL_TITLE_TIME") : TEXT("UI_FAIL_TITLE_BOOM"));
	V.SubUiId = FName(bTime ? TEXT("UI_FAIL_SUB_TIME") : TEXT("UI_FAIL_SUB_BOOM"));
	V.Stars = 1;
	V.ScrapKept = O ? O->ScrapCollected : 0;
	return V;
}

// ------------------------------------------------------------------------------------------------ Garage and Profile

bool FMenuFlow::OpenGarage()
{
	if (Screen != EMenuScreen::RouteMap || !Idle()) { return false; }
	GarageTab = EGarageTab::Upgrades;
	GoTo(EMenuScreen::Garage);
	return true;
}

bool FMenuFlow::SetGarageTab(EGarageTab Tab)
{
	if (Screen != EMenuScreen::Garage || !Idle()) { return false; }
	GarageTab = Tab;
	return true;
}

TArray<FUpgradeRowView> FMenuFlow::GetUpgradeRows() const
{
	const UStarcrustSaveGame& P = FProfileStore::Get();
	TArray<FUpgradeRowView> Rows;
	for (int32 i = 0; i < MetaCounts::NumUpgrades; ++i)
	{
		FUpgradeRowView R;
		R.Id = static_cast<EUpgradeId>(i);
		R.NameUiId = FName(UpgradeNameId(R.Id));
		R.MaxLevel = FMetaRules::MaxUpgradeLevel;
		R.Level = P.UpgradeLevels.IsValidIndex(i) ? P.UpgradeLevels[i] : 0;
		R.bMaxed = R.Level >= R.MaxLevel;
		if (!R.bMaxed)
		{
			R.EffectUiId = FName(*(FString(UpgradeNameId(R.Id)) + TEXT("_EFFECT")));
			R.NextPrice = FMetaRules::UpgradePrice(R.Level + 1);
			R.bCanBuy = P.Cheddar >= R.NextPrice;
			R.NeedMore = FMath::Max(0, R.NextPrice - P.Cheddar);
		}
		Rows.Add(R);
	}
	return Rows;
}

TArray<FItemRowView> FMenuFlow::GetItemRows(ECosmeticGroup Group) const
{
	const UStarcrustSaveGame& P = FProfileStore::Get();
	TArray<FItemRowView> Rows;
	auto Make = [&](FName Id, int32 Price)
	{
		FItemRowView R;
		R.Id = Id;
		R.Group = Group;
		R.Price = Price;
		if (P.GetEquippedCosmetic(Group) == Id) { R.State = ECosmeticState::Equipped; }
		else if (P.IsCosmeticOwned(Id) || Price == 0) { R.State = ECosmeticState::Owned; }
		else { R.State = ECosmeticState::Buy; }
		if (R.State == ECosmeticState::Buy)
		{
			R.bCanBuy = P.Cheddar >= Price;
			R.NeedMore = FMath::Max(0, Price - P.Cheddar);
		}
		Rows.Add(R);
	};
	Make(FMetaRules::GetDefaultCosmetic(Group), 0);
	for (const FCosmeticDef& D : FMetaRules::GetCosmeticCatalogue())
	{
		if (D.Group == Group) { Make(D.Id, D.Price); }
	}
	return Rows;
}

FSellView FMenuFlow::GetSellView() const
{
	FSellView V = LastSale;
	V.Scrap = FProfileStore::Get().ScrapInHold;
	V.Value = V.Scrap;
	V.bEmpty = V.Scrap <= 0;
	return V;
}

bool FMenuFlow::BuyUpgrade(EUpgradeId Id)
{
	if (Screen != EMenuScreen::Garage || !Idle()) { return false; }
	const UStarcrustSaveGame& P = FProfileStore::Get();
	const int32 Level = P.GetUpgradeLevel(Id);
	if (Level >= FMetaRules::MaxUpgradeLevel || P.Cheddar < FMetaRules::UpgradePrice(Level + 1)) { return false; }
	PendingUpgrade = Id;
	OpenConfirm = EMenuConfirm::BuyUpgrade;
	return true;
}

bool FMenuFlow::BuyCosmetic(FName Id)
{
	if (Screen != EMenuScreen::Garage || !Idle()) { return false; }
	const UStarcrustSaveGame& P = FProfileStore::Get();
	FCosmeticDef Def;
	if (!FMetaRules::FindCosmetic(Id, Def) || Def.Price <= 0 || P.IsCosmeticOwned(Id) || P.Cheddar < Def.Price) { return false; }
	PendingCosmetic = Id;
	OpenConfirm = EMenuConfirm::BuyCosmetic;
	return true;
}

bool FMenuFlow::Equip(FName Id)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Garage || !Idle()) { return false; }
	if (FProfileStore::Get().EquipCosmetic(Id) != EGarageResult::Ok) { return false; }
	AddToast(FName(TEXT("UI_MENU_GARAGE_EQUIPPED_TOAST")), CosmeticNameUiId(Id));
	return true;
}

int32 FMenuFlow::SellScrap()
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Garage || !Idle()) { return 0; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	const int32 Scrap = P.ScrapInHold;
	if (Scrap <= 0) { return 0; }
	const int32 Gained = P.SellAllScrap();
	FStarcrustAudio::PlaySfx(FName(TEXT("SFX_UI_SCRAP_SELL")));
	LastSale.bHasResult = true;
	LastSale.SoldScrap = Scrap;
	LastSale.SoldCheddar = Gained;
	return Gained;
}

bool FMenuFlow::OpenProfile()
{
	if (Screen != EMenuScreen::RouteMap || !Idle()) { return false; }
	GoTo(EMenuScreen::Profile);
	return true;
}

FProfileView FMenuFlow::GetProfileView() const
{
	const UStarcrustSaveGame& P = FProfileStore::Get();
	FProfileView V;
	V.Name = P.CourierName;
	const int32 Rank = FMetaRules::RankFor(P.TotalCheddarEarned);
	V.RankUiId = RankId(Rank);
	V.Rating = P.GetDriverRating();
	const int32 N = P.Reviews.Num();
	if (N > 0 && !P.Reviews[N - 1].bPlaceholder)
	{
		const float Before = RatingOf(P.Reviews, N - 1);
		V.Trend = V.Rating > Before + 0.0001f ? 1 : (V.Rating < Before - 0.0001f ? -1 : 0);
	}
	for (int32 i = N - 1; i >= 0 && V.Recent.Num() < FMetaRules::RatingWindow; --i) { V.Recent.Add(P.Reviews[i]); }
	V.bHasBestWorst = P.bHasBestWorst;
	V.Best = P.BestReview;
	V.Worst = P.WorstReview;
	V.Tunnels = P.Tunnels;
	V.TotalEarned = P.TotalCheddarEarned;
	V.NextRankNeed = Rank < 4 ? FMath::Max(0, FMetaRules::GetTuning().RankThresholds[Rank] - P.TotalCheddarEarned) : 0;
	V.bTopRated = V.Rating >= 4.5f - 0.00001f;
	V.bHrHat = V.Rating < 2.f;
	return V;
}

bool FMenuFlow::RenameCourier(const FString& Name)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Profile || !Idle()) { return false; }
	const FString Trimmed = Name.TrimStartAndEnd();
	if (Trimmed.IsEmpty()) { return false; }
	FProfileStore::Get().CourierName = Trimmed;
	FProfileStore::SaveActive();
	return true;
}

// ------------------------------------------------------------------------------------------------ Options

float FMenuFlow::GetOption(EMenuOption O) const
{
	const FStarcrustSettings& S = FProfileStore::Get().Settings;
	switch (O)
	{
	case EMenuOption::MusicVolume: return S.MusicVolume;
	case EMenuOption::EffectsVolume: return S.EffectsVolume;
	case EMenuOption::InvertY: return S.bInvertY ? 1.f : 0.f;
	case EMenuOption::ReticleNudge: return S.bReticleNudge ? 1.f : 0.f;
	case EMenuOption::BulletTime: return S.bBulletTime ? 1.f : 0.f;
	case EMenuOption::ReduceShake: return S.bReduceShake ? 1.f : 0.f;
	case EMenuOption::ReduceBlur: return S.bReduceBlur ? 1.f : 0.f;
	case EMenuOption::GraphicsPreset: return static_cast<float>(static_cast<int32>(S.GraphicsPreset));
	case EMenuOption::VSync: return S.bVSync ? 1.f : 0.f;
	case EMenuOption::FrameCap: return static_cast<float>(S.FrameCapFps);
	case EMenuOption::PerfOverlay: return S.bShowPerfOverlay ? 1.f : 0.f;
	}
	return 0.f;
}

bool FMenuFlow::SetOption(EMenuOption O, float Value, bool bCommit)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Options || !Idle()) { return false; }
	FStarcrustSettings S = FProfileStore::Get().Settings;
	const bool bOn = Value >= 0.5f;
	switch (O)
	{
	case EMenuOption::MusicVolume: S.MusicVolume = FMath::Clamp(Value, 0.f, 1.f); break;
	case EMenuOption::EffectsVolume: S.EffectsVolume = FMath::Clamp(Value, 0.f, 1.f); break;
	case EMenuOption::InvertY: S.bInvertY = bOn; break;
	case EMenuOption::ReticleNudge: S.bReticleNudge = bOn; break;
	case EMenuOption::BulletTime: S.bBulletTime = bOn; break;
	case EMenuOption::ReduceShake: S.bReduceShake = bOn; break;
	case EMenuOption::ReduceBlur: S.bReduceBlur = bOn; break;
	case EMenuOption::GraphicsPreset: S.GraphicsPreset = static_cast<EGfxPreset>(FMath::Clamp(FMath::RoundToInt(Value), 0, 3)); break;
	case EMenuOption::VSync: S.bVSync = bOn; break;
	case EMenuOption::FrameCap: S.FrameCapFps = GraphicsRules::ClampFrameCap(FMath::RoundToInt(Value)); break;
	case EMenuOption::PerfOverlay: S.bShowPerfOverlay = bOn; break;
	}
	FStarcrustAudio::SetVolumes(S.MusicVolume, S.EffectsVolume);   // the sound classes follow the sliders at once
	if (O == EMenuOption::GraphicsPreset || O == EMenuOption::VSync || O == EMenuOption::FrameCap) { GraphicsRules::Apply(S); }   // applied at once, also while dragging
	const FStarcrustSettings& Old = FProfileStore::Get().Settings;
	const bool bSame = FMath::IsNearlyEqual(S.MusicVolume, Old.MusicVolume) && FMath::IsNearlyEqual(S.EffectsVolume, Old.EffectsVolume) && S.bInvertY == Old.bInvertY
		&& S.bReticleNudge == Old.bReticleNudge && S.bBulletTime == Old.bBulletTime && S.bReduceShake == Old.bReduceShake && S.bReduceBlur == Old.bReduceBlur
		&& S.GraphicsPreset == Old.GraphicsPreset && S.bVSync == Old.bVSync && S.FrameCapFps == Old.FrameCapFps && S.bShowPerfOverlay == Old.bShowPerfOverlay;
	if (bSame)
	{
		if (bCommit && bOptionPending) { return CommitOption(O); }
		return true;
	}
	if (!bCommit)
	{
		FProfileStore::Get().Settings = S;   // a slider drag: in memory only, the release saves
		bOptionPending = true;
		return true;
	}
	bOptionPending = false;
	if (OptionsReturn == EMenuScreen::Title && !FProfileStore::HasSave())
	{
		// No game exists yet: keep the choice in memory (the new game saves it), never create a save file from the Options screen.
		FProfileStore::Get().Settings = S;
		return true;
	}
	FProfileStore::Get().SetSettings(S);
	return true;
}

bool FMenuFlow::CommitOption(EMenuOption)
{
	FSaveSync Sync(*this);
	if (Screen != EMenuScreen::Options || !Idle()) { return false; }
	if (!bOptionPending) { return true; }
	bOptionPending = false;
	if (OptionsReturn == EMenuScreen::Title && !FProfileStore::HasSave()) { return true; }   // no game yet: the new game saves it
	FProfileStore::Get().SetSettings(FProfileStore::Get().Settings);
	return true;
}

void FMenuFlow::ApplySettingsToPawn(ACrustBucketPawn& Pawn, const FStarcrustSettings& S)
{
	Pawn.bReticleNudgeEnabled = S.bReticleNudge;
	Pawn.bSlowMoEnabled = S.bBulletTime;
	Pawn.bReticleInvertY = S.bInvertY;
}

FName FMenuFlow::UpgradeNameUiId(EUpgradeId Id)
{
	return FName(UpgradeNameId(Id));
}

FName FMenuFlow::CosmeticNameUiId(FName Id)
{
	struct FEntry { const TCHAR* Cosmetic; const TCHAR* Ui; };
	static const FEntry Table[] = {
		{ TEXT("Paint_PlorzodOrange"), TEXT("UI_COS_STOCK_PAINT") }, { TEXT("Decal_None"), TEXT("UI_COS_STOCK_DECAL") }, { TEXT("Trail_Standard"), TEXT("UI_COS_STOCK_TRAIL") },
		{ TEXT("Topper_Plorzod"), TEXT("UI_COS_STOCK_TOPPER") }, { TEXT("Laser_Red"), TEXT("UI_COS_STOCK_LASER") },
		{ TEXT("Paint_TomatoRed"), TEXT("UI_COS_TOMATO_NAME") }, { TEXT("Paint_CheeseWedge"), TEXT("UI_COS_CHEESE_NAME") }, { TEXT("Paint_HotFlames"), TEXT("UI_COS_FLAMES_NAME") },
		{ TEXT("Paint_GoldCrust"), TEXT("UI_COS_GOLD_NAME") }, { TEXT("Decal_HowsMyDriving"), TEXT("UI_COS_DRIVING_NAME") }, { TEXT("Decal_PeppyMascot"), TEXT("UI_COS_MASCOT_NAME") },
		{ TEXT("Trail_MeltedCheese"), TEXT("UI_COS_TRAIL_CHEESE_NAME") }, { TEXT("Trail_Confetti"), TEXT("UI_COS_CONFETTI_NAME") }, { TEXT("Topper_SpinningSlice"), TEXT("UI_COS_SLICE_NAME") },
		{ TEXT("Topper_NeonOpen24"), TEXT("UI_COS_NEON_NAME") }, { TEXT("Laser_BasilGreen"), TEXT("UI_COS_BASIL_NAME") }, { TEXT("Laser_RainbowZap"), TEXT("UI_COS_RAINBOW_NAME") } };
	for (const FEntry& E : Table) { if (Id == FName(E.Cosmetic)) { return FName(E.Ui); } }
	return Id;
}
