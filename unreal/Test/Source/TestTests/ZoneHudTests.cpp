// T-012: delivery HUD tests. Written before the implementation exists.
// API the Programmer must provide in unreal/Test/Source/Test/CrustBucketHUD.h (see work/T-012/handoff.md):
//
//   struct FCrustBucketHudData {
//       bool bHasOrder; float TimerRemainingSec; EDeliveryTier Tier; float DistanceMeters; int32 WarpCharges; int32 WarpSlots; bool bLate;
//   };
//   class TEST_API ACrustBucketHUD : public AHUD {
//       void UpdateHudData(const ACrustBucketPawn* Pawn, const ADeliveryDropZone* Zone);  // null-safe; also called from DrawHUD
//       const FCrustBucketHudData& GetHudData() const;
//       void ShowPayout(const FDeliveryPayout& Payout, EDeliveryTier Tier);
//       bool IsPayoutShown() const;  const FDeliveryPayout& GetLastPayout() const;  EDeliveryTier GetLastPayoutTier() const;
//       static FString GetUIText(const FString& Id);   // text for a design/ui_text.csv ID; unknown ID returns the ID itself
//   };
//   ACrustBucketGameMode::HUDClass = ACrustBucketHUD.

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "GameFramework/HUD.h"
#include "CrustBucketHUD.h"
#include "CrustBucketGameMode.h"
#include "CrustBucketPawn.h"
#include "DeliveryDropZone.h"
#include "DeliveryRules.h"
#include "PowerUpInventoryComponent.h"
#include "WorldTestHelpers.h"
#include "FlightTestHelpers.h"

#define ZONE_HUD_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
#define ZONE_HUD_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Name, ZONE_HUD_FLAGS)

namespace ZoneHud
{
	inline FString RepoPath(const TCHAR* Relative)
	{
		// ProjectDir is <repo>/unreal/Test/.
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../"), Relative));
	}

	// Parses design/ui_text.csv (Name,Text; text may be quoted and contain commas).
	inline TMap<FString, FString> LoadUiCsv()
	{
		TMap<FString, FString> Out;
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *RepoPath(TEXT("design/ui_text.csv")));
		for (int32 i = 1; i < Lines.Num(); ++i)   // line 0 is the header
		{
			int32 Comma = INDEX_NONE;
			if (!Lines[i].FindChar(TEXT(','), Comma)) { continue; }
			FString Id = Lines[i].Left(Comma).TrimStartAndEnd();
			FString Text = Lines[i].Mid(Comma + 1).TrimStartAndEnd();
			if (Text.Len() >= 2 && Text.StartsWith(TEXT("\"")) && Text.EndsWith(TEXT("\"")))
			{
				Text = Text.Mid(1, Text.Len() - 2).Replace(TEXT("\"\""), TEXT("\""));
			}
			if (!Id.IsEmpty()) { Out.Add(Id, Text); }
		}
		return Out;
	}

	struct FHudScene
	{
		FQaTestWorld World;
		ACrustBucketPawn* Pawn = nullptr;
		ADeliveryDropZone* Zone = nullptr;
		ACrustBucketHUD* Hud = nullptr;

		// Pawn at the origin flying +X; the drop zone is far off to the side (+Y) so the pawn never reaches it.
		FHudScene(int32 Fare, float TimerSec)
		{
			Pawn = World.Spawn<ACrustBucketPawn>();
			FlightTest::Fly(Pawn);
			Zone = World.Spawn<ADeliveryDropZone>(FVector(0.0, 200000.0, 0.0));
			Hud = World.Spawn<ACrustBucketHUD>();
			if (Zone && Fare > 0) { Zone->StartOrder(Fare, TimerSec); }
		}
		bool Valid() const { return World.IsReady() && Pawn && Zone && Hud; }
	};
}
using namespace ZoneHud;

// ---------------------------------------------------------------- class and wiring

ZONE_HUD_TEST(FZoneHudClass, "Test.Zone.Hud.ClassExistsAndIsTheGameModesHud")
bool FZoneHudClass::RunTest(const FString&)
{
	TestTrue(TEXT("ACrustBucketHUD derives from AHUD"), ACrustBucketHUD::StaticClass()->IsChildOf(AHUD::StaticClass()));
	const ACrustBucketGameMode* GM = GetDefault<ACrustBucketGameMode>();
	TestTrue(TEXT("Game mode HUDClass is ACrustBucketHUD"), GM && GM->HUDClass && GM->HUDClass->IsChildOf(ACrustBucketHUD::StaticClass()));
	return true;
}

// ---------------------------------------------------------------- exposed data

ZONE_HUD_TEST(FZoneHudTimerAndTier, "Test.Zone.Hud.ExposesTimerAndTierAsTheOrderRuns")
bool FZoneHudTimerAndTier::RunTest(const FString&)
{
	FHudScene S(100, 20.f);
	if (!TestTrue(TEXT("Scene spawned"), S.Valid())) { return false; }

	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	TestTrue(TEXT("Has an order"), S.Hud->GetHudData().bHasOrder);
	TestTrue(FString::Printf(TEXT("Timer starts at 20 s (%f)"), S.Hud->GetHudData().TimerRemainingSec), FMath::IsNearlyEqual(S.Hud->GetHudData().TimerRemainingSec, 20.f, 0.1f));
	TestEqual(TEXT("Tier Blazing at start"), static_cast<int32>(S.Hud->GetHudData().Tier), static_cast<int32>(EDeliveryTier::Blazing));
	TestFalse(TEXT("Not late at start"), S.Hud->GetHudData().bLate);

	struct FStep { float AdvanceSec; float ExpectRemaining; EDeliveryTier Tier; bool bLate; };
	const FStep Steps[] = {
		{ 7.f,  13.f, EDeliveryTier::Hot,      false },   // 65% left
		{ 6.f,   7.f, EDeliveryTier::Warm,     false },   // 35%
		{ 5.f,   2.f, EDeliveryTier::Lukewarm, false },   // 10%
		{ 3.f,  -1.f, EDeliveryTier::Late,     true  },   // overdue: keeps counting
	};
	for (const FStep& Step : Steps)
	{
		S.World.Tick(Step.AdvanceSec);
		S.Hud->UpdateHudData(S.Pawn, S.Zone);
		const FCrustBucketHudData& D = S.Hud->GetHudData();
		TestTrue(FString::Printf(TEXT("Remaining %f ~ %f"), D.TimerRemainingSec, Step.ExpectRemaining), FMath::IsNearlyEqual(D.TimerRemainingSec, Step.ExpectRemaining, 0.1f));
		TestEqual(FString::Printf(TEXT("Tier at %f s left"), Step.ExpectRemaining), static_cast<int32>(D.Tier), static_cast<int32>(Step.Tier));
		TestEqual(FString::Printf(TEXT("bLate at %f s left"), Step.ExpectRemaining), D.bLate, Step.bLate);
	}
	return true;
}

ZONE_HUD_TEST(FZoneHudDistance, "Test.Zone.Hud.ExposesDistanceToDestinationInMeters")
bool FZoneHudDistance::RunTest(const FString&)
{
	FHudScene S(100, 60.f);
	if (!TestTrue(TEXT("Scene spawned"), S.Valid())) { return false; }
	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	float Expected = static_cast<float>(FVector::Dist(S.Pawn->GetActorLocation(), S.Zone->GetActorLocation())) / 100.f;
	TestTrue(FString::Printf(TEXT("Distance %f m ~ %f m (cm / 100)"), S.Hud->GetHudData().DistanceMeters, Expected),
		FMath::IsNearlyEqual(S.Hud->GetHudData().DistanceMeters, Expected, 0.05f));
	TestTrue(TEXT("About 2000 m at the start"), FMath::IsNearlyEqual(S.Hud->GetHudData().DistanceMeters, 2000.f, 5.f));

	S.Pawn->SetActorLocation(FVector(0.0, 190000.0, 0.0));   // 100 m from the zone
	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	Expected = static_cast<float>(FVector::Dist(S.Pawn->GetActorLocation(), S.Zone->GetActorLocation())) / 100.f;
	TestTrue(FString::Printf(TEXT("Distance follows the pawn: %f m ~ %f m"), S.Hud->GetHudData().DistanceMeters, Expected),
		FMath::IsNearlyEqual(S.Hud->GetHudData().DistanceMeters, Expected, 0.05f));
	TestTrue(TEXT("Closer than before"), S.Hud->GetHudData().DistanceMeters < 500.f);
	return true;
}

ZONE_HUD_TEST(FZoneHudWarpCharges, "Test.Zone.Hud.ExposesWarpCharges")
bool FZoneHudWarpCharges::RunTest(const FString&)
{
	FHudScene S(100, 60.f);
	if (!TestTrue(TEXT("Scene spawned"), S.Valid())) { return false; }
	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	TestEqual(TEXT("0 charges at start"), S.Hud->GetHudData().WarpCharges, 0);
	TestEqual(TEXT("Slots mirror the inventory"), S.Hud->GetHudData().WarpSlots, S.Pawn->GetInventory()->Slots);

	S.Pawn->GetInventory()->AddCharge();
	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	TestEqual(TEXT("1 charge after pickup"), S.Hud->GetHudData().WarpCharges, 1);

	S.Pawn->UsePowerUp();
	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	TestEqual(TEXT("0 charges after using it"), S.Hud->GetHudData().WarpCharges, 0);
	return true;
}

ZONE_HUD_TEST(FZoneHudNoOrderAndNulls, "Test.Zone.Hud.HandlesNoOrderAndNullsWithoutCrashing")
bool FZoneHudNoOrderAndNulls::RunTest(const FString&)
{
	FHudScene S(0, 0.f);   // zone exists but no order started
	if (!TestTrue(TEXT("Scene spawned"), S.Valid())) { return false; }
	S.Hud->UpdateHudData(S.Pawn, S.Zone);
	TestFalse(TEXT("No order: bHasOrder false"), S.Hud->GetHudData().bHasOrder);
	TestFalse(TEXT("No order: not late"), S.Hud->GetHudData().bLate);

	S.Hud->UpdateHudData(nullptr, S.Zone);
	S.Hud->UpdateHudData(S.Pawn, nullptr);
	S.Hud->UpdateHudData(nullptr, nullptr);
	TestFalse(TEXT("Null zone: bHasOrder false"), S.Hud->GetHudData().bHasOrder);
	TestEqual(TEXT("Null pawn: 0 charges"), S.Hud->GetHudData().WarpCharges, 0);
	return true;
}

ZONE_HUD_TEST(FZoneHudPayout, "Test.Zone.Hud.PayoutScreenShowsTheDeliveryResult")
bool FZoneHudPayout::RunTest(const FString&)
{
	FHudScene S(100, 60.f);
	if (!TestTrue(TEXT("Scene spawned"), S.Valid())) { return false; }
	TestFalse(TEXT("No payout screen before a delivery"), S.Hud->IsPayoutShown());

	FDeliveryPayout P;
	P.Fare = 100;
	P.Tip = 60;
	S.Hud->ShowPayout(P, EDeliveryTier::Hot);
	TestTrue(TEXT("Payout screen shown"), S.Hud->IsPayoutShown());
	TestEqual(TEXT("Fare"), S.Hud->GetLastPayout().Fare, 100);
	TestEqual(TEXT("Tip"), S.Hud->GetLastPayout().Tip, 60);
	TestEqual(TEXT("Tier"), static_cast<int32>(S.Hud->GetLastPayoutTier()), static_cast<int32>(EDeliveryTier::Hot));

	// Late delivery pays nothing and must still show the screen.
	FDeliveryPayout Late;
	S.Hud->ShowPayout(Late, EDeliveryTier::Late);
	TestTrue(TEXT("Late payout screen shown"), S.Hud->IsPayoutShown());
	TestEqual(TEXT("Late total is 0"), S.Hud->GetLastPayout().Total(), 0);
	return true;
}

// ---------------------------------------------------------------- strings come from design/ui_text.csv

ZONE_HUD_TEST(FZoneHudUiTextFromCsv, "Test.Zone.Hud.UiTextMatchesUiTextCsvForEveryId")
bool FZoneHudUiTextFromCsv::RunTest(const FString&)
{
	const TMap<FString, FString> Csv = LoadUiCsv();
	if (!TestTrue(FString::Printf(TEXT("design/ui_text.csv loaded (%d rows)"), Csv.Num()), Csv.Num() > 10)) { return false; }
	for (const TPair<FString, FString>& Row : Csv)
	{
		TestEqual(FString::Printf(TEXT("GetUIText(%s)"), *Row.Key), ACrustBucketHUD::GetUIText(Row.Key), Row.Value);
	}
	TestEqual(TEXT("Unknown ID returns the ID itself (so a missing string is visible)"), ACrustBucketHUD::GetUIText(TEXT("UI_DOES_NOT_EXIST")), FString(TEXT("UI_DOES_NOT_EXIST")));
	return true;
}

ZONE_HUD_TEST(FZoneHudNoHardCodedStrings, "Test.Zone.Hud.SourceHasNoHardCodedUiStringsAndUsesCsvIds")
bool FZoneHudNoHardCodedStrings::RunTest(const FString&)
{
	const TMap<FString, FString> Csv = LoadUiCsv();
	if (!TestTrue(TEXT("design/ui_text.csv loaded"), Csv.Num() > 10)) { return false; }

	// Every .cpp/.h directly in Source/Test (not the Variant_* template folders).
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(RepoPath(TEXT("unreal/Test/Source/Test/")) / TEXT("*.*")), true, false);
	FString All;
	int32 Scanned = 0;
	for (const FString& File : Files)
	{
		if (!(File.EndsWith(TEXT(".cpp")) || File.EndsWith(TEXT(".h")))) { continue; }
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *(RepoPath(TEXT("unreal/Test/Source/Test/")) / File));
		++Scanned;
		for (const FString& Line : Lines)
		{
			if (Line.TrimStart().StartsWith(TEXT("//"))) { continue; }
			All += Line + TEXT("\n");
			// Visible strings of 5+ chars from the CSV must not appear as literals (tier names, stamp, titles, etc).
			for (const TPair<FString, FString>& Row : Csv)
			{
				if (Row.Value.Len() >= 5 && (Line.Contains(FString::Printf(TEXT("\"%s\""), *Row.Value), ESearchCase::CaseSensitive)))
				{
					AddError(FString::Printf(TEXT("%s hard-codes \"%s\" (use ID %s): %s"), *File, *Row.Value, *Row.Key, *Line.TrimStartAndEnd()));
				}
			}
		}
	}
	TestTrue(TEXT("Scanned the gameplay sources"), Scanned > 5);

	// The HUD must look up at least these IDs by name.
	for (const TCHAR* Id : { TEXT("UI_HUD_TIMER"), TEXT("UI_HUD_TIP"), TEXT("UI_HUD_DISTANCE"), TEXT("UI_HUD_WARP"), TEXT("UI_STAMP_FREE_PIZZA"),
		TEXT("UI_PAYOUT_TITLE"), TEXT("UI_PAYOUT_TOTAL"), TEXT("UI_PAYOUT_RESTART"), TEXT("UI_TIER_BLAZING"), TEXT("UI_TIER_LATE") })
	{
		TestTrue(FString::Printf(TEXT("Source references %s"), Id), All.Contains(Id, ESearchCase::CaseSensitive));
	}
	return true;
}
