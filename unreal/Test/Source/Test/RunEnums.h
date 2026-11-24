#pragma once

#include "CoreMinimal.h"
#include "RunEnums.generated.h"

/** The reviewer types (Story Bible: Recurring customer types). None = no quirk. */
UENUM(BlueprintType)
enum class ECustomerType : uint8
{
	None,
	ClockWatcher,
	BigSpender,
	Critic,
	Cheapskate,
	HangryHordes,
	SleepyHermit
};

/** Sets the fare of a tunnel: Easy 100, Medium 200, Hard 400 Cheddar. */
UENUM(BlueprintType)
enum class ETunnelDifficulty : uint8
{
	Easy,
	Medium,
	Hard
};
