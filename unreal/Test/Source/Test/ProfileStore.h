#pragma once

#include "CoreMinimal.h"
#include "ProfileTypes.h"

class UStarcrustSaveGame;

/** The one place that touches the disk for the profile (Design Doc: Save game (M3)). The active profile is what the run code and the Garage read and write. */
struct TEST_API FProfileStore
{
	/** The ACTIVE profile (rooted, created as a new game on first use). */
	static UStarcrustSaveGame& Get();
	/** The active profile becomes a new game, in memory only: no disk access, no autosave. */
	static void ResetActive();

	/** Default "Slot0" (slot 0); "Slot0_Automation" while GIsAutomationTesting so a test run never touches the player's save. */
	static FString GetSlotName();
	static void SetSlotName(const FString& Slot);
	/** Saved/SaveGames/<Slot>.sav, as UGameplayStatics::SaveGameToSlot writes it. */
	static FString GetSavePath(const FString& Slot);
	static bool HasSave();

	/** Synchronous write of the active profile: temp file, then swapped in (no .tmp is left behind). */
	static bool SaveActive();
	/** Ok: the file replaces the active profile. NoSave: nothing changes. NewerVersion: file untouched, profile unchanged. Corrupt: file renamed to <Slot>_corrupt_<time>.bak, profile unchanged. */
	static ELoadResult LoadActive();
	/** Successful writes since the process started. */
	static int32 GetSaveCount();
	/** Writes are synchronous today, so this returns at once; callers use it so a later background write needs no change. */
	static void FlushSaves();

	/** Called by the profile after a successful change: saves when P is the active profile. */
	static void AutosaveIfActive(const UStarcrustSaveGame* P);
};
