// T-105 (code task T-106): static checks of the menu work: the widget blueprints exist, the menu C++ takes every string from design/ui_text.csv by id (no hard-coded text), and the project starts on the title map.
// These need no world. The first and last fail until T-106 builds the assets and sets the default map. Contract: M3MenuHelpers.h.

#include "M3MenuHelpers.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
using namespace M3Menu;

namespace
{
	bool LoadCsv(FAutomationTestBase& T, FString& Csv)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../../design/ui_text.csv")));
		return T.TestTrue(TEXT("design/ui_text.csv loads"), FFileHelper::LoadFileToString(Csv, *Path));
	}

	bool CsvHas(const FString& Csv, const FString& Id)
	{
		return Csv.Contains(Id + TEXT(","), ESearchCase::CaseSensitive);
	}

	/** Menu C++: Source/Test/Menu*.h|.cpp and *Widget*.h|.cpp (not Variant_*). */
	TArray<FString> MenuSources()
	{
		const FString Dir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test"));
		TArray<FString> Found, Out;
		IFileManager::Get().FindFiles(Found, *(Dir / TEXT("*.*")), true, false);
		for (const FString& F : Found)
		{
			const bool bCpp = F.EndsWith(TEXT(".cpp")) || F.EndsWith(TEXT(".h"));
			if (bCpp && (F.StartsWith(TEXT("Menu")) || F.Contains(TEXT("Widget")))) { Out.Add(Dir / F); }
		}
		return Out;
	}

	/** Every "UI_..." id that appears in a string literal. */
	void CollectIds(const FString& Src, TSet<FString>& Ids)
	{
		int32 Pos = 0;
		while ((Pos = Src.Find(TEXT("\"UI_"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos)) != INDEX_NONE)
		{
			const int32 End = Src.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos + 1);
			if (End == INDEX_NONE) { break; }
			Ids.Add(Src.Mid(Pos + 1, End - Pos - 1));
			Pos = End + 1;
		}
	}
}

MENU_TEST(FMenuStaticWidgets, "Test.M3Menu.Static.EveryMenuWidgetBlueprintExists")
bool FMenuStaticWidgets::RunTest(const FString&)
{
	for (const TCHAR* Name : WidgetNames())
	{
		const FString Pkg = FString(TEXT("/Game/UI/")) + Name;
		TestTrue(*FString::Printf(TEXT("%s exists"), *Pkg), FPackageName::DoesPackageExist(Pkg));
	}
	return true;
}

MENU_TEST(FMenuStaticTitleMap, "Test.M3Menu.Static.TheProjectStartsOnTheTitleMapAndItExists")
bool FMenuStaticTitleMap::RunTest(const FString&)
{
	const FString Ini = FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultEngine.ini"));
	FString Text;
	if (!TestTrue(TEXT("DefaultEngine.ini loads"), FFileHelper::LoadFileToString(Text, *Ini))) { return false; }
	FString Line;
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	for (const FString& L : Lines) { if (L.TrimStart().StartsWith(TEXT("GameDefaultMap="))) { Line = L.TrimStart(); } }
	if (!TestFalse(TEXT("GameDefaultMap is set"), Line.IsEmpty())) { return false; }
	TestTrue(TEXT("It is the title map"), Line.Contains(FString(TitleMap()) + TEXT(".")) || Line.EndsWith(TitleMap()));
	TestTrue(TEXT("The title map exists"), FPackageName::DoesPackageExist(TitleMap()));
	return true;
}

MENU_TEST(FMenuStaticFlowSource, "Test.M3Menu.Static.TheFlowLayerSourceExists")
bool FMenuStaticFlowSource::RunTest(const FString&)
{
	const FString Dir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Source/Test"));
	TestTrue(TEXT("MenuFlow.h"), IFileManager::Get().FileExists(*(Dir / TEXT("MenuFlow.h"))));
	TestTrue(TEXT("MenuFlow.cpp"), IFileManager::Get().FileExists(*(Dir / TEXT("MenuFlow.cpp"))));
	return true;
}

MENU_TEST(FMenuStaticNoLiterals, "Test.M3Menu.Static.MenuCodeHasNoHardCodedUiTextAndOnlyUsesIdsFromUiTextCsv")
bool FMenuStaticNoLiterals::RunTest(const FString&)
{
	FString Csv;
	if (!LoadCsv(*this, Csv)) { return false; }
	const TArray<FString> Files = MenuSources();
	if (!TestTrue(TEXT("There is menu C++ to scan"), Files.Num() >= 2)) { return false; }
	TSet<FString> Ids;
	for (const FString& Path : Files)
	{
		FString Src;
		if (!TestTrue(*FString::Printf(TEXT("%s loads"), *FPaths::GetCleanFilename(Path)), FFileHelper::LoadFileToString(Src, *Path))) { continue; }
		// Text that goes straight to the screen must come from the CSV, never from a literal.
		const TCHAR* Banned[] = { TEXT("INVTEXT("), TEXT("LOCTEXT("), TEXT("NSLOCTEXT("), TEXT("FText::FromString(TEXT(\""), TEXT("FText::FromString(FString(TEXT(\""), TEXT("AsCultureInvariant(TEXT(\""),
			TEXT("SetText(FText::FromString(TEXT(\"") };
		for (const TCHAR* B : Banned)
		{
			TestFalse(*FString::Printf(TEXT("%s has no %s"), *FPaths::GetCleanFilename(Path), B), Src.Contains(B, ESearchCase::CaseSensitive));
		}
		CollectIds(Src, Ids);
	}
	TestTrue(TEXT("The menu code uses ui_text.csv ids"), Ids.Num() >= 25);
	for (const FString& Id : Ids)
	{
		TestTrue(*FString::Printf(TEXT("%s is a row of ui_text.csv"), *Id), CsvHas(Csv, Id));
	}
	// The ids the flow layer itself hands to the widgets (see the contract).
	const TCHAR* Required[] = { TEXT("UI_SAVE_SAVED"), TEXT("UI_SAVE_LOADED"), TEXT("UI_SAVE_NONE"), TEXT("UI_SAVE_CORRUPT"), TEXT("UI_SAVE_NEWER"),
		TEXT("UI_RANK_TRAINEE"), TEXT("UI_RANK_COURIER"), TEXT("UI_RANK_SENIOR"), TEXT("UI_RANK_SHIFT_LEAD"), TEXT("UI_RANK_EMPLOYEE"),
		TEXT("UI_PAYOUT_FARE"), TEXT("UI_PAYOUT_TIP"), TEXT("UI_PAYOUT_MULTIPLIER"), TEXT("UI_PAYOUT_TOTAL"), TEXT("UI_PAYOUT_SCRAP"), TEXT("UI_PAYOUT_NEW_BEST"),
		TEXT("UI_REVIEW_RATING_UP"), TEXT("UI_REVIEW_RATING_DOWN"), TEXT("UI_FAIL_TITLE_BOOM"), TEXT("UI_FAIL_TITLE_TIME"), TEXT("UI_FAIL_SUB_BOOM"), TEXT("UI_FAIL_SUB_TIME"),
		TEXT("UI_MENU_GARAGE_BOUGHT"), TEXT("UI_MENU_GARAGE_EQUIPPED_TOAST"), TEXT("UI_UPGRADE_ENGINE"), TEXT("UI_UPGRADE_BOOST"), TEXT("UI_UPGRADE_STEERING"), TEXT("UI_UPGRADE_BRAKES"),
		TEXT("UI_UPGRADE_HULL"), TEXT("UI_UPGRADE_LASER_COIL"), TEXT("UI_UPGRADE_SCRAP_MAGNET") };
	for (const TCHAR* R : Required)
	{
		TestTrue(*FString::Printf(TEXT("%s is a row of ui_text.csv"), R), CsvHas(Csv, R));
		TestTrue(*FString::Printf(TEXT("The menu code uses %s"), R), Ids.Contains(R));
	}
	return true;
}

MENU_TEST(FMenuStaticCsvRows, "Test.M3Menu.Static.EveryUiIdThatTheScreensNeedIsInUiTextCsv")
bool FMenuStaticCsvRows::RunTest(const FString&)
{
	FString Csv;
	if (!LoadCsv(*this, Csv)) { return false; }
	const TCHAR* Ids[] = {
		// Title and name prompt
		TEXT("UI_TITLE_GAME"), TEXT("UI_TITLE_CONTINUE"), TEXT("UI_MENU_START"), TEXT("UI_TITLE_NEW_GAME"), TEXT("UI_MENU_OPTIONS"), TEXT("UI_MENU_QUIT"), TEXT("UI_TITLE_NAME_PROMPT"),
		TEXT("UI_TITLE_NAME_DEFAULT"), TEXT("UI_TITLE_ERASE_CONFIRM"), TEXT("UI_TITLE_ERASE_YES"), TEXT("UI_TITLE_QUIT_CONFIRM"),
		// Route map and order card
		TEXT("UI_MENU_ROUTE_MAP"), TEXT("UI_MENU_ROUTE_NEW"), TEXT("UI_MENU_ROUTE_LOCKED_NEEDS"), TEXT("UI_MENU_ROUTE_SOON"), TEXT("UI_MENU_ROUTE_SCRAP_REMINDER"), TEXT("UI_MENU_ROUTE_TO_TITLE"),
		TEXT("UI_MENU_ROUTE_GARAGE"), TEXT("UI_MENU_ROUTE_PROFILE"), TEXT("UI_ORDER_LAUNCH"), TEXT("UI_CUSTTYPE_NONE_QUIRK"),
		// Garage
		TEXT("UI_MENU_GARAGE_UPGRADES"), TEXT("UI_MENU_GARAGE_PAINT"), TEXT("UI_MENU_GARAGE_SCRAP"), TEXT("UI_MENU_GARAGE_SOLD_OUT"), TEXT("UI_MENU_GARAGE_CONFIRM_UPGRADE"),
		TEXT("UI_MENU_GARAGE_CONFIRM_ITEM"), TEXT("UI_MENU_GARAGE_NEED_MORE"), TEXT("UI_MENU_GARAGE_SELL_RESULT"), TEXT("UI_MENU_GARAGE_SELL_EMPTY"),
		// Profile
		TEXT("UI_MENU_PROFILE_RATING"), TEXT("UI_MENU_PROFILE_HISTORY"), TEXT("UI_MENU_PROFILE_TOP_RATED"), TEXT("UI_MENU_PROFILE_HR_HAT"), TEXT("UI_MENU_PROFILE_STARTER"),
		// Pause, options, save messages
		TEXT("UI_PAUSE_TITLE"), TEXT("UI_PAUSE_RESUME"), TEXT("UI_PAUSE_RETRY"), TEXT("UI_PAUSE_OPTIONS"), TEXT("UI_PAUSE_QUIT"), TEXT("UI_PAUSE_QUIT_CONFIRM"), TEXT("UI_PAUSE_QUIT_YES"),
		TEXT("UI_OPT_MUSIC"), TEXT("UI_OPT_SFX"), TEXT("UI_OPT_INVERT_Y"), TEXT("UI_OPT_RETICLE_NUDGE"), TEXT("UI_OPT_SLOWMO"), TEXT("UI_OPT_REDUCE_SHAKE"), TEXT("UI_OPT_REDUCE_BLUR"),
		TEXT("UI_SAVE_SAVED"), TEXT("UI_SAVE_LOADED"), TEXT("UI_SAVE_NONE"), TEXT("UI_SAVE_CORRUPT"), TEXT("UI_SAVE_NEWER"),
		// Payout
		TEXT("UI_PAYOUT_FARE"), TEXT("UI_PAYOUT_TIP"), TEXT("UI_PAYOUT_MULTIPLIER"), TEXT("UI_PAYOUT_TOTAL"), TEXT("UI_PAYOUT_SCRAP"), TEXT("UI_PAYOUT_NEW_BEST"),
		TEXT("UI_REVIEW_RATING_UP"), TEXT("UI_REVIEW_RATING_DOWN"), TEXT("UI_FAIL_TITLE_BOOM"), TEXT("UI_FAIL_TITLE_TIME"), TEXT("UI_FAIL_SUB_BOOM"), TEXT("UI_FAIL_SUB_TIME") };
	for (const TCHAR* Id : Ids) { TestTrue(*FString::Printf(TEXT("%s is in ui_text.csv"), Id), CsvHas(Csv, Id)); }
	return true;
}
