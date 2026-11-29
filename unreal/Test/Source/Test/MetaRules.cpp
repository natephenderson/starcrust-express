#include "MetaRules.h"

FMetaTuning& FMetaRules::GetTuning()
{
	static FMetaTuning Tuning;
	return Tuning;
}

int32 FMetaRules::UpgradePrice(int32 TargetLevel)
{
	if (TargetLevel < 1 || TargetLevel > MaxUpgradeLevel) { return 0; }
	return GetTuning().UpgradePrices[TargetLevel - 1];
}

const TArray<FCosmeticDef>& FMetaRules::GetCosmeticCatalogue()
{
	static TArray<FCosmeticDef> Catalogue;
	if (Catalogue.Num() == 0)
	{
		auto Add = [](const TCHAR* Id, ECosmeticGroup Group, int32 Price)
		{
			FCosmeticDef D;
			D.Id = FName(Id); D.Group = Group; D.Price = Price;
			Catalogue.Add(D);
		};
		Add(TEXT("Paint_TomatoRed"), ECosmeticGroup::Paint, 100);
		Add(TEXT("Paint_CheeseWedge"), ECosmeticGroup::Paint, 200);
		Add(TEXT("Paint_HotFlames"), ECosmeticGroup::Paint, 450);
		Add(TEXT("Paint_GoldCrust"), ECosmeticGroup::Paint, 1500);
		Add(TEXT("Decal_HowsMyDriving"), ECosmeticGroup::Decal, 120);
		Add(TEXT("Decal_PeppyMascot"), ECosmeticGroup::Decal, 250);
		Add(TEXT("Trail_MeltedCheese"), ECosmeticGroup::Trail, 300);
		Add(TEXT("Trail_Confetti"), ECosmeticGroup::Trail, 600);
		Add(TEXT("Topper_SpinningSlice"), ECosmeticGroup::Topper, 350);
		Add(TEXT("Topper_NeonOpen24"), ECosmeticGroup::Topper, 900);
		Add(TEXT("Laser_BasilGreen"), ECosmeticGroup::LaserColour, 150);
		Add(TEXT("Laser_RainbowZap"), ECosmeticGroup::LaserColour, 1000);
	}
	return Catalogue;
}

FName FMetaRules::GetDefaultCosmetic(ECosmeticGroup Group)
{
	switch (Group)
	{
	case ECosmeticGroup::Paint: return FName(TEXT("Paint_PlorzodOrange"));
	case ECosmeticGroup::Decal: return FName(TEXT("Decal_None"));
	case ECosmeticGroup::Trail: return FName(TEXT("Trail_Standard"));
	case ECosmeticGroup::Topper: return FName(TEXT("Topper_Plorzod"));
	default: return FName(TEXT("Laser_Red"));
	}
}

bool FMetaRules::FindCosmetic(FName Id, FCosmeticDef& Out)
{
	for (const FCosmeticDef& D : GetCosmeticCatalogue())
	{
		if (D.Id == Id) { Out = D; return true; }
	}
	for (int32 G = 0; G < MetaCounts::NumGroups; ++G)
	{
		const ECosmeticGroup Group = static_cast<ECosmeticGroup>(G);
		if (GetDefaultCosmetic(Group) == Id)
		{
			Out.Id = Id; Out.Group = Group; Out.Price = 0;
			return true;
		}
	}
	return false;
}

int32 FMetaRules::UnlockStarsNeeded(ETunnelId Tunnel)
{
	const int32 Ix = static_cast<int32>(Tunnel);
	return Ix >= 0 && Ix < MetaCounts::NumTunnels ? GetTuning().UnlockStars[Ix] : 0;
}

ETunnelId FMetaRules::TunnelFor(ETunnelDifficulty D)
{
	switch (D)
	{
	case ETunnelDifficulty::Medium: return ETunnelId::SauceNebulaBypass;
	case ETunnelDifficulty::Hard: return ETunnelId::PepperoniRingsLoop;
	default: return ETunnelId::CheddarReachRun;
	}
}

int32 FMetaRules::RankFor(int32 TotalCheddarEarned)
{
	int32 Rank = 0;
	for (int32 i = 0; i < 4; ++i)
	{
		if (TotalCheddarEarned >= GetTuning().RankThresholds[i]) { Rank = i + 1; }
	}
	return Rank;
}
