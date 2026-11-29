// T-101 (code task T-102): the tunnel registry (route map data, unlock stars, rosters, the Coming Soon card), the customer picked per launch and shown on the order card,
// the fares reaching the payout, and the Cheapskate's 10 percent. Does not compile until the Programmer adds the API in M3TunnelHelpers.h.
// Spec: design/design_doc.md Progression (customers by tunnel, unlocks), Tunnel briefs (M3), Screens and flow (M3), Payout and driver rating (M3), Rating and reviews.

#include "M3TunnelHelpers.h"
#include "Misc/PackageName.h"
using namespace M3;

namespace M3Tun
{
	const TCHAR* const CheddarMap = TEXT("/Game/Maps/T2_TunnelGreybox");

	inline bool LoadUiCsv(FAutomationTestBase& T, FString& Csv)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
		return T.TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *Path));
	}

	inline bool HasUi(const FString& Csv, FName Id)
	{
		return Csv.Contains(Id.ToString() + TEXT(","), ESearchCase::CaseSensitive);
	}

	inline TArray<ECustomerType> Roster(std::initializer_list<ECustomerType> L) { return TArray<ECustomerType>(L); }

	inline FString RosterText(const TArray<ECustomerType>& R)
	{
		FString S;
		for (ECustomerType C : R) { S += FString(CustomerName(C)) + TEXT(" "); }
		return S;
	}
}

// ---------------------------------------------------------------- the registry (route map data)

M3_TEST(FM3RegList, "Test.M3Tunnel.Registry.ListsTheThreeTunnelsAndTheGorgonzolaComingSoonCardInRouteOrder")
bool FM3RegList::RunTest(const FString&)
{
	const TArray<FTunnelInfo>& All = FTunnelRegistry::GetAll();
	if (!TestEqual(TEXT("Four cards"), All.Num(), 4)) { return false; }
	const ETunnelId Ids[3] = { ETunnelId::CheddarReachRun, ETunnelId::SauceNebulaBypass, ETunnelId::PepperoniRingsLoop };
	for (int32 i = 0; i < 3; ++i)
	{
		TestTrue(FString::Printf(TEXT("Card %d is the tunnel with that id"), i + 1), All[i].Id == Ids[i]);
		TestFalse(FString::Printf(TEXT("Card %d is playable"), i + 1), All[i].bComingSoon);
		TestTrue(FString::Printf(TEXT("Card %d has a map path"), i + 1), !All[i].MapPath.IsEmpty());
		const FTunnelInfo* Found = FTunnelRegistry::Find(Ids[i]);
		if (TestNotNull(FString::Printf(TEXT("Find(%d)"), i), Found)) { TestEqual(TEXT("Find returns the same card"), Found->MapPath, All[i].MapPath); }
	}
	TestTrue(TEXT("The fourth card is Coming Soon"), All[3].bComingSoon);
	TestTrue(TEXT("... with no map, so it cannot be opened"), All[3].MapPath.IsEmpty());
	TestEqual(TEXT("... no customers"), All[3].Roster.Num(), 0);
	TestEqual(TEXT("... no fare"), All[3].Fare, 0);
	TestTrue(TEXT("... named Gorgonzola Gap Interchange"), All[3].NameUiId == FName(TEXT("UI_TUNNEL_GAP_NAME")));
	return true;
}

M3_TEST(FM3RegValues, "Test.M3Tunnel.Registry.FaresDifficultiesUnlockStarsAndMapPathsAre40_70_110_And0_2_6")
bool FM3RegValues::RunTest(const FString&)
{
	const TArray<FTunnelInfo>& All = FTunnelRegistry::GetAll();
	if (!TestTrue(TEXT("Four cards"), All.Num() == 4)) { return false; }
	const struct { ETunnelDifficulty D; int32 Fare; int32 Stars; const TCHAR* Map; const TCHAR* Name; } Rows[3] = {
		{ ETunnelDifficulty::Easy,   40,  0, TEXT("/Game/Maps/T2_TunnelGreybox"),         TEXT("Cheddar Reach Run") },
		{ ETunnelDifficulty::Medium, 70,  2, TEXT("/Game/Maps/M3_SauceNebulaBypass"),     TEXT("Sauce Nebula Bypass") },
		{ ETunnelDifficulty::Hard,   110, 6, TEXT("/Game/Maps/M3_PepperoniRingsLoop"),    TEXT("Pepperoni Rings Loop") } };
	for (int32 i = 0; i < 3; ++i)
	{
		const FTunnelInfo& I = All[i];
		TestTrue(FString::Printf(TEXT("%s: difficulty"), Rows[i].Name), I.Difficulty == Rows[i].D);
		TestEqual(FString::Printf(TEXT("%s: fare"), Rows[i].Name), I.Fare, Rows[i].Fare);
		TestEqual(FString::Printf(TEXT("%s: fare is FareFor(difficulty)"), Rows[i].Name), I.Fare, FRunScoring::FareFor(I.Difficulty));
		TestEqual(FString::Printf(TEXT("%s: unlock stars"), Rows[i].Name), I.UnlockStars, Rows[i].Stars);
		TestEqual(FString::Printf(TEXT("%s: unlock stars match the meta rules"), Rows[i].Name), I.UnlockStars, FMetaRules::UnlockStarsNeeded(I.Id));
		TestTrue(FString::Printf(TEXT("%s: difficulty maps back to the tunnel"), Rows[i].Name), FMetaRules::TunnelFor(I.Difficulty) == I.Id);
		TestEqual(FString::Printf(TEXT("%s: map path"), Rows[i].Name), I.MapPath, FString(Rows[i].Map));
		TestTrue(FString::Printf(TEXT("%s: the map exists"), Rows[i].Name), FPackageName::DoesPackageExist(I.MapPath));
	}
	return true;
}

M3_TEST(FM3RegUiIds, "Test.M3Tunnel.Registry.NamesDescriptionsAndJunctionsUseTheUiTextIds")
bool FM3RegUiIds::RunTest(const FString&)
{
	FString Csv;
	if (!M3Tun::LoadUiCsv(*this, Csv)) { return false; }
	const TArray<FTunnelInfo>& All = FTunnelRegistry::GetAll();
	if (!TestTrue(TEXT("Four cards"), All.Num() == 4)) { return false; }
	const struct { const TCHAR* Name; const TCHAR* Desc; const TCHAR* Junction; } Rows[4] = {
		{ TEXT("UI_TUNNEL_CHEDDAR_NAME"), TEXT("UI_TUNNEL_CHEDDAR_DESC"), TEXT("UI_JUNCTION_CRUST_NAME") },
		{ TEXT("UI_TUNNEL_SAUCE_NAME"),   TEXT("UI_TUNNEL_SAUCE_DESC"),   TEXT("UI_JUNCTION_MOZZARELLA_NAME") },
		{ TEXT("UI_TUNNEL_RINGS_NAME"),   TEXT("UI_TUNNEL_RINGS_DESC"),   TEXT("UI_JUNCTION_STUFFED_NAME") },
		{ TEXT("UI_TUNNEL_GAP_NAME"),     TEXT("UI_TUNNEL_GAP_DESC"),     TEXT("UI_JUNCTION_GORGONZOLA_NAME") } };
	for (int32 i = 0; i < 4; ++i)
	{
		TestTrue(FString::Printf(TEXT("Card %d name id"), i + 1), All[i].NameUiId == FName(Rows[i].Name));
		TestTrue(FString::Printf(TEXT("Card %d description id"), i + 1), All[i].DescUiId == FName(Rows[i].Desc));
		TestTrue(FString::Printf(TEXT("Card %d junction id"), i + 1), All[i].JunctionUiId == FName(Rows[i].Junction));
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Rows[i].Name), M3Tun::HasUi(Csv, FName(Rows[i].Name)));
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Rows[i].Desc), M3Tun::HasUi(Csv, FName(Rows[i].Desc)));
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Rows[i].Junction), M3Tun::HasUi(Csv, FName(Rows[i].Junction)));
	}
	return true;
}

M3_TEST(FM3RegRosters, "Test.M3Tunnel.Registry.CustomerRostersMatchTheBriefAndTheCheddarReachRunHasNone")
bool FM3RegRosters::RunTest(const FString&)
{
	using M3Tun::Roster;
	const TArray<ECustomerType> Sauce = Roster({ ECustomerType::ClockWatcher, ECustomerType::SleepyHermit, ECustomerType::Critic, ECustomerType::Cheapskate });
	const TArray<ECustomerType> Rings = Roster({ ECustomerType::BigSpender, ECustomerType::Critic, ECustomerType::HangryHordes, ECustomerType::Cheapskate });
	TestEqual(TEXT("Cheddar Reach Run: no customer type (plain score)"), FTunnelRegistry::GetRoster(ETunnelId::CheddarReachRun).Num(), 0);
	TestTrue(FString::Printf(TEXT("Sauce Nebula Bypass: Clock-Watcher, Sleepy Hermit, Critic, Cheapskate (got %s)"), *M3Tun::RosterText(FTunnelRegistry::GetRoster(ETunnelId::SauceNebulaBypass))), FTunnelRegistry::GetRoster(ETunnelId::SauceNebulaBypass) == Sauce);
	TestTrue(FString::Printf(TEXT("Pepperoni Rings Loop: Big Spender, Critic, Hangry Hordes, Cheapskate (got %s)"), *M3Tun::RosterText(FTunnelRegistry::GetRoster(ETunnelId::PepperoniRingsLoop))), FTunnelRegistry::GetRoster(ETunnelId::PepperoniRingsLoop) == Rings);
	const TArray<FTunnelInfo>& All = FTunnelRegistry::GetAll();
	if (TestTrue(TEXT("Four cards"), All.Num() == 4))
	{
		TestTrue(TEXT("The cards carry the same rosters"), All[0].Roster.Num() == 0 && All[1].Roster == Sauce && All[2].Roster == Rings);
	}
	return true;
}

M3_TEST(FM3RegPick, "Test.M3Tunnel.Registry.PickCustomerSplitsTheRollIntoEqualSlices")
bool FM3RegPick::RunTest(const FString&)
{
	for (ETunnelId Id : { ETunnelId::SauceNebulaBypass, ETunnelId::PepperoniRingsLoop })
	{
		const TArray<ECustomerType>& R = FTunnelRegistry::GetRoster(Id);
		if (!TestEqual(TEXT("A roster of four"), R.Num(), 4)) { return false; }
		const struct { float Roll; int32 Index; } Rows[] = { { 0.f, 0 }, { 0.24f, 0 }, { 0.26f, 1 }, { 0.49f, 1 }, { 0.51f, 2 }, { 0.74f, 2 }, { 0.76f, 3 }, { 0.99f, 3 }, { 1.f, 3 }, { 7.f, 3 }, { -1.f, 0 } };
		for (const auto& Row : Rows)
		{
			TestTrue(FString::Printf(TEXT("Tunnel %d, roll %.2f picks roster slot %d"), (int32)Id, Row.Roll, Row.Index), FTunnelRegistry::PickCustomer(Id, Row.Roll) == R[Row.Index]);
		}
	}
	for (float Roll : { 0.f, 0.5f, 1.f }) { TestTrue(TEXT("Cheddar Reach Run always picks None"), FTunnelRegistry::PickCustomer(ETunnelId::CheddarReachRun, Roll) == ECustomerType::None); }
	return true;
}

M3_TEST(FM3RegQuirks, "Test.M3Tunnel.Registry.EveryCustomerTypeHasAQuirkLineForTheOrderCard")
bool FM3RegQuirks::RunTest(const FString&)
{
	FString Csv;
	if (!M3Tun::LoadUiCsv(*this, Csv)) { return false; }
	const struct { ECustomerType C; const TCHAR* Id; } Rows[] = {
		{ ECustomerType::None, TEXT("UI_CUSTTYPE_NONE_QUIRK") }, { ECustomerType::ClockWatcher, TEXT("UI_CUSTTYPE_CLOCK_QUIRK") }, { ECustomerType::BigSpender, TEXT("UI_CUSTTYPE_SPENDER_QUIRK") },
		{ ECustomerType::Critic, TEXT("UI_CUSTTYPE_CRITIC_QUIRK") }, { ECustomerType::Cheapskate, TEXT("UI_CUSTTYPE_CHEAP_QUIRK") }, { ECustomerType::HangryHordes, TEXT("UI_CUSTTYPE_HORDES_QUIRK") },
		{ ECustomerType::SleepyHermit, TEXT("UI_CUSTTYPE_HERMIT_QUIRK") } };
	for (const auto& Row : Rows)
	{
		TestTrue(FString::Printf(TEXT("%s: quirk id"), CustomerName(Row.C)), FTunnelRegistry::QuirkUiId(Row.C) == FName(Row.Id));
		TestTrue(FString::Printf(TEXT("%s is in ui_text.csv"), Row.Id), M3Tun::HasUi(Csv, FName(Row.Id)));
	}
	return true;
}

// ---------------------------------------------------------------- the maps carry the right flags (read from the saved levels)

M3_TEST(FM3MapCustomerFlags, "Test.M3Tunnel.Customer.NewMapsPickFromTheRosterAndTheCheddarReachRunKeepsThePlainScore")
bool FM3MapCustomerFlags::RunTest(const FString&)
{
	for (const M3Map::FSpec* S : { &M3Map::Sauce(), &M3Map::Rings() })
	{
		ATunnelTrack* T = M3Map::LoadTrack(*this, S->MapPath);
		if (!T) { return false; }
		TestTrue(FString::Printf(TEXT("%s picks its customer from the roster"), S->Label), T->bPickCustomerFromRoster);
		TestTrue(FString::Printf(TEXT("%s: the fixed customer property stays None"), S->Label), T->CustomerType == ECustomerType::None);
	}
	ATunnelTrack* Cheddar = M3Map::LoadTrack(*this, M3Tun::CheddarMap);
	if (!Cheddar) { return false; }
	TestFalse(TEXT("Cheddar Reach Run does not pick a customer"), Cheddar->bPickCustomerFromRoster);
	TestTrue(TEXT("Cheddar Reach Run: no customer type"), Cheddar->CustomerType == ECustomerType::None);
	return true;
}

M3_TEST(FM3CheddarKept, "Test.M3Tunnel.Cheddar.IsKeptAsBuiltWithFare40AndRetunedAscendingThresholds")
bool FM3CheddarKept::RunTest(const FString&)
{
	M3Map::FSpec S = M3Map::Sauce();
	S.MapPath = M3Tun::CheddarMap;
	S.Label = TEXT("Cheddar Reach Run");
	S.Difficulty = ETunnelDifficulty::Easy;
	S.Fare = 40;
	if (!M3Map::CheckFare(*this, S)) { return false; }
	M3Map::CheckStarThresholds(*this, S);
	UWorld* World = nullptr;
	ATunnelTrack* T = M3Map::LoadTrack(*this, M3Tun::CheddarMap, &World);
	if (!T) { return false; }
	int32 Encounters = 0;
	for (TActorIterator<AEnforcerEncounter> It(World); It; ++It) { ++Encounters; }
	TestEqual(TEXT("The four encounters of the Cheddar Reach Run are kept"), Encounters, 4);
	TestTrue(TEXT("Its tunnel is the Cheddar Reach Run record"), FMetaRules::TunnelFor(T->Difficulty) == ETunnelId::CheddarReachRun);
	return true;
}

// ---------------------------------------------------------------- the customer is picked per launch

namespace M3Tun
{
	inline bool PickedFromRoster(FAutomationTestBase& T, ETunnelDifficulty D, ETunnelId Id)
	{
		FMetaRig M(D);
		if (!T.TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.R.T->bPickCustomerFromRoster = true;
		const TArray<ECustomerType>& R = FTunnelRegistry::GetRoster(Id);
		TMap<int32, int32> Counts;
		for (int32 i = 0; i < 200; ++i)
		{
			const ECustomerType C = M.R.T->RollCustomer();
			if (!R.Contains(C)) { T.AddError(FString::Printf(TEXT("Roll %d gave %s, not in the roster"), i, CustomerName(C))); return false; }
			Counts.FindOrAdd((int32)C)++;
		}
		for (ECustomerType C : R)
		{
			const int32 N = Counts.FindRef((int32)C);
			T.TestTrue(FString::Printf(TEXT("%s was rolled %d times of 200 (equal chances: about 50, accepted 20..90)"), CustomerName(C), N), N >= 20 && N <= 90);
		}
		return true;
	}
}

M3_TEST(FM3PickSauce, "Test.M3Tunnel.Customer.SauceNebulaBypassRollsOneOfItsFourWithEqualChances")
bool FM3PickSauce::RunTest(const FString&) { return M3Tun::PickedFromRoster(*this, ETunnelDifficulty::Medium, ETunnelId::SauceNebulaBypass); }

M3_TEST(FM3PickRings, "Test.M3Tunnel.Customer.PepperoniRingsLoopRollsOneOfItsFourWithEqualChances")
bool FM3PickRings::RunTest(const FString&) { return M3Tun::PickedFromRoster(*this, ETunnelDifficulty::Hard, ETunnelId::PepperoniRingsLoop); }

M3_TEST(FM3PickEasy, "Test.M3Tunnel.Customer.EasyTunnelNeverRollsEvenWithTheFlagAndAFlagOffTrackKeepsItsFixedCustomer")
bool FM3PickEasy::RunTest(const FString&)
{
	{
		FMetaRig M(ETunnelDifficulty::Easy);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.R.T->bPickCustomerFromRoster = true;
		for (int32 i = 0; i < 20; ++i) { TestTrue(TEXT("Easy: no roster, no customer"), M.R.T->RollCustomer() == ECustomerType::None); }
		M.R.Start();
		TestTrue(TEXT("Easy: the run has no customer type"), M.R.T->GetRunCustomer() == ECustomerType::None);
	}
	{
		FMetaRig M(ETunnelDifficulty::Medium, ECustomerType::Critic);   // flag off (default): the fixed property is the customer, as before M3
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		TestFalse(TEXT("The flag defaults to off"), M.R.T->bPickCustomerFromRoster);
		for (int32 i = 0; i < 20; ++i) { TestTrue(TEXT("Flag off: always the fixed customer"), M.R.T->RollCustomer() == ECustomerType::Critic); }
		TestTrue(TEXT("The order card shows it"), M.R.T->GetOrderCustomer() == ECustomerType::Critic);
		M.R.Start();
		TestTrue(TEXT("The run uses it"), M.R.T->GetRunCustomer() == ECustomerType::Critic);
	}
	return true;
}

M3_TEST(FM3PickCard, "Test.M3Tunnel.Customer.TheOrderCardShowsThePickBeforeLaunchAndTheRunUsesItForPayAndReview")
bool FM3PickCard::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Hard);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.T->bPickCustomerFromRoster = true;
	const TArray<ECustomerType>& R = FTunnelRegistry::GetRoster(ETunnelId::PepperoniRingsLoop);
	ECustomerType Last = ECustomerType::None;
	for (int32 i = 0; i < 15; ++i)
	{
		const ECustomerType C = M.R.T->RollCustomer();
		const FOrderCardInfo Card = M.R.T->GetOrderCard();
		TestTrue(TEXT("The card shows the pick"), Card.Customer == C);
		TestTrue(TEXT("GetOrderCustomer is the pick"), M.R.T->GetOrderCustomer() == C);
		TestTrue(TEXT("The pick is in the roster"), R.Contains(C));
		TestTrue(TEXT("The card shows the type's UI id"), Card.CustomerUiId == FName(FRunScoring::CustomerUiId(C)));
		TestTrue(TEXT("... and its quirk id"), Card.QuirkUiId == FTunnelRegistry::QuirkUiId(C));
		M.R.Start();
		if (!TestTrue(TEXT("Launching uses the pick"), M.R.T->GetRunCustomer() == C)) { return false; }
		Last = C;
	}
	M.R.T->StarThresholds = ThresholdsFor(3);
	M.R.W.Tick(1.f);
	const FTunnelRunOutcome& O = M.R.Deliver();
	TestTrue(TEXT("The outcome carries the customer"), O.CustomerType == Last);
	TestTrue(TEXT("The review in the profile carries the customer"), M.Profile().Reviews.Num() > 0 && M.Profile().Reviews.Last().Customer == Last);
	TestTrue(TEXT("... and the tunnel"), M.Profile().Reviews.Last().Tunnel == ETunnelId::PepperoniRingsLoop);
	return true;
}

M3_TEST(FM3PickUnrolled, "Test.M3Tunnel.Customer.LaunchingWithoutAnOrderCardRollStillPicksFromTheRoster")
bool FM3PickUnrolled::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Medium);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	M.R.T->bPickCustomerFromRoster = true;
	const TArray<ECustomerType>& R = FTunnelRegistry::GetRoster(ETunnelId::SauceNebulaBypass);
	TSet<int32> Seen;
	for (int32 i = 0; i < 60; ++i)
	{
		M.R.Start();
		const ECustomerType C = M.R.T->GetRunCustomer();
		if (!TestTrue(FString::Printf(TEXT("Launch %d: a roster customer (%s)"), i, CustomerName(C)), R.Contains(C))) { return false; }
		Seen.Add((int32)C);
	}
	TestTrue(FString::Printf(TEXT("Every fresh launch picks again: %d different customers in 60 launches"), Seen.Num()), Seen.Num() >= 3);
	return true;
}

M3_TEST(FM3PickRetry, "Test.M3Tunnel.Customer.RetryKeepsTheSameCustomer")
bool FM3PickRetry::RunTest(const FString&)
{
	for (int32 Rep = 0; Rep < 6; ++Rep)
	{
		FMetaRig M(ETunnelDifficulty::Hard);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		M.R.T->bPickCustomerFromRoster = true;
		M.R.Start();
		const ECustomerType C = M.R.T->GetRunCustomer();
		for (int32 i = 0; i < 12; ++i)
		{
			M.R.W.Tick(0.3f);
			M.R.T->RestartRun();
			if (!TestTrue(FString::Printf(TEXT("Rep %d retry %d keeps %s (got %s)"), Rep, i, CustomerName(C), CustomerName(M.R.T->GetRunCustomer())), M.R.T->GetRunCustomer() == C)) { return false; }
		}
		M.R.T->StarThresholds = ThresholdsFor(3);
		M.R.W.Tick(1.f);
		TestTrue(TEXT("The delivery after retries is still for that customer"), M.R.Deliver().CustomerType == C);
	}
	return true;
}

// ---------------------------------------------------------------- the order card

M3_TEST(FM3CardFare, "Test.M3Tunnel.OrderCard.ShowsTheTunnelFareAndTimer")
bool FM3CardFare::RunTest(const FString&)
{
	const struct { ETunnelDifficulty D; ETunnelId Id; int32 Fare; } Rows[] = {
		{ ETunnelDifficulty::Easy, ETunnelId::CheddarReachRun, 40 }, { ETunnelDifficulty::Medium, ETunnelId::SauceNebulaBypass, 70 }, { ETunnelDifficulty::Hard, ETunnelId::PepperoniRingsLoop, 110 } };
	for (const auto& Row : Rows)
	{
		FMetaRig M(Row.D);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		const FOrderCardInfo Card = M.R.T->GetOrderCard();
		TestTrue(TEXT("Tunnel id"), Card.Tunnel == Row.Id);
		TestEqual(TEXT("Fare"), Card.Fare, Row.Fare);
		TestTrue(TEXT("No customer: None"), Card.Customer == ECustomerType::None);
		TestTrue(TEXT("No customer: the plain-score quirk line"), Card.QuirkUiId == FName(TEXT("UI_CUSTTYPE_NONE_QUIRK")));
		TestNearlyEqual(TEXT("Time limit is the tunnel timer"), Card.TimerSec, M.R.T->GetTimerSeconds(), 0.01f);
	}
	return true;
}

M3_TEST(FM3CardHermit, "Test.M3Tunnel.OrderCard.SleepyHermitShowsTheTenExtraSecondsAndTheFlightHasThem")
bool FM3CardHermit::RunTest(const FString&)
{
	FMetaRig M(ETunnelDifficulty::Medium, ECustomerType::SleepyHermit);
	if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
	const FOrderCardInfo Card = M.R.T->GetOrderCard();
	TestTrue(TEXT("Customer"), Card.Customer == ECustomerType::SleepyHermit);
	TestTrue(TEXT("Customer id"), Card.CustomerUiId == FName(TEXT("UI_CUSTTYPE_HERMIT")));
	TestTrue(TEXT("Quirk id"), Card.QuirkUiId == FName(TEXT("UI_CUSTTYPE_HERMIT_QUIRK")));
	TestNearlyEqual(TEXT("Time limit shows the 10 extra seconds"), Card.TimerSec, M.R.T->GetTimerSeconds() + 10.f, 0.01f);
	UDeliveryOrder* O = M.R.Start();
	if (TestNotNull(TEXT("Order"), O)) { TestNearlyEqual(TEXT("The flight's timer is what the card promised"), O->GetTimerSec(), Card.TimerSec, 0.01f); }
	return true;
}

// ---------------------------------------------------------------- pay through runs

M3_TEST(FM3PayHardBigSpender, "Test.M3Tunnel.Pay.PepperoniRingsLoopFare110WithABigSpenderTipDoubledAtFiveStarsAndNoneBelowFour")
bool FM3PayHardBigSpender::RunTest(const FString&)
{
	// Rating before the run is the new-game 3.0 (multiplier 1.0). Fare 110: 5 stars tip 110 doubled = 220; 4 stars tip 66; 3 and 2 stars no tip for a Big Spender.
	const struct { int32 Stars; int32 Pay; } Rows[] = { { 5, 330 }, { 4, 176 }, { 3, 110 }, { 2, 110 }, { 1, 110 } };
	for (const auto& Row : Rows)
	{
		FMetaRig M(ETunnelDifficulty::Hard, ECustomerType::BigSpender);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		const FTunnelRunOutcome& O = M.DeliverAt(Row.Stars);
		TestEqual(FString::Printf(TEXT("%d stars"), Row.Stars), O.Stars, Row.Stars);
		TestEqual(FString::Printf(TEXT("%d stars: Big Spender pays"), Row.Stars), O.Payout, Row.Pay);
		TestEqual(TEXT("Cheddar in the wallet"), M.Profile().Cheddar, Row.Pay);
		TestEqual(TEXT("Recorded on the Pepperoni Rings Loop"), M.Profile().Tunnels[(int32)ETunnelId::PepperoniRingsLoop].Deliveries, 1);
		TestEqual(TEXT("... and not on the Cheddar Reach Run"), M.Profile().Tunnels[(int32)ETunnelId::CheddarReachRun].Deliveries, 0);
	}
	return true;
}

M3_TEST(FM3PayMedium, "Test.M3Tunnel.Pay.SauceNebulaBypassFare70PaysTheTipTableAndIsRecordedOnItsOwnTunnel")
bool FM3PayMedium::RunTest(const FString&)
{
	// Fare 70 at rating 3.0: tip share 100 / 60 / 30 / 10 / 0 percent -> 140 / 112 / 91 / 77 / 70.
	const struct { int32 Stars; int32 Pay; } Rows[] = { { 5, 140 }, { 4, 112 }, { 3, 91 }, { 2, 77 }, { 1, 70 } };
	for (const auto& Row : Rows)
	{
		FMetaRig M(ETunnelDifficulty::Medium);
		if (!TestTrue(TEXT("Rig"), M.Valid())) { return false; }
		const FTunnelRunOutcome& O = M.DeliverAt(Row.Stars);
		TestEqual(FString::Printf(TEXT("%d stars: pay"), Row.Stars), O.Payout, Row.Pay);
		TestEqual(TEXT("Recorded on the Sauce Nebula Bypass"), M.Profile().Tunnels[(int32)ETunnelId::SauceNebulaBypass].Deliveries, 1);
		TestEqual(TEXT("Best stars"), M.Profile().Tunnels[(int32)ETunnelId::SauceNebulaBypass].BestStars, Row.Stars);
	}
	return true;
}

// ---------------------------------------------------------------- Cheapskate: 10 percent

M3_TEST(FM3CheapTen, "Test.M3Tunnel.Cheapskate.ThresholdsAreTenPercentHarderSoA435BarBecomesAbout480")
bool FM3CheapTen::RunTest(const FString&)
{
	TestNearlyEqual(TEXT("The default Cheapskate scale is 1.1"), FRunScoreTuning().CheapskateThresholdScale, 1.1f, 0.0001f);
	const TArray<float> Th = { 100.f, 300.f, 410.f, 435.f };   // x1.1 = 110, 330, 451, 478.5
	const struct { float Score; int32 Stars; } Rows[] = { { 109.f, 1 }, { 111.f, 2 }, { 329.f, 2 }, { 331.f, 3 }, { 450.f, 3 }, { 452.f, 4 }, { 478.f, 4 }, { 479.f, 5 } };
	for (const auto& Row : Rows)
	{
		TestEqual(*FString::Printf(TEXT("Cheapskate, score %.0f"), Row.Score), FRunScoring::ComputeStars(Row.Score, Th, ECustomerType::Cheapskate), Row.Stars);
	}
	for (ECustomerType Other : AllCustomers())
	{
		if (Other == ECustomerType::Cheapskate) { continue; }
		TestEqual(FString::Printf(TEXT("%s: 435 is still 5 stars"), CustomerName(Other)), FRunScoring::ComputeStars(435.f, Th, Other), 5);
		TestEqual(FString::Printf(TEXT("%s: 100 is still 2 stars"), CustomerName(Other)), FRunScoring::ComputeStars(100.f, Th, Other), 2);
	}
	return true;
}
