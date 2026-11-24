#pragma once

#include "CoreMinimal.h"

/** Why a tunnel run failed (Design Doc: Hull and fail states). Captured is used by the later heat task. */
enum class ERunFailReason : uint8
{
	None,
	BlownUp,
	Captured,
	OutOfTime,
};

/** What the rating system reads: one per run. */
struct FTunnelRunOutcome
{
	/** The run ended, by a fail or a delivery. */
	bool bFinished = false;
	bool bFailed = false;
	/** Flew through the drop ring before the timer ran out. */
	bool bDelivered = false;
	ERunFailReason FailReason = ERunFailReason::None;
	/** 1 when failed (a fail is always 1 star). A delivery's stars come from the score (T-060). */
	int32 Stars = 0;
	/** 0 when failed. */
	int32 Payout = 0;
	float HullLeft = 0.f;
	float SecondsRemaining = 0.f;
	/** The highest heat of the run (T-056), set when the run ends. */
	float HeatPeak = 0.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTunnelRunFailed, const FTunnelRunOutcome&);
