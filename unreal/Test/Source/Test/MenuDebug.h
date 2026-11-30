#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MenuDebug.generated.h"

/** Drives the menu flow from editor Python (screenshot scripts): one command per call, e.g. "start", "submit", "select 0", "garage", "tab 1", "launch", "advance". */
UCLASS()
class TEST_API UMenuDebugLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Menu", meta = (WorldContext = "WorldContext"))
	static FString MenuCommand(UObject* WorldContext, const FString& Command);
};
