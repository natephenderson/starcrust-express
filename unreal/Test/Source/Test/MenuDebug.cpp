#include "MenuDebug.h"
#include "MenuFlowSubsystem.h"
#include "ProfileStore.h"
#include "StarcrustSaveGame.h"

FString UMenuDebugLibrary::MenuCommand(UObject* WorldContext, const FString& Command)
{
	UMenuFlowSubsystem* Sub = UMenuFlowSubsystem::Get(WorldContext);
	if (!Sub) { return FString(TEXT("no flow")); }
	FMenuFlow& F = Sub->GetFlow();
	TArray<FString> Parts;
	Command.ParseIntoArray(Parts, TEXT(" "));
	if (Parts.IsEmpty()) { return FString(); }
	const FString& C = Parts[0];
	const int32 N = Parts.Num() > 1 ? FCString::Atoi(*Parts[1]) : 0;
	bool bOk = true;
	if (C == TEXT("start")) { bOk = F.StartGame(); }
	else if (C == TEXT("continue")) { bOk = F.Continue(); }
	else if (C == TEXT("submit")) { bOk = F.SubmitName(Parts.Num() > 1 ? Parts[1] : FString()); }
	else if (C == TEXT("select")) { bOk = F.SelectCard(N); }
	else if (C == TEXT("garage")) { bOk = F.OpenGarage(); }
	else if (C == TEXT("tab")) { bOk = F.SetGarageTab(static_cast<EGarageTab>(FMath::Clamp(N, 0, 2))); }
	else if (C == TEXT("buyupgrade")) { bOk = F.BuyUpgrade(static_cast<EUpgradeId>(N)); }
	else if (C == TEXT("profile")) { bOk = F.OpenProfile(); }
	else if (C == TEXT("options")) { bOk = F.OpenOptions(); }
	else if (C == TEXT("quit")) { bOk = F.QuitGame(false); }
	else if (C == TEXT("newgame")) { bOk = F.NewGame(false); }
	else if (C == TEXT("back")) { bOk = F.Back(); }
	else if (C == TEXT("launch")) { bOk = F.Launch(); }
	else if (C == TEXT("advance")) { bOk = F.Advance(); }
	else if (C == TEXT("pause")) { bOk = F.Pause(); }
	else if (C == TEXT("grant"))
	{
		UStarcrustSaveGame& P = FProfileStore::Get();
		P.Cheddar += N;
		P.ScrapInHold += 7;
	}
	else if (C == TEXT("unlockall"))
	{
		// Smoke runs: open every tunnel on the route map without playing for the stars.
		UStarcrustSaveGame& P = FProfileStore::Get();
		P.Normalize();
		for (FTunnelRecord& T : P.Tunnels) { T.bUnlocked = true; }
	}
	else { bOk = false; }
	return FString::Printf(TEXT("%s %s screen=%d"), *C, bOk ? TEXT("ok") : TEXT("refused"), static_cast<int32>(F.GetScreen()));
}
