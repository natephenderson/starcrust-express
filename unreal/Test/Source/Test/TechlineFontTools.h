#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TechlineFontTools.generated.h"

/** Editor-only helper for unreal/Test/Scripts/import_techline_font.py: the stock font factory needs a Slate window, so a headless run builds the font assets here. */
UCLASS()
class TEST_API UTechlineFontTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Builds and saves a UFontFace from the TTF and a runtime UFont that uses it. False outside the editor or on failure. */
	UFUNCTION(BlueprintCallable, Category = "Techline")
	static bool BuildFontAssets(const FString& TtfPath, const FString& FacePackage, const FString& FontPackage);
};
