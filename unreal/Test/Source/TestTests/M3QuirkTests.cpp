// T-103 (code task T-104): customer quirks keep the plain star bars reachable. See M3QuirkHelpers.h for the rule and the API contract.

#include "M3QuirkHelpers.h"
#include "M3Helpers.h"
using namespace RatingTest;
using namespace M3Quirk;

#define QRK_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, M3_FLAGS)

namespace
{
	/** The worked example: 12.5 s left, condition 0.8 -> plain 75 + 240. */
	constexpr float SecLeft = 12.5f, Cond = 0.8f;
}

QRK_TEST(FQrkDefaults, "Test.Customer.Quirk.TheMultipliersAreTunablesWithTheDesignDocDefaults")
bool FQrkDefaults::RunTest(const FString&)
{
	const FRunScoreTuning Tu;
	TestEqual(TEXT("Clock-Watcher time x2"), Tu.ClockWatcherTimeMult, 2.f);
	TestEqual(TEXT("Clock-Watcher condition x0.5"), Tu.ClockWatcherConditionMult, 0.5f);
	TestEqual(TEXT("Critic time x0.5"), Tu.CriticTimeMult, 0.5f);
	TestEqual(TEXT("Critic condition x2"), Tu.CriticConditionMult, 2.f);
	TestTrue(TEXT("Hangry Hordes perfect-condition rule is on"), Tu.bHangryHordesPerfectCondition);
	TestEqual(TEXT("Hermit +10 s unchanged"), Tu.HermitExtraSeconds, 10.f);
	TestEqual(TEXT("Cheapskate x1.1 unchanged"), Tu.CheapskateThresholdScale, 1.1f);
	return true;
}

QRK_TEST(FQrkNone, "Test.Customer.Quirk.NoCustomerBigSpenderCheapskateAndHermitScorePlain")
bool FQrkNone::RunTest(const FString&)
{
	for (ECustomerType C : { ECustomerType::None, ECustomerType::BigSpender, ECustomerType::Cheapskate, ECustomerType::SleepyHermit })
	{
		const FRunScoreTerms S = FRunScoring::ComputeScore(In(C, SecLeft, Cond));
		const FString N = CustomerName(C);
		TestNearlyEqual(*(N + TEXT(": time 12.5 x 6")), S.Time, 75.f, 0.01f);
		TestNearlyEqual(*(N + TEXT(": condition 0.8 x 300")), S.Condition, 240.f, 0.01f);
		TestNearlyEqual(*(N + TEXT(": total")), S.Total, 315.f, 0.01f);
	}
	return true;
}

QRK_TEST(FQrkClock, "Test.Customer.Quirk.ClockWatcherScoresTimeLeftTimes6Times2PlusConditionTimes300Times0Point5")
bool FQrkClock::RunTest(const FString&)
{
	const FRunScoreTerms S = FRunScoring::ComputeScore(In(ECustomerType::ClockWatcher, SecLeft, Cond));
	TestNearlyEqual(TEXT("Time 12.5 x 6 x 2"), S.Time, 150.f, 0.01f);
	TestNearlyEqual(TEXT("Condition 0.8 x 300 x 0.5"), S.Condition, 120.f, 0.01f);
	TestNearlyEqual(TEXT("Total"), S.Total, 270.f, 0.01f);
	TestNearlyEqual(TEXT("A perfect pizza and no time: 150"), FRunScoring::ComputeScore(In(ECustomerType::ClockWatcher, 0.f, 1.f)).Total, 150.f, 0.01f);
	TestNearlyEqual(TEXT("10 s and a ruined pizza: 120"), FRunScoring::ComputeScore(In(ECustomerType::ClockWatcher, 10.f, 0.f)).Total, 120.f, 0.01f);
	return true;
}

QRK_TEST(FQrkCritic, "Test.Customer.Quirk.CriticScoresTimeLeftTimes6Times0Point5PlusConditionTimes300Times2")
bool FQrkCritic::RunTest(const FString&)
{
	const FRunScoreTerms S = FRunScoring::ComputeScore(In(ECustomerType::Critic, SecLeft, Cond));
	TestNearlyEqual(TEXT("Time 12.5 x 6 x 0.5"), S.Time, 37.5f, 0.01f);
	TestNearlyEqual(TEXT("Condition 0.8 x 300 x 2"), S.Condition, 480.f, 0.01f);
	TestNearlyEqual(TEXT("Total"), S.Total, 517.5f, 0.01f);
	TestNearlyEqual(TEXT("A perfect pizza and no time: 600"), FRunScoring::ComputeScore(In(ECustomerType::Critic, 0.f, 1.f)).Total, 600.f, 0.01f);
	TestNearlyEqual(TEXT("10 s and a ruined pizza: 30"), FRunScoring::ComputeScore(In(ECustomerType::Critic, 10.f, 0.f)).Total, 30.f, 0.01f);
	return true;
}

QRK_TEST(FQrkHangry, "Test.Customer.Quirk.HangryHordesConditionCountsAsPerfectWhateverTheDamage")
bool FQrkHangry::RunTest(const FString&)
{
	for (const float C : { 1.f, 0.8f, 0.5f, 0.f })
	{
		const FRunScoreTerms S = FRunScoring::ComputeScore(In(ECustomerType::HangryHordes, SecLeft, C));
		TestNearlyEqual(*FString::Printf(TEXT("Condition %.1f: time unchanged (x1)"), C), S.Time, 75.f, 0.01f);
		TestNearlyEqual(*FString::Printf(TEXT("Condition %.1f: condition term is 300"), C), S.Condition, 300.f, 0.01f);
		TestNearlyEqual(*FString::Printf(TEXT("Condition %.1f: total 375"), C), S.Total, 375.f, 0.01f);
	}
	TestNearlyEqual(TEXT("No time and a smashed pizza still scores 300"), FRunScoring::ComputeScore(In(ECustomerType::HangryHordes, 0.f, 0.f)).Total, 300.f, 0.01f);
	return true;
}

QRK_TEST(FQrkClamp, "Test.Customer.Quirk.TheConditionIsClampedBeforeTheMultiplier")
bool FQrkClamp::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("Critic, condition 2: 600 not 1200"), FRunScoring::ComputeScore(In(ECustomerType::Critic, 0.f, 2.f)).Condition, 600.f, 0.01f);
	TestNearlyEqual(TEXT("Critic, condition -1: 0"), FRunScoring::ComputeScore(In(ECustomerType::Critic, 0.f, -1.f)).Condition, 0.f, 0.01f);
	TestNearlyEqual(TEXT("Clock-Watcher, condition 2: 150"), FRunScoring::ComputeScore(In(ECustomerType::ClockWatcher, 0.f, 2.f)).Condition, 150.f, 0.01f);
	return true;
}

QRK_TEST(FQrkTunable, "Test.Customer.Quirk.ChangingAMultiplierTunableChangesTheScore")
bool FQrkTunable::RunTest(const FString&)
{
	FRunScoreTuning Tu;
	Tu.ClockWatcherTimeMult = 3.f; Tu.ClockWatcherConditionMult = 1.f;
	FRunScoreTerms S = FRunScoring::ComputeScore(In(ECustomerType::ClockWatcher, SecLeft, Cond), Tu);
	TestNearlyEqual(TEXT("Clock-Watcher time x3"), S.Time, 225.f, 0.01f);
	TestNearlyEqual(TEXT("Clock-Watcher condition x1"), S.Condition, 240.f, 0.01f);
	Tu = FRunScoreTuning();
	Tu.CriticTimeMult = 1.f; Tu.CriticConditionMult = 3.f;
	S = FRunScoring::ComputeScore(In(ECustomerType::Critic, SecLeft, Cond), Tu);
	TestNearlyEqual(TEXT("Critic time x1"), S.Time, 75.f, 0.01f);
	TestNearlyEqual(TEXT("Critic condition x3"), S.Condition, 720.f, 0.01f);
	Tu = FRunScoreTuning();
	Tu.bHangryHordesPerfectCondition = false;
	S = FRunScoring::ComputeScore(In(ECustomerType::HangryHordes, SecLeft, Cond), Tu);
	TestNearlyEqual(TEXT("Hangry rule off: the real condition counts"), S.Condition, 240.f, 0.01f);
	// The quirk knobs do not leak into other customers.
	Tu = FRunScoreTuning();
	Tu.ClockWatcherTimeMult = 9.f; Tu.CriticConditionMult = 9.f;
	TestNearlyEqual(TEXT("A plain customer ignores the quirk tunables"), FRunScoring::ComputeScore(In(ECustomerType::None, SecLeft, Cond), Tu).Total, 315.f, 0.01f);
	// The multipliers scale the weights (they do not replace them).
	FRunScoreTuning W;
	W.TimePointsPerSec = 10.f; W.ConditionPoints = 100.f;
	TestNearlyEqual(TEXT("Critic with weights 10 and 100: 10 x 10 x 0.5 + 1 x 100 x 2"), FRunScoring::ComputeScore(In(ECustomerType::Critic, 10.f, 1.f), W).Total, 250.f, 0.01f);
	return true;
}

QRK_TEST(FQrkStarBars, "Test.Customer.Quirk.TheQuirksKeepThePlainStarBarsReachable")
bool FQrkStarBars::RunTest(const FString&)
{
	// A clean balanced run (20 s left, perfect pizza) is 420 plain. Each quirk stays near it, so the map's plain bars remain reachable for every customer.
	const float Plain = FRunScoring::ComputeScore(In(ECustomerType::None, 20.f, 1.f)).Total;
	for (ECustomerType C : { ECustomerType::ClockWatcher, ECustomerType::Critic, ECustomerType::HangryHordes })
	{
		const float Q = FRunScoring::ComputeScore(In(C, 20.f, 1.f)).Total;
		TestTrue(FString::Printf(TEXT("%s: a clean balanced run stays within 0.5x..1.6x the plain score (%.0f vs %.0f)"), CustomerName(C), Q, Plain), Q >= 0.5f * Plain && Q <= 1.6f * Plain);
	}
	// Cheapskate thresholds x1.1 still apply.
	const TArray<float> Th = { 100.f, 200.f, 300.f, 400.f };
	TestEqual(TEXT("Cheapskate: 439 is 4 stars"), FRunScoring::ComputeStars(439.f, Th, ECustomerType::Cheapskate), 4);
	TestEqual(TEXT("Cheapskate: 440 is 5 stars"), FRunScoring::ComputeStars(440.f, Th, ECustomerType::Cheapskate), 5);
	TestEqual(TEXT("Others: 400 is 5 stars"), FRunScoring::ComputeStars(400.f, Th, ECustomerType::Critic), 5);
	return true;
}

// ---------------------------------------------------------------- in a run

QRK_TEST(FQrkRunTerms, "Test.Customer.Quirk.Run.TheRunOutcomeUsesTheQuirkTermsOfItsCustomer")
bool FQrkRunTerms::RunTest(const FString&)
{
	struct FRow { ECustomerType C; float TM, CM; };
	const FRow Rows[] = { { ECustomerType::ClockWatcher, 2.f, 0.5f }, { ECustomerType::Critic, 0.5f, 2.f } };
	for (const FRow& Row : Rows)
	{
		FRunRig R(Row.C);
		if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
		R.T->StarThresholds = M3::ThresholdsFor(3);
		R.Start();
		R.W.Tick(1.f);
		R.P->ApplyHullDamage(25.f);
		const FTunnelRunOutcome& O = R.Deliver();
		const FString N = CustomerName(Row.C);
		if (!TestTrue(*(N + TEXT(": delivered")), O.bDelivered)) { continue; }
		TestNearlyEqual(*(N + TEXT(": time term = left x 6 x mult")), O.ScoreTime, O.SecondsRemaining * 6.f * Row.TM, 0.1f);
		TestNearlyEqual(*(N + TEXT(": condition term = condition x 300 x mult")), O.ScoreCondition, O.PizzaCondition * 300.f * Row.CM, 0.1f);
		TestNearlyEqual(*(N + TEXT(": score is the sum")), O.Score, O.ScoreTime + O.ScoreCondition, 0.1f);
	}
	return true;
}

QRK_TEST(FQrkRunTunnelTuning, "Test.Customer.Quirk.Run.TheTunnelsOwnScoreTuningDrivesTheQuirk")
bool FQrkRunTunnelTuning::RunTest(const FString&)
{
	FRunRig R(ECustomerType::Critic);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->ScoreTuning.CriticTimeMult = 1.f;
	R.T->ScoreTuning.CriticConditionMult = 1.f;
	R.T->StarThresholds = M3::ThresholdsFor(3);
	R.Start();
	R.W.Tick(1.f);
	const FTunnelRunOutcome& O = R.Deliver();
	TestNearlyEqual(TEXT("Time term follows the tunnel's tunable"), O.ScoreTime, O.SecondsRemaining * 6.f, 0.1f);
	TestNearlyEqual(TEXT("Condition term follows the tunnel's tunable"), O.ScoreCondition, O.PizzaCondition * 300.f, 0.1f);
	return true;
}

QRK_TEST(FQrkRunHangry, "Test.Customer.Quirk.Run.HangryHordesRunWithDamageStillScoresAPerfectConditionTerm")
bool FQrkRunHangry::RunTest(const FString&)
{
	FRunRig R(ECustomerType::HangryHordes);
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StarThresholds = M3::ThresholdsFor(3);
	R.Start();
	R.W.Tick(1.f);
	TestTrue(TEXT("Damage applies (set up)"), R.P->ApplyHullDamage(60.f));
	const FTunnelRunOutcome& O = R.Deliver();
	if (!TestTrue(TEXT("Delivered"), O.bDelivered)) { return false; }
	TestNearlyEqual(TEXT("Condition term is 300 with 60 damage taken"), O.ScoreCondition, 300.f, 0.1f);
	TestNearlyEqual(TEXT("Time term x1"), O.ScoreTime, O.SecondsRemaining * 6.f, 0.1f);
	TestNearlyEqual(TEXT("Score = time + 300"), O.Score, O.SecondsRemaining * 6.f + 300.f, 0.1f);
	return true;
}

QRK_TEST(FQrkRunPlain, "Test.Customer.Quirk.Run.APlainRunScoresSixPerSecondPlusThreeHundredTimesCondition")
bool FQrkRunPlain::RunTest(const FString&)
{
	FRunRig R;
	if (!TestTrue(TEXT("Rig"), R.Valid())) { return false; }
	R.T->StarThresholds = M3::ThresholdsFor(3);
	R.Start();
	R.W.Tick(1.f);
	R.P->ApplyHullDamage(25.f);
	const FTunnelRunOutcome& O = R.Deliver();
	TestNearlyEqual(TEXT("Time"), O.ScoreTime, O.SecondsRemaining * 6.f, 0.1f);
	TestNearlyEqual(TEXT("Condition"), O.ScoreCondition, O.PizzaCondition * 300.f, 0.1f);
	return true;
}

// ---------------------------------------------------------------- static: the T2 build script

namespace
{
	bool LoadProjectFile(FAutomationTestBase& T, const TCHAR* Rel, FString& Out)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), Rel));
		return T.TestTrue(*FString::Printf(TEXT("%s loads"), Rel), FFileHelper::LoadFileToString(Out, *Path));
	}
	FString Norm(const FString& S) { return S.Replace(TEXT("_"), TEXT("")).ToLower(); }
}

QRK_TEST(FQrkScriptNoRetired, "Test.Customer.Quirk.Script.BuildT2TunnelGreyboxDoesNotSetRetiredScoreProperties")
bool FQrkScriptNoRetired::RunTest(const FString&)
{
	FString Script, Layout;
	if (!LoadProjectFile(*this, TEXT("Scripts/build_t2_tunnel_greybox.py"), Script)) { return false; }
	if (!LoadProjectFile(*this, TEXT("Scripts/t2_layout.py"), Layout)) { return false; }
	// The script copies L.SCORE_TUNING (t2_layout.py) onto the track's score tuning, so both files count.
	const TCHAR* Retired[] = { TEXT("PointsPerSecond"), TEXT("PointsPerStyle"), TEXT("PointsPerHeatStar"), TEXT("PointsPerCivilian"), TEXT("points_per_") };
	for (const TCHAR* Name : Retired)
	{
		TestFalse(*FString::Printf(TEXT("build_t2_tunnel_greybox.py does not mention %s"), Name), Script.Contains(Name, ESearchCase::CaseSensitive));
		TestFalse(*FString::Printf(TEXT("t2_layout.py does not mention %s"), Name), Layout.Contains(Name, ESearchCase::CaseSensitive));
	}
	return true;
}

QRK_TEST(FQrkScriptKeysExist, "Test.Customer.Quirk.Script.EveryScoreTuningKeyOfTheT2LayoutIsAnFRunScoreTuningProperty")
bool FQrkScriptKeysExist::RunTest(const FString&)
{
	FString Layout, Header;
	if (!LoadProjectFile(*this, TEXT("Scripts/t2_layout.py"), Layout)) { return false; }
	if (!LoadProjectFile(*this, TEXT("Source/Test/RunScoring.h"), Header)) { return false; }
	const int32 At = Layout.Find(TEXT("SCORE_TUNING"), ESearchCase::CaseSensitive);
	if (!TestTrue(TEXT("t2_layout.py defines SCORE_TUNING"), At != INDEX_NONE)) { return false; }
	const int32 Open = Layout.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, At);
	const int32 Close = Layout.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, At);
	if (!TestTrue(TEXT("SCORE_TUNING is a dict literal"), Open != INDEX_NONE && Close > Open)) { return false; }
	const FString Body = Layout.Mid(Open + 1, Close - Open - 1);
	TArray<FString> Parts;
	Body.ParseIntoArray(Parts, TEXT(","));
	for (const FString& P : Parts)
	{
		FString Key, Rest;
		if (!P.Split(TEXT(":"), &Key, &Rest)) { continue; }
		Key = Key.TrimStartAndEnd().Replace(TEXT("\""), TEXT("")).Replace(TEXT("'"), TEXT(""));
		if (Key.IsEmpty()) { continue; }
		const bool bFound = Header.Contains(FString(TEXT("float ")) + Key, ESearchCase::CaseSensitive) || Header.Contains(FString(TEXT("bool ")) + Key, ESearchCase::CaseSensitive);
		TestTrue(*FString::Printf(TEXT("SCORE_TUNING key %s is a property of FRunScoreTuning"), *Key), bFound);
	}
	return true;
}

QRK_TEST(FQrkScriptTrackProps, "Test.Customer.Quirk.Script.EveryPropertyTheT2ScriptSetsOnTheTrackStillExists")
bool FQrkScriptTrackProps::RunTest(const FString&)
{
	FString Script, Header;
	if (!LoadProjectFile(*this, TEXT("Scripts/build_t2_tunnel_greybox.py"), Script)) { return false; }
	if (!LoadProjectFile(*this, TEXT("Source/Test/TunnelTrack.h"), Header)) { return false; }
	// Every identifier of the header, normalised (snake_case and CamelCase compare equal once underscores and case are dropped).
	TSet<FString> Names;
	FString Cur;
	const FString Padded = Header + TEXT(" ");
	for (const TCHAR Ch : Padded)
	{
		if (FChar::IsAlnum(Ch) || Ch == TEXT('_')) { Cur.AppendChar(Ch); }
		else if (!Cur.IsEmpty())
		{
			Names.Add(Norm(Cur));
			// Unreal Python drops the bool prefix: bAutoStartRun is auto_start_run.
			if (Cur.Len() > 1 && Cur[0] == TEXT('b') && FChar::IsUpper(Cur[1])) { Names.Add(Norm(Cur.Mid(1))); }
			Cur.Reset();
		}
	}
	int32 Checked = 0;
	int32 Pos = 0;
	const FString Needle = TEXT("track.set_editor_property(\"");
	while ((Pos = Script.Find(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos)) != INDEX_NONE)
	{
		Pos += Needle.Len();
		const int32 End = Script.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos);
		if (End == INDEX_NONE) { break; }
		const FString Prop = Script.Mid(Pos, End - Pos);
		TestTrue(*FString::Printf(TEXT("ATunnelTrack still has a property %s"), *Prop), Names.Contains(Norm(Prop)));
		++Checked;
	}
	TestTrue(TEXT("The script sets some track properties (parser sanity)"), Checked > 5);
	return true;
}
