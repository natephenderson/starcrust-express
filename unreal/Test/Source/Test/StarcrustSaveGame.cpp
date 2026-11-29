#include "StarcrustSaveGame.h"
#include "MetaRules.h"
#include "ProfileStore.h"
#include "RunScoring.h"
#include "CrustBucketHUD.h"
#include "UObject/UnrealType.h"

UStarcrustSaveGame::UStarcrustSaveGame()
{
	ResetToNewGame();
}

void UStarcrustSaveGame::ResetToNewGame()
{
	SaveVersion = CurrentVersion;
	CourierName = ACrustBucketHUD::GetUIText(TEXT("UI_TITLE_NAME_DEFAULT"));
	Cheddar = 0;
	TotalCheddarEarned = 0;
	ScrapInHold = 0;
	Tunnels.Init(FTunnelRecord(), MetaCounts::NumTunnels);
	Tunnels[0].bUnlocked = true;
	Reviews.Reset();
	for (int32 i = 0; i < FMetaRules::RatingStartPlaceholders; ++i)
	{
		FReviewRecord R;
		R.Stars = 3;
		R.bPlaceholder = true;
		Reviews.Add(R);
	}
	BestReview = FReviewRecord();
	WorstReview = FReviewRecord();
	bHasBestWorst = false;
	StoredDriverRating = 3.f;
	UpgradeLevels.Init(0, MetaCounts::NumUpgrades);
	OwnedCosmetics.Reset();
	EquippedCosmetics.Reset();
	for (int32 G = 0; G < MetaCounts::NumGroups; ++G)
	{
		const FName Default = FMetaRules::GetDefaultCosmetic(static_cast<ECosmeticGroup>(G));
		OwnedCosmetics.Add(Default);
		EquippedCosmetics.Add(Default);
	}
	Settings = FStarcrustSettings();
	HintsShown.Reset();
}

void UStarcrustSaveGame::CopyFrom(const UStarcrustSaveGame& Other)
{
	for (TFieldIterator<FProperty> It(UStarcrustSaveGame::StaticClass()); It; ++It)
	{
		if (It->GetOwnerClass() == UStarcrustSaveGame::StaticClass())
		{
			It->CopyCompleteValue_InContainer(this, &Other);
		}
	}
	Normalize();
}

void UStarcrustSaveGame::Normalize()
{
	while (Tunnels.Num() < MetaCounts::NumTunnels) { Tunnels.Add(FTunnelRecord()); }
	Tunnels[0].bUnlocked = true;
	while (UpgradeLevels.Num() < MetaCounts::NumUpgrades) { UpgradeLevels.Add(0); }
	for (int32& L : UpgradeLevels) { L = FMath::Clamp(L, 0, FMetaRules::MaxUpgradeLevel); }
	while (EquippedCosmetics.Num() < MetaCounts::NumGroups)
	{
		EquippedCosmetics.Add(FMetaRules::GetDefaultCosmetic(static_cast<ECosmeticGroup>(EquippedCosmetics.Num())));
	}
	for (int32 G = 0; G < MetaCounts::NumGroups; ++G)
	{
		OwnedCosmetics.AddUnique(FMetaRules::GetDefaultCosmetic(static_cast<ECosmeticGroup>(G)));
	}
}

float UStarcrustSaveGame::GetDriverRating() const
{
	const int32 Count = FMath::Min(Reviews.Num(), FMetaRules::RatingWindow);
	if (Count == 0) { return 3.f; }
	int32 Sum = 0;
	for (int32 i = Reviews.Num() - Count; i < Reviews.Num(); ++i) { Sum += Reviews[i].Stars; }
	return static_cast<float>(Sum) / Count;
}

void UStarcrustSaveGame::AddReview(const FReviewRecord& InReview)
{
	FReviewRecord R = InReview;
	R.Stars = FMath::Clamp(R.Stars, 1, 5);
	Reviews.Add(R);
	while (Reviews.Num() > FMetaRules::MaxStoredReviews) { Reviews.RemoveAt(0); }
	if (!R.bPlaceholder)
	{
		if (!bHasBestWorst) { BestReview = R; WorstReview = R; bHasBestWorst = true; }
		else
		{
			if (R.Stars > BestReview.Stars) { BestReview = R; }
			if (R.Stars < WorstReview.Stars) { WorstReview = R; }
		}
	}
}

int32 UStarcrustSaveGame::GetTotalBestStars() const
{
	int32 Total = 0;
	for (const FTunnelRecord& T : Tunnels) { Total += T.BestStars; }
	return Total;
}

bool UStarcrustSaveGame::IsTunnelUnlocked(ETunnelId Tunnel) const
{
	const int32 Ix = static_cast<int32>(Tunnel);
	return Tunnels.IsValidIndex(Ix) && Tunnels[Ix].bUnlocked;
}

FRunApplyResult UStarcrustSaveGame::ApplyRunOutcome(ETunnelId Tunnel, const FTunnelRunOutcome& O)
{
	FRunApplyResult Result;
	if (!O.bDelivered && !O.bFailed) { return Result; }
	Normalize();
	FTunnelRecord& Rec = Tunnels[FMath::Clamp(static_cast<int32>(Tunnel), 0, MetaCounts::NumTunnels - 1)];

	FReviewRecord R;
	R.Tunnel = Tunnel;
	R.Customer = O.CustomerType;
	R.TimeLeftSec = O.SecondsRemaining;
	R.PizzaCondition = O.PizzaCondition;
	if (!O.CommentId.IsNone()) { R.CommentIds.Add(O.CommentId); }
	R.TagIds = O.Tags;

	ScrapInHold += FMath::Max(0, O.ScrapCollected);
	if (O.bDelivered)
	{
		Cheddar += O.Payout;
		TotalCheddarEarned += O.Payout;
		R.Stars = O.Stars;
		const bool bFirst = Rec.Deliveries == 0;
		const bool bMoreStars = O.Stars > Rec.BestStars;
		const bool bFaster = O.ElapsedSec > 0.f && (Rec.BestTimeSec <= 0.f || O.ElapsedSec < Rec.BestTimeSec);
		Result.bNewBest = bFirst || bMoreStars || bFaster;
		++Rec.Deliveries;
		Rec.BestStars = FMath::Max(Rec.BestStars, O.Stars);
		Rec.BestScore = FMath::Max(Rec.BestScore, O.Score);
		if (bFaster) { Rec.BestTimeSec = O.ElapsedSec; }
	}
	else
	{
		// A fail is Stars 0 on the card but a 1-star review in the rating.
		R.Stars = 1;
		++Rec.Fails;
	}
	AddReview(R);

	const int32 Total = GetTotalBestStars();
	for (int32 i = 0; i < MetaCounts::NumTunnels; ++i)
	{
		if (!Tunnels[i].bUnlocked && FMetaRules::UnlockStarsNeeded(static_cast<ETunnelId>(i)) <= Total)
		{
			Tunnels[i].bUnlocked = true;
			Result.NewlyUnlocked.Add(static_cast<ETunnelId>(i));
		}
	}
	return Result;
}

int32 UStarcrustSaveGame::GetUpgradeLevel(EUpgradeId Id) const
{
	const int32 Ix = static_cast<int32>(Id);
	return UpgradeLevels.IsValidIndex(Ix) ? UpgradeLevels[Ix] : 0;
}

EGarageResult UStarcrustSaveGame::BuyUpgrade(EUpgradeId Id)
{
	Normalize();
	const int32 Ix = static_cast<int32>(Id);
	const int32 Level = UpgradeLevels[Ix];
	if (Level >= FMetaRules::MaxUpgradeLevel) { return EGarageResult::MaxLevel; }
	const int32 Price = FMetaRules::UpgradePrice(Level + 1);
	if (Cheddar < Price) { return EGarageResult::NotEnoughCheddar; }
	Cheddar -= Price;
	UpgradeLevels[Ix] = Level + 1;
	FProfileStore::AutosaveIfActive(this);
	return EGarageResult::Ok;
}

int32 UStarcrustSaveGame::SellAllScrap()
{
	if (ScrapInHold <= 0) { return 0; }
	const int32 Gained = FRunScoring::ScrapToCheddar(ScrapInHold);
	Cheddar += Gained;
	TotalCheddarEarned += Gained;
	ScrapInHold = 0;
	FProfileStore::AutosaveIfActive(this);
	return Gained;
}

EGarageResult UStarcrustSaveGame::BuyCosmetic(FName Id)
{
	Normalize();
	FCosmeticDef Def;
	const bool bForSale = FMetaRules::GetCosmeticCatalogue().ContainsByPredicate([Id](const FCosmeticDef& D) { return D.Id == Id; });
	if (!bForSale || !FMetaRules::FindCosmetic(Id, Def)) { return EGarageResult::UnknownItem; }
	if (IsCosmeticOwned(Id)) { return EGarageResult::AlreadyOwned; }
	if (Cheddar < Def.Price) { return EGarageResult::NotEnoughCheddar; }
	Cheddar -= Def.Price;
	OwnedCosmetics.Add(Id);
	EquippedCosmetics[static_cast<int32>(Def.Group)] = Id;
	FProfileStore::AutosaveIfActive(this);
	return EGarageResult::Ok;
}

EGarageResult UStarcrustSaveGame::EquipCosmetic(FName Id)
{
	Normalize();
	FCosmeticDef Def;
	if (!FMetaRules::FindCosmetic(Id, Def)) { return EGarageResult::UnknownItem; }
	if (!IsCosmeticOwned(Id)) { return EGarageResult::NotOwned; }
	EquippedCosmetics[static_cast<int32>(Def.Group)] = Id;
	FProfileStore::AutosaveIfActive(this);
	return EGarageResult::Ok;
}

bool UStarcrustSaveGame::IsCosmeticOwned(FName Id) const
{
	return OwnedCosmetics.Contains(Id);
}

FName UStarcrustSaveGame::GetEquippedCosmetic(ECosmeticGroup Group) const
{
	const int32 Ix = static_cast<int32>(Group);
	return EquippedCosmetics.IsValidIndex(Ix) ? EquippedCosmetics[Ix] : FMetaRules::GetDefaultCosmetic(Group);
}

void UStarcrustSaveGame::SetSettings(const FStarcrustSettings& NewSettings)
{
	Settings = NewSettings;
	FProfileStore::AutosaveIfActive(this);
}
