#pragma once

#include "CoreMinimal.h"

/** Text for the menu widgets: every string comes from design/ui_text.csv by id (never typed in code). */
namespace MenuText
{
	/** The row's text; an unknown id returns the id itself so a missing string is visible. */
	TEST_API FString Get(const FName& Id);
	TEST_API FString Get(const TCHAR* Id);
	/** The row's text with each {Key} replaced by its value. */
	TEST_API FString Fmt(const FName& Id, const TArray<TPair<FString, FString>>& Args);
	TEST_API FString Fmt(const TCHAR* Id, const TArray<TPair<FString, FString>>& Args);
	/** An integer with thousands kept plain (no grouping). */
	TEST_API FString Num(int32 Value);
	/** One decimal. */
	TEST_API FString Dec(float Value, int32 Digits = 1);
	/** Star pips: Filled of Total as "*" and "-" (a graphic, not text). */
	TEST_API FString Pips(int32 Filled, int32 Total);
}
