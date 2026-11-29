#include "ProfileStore.h"
#include "StarcrustSaveGame.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	UStarcrustSaveGame* GActive = nullptr;
	FString GSlot;
	bool GSlotSet = false;
	int32 GSaveCount = 0;

	/** The engine's save format starts with the GVAS magic. Junk is rejected before the engine parses it. */
	bool LooksLikeSave(const TArray<uint8>& Bytes)
	{
		return Bytes.Num() > 8 && Bytes[0] == 'G' && Bytes[1] == 'V' && Bytes[2] == 'A' && Bytes[3] == 'S';
	}
}

UStarcrustSaveGame& FProfileStore::Get()
{
	if (!GActive || !IsValid(GActive))
	{
		GActive = NewObject<UStarcrustSaveGame>(GetTransientPackage());
		GActive->AddToRoot();
	}
	return *GActive;
}

void FProfileStore::ResetActive()
{
	Get().ResetToNewGame();
}

FString FProfileStore::GetSlotName()
{
	if (GSlotSet) { return GSlot; }
	return GIsAutomationTesting ? TEXT("Slot0_Automation") : TEXT("Slot0");
}

void FProfileStore::SetSlotName(const FString& Slot)
{
	GSlot = Slot;
	GSlotSet = true;
}

FString FProfileStore::GetSavePath(const FString& Slot)
{
	return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav"));
}

bool FProfileStore::HasSave()
{
	return IFileManager::Get().FileExists(*GetSavePath(GetSlotName()));
}

bool FProfileStore::SaveActive()
{
	UStarcrustSaveGame& P = Get();
	P.SaveVersion = UStarcrustSaveGame::CurrentVersion;
	P.StoredDriverRating = P.GetDriverRating();
	TArray<uint8> Bytes;
	if (!UGameplayStatics::SaveGameToMemory(&P, Bytes)) { return false; }
	const FString Path = GetSavePath(GetSlotName());
	const FString Tmp = Path + TEXT(".tmp");
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
	if (!FFileHelper::SaveArrayToFile(Bytes, *Tmp)) { return false; }
	if (!IFileManager::Get().Move(*Path, *Tmp, true, true, false, true))
	{
		IFileManager::Get().Delete(*Tmp, false, true, true);
		return false;
	}
	++GSaveCount;
	return true;
}

ELoadResult FProfileStore::LoadActive()
{
	const FString Slot = GetSlotName();
	const FString Path = GetSavePath(Slot);
	if (!IFileManager::Get().FileExists(*Path)) { return ELoadResult::NoSave; }
	TArray<uint8> Bytes;
	UStarcrustSaveGame* Loaded = nullptr;
	if (FFileHelper::LoadFileToArray(Bytes, *Path) && LooksLikeSave(Bytes))
	{
		Loaded = Cast<UStarcrustSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	}
	if (!Loaded)
	{
		const FString Dir = FPaths::GetPath(Path);
		const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
		FString Backup = Dir / (Slot + TEXT("_corrupt_") + Stamp + TEXT(".bak"));
		for (int32 n = 2; IFileManager::Get().FileExists(*Backup); ++n)
		{
			Backup = Dir / (Slot + TEXT("_corrupt_") + Stamp + FString::Printf(TEXT("_%d.bak"), n));
		}
		IFileManager::Get().Move(*Backup, *Path, false, true, false, true);
		return ELoadResult::Corrupt;
	}
	if (Loaded->SaveVersion > UStarcrustSaveGame::CurrentVersion) { return ELoadResult::NewerVersion; }
	Get().CopyFrom(*Loaded);
	return ELoadResult::Ok;
}

int32 FProfileStore::GetSaveCount()
{
	return GSaveCount;
}

void FProfileStore::FlushSaves()
{
}

void FProfileStore::AutosaveIfActive(const UStarcrustSaveGame* P)
{
	if (P && P == GActive) { SaveActive(); }
}
