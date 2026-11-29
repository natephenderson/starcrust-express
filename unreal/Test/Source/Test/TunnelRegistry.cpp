#include "TunnelRegistry.h"
#include "MetaRules.h"
#include "RunScoring.h"

const TArray<FTunnelInfo>& FTunnelRegistry::GetAll()
{
	static TArray<FTunnelInfo> All;
	if (All.Num() == 0)
	{
		auto Add = [&](ETunnelId Id, const TCHAR* Name, const TCHAR* Desc, const TCHAR* Junction, const TCHAR* Map, ETunnelDifficulty D, std::initializer_list<ECustomerType> Roster)
		{
			FTunnelInfo I;
			I.Id = Id;
			I.NameUiId = Name; I.DescUiId = Desc; I.JunctionUiId = Junction;
			I.MapPath = Map;
			I.Difficulty = D;
			I.Fare = FRunScoring::FareFor(D);
			I.UnlockStars = FMetaRules::UnlockStarsNeeded(Id);
			I.Roster = TArray<ECustomerType>(Roster);
			All.Add(I);
		};
		Add(ETunnelId::CheddarReachRun, TEXT("UI_TUNNEL_CHEDDAR_NAME"), TEXT("UI_TUNNEL_CHEDDAR_DESC"), TEXT("UI_JUNCTION_CRUST_NAME"), TEXT("/Game/Maps/T2_TunnelGreybox"), ETunnelDifficulty::Easy, {});
		Add(ETunnelId::SauceNebulaBypass, TEXT("UI_TUNNEL_SAUCE_NAME"), TEXT("UI_TUNNEL_SAUCE_DESC"), TEXT("UI_JUNCTION_MOZZARELLA_NAME"), TEXT("/Game/Maps/M3_SauceNebulaBypass"), ETunnelDifficulty::Medium,
			{ ECustomerType::ClockWatcher, ECustomerType::SleepyHermit, ECustomerType::Critic, ECustomerType::Cheapskate });
		Add(ETunnelId::PepperoniRingsLoop, TEXT("UI_TUNNEL_RINGS_NAME"), TEXT("UI_TUNNEL_RINGS_DESC"), TEXT("UI_JUNCTION_STUFFED_NAME"), TEXT("/Game/Maps/M3_PepperoniRingsLoop"), ETunnelDifficulty::Hard,
			{ ECustomerType::BigSpender, ECustomerType::Critic, ECustomerType::HangryHordes, ECustomerType::Cheapskate });
		FTunnelInfo Gap;
		Gap.NameUiId = TEXT("UI_TUNNEL_GAP_NAME"); Gap.DescUiId = TEXT("UI_TUNNEL_GAP_DESC"); Gap.JunctionUiId = TEXT("UI_JUNCTION_GORGONZOLA_NAME");
		Gap.bComingSoon = true;
		All.Add(Gap);
	}
	return All;
}

const FTunnelInfo* FTunnelRegistry::Find(ETunnelId Id)
{
	for (const FTunnelInfo& I : GetAll()) { if (!I.bComingSoon && I.Id == Id) { return &I; } }
	return nullptr;
}

const TArray<ECustomerType>& FTunnelRegistry::GetRoster(ETunnelId Id)
{
	static const TArray<ECustomerType> Empty;
	const FTunnelInfo* I = Find(Id);
	return I ? I->Roster : Empty;
}

ECustomerType FTunnelRegistry::PickCustomer(ETunnelId Id, float Roll01)
{
	const TArray<ECustomerType>& R = GetRoster(Id);
	if (R.Num() == 0) { return ECustomerType::None; }
	const float Roll = FMath::Clamp(Roll01, 0.f, 1.f);
	return R[FMath::Clamp(FMath::FloorToInt(Roll * R.Num()), 0, R.Num() - 1)];
}

FName FTunnelRegistry::QuirkUiId(ECustomerType Customer)
{
	switch (Customer)
	{
	case ECustomerType::ClockWatcher: return TEXT("UI_CUSTTYPE_CLOCK_QUIRK");
	case ECustomerType::BigSpender: return TEXT("UI_CUSTTYPE_SPENDER_QUIRK");
	case ECustomerType::Critic: return TEXT("UI_CUSTTYPE_CRITIC_QUIRK");
	case ECustomerType::Cheapskate: return TEXT("UI_CUSTTYPE_CHEAP_QUIRK");
	case ECustomerType::HangryHordes: return TEXT("UI_CUSTTYPE_HORDES_QUIRK");
	case ECustomerType::SleepyHermit: return TEXT("UI_CUSTTYPE_HERMIT_QUIRK");
	default: return TEXT("UI_CUSTTYPE_NONE_QUIRK");
	}
}
