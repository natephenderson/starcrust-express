#pragma once

#include "CoreMinimal.h"
#include "RunEnums.h"
#include "ProfileTypes.h"

/** One card of the Route map (Design Doc: Tunnels (M3), Progression, Screens and flow (M3)). */
struct TEST_API FTunnelInfo
{
	ETunnelId Id = ETunnelId::CheddarReachRun;
	FName NameUiId, DescUiId, JunctionUiId;
	FString MapPath;
	ETunnelDifficulty Difficulty = ETunnelDifficulty::Easy;
	int32 Fare = 0;
	int32 UnlockStars = 0;
	bool bComingSoon = false;
	TArray<ECustomerType> Roster;
};

/** What the order card shows before launch. */
struct TEST_API FOrderCardInfo
{
	ETunnelId Tunnel = ETunnelId::CheddarReachRun;
	ECustomerType Customer = ECustomerType::None;
	FName CustomerUiId, QuirkUiId;
	int32 Fare = 0;
	float TimerSec = 0.f;
};

/** The route map's data: the three playable tunnels and the Gorgonzola Gap Coming Soon card (pure statics). */
struct TEST_API FTunnelRegistry
{
	/** Four entries in route order; the last one is Coming Soon. */
	static const TArray<FTunnelInfo>& GetAll();
	/** The playable three. Null for anything else. */
	static const FTunnelInfo* Find(ETunnelId Id);
	/** Cheddar: empty (plain score). */
	static const TArray<ECustomerType>& GetRoster(ETunnelId Id);
	/** Equal chances: roster[floor(Roll01 x N)], the roll clamped to 0..1. None for an empty roster. */
	static ECustomerType PickCustomer(ETunnelId Id, float Roll01);
	static FName QuirkUiId(ECustomerType Customer);
};
