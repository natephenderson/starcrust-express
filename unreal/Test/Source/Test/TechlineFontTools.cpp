#include "TechlineFontTools.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

#if WITH_EDITOR
namespace
{
	bool SaveObject(UPackage* Pkg, UObject* Obj)
	{
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		const FString File = FPackageName::LongPackageNameToFilename(Pkg->GetName(), FPackageName::GetAssetPackageExtension());
		return UPackage::SavePackage(Pkg, Obj, *File, Args);
	}
}
#endif

bool UTechlineFontTools::BuildFontAssets(const FString& TtfPath, const FString& FacePackage, const FString& FontPackage)
{
#if WITH_EDITOR
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *TtfPath)) { return false; }
	UPackage* FacePkg = CreatePackage(*FacePackage);
	UFontFace* Face = NewObject<UFontFace>(FacePkg, *FPackageName::GetShortName(FacePackage), RF_Public | RF_Standalone);
	Face->InitializeFromBulkData(TtfPath, EFontHinting::Default, Bytes.GetData(), Bytes.Num());
	FacePkg->MarkPackageDirty();

	UPackage* FontPkg = CreatePackage(*FontPackage);
	UFont* Font = NewObject<UFont>(FontPkg, *FPackageName::GetShortName(FontPackage), RF_Public | RF_Standalone);
	Font->FontCacheType = EFontCacheType::Runtime;
	FTypefaceEntry Entry(TEXT("Default"));
	Entry.Font = FFontData(Face);
	Font->CompositeFont.DefaultTypeface.Fonts.Add(Entry);
	FontPkg->MarkPackageDirty();
	return SaveObject(FacePkg, Face) && SaveObject(FontPkg, Font);
#else
	return false;
#endif
}
