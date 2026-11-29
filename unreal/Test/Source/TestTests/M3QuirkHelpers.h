// T-103 (code task T-104): customer quirk scoring. Spec: design_doc "Rating and reviews" customer-type bullet, Director decision: each quirk shifts what matters but keeps the plain star bars reachable.
//   Score = TimeLeftSec x TimePointsPerSec x TimeMult + PizzaCondition x ConditionPoints x ConditionMult   (defaults 6 and 300)
//     none / Big Spender / Cheapskate / Sleepy Hermit: 1 / 1        Clock-Watcher: 2 / 0.5        Critic: 0.5 / 2        Hangry Hordes: time x1, condition counts as 1.0 whatever the damage
//   Sleepy Hermit +10 s on the timer and Cheapskate thresholds x1.1 are unchanged (HermitExtraSeconds, CheapskateThresholdScale).
//
// API CONTRACT (QA's names; the Programmer matches them or tells QA in a task note). All are new UPROPERTYs on FRunScoreTuning (RunScoring.h), EditAnywhere, defaults as below:
//   float ClockWatcherTimeMult = 2.f;        float ClockWatcherConditionMult = 0.5f;
//   float CriticTimeMult = 0.5f;             float CriticConditionMult = 2.f;
//   bool  bHangryHordesPerfectCondition = true;      // true: the Hangry Hordes' condition term uses condition 1.0 (x ConditionPoints); false: the real condition (plain).
// FRunScoring::ComputeScore applies them (Terms.Time and Terms.Condition are AFTER the quirk; Total = sum). The run (ATunnelTrack, using its ScoreTuning) must produce the same terms in FTunnelRunOutcome
// (ScoreTime, ScoreCondition, Score). The input condition is clamped to 0..1 BEFORE the multiplier (a condition of 2 under Critic is 1 x 300 x 2 = 600).
// NOT specified (Director to say): whether O.PizzaCondition on the outcome / review shows the real condition for Hangry Hordes (tests pin only the score terms).
#pragma once

#include "RatingTestHelpers.h"
#include "RunScoring.h"

namespace M3Quirk
{
	inline FRunScoreInput In(ECustomerType C, float Left, float Condition)
	{
		FRunScoreInput I;
		I.SecondsLeft = Left; I.PizzaCondition = Condition; I.Customer = C;
		return I;
	}
}
