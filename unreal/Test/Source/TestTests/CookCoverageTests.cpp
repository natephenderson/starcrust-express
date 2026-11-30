// T-136 (code task T-137): packaged-build cook coverage. Assets loaded by string path are not cooked unless Config/DefaultGame.ini lists them
// (MapsToCook / DirectoriesToAlwaysCook) or they are GameDefaultMap. Scans Source/Test for "/Game/..." literals (format strings are cut at the first
// '%' token, so "/Game/Audio/%s/%s.%s" becomes the directory prefix "/Game/Audio/") and checks the ini files read from disk.

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"

#define CC_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace CookCov
{
	static FString Proj(const TCHAR* Rel) { return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), Rel)); }

	static FString PackageOf(FString P)
	{
		int32 Dot; if (P.FindChar(TEXT('.'), Dot)) P.LeftInline(Dot);
		return P;
	}

	static void ReadIni(TArray<FString>& Maps, TArray<FString>& Dirs, FString& DefaultMap, FString& Err)
	{
		TArray<FString> L;
		if (!FFileHelper::LoadFileToStringArray(L, *Proj(TEXT("Config/DefaultGame.ini")))) Err += TEXT("cannot read DefaultGame.ini; ");
		const FRegexPattern MapPat(TEXT("MapsToCook=[(]FilePath=\"([^\"]+)\"[)]")), DirPat(TEXT("DirectoriesToAlwaysCook=[(]Path=\"([^\"]+)\"[)]"));
		for (const FString& Line : L)
		{
			FRegexMatcher M(MapPat, Line); if (M.FindNext()) Maps.Add(PackageOf(M.GetCaptureGroup(1)));
			FRegexMatcher D(DirPat, Line); if (D.FindNext()) { FString P = D.GetCaptureGroup(1); P.RemoveFromEnd(TEXT("/")); Dirs.Add(P); }
		}
		TArray<FString> E;
		if (!FFileHelper::LoadFileToStringArray(E, *Proj(TEXT("Config/DefaultEngine.ini")))) Err += TEXT("cannot read DefaultEngine.ini; ");
		for (const FString& Line : E) if (Line.StartsWith(TEXT("GameDefaultMap="))) DefaultMap = PackageOf(Line.RightChop(15).TrimStartAndEnd());
	}

	// Collects every "/Game/..." literal in the file; format strings are cut at the first '%'.
	static void Scan(const FString& File, TMap<FString, FString>& OutPathToFile)
	{
		FString Text; if (!FFileHelper::LoadFileToString(Text, *File)) return;
		const FRegexPattern Pat(TEXT("\"(/Game/[^\"]*)\""));
		FRegexMatcher M(Pat, Text);
		while (M.FindNext())
		{
			FString P = M.GetCaptureGroup(1);
			int32 Pct; if (P.FindChar(TEXT('%'), Pct)) P.LeftInline(Pct);
			OutPathToFile.FindOrAdd(P) = FPaths::GetCleanFilename(File);
		}
	}

	static bool Covered(const FString& Path, const TArray<FString>& Maps, const TArray<FString>& Dirs, const FString& DefaultMap)
	{
		const FString Pkg = PackageOf(Path);
		if (Maps.Contains(Pkg) || Pkg == DefaultMap) return true;
		for (const FString& D : Dirs) if (Path.StartsWith(D + TEXT("/"))) return true;
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCookCovStringPaths, "Test.Packaging.CookCoverage.EveryStringLoadedGamePathIsCooked", CC_FLAGS)
bool FCookCovStringPaths::RunTest(const FString&)
{
	TArray<FString> Maps, Dirs; FString Default, Err;
	CookCov::ReadIni(Maps, Dirs, Default, Err);
	TestTrue(*FString::Printf(TEXT("ini files read (%s)"), *Err), Err.IsEmpty());

	TArray<FString> Files;
	IFileManager::Get().FindFilesRecursive(Files, *CookCov::Proj(TEXT("Source/Test")), TEXT("*.cpp"), true, false);
	TArray<FString> Headers; // FindFilesRecursive empties its output array, so use a second one
	IFileManager::Get().FindFilesRecursive(Headers, *CookCov::Proj(TEXT("Source/Test")), TEXT("*.h"), true, false);
	Files.Append(Headers);
	TestTrue(TEXT("found source files to scan"), Files.Num() > 20);

	TMap<FString, FString> Paths;
	for (const FString& F : Files) CookCov::Scan(F, Paths);
	TestTrue(*FString::Printf(TEXT("found /Game/ paths in source (%d files, %d paths, first %s)"), Files.Num(), Paths.Num(), Files.Num() ? *Files[0] : TEXT("")), Paths.Num() > 10);

	for (const TPair<FString, FString>& P : Paths)
		if (!CookCov::Covered(P.Key, Maps, Dirs, Default))
			AddError(FString::Printf(TEXT("Not cooked: %s (used in %s). Add it to MapsToCook/DirectoriesToAlwaysCook in Config/DefaultGame.ini"), *P.Key, *P.Value));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCookCovTunnelMaps, "Test.Packaging.CookCoverage.EveryTunnelRegistryMapIsInMapsToCook", CC_FLAGS)
bool FCookCovTunnelMaps::RunTest(const FString&)
{
	TArray<FString> Maps, Dirs; FString Default, Err;
	CookCov::ReadIni(Maps, Dirs, Default, Err);
	TestTrue(*FString::Printf(TEXT("ini files read (%s)"), *Err), Err.IsEmpty());

	TMap<FString, FString> Paths;
	CookCov::Scan(CookCov::Proj(TEXT("Source/Test/TunnelRegistry.cpp")), Paths);
	int32 MapCount = 0;
	for (const TPair<FString, FString>& P : Paths)
	{
		if (!P.Key.StartsWith(TEXT("/Game/Maps/"))) continue;
		++MapCount;
		TestTrue(*FString::Printf(TEXT("TunnelRegistry map %s is in MapsToCook"), *P.Key), Maps.Contains(CookCov::PackageOf(P.Key)));
	}
	TestTrue(TEXT("TunnelRegistry lists at least 3 maps"), MapCount >= 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCookCovStartMap, "Test.Packaging.CookCoverage.TitleMapIsTheDefaultMapAndCooked", CC_FLAGS)
bool FCookCovStartMap::RunTest(const FString&)
{
	TArray<FString> Maps, Dirs; FString Default, Err;
	CookCov::ReadIni(Maps, Dirs, Default, Err);
	TestEqual(TEXT("GameDefaultMap"), Default, FString(TEXT("/Game/Maps/M3_Title")));
	return true;
}
