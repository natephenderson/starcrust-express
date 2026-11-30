#include "HudStyle.h"
#include "Engine/Font.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

namespace HudStyle
{
	FLinearColor Primary() { return FLinearColor::FromSRGBColor(FColor(0, 209, 209)); }
	FLinearColor Panel() { return FLinearColor::FromSRGBColor(FColor(15, 29, 69)); }
	FLinearColor Accent() { return FLinearColor::FromSRGBColor(FColor(140, 80, 230)); }
	FLinearColor Warning() { return FLinearColor::FromSRGBColor(FColor(255, 90, 60)); }
	FLinearColor Text() { return FLinearColor::FromSRGBColor(FColor(230, 251, 255)); }

	const TCHAR* FontPackage() { return TEXT("/Game/UI/Fonts/F_Techline"); }

	FString FontLicencePath()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectContentDir(), TEXT("UI/Fonts/OFL.txt")));
	}

	FSlateFontInfo Font(int32 Size)
	{
		const FString Path = FString(FontPackage()) + TEXT(".") + FPackageName::GetShortName(FontPackage());
		UFont* Face = LoadObject<UFont>(nullptr, *Path);
		return FSlateFontInfo(Face, static_cast<float>(Size));
	}
}
