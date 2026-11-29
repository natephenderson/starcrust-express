// T-105 (code task T-106): the Garage, Profile and Options screens of the menu flow, and the toasts. API contract: M3MenuHelpers.h.
// Spec: design/design_doc.md "Currency and the Garage" (Garage screens, in detail), "Garage upgrades (M3)", "Starter cosmetics (M3)", "Screens and flow (M3)" (Profile, Options, Messages), "Save game (M3)" (when it saves).

#include "M3MenuHelpers.h"
using namespace M3Menu;

namespace
{
	/** Route map on a clean slot with a given wallet, in the Garage. */
	bool ToGarage(FMenuFlow& F, int32 Cheddar = 0, int32 Scrap = 0)
	{
		if (!ToRoute(F)) { return false; }
		FProfileStore::Get().Cheddar = Cheddar;
		FProfileStore::Get().ScrapInHold = Scrap;
		return F.OpenGarage();
	}

	const FUpgradeRowView* Row(const TArray<FUpgradeRowView>& Rows, EUpgradeId Id)
	{
		for (const FUpgradeRowView& R : Rows) { if (R.Id == Id) { return &R; } }
		return nullptr;
	}

	const FItemRowView* Item(const TArray<FItemRowView>& Rows, const TCHAR* Id)
	{
		for (const FItemRowView& R : Rows) { if (R.Id == FName(Id)) { return &R; } }
		return nullptr;
	}
}

// ---------------------------------------------------------------- Garage: opening and tabs

MENU_TEST(FMenuGarageOpen, "Test.M3Menu.Garage.OpensFromTheRouteMapOnTheUpgradesTabAndHasThreeTabs")
bool FMenuGarageOpen::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F))) { return false; }
	TestTrue(TEXT("Garage screen"), F.GetScreen() == EMenuScreen::Garage);
	TestTrue(TEXT("Upgrades tab"), F.GetGarageTab() == EGarageTab::Upgrades);
	TestTrue(TEXT("Paint and Parts"), F.SetGarageTab(EGarageTab::PaintAndParts) && F.GetGarageTab() == EGarageTab::PaintAndParts);
	TestTrue(TEXT("Sell Scrap"), F.SetGarageTab(EGarageTab::SellScrap) && F.GetGarageTab() == EGarageTab::SellScrap);
	TestTrue(TEXT("Back to the Route map"), F.Back() && F.GetScreen() == EMenuScreen::RouteMap);
	TestFalse(TEXT("SetGarageTab outside the Garage"), F.SetGarageTab(EGarageTab::Upgrades));
	return true;
}

MENU_TEST(FMenuGarageActionsOutside, "Test.M3Menu.Garage.ActionsAreRefusedOutsideTheGarage")
bool FMenuGarageActionsOutside::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	ToRoute(F);
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.Cheddar = 5000; P.ScrapInHold = 10;
	TestFalse(TEXT("BuyUpgrade on the Route map"), F.BuyUpgrade(EUpgradeId::Engine));
	TestFalse(TEXT("BuyCosmetic on the Route map"), F.BuyCosmetic(TEXT("Paint_TomatoRed")));
	TestFalse(TEXT("Equip on the Route map"), F.Equip(TEXT("Paint_PlorzodOrange")));
	TestEqual(TEXT("SellScrap on the Route map"), F.SellScrap(), 0);
	TestEqual(TEXT("Nothing changed: Cheddar"), P.Cheddar, 5000);
	TestEqual(TEXT("Nothing changed: scrap"), P.ScrapInHold, 10);
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	return true;
}

// ---------------------------------------------------------------- Garage: Upgrades tab

MENU_TEST(FMenuGarageUpgradeRows, "Test.M3Menu.Garage.TheUpgradesTabHasSevenRowsWithPriceNextLevelAndAGreyedBuyWhenBroke")
bool FMenuGarageUpgradeRows::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 100))) { return false; }
	const TArray<FUpgradeRowView> Rows = F.GetUpgradeRows();
	if (!TestEqual(TEXT("Seven rows"), Rows.Num(), 7)) { return false; }
	const TCHAR* Names[7] = { TEXT("UI_UPGRADE_ENGINE"), TEXT("UI_UPGRADE_BOOST"), TEXT("UI_UPGRADE_STEERING"), TEXT("UI_UPGRADE_BRAKES"), TEXT("UI_UPGRADE_HULL"), TEXT("UI_UPGRADE_LASER_COIL"), TEXT("UI_UPGRADE_SCRAP_MAGNET") };
	for (int32 i = 0; i < 7; ++i)
	{
		const FUpgradeRowView& R = Rows[i];
		TestEqual(*FString::Printf(TEXT("Row %d is upgrade %d"), i, i), static_cast<int32>(R.Id), i);
		TestTrue(*FString::Printf(TEXT("Row %d name id"), i), R.NameUiId == FName(Names[i]));
		TestTrue(*FString::Printf(TEXT("Row %d effect id is the name + _EFFECT"), i), R.EffectUiId == FName(*(FString(Names[i]) + TEXT("_EFFECT"))));
		TestEqual(*FString::Printf(TEXT("Row %d level"), i), R.Level, 0);
		TestEqual(*FString::Printf(TEXT("Row %d max level"), i), R.MaxLevel, 5);
		TestFalse(*FString::Printf(TEXT("Row %d not maxed"), i), R.bMaxed);
		TestEqual(*FString::Printf(TEXT("Row %d next price"), i), R.NextPrice, 150);
		TestFalse(*FString::Printf(TEXT("Row %d: Buy greyed with 100 Cheddar"), i), R.bCanBuy);
		TestEqual(*FString::Printf(TEXT("Row %d: needs 50 more"), i), R.NeedMore, 50);
	}
	FProfileStore::Get().Cheddar = 150;
	const FUpgradeRowView* E = Row(F.GetUpgradeRows(), EUpgradeId::Engine);
	if (TestNotNull(TEXT("Engine row"), E)) { TestTrue(TEXT("Buy is live at exactly 150"), E->bCanBuy && E->NeedMore == 0); }
	return true;
}

MENU_TEST(FMenuGarageUpgradePrices, "Test.M3Menu.Garage.TheNextPriceFollowsTheLevel")
bool FMenuGarageUpgradePrices::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 10000))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	const int32 Expect[5] = { 150, 300, 600, 1200, 2400 };
	for (int32 L = 0; L < 5; ++L)
	{
		P.UpgradeLevels[static_cast<int32>(EUpgradeId::Brakes)] = L;
		const FUpgradeRowView* R = Row(F.GetUpgradeRows(), EUpgradeId::Brakes);
		if (!TestNotNull(TEXT("Row"), R)) { return false; }
		TestEqual(*FString::Printf(TEXT("Level %d: next price"), L), R->NextPrice, Expect[L]);
		TestEqual(*FString::Printf(TEXT("Level %d: level shown"), L), R->Level, L);
	}
	return true;
}

MENU_TEST(FMenuGarageMaxed, "Test.M3Menu.Garage.AMaxedUpgradeShowsMaxLevelAndCannotBeBought")
bool FMenuGarageMaxed::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 99999))) { return false; }
	FProfileStore::Get().UpgradeLevels[static_cast<int32>(EUpgradeId::Engine)] = 5;
	const FUpgradeRowView* R = Row(F.GetUpgradeRows(), EUpgradeId::Engine);
	if (!TestNotNull(TEXT("Row"), R)) { return false; }
	TestTrue(TEXT("Maxed"), R->bMaxed);
	TestEqual(TEXT("No next price"), R->NextPrice, 0);
	TestFalse(TEXT("Buy is not available"), R->bCanBuy);
	TestEqual(TEXT("Needs nothing"), R->NeedMore, 0);
	TestFalse(TEXT("BuyUpgrade refused"), F.BuyUpgrade(EUpgradeId::Engine));
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	return true;
}

MENU_TEST(FMenuGarageBuyConfirm, "Test.M3Menu.Garage.BuyUpgradeOpensAConfirmAndSpendsNothingUntilYes")
bool FMenuGarageBuyConfirm::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 400))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	const int32 Saves = FProfileStore::GetSaveCount();
	TestTrue(TEXT("BuyUpgrade opens the dialog"), F.BuyUpgrade(EUpgradeId::Steering));
	TestTrue(TEXT("BuyUpgrade dialog"), F.GetConfirm() == EMenuConfirm::BuyUpgrade);
	TestEqual(TEXT("Nothing spent"), P.Cheddar, 400);
	TestEqual(TEXT("Level unchanged"), P.GetUpgradeLevel(EUpgradeId::Steering), 0);
	TestTrue(TEXT("Cancel"), F.Confirm(false));
	TestEqual(TEXT("Still nothing spent"), P.Cheddar, 400);
	TestEqual(TEXT("Level unchanged"), P.GetUpgradeLevel(EUpgradeId::Steering), 0);
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	TestTrue(TEXT("Still in the Garage"), F.GetScreen() == EMenuScreen::Garage);
	return true;
}

MENU_TEST(FMenuGarageBuyYes, "Test.M3Menu.Garage.ConfirmingAnUpgradeGoesThroughTheProfileSpendsOnceAndAutosaves")
bool FMenuGarageBuyYes::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 400))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	FProfileStore::SaveActive();
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	F.BuyUpgrade(EUpgradeId::Steering);
	TestTrue(TEXT("Yes"), F.Confirm(true));
	TestEqual(TEXT("Cheddar 400 - 150"), P.Cheddar, 250);
	TestEqual(TEXT("Level 1"), P.GetUpgradeLevel(EUpgradeId::Steering), 1);
	TestEqual(TEXT("Exactly one save"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("Dialog closed"), F.GetConfirm() == EMenuConfirm::None);
	TestEqual(TEXT("The header balance updated"), F.GetHeader().Cheddar, 250);
	TestTrue(TEXT("Toast: bought"), HasToast(F, TEXT("UI_MENU_GARAGE_BOUGHT")));
	TestTrue(TEXT("Toast: saved"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	FProfileStore::FlushSaves();
	UStarcrustSaveGame* OnDisk = Cast<UStarcrustSaveGame>(UGameplayStatics::LoadGameFromSlot(TestSlot(), 0));
	if (TestNotNull(TEXT("The file loads"), OnDisk)) { TestEqual(TEXT("The purchase is on disk"), OnDisk->GetUpgradeLevel(EUpgradeId::Steering), 1); }
	const FUpgradeRowView* R = Row(F.GetUpgradeRows(), EUpgradeId::Steering);
	if (TestNotNull(TEXT("Row"), R)) { TestTrue(TEXT("Row now level 1, next price 300"), R->Level == 1 && R->NextPrice == 300); }
	return true;
}

MENU_TEST(FMenuGarageBuyBroke, "Test.M3Menu.Garage.BuyingWithTooLittleCheddarIsRefusedWithNoDialogNoChangeAndNoSave")
bool FMenuGarageBuyBroke::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 149))) { return false; }
	const int32 Saves = FProfileStore::GetSaveCount();
	F.ClearToasts();
	TestFalse(TEXT("BuyUpgrade refused"), F.BuyUpgrade(EUpgradeId::Engine));
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	TestEqual(TEXT("Cheddar unchanged"), FProfileStore::Get().Cheddar, 149);
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	TestFalse(TEXT("No Saved toast"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	TestFalse(TEXT("No bought toast"), HasToast(F, TEXT("UI_MENU_GARAGE_BOUGHT")));
	return true;
}

// ---------------------------------------------------------------- Garage: Paint and Parts

MENU_TEST(FMenuGarageItems, "Test.M3Menu.Garage.EachGroupListsItsFreeDefaultFirstThenTheCatalogueItemsWithState")
bool FMenuGarageItems::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 200))) { return false; }
	struct FGroup { ECosmeticGroup G; int32 Rows; const TCHAR* Default; };
	const FGroup Groups[5] = { { ECosmeticGroup::Paint, 5, TEXT("Paint_PlorzodOrange") }, { ECosmeticGroup::Decal, 3, TEXT("Decal_None") }, { ECosmeticGroup::Trail, 3, TEXT("Trail_Standard") },
		{ ECosmeticGroup::Topper, 3, TEXT("Topper_Plorzod") }, { ECosmeticGroup::LaserColour, 3, TEXT("Laser_Red") } };
	int32 Total = 0;
	for (const FGroup& G : Groups)
	{
		const TArray<FItemRowView> Rows = F.GetItemRows(G.G);
		Total += Rows.Num();
		if (!TestEqual(*FString::Printf(TEXT("Group %d rows"), static_cast<int32>(G.G)), Rows.Num(), G.Rows)) { continue; }
		TestTrue(TEXT("The free default is first"), Rows[0].Id == FName(G.Default));
		TestEqual(TEXT("... price 0"), Rows[0].Price, 0);
		TestTrue(TEXT("... Equipped at the start"), Rows[0].State == ECosmeticState::Equipped);
		for (int32 i = 1; i < Rows.Num(); ++i)
		{
			TestTrue(TEXT("Every other item is for sale"), Rows[i].State == ECosmeticState::Buy && Rows[i].Price > 0 && Rows[i].Group == G.G);
		}
	}
	TestEqual(TEXT("17 rows in all (12 items and 5 defaults)"), Total, 17);
	const TArray<FItemRowView> Paint = F.GetItemRows(ECosmeticGroup::Paint);
	if (Paint.Num() == 5)
	{
		TestTrue(TEXT("Paint rows in table order: Tomato Red 100"), Paint[1].Id == FName(TEXT("Paint_TomatoRed")) && Paint[1].Price == 100);
		TestTrue(TEXT("Tomato Red affordable with 200"), Paint[1].bCanBuy && Paint[1].NeedMore == 0);
		TestTrue(TEXT("Cheese Wedge 200 affordable with exactly 200"), Paint[2].Id == FName(TEXT("Paint_CheeseWedge")) && Paint[2].bCanBuy);
		TestTrue(TEXT("Hot Flames 450 not affordable, needs 250"), Paint[3].Id == FName(TEXT("Paint_HotFlames")) && !Paint[3].bCanBuy && Paint[3].NeedMore == 250);
		TestTrue(TEXT("Gold Crust 1500 not affordable"), Paint[4].Id == FName(TEXT("Paint_GoldCrust")) && Paint[4].Price == 1500 && !Paint[4].bCanBuy);
	}
	return true;
}

MENU_TEST(FMenuGarageBuyCosmetic, "Test.M3Menu.Garage.BuyingAnItemAsksThenBuysAndEquipsItAndTheDefaultBecomesOwned")
bool FMenuGarageBuyCosmetic::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 250))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	F.SetGarageTab(EGarageTab::PaintAndParts);
	FProfileStore::SaveActive();
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	TestTrue(TEXT("BuyCosmetic opens the dialog"), F.BuyCosmetic(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("BuyCosmetic dialog"), F.GetConfirm() == EMenuConfirm::BuyCosmetic);
	TestEqual(TEXT("Nothing spent yet"), P.Cheddar, 250);
	TestFalse(TEXT("Not owned yet"), P.IsCosmeticOwned(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("Yes"), F.Confirm(true));
	TestEqual(TEXT("Cheddar 250 - 100"), P.Cheddar, 150);
	TestTrue(TEXT("Owned"), P.IsCosmeticOwned(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("Equipped at once"), P.GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_TomatoRed")));
	TestEqual(TEXT("One save"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("Toast: bought"), HasToast(F, TEXT("UI_MENU_GARAGE_BOUGHT")));
	const TArray<FItemRowView> Rows = F.GetItemRows(ECosmeticGroup::Paint);
	const FItemRowView* Tomato = Item(Rows, TEXT("Paint_TomatoRed"));
	const FItemRowView* Orange = Item(Rows, TEXT("Paint_PlorzodOrange"));
	if (TestTrue(TEXT("Rows found"), Tomato && Orange))
	{
		TestTrue(TEXT("Tomato Red is Equipped"), Tomato->State == ECosmeticState::Equipped);
		TestTrue(TEXT("The default paint is now Owned (one equipped per group)"), Orange->State == ECosmeticState::Owned);
	}
	return true;
}

MENU_TEST(FMenuGarageBuyCosmeticNo, "Test.M3Menu.Garage.CancellingAnItemPurchaseBuysAndEquipsNothing")
bool FMenuGarageBuyCosmeticNo::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 250))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	const int32 Saves = FProfileStore::GetSaveCount();
	F.BuyCosmetic(TEXT("Paint_TomatoRed"));
	TestTrue(TEXT("Back cancels the dialog"), F.Back());
	TestEqual(TEXT("Cheddar unchanged"), P.Cheddar, 250);
	TestFalse(TEXT("Not owned"), P.IsCosmeticOwned(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("Default still equipped"), P.GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange")));
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	TestTrue(TEXT("Still in the Garage"), F.GetScreen() == EMenuScreen::Garage);
	return true;
}

MENU_TEST(FMenuGarageBuyCosmeticRefused, "Test.M3Menu.Garage.CosmeticsThatCannotBeBoughtAreRefusedWithoutADialog")
bool FMenuGarageBuyCosmeticRefused::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 150))) { return false; }
	const int32 Saves = FProfileStore::GetSaveCount();
	TestFalse(TEXT("Too expensive (Gold Crust)"), F.BuyCosmetic(TEXT("Paint_GoldCrust")));
	TestFalse(TEXT("A free default is not for sale"), F.BuyCosmetic(TEXT("Paint_PlorzodOrange")));
	TestFalse(TEXT("Unknown id"), F.BuyCosmetic(TEXT("Paint_Nonsense")));
	TestTrue(TEXT("No dialog"), F.GetConfirm() == EMenuConfirm::None);
	FProfileStore::Get().OwnedCosmetics.Add(TEXT("Paint_TomatoRed"));
	TestFalse(TEXT("Already owned"), F.BuyCosmetic(TEXT("Paint_TomatoRed")));
	TestTrue(TEXT("Still no dialog"), F.GetConfirm() == EMenuConfirm::None);
	TestEqual(TEXT("Cheddar unchanged"), FProfileStore::Get().Cheddar, 150);
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	return true;
}

MENU_TEST(FMenuGarageEquip, "Test.M3Menu.Garage.EquipSwitchesAnOwnedItemInItsGroupAutosavesAndToasts")
bool FMenuGarageEquip::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 1000))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.BuyCosmetic(TEXT("Paint_TomatoRed"));
	P.BuyCosmetic(TEXT("Trail_MeltedCheese"));
	TestTrue(TEXT("Set-up: tomato equipped"), P.GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_TomatoRed")));
	FProfileStore::FlushSaves();
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	TestTrue(TEXT("Equip the default paint again"), F.Equip(TEXT("Paint_PlorzodOrange")));
	TestTrue(TEXT("Paint switched"), P.GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange")));
	TestTrue(TEXT("The trail group is untouched"), P.GetEquippedCosmetic(ECosmeticGroup::Trail) == FName(TEXT("Trail_MeltedCheese")));
	TestEqual(TEXT("One save"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("No dialog for Equip"), F.GetConfirm() == EMenuConfirm::None);
	TestTrue(TEXT("Toast: equipped"), HasToast(F, TEXT("UI_MENU_GARAGE_EQUIPPED_TOAST")));
	TestEqual(TEXT("Cheddar not spent"), P.Cheddar, 1000 - 100 - 300);
	return true;
}

MENU_TEST(FMenuGarageEquipUnowned, "Test.M3Menu.Garage.EquippingAnItemYouDoNotOwnIsRefusedAndNothingSaves")
bool FMenuGarageEquipUnowned::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 1000))) { return false; }
	const int32 Saves = FProfileStore::GetSaveCount();
	F.ClearToasts();
	TestFalse(TEXT("Unowned"), F.Equip(TEXT("Paint_GoldCrust")));
	TestFalse(TEXT("Unknown"), F.Equip(TEXT("Paint_Nonsense")));
	TestTrue(TEXT("Paint unchanged"), FProfileStore::Get().GetEquippedCosmetic(ECosmeticGroup::Paint) == FName(TEXT("Paint_PlorzodOrange")));
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	TestFalse(TEXT("No toast"), HasToast(F, TEXT("UI_MENU_GARAGE_EQUIPPED_TOAST")));
	return true;
}

// ---------------------------------------------------------------- Garage: Sell Scrap

MENU_TEST(FMenuGarageSellView, "Test.M3Menu.Garage.TheSellScrapTabShowsTheHoldAndItsValue")
bool FMenuGarageSellView::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 0, 37))) { return false; }
	F.SetGarageTab(EGarageTab::SellScrap);
	FSellView V = F.GetSellView();
	TestEqual(TEXT("Scrap in the hold"), V.Scrap, 37);
	TestEqual(TEXT("Worth 1 Cheddar each"), V.Value, 37);
	TestFalse(TEXT("Not empty"), V.bEmpty);
	TestFalse(TEXT("No result yet"), V.bHasResult);
	FProfileStore::Get().ScrapInHold = 0;
	TestTrue(TEXT("Empty hold"), F.GetSellView().bEmpty);
	return true;
}

MENU_TEST(FMenuGarageSell, "Test.M3Menu.Garage.SellAllScrapPaysOneCheddarEachEmptiesTheHoldAutosavesAndShowsTheResult")
bool FMenuGarageSell::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 10, 40))) { return false; }
	UStarcrustSaveGame& P = FProfileStore::Get();
	P.TotalCheddarEarned = 0;
	FProfileStore::FlushSaves();
	F.ClearToasts();
	const int32 Saves = FProfileStore::GetSaveCount();
	TestEqual(TEXT("Returns the Cheddar gained"), F.SellScrap(), 40);
	TestEqual(TEXT("Cheddar 10 + 40"), P.Cheddar, 50);
	TestEqual(TEXT("Total earned counts it"), P.TotalCheddarEarned, 40);
	TestEqual(TEXT("The hold is empty"), P.ScrapInHold, 0);
	TestEqual(TEXT("One save"), FProfileStore::GetSaveCount(), Saves + 1);
	TestTrue(TEXT("Toast: saved"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	TestEqual(TEXT("The header shows no scrap"), F.GetHeader().Scrap, 0);
	TestEqual(TEXT("The header shows the Cheddar"), F.GetHeader().Cheddar, 50);
	const FSellView V = F.GetSellView();
	TestTrue(TEXT("The result is shown: Sold 40 scrap for 40 Cheddar"), V.bHasResult && V.SoldScrap == 40 && V.SoldCheddar == 40);
	TestTrue(TEXT("The hold is empty now"), V.bEmpty && V.Scrap == 0);
	return true;
}

MENU_TEST(FMenuGarageSellEmpty, "Test.M3Menu.Garage.SellingWithAnEmptyHoldPaysNothingAndDoesNotSave")
bool FMenuGarageSellEmpty::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 10, 0))) { return false; }
	const int32 Saves = FProfileStore::GetSaveCount();
	F.ClearToasts();
	TestEqual(TEXT("Nothing gained"), F.SellScrap(), 0);
	TestEqual(TEXT("Cheddar unchanged"), FProfileStore::Get().Cheddar, 10);
	TestEqual(TEXT("No save"), FProfileStore::GetSaveCount(), Saves);
	TestFalse(TEXT("No Saved toast"), HasToast(F, TEXT("UI_SAVE_SAVED")));
	return true;
}

MENU_TEST(FMenuGarageHeader, "Test.M3Menu.Garage.TheWalletHeaderIsLiveOnTheGarageScreenToo")
bool FMenuGarageHeader::RunTest(const FString&)
{
	FSlotScope Slot;
	FMenuFlow F;
	if (!TestTrue(TEXT("Open"), ToGarage(F, 321, 7))) { return false; }
	const FHeaderView H = F.GetHeader();
	TestEqual(TEXT("Cheddar"), H.Cheddar, 321);
	TestEqual(TEXT("Scrap"), H.Scrap, 7);
	return true;
}
