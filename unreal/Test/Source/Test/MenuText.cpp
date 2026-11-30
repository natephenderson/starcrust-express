#include "MenuText.h"
#include "CrustBucketHUD.h"

namespace MenuText
{
	FString Get(const TCHAR* Id)
	{
		return ACrustBucketHUD::GetUIText(FString(Id));
	}

	FString Get(const FName& Id)
	{
		return Id.IsNone() ? FString() : ACrustBucketHUD::GetUIText(Id.ToString());
	}

	FString Fmt(const TCHAR* Id, const TArray<TPair<FString, FString>>& Args)
	{
		FString Text = Get(Id);
		for (const TPair<FString, FString>& A : Args) { Text = Text.Replace(*A.Key, *A.Value); }
		return Text;
	}

	FString Fmt(const FName& Id, const TArray<TPair<FString, FString>>& Args)
	{
		return Fmt(*Id.ToString(), Args);
	}

	FString Num(int32 Value) { return FString::FromInt(Value); }

	FString Dec(float Value, int32 Digits) { return FString::Printf(TEXT("%.*f"), Digits, Value); }

	FString Pips(int32 Filled, int32 Total)
	{
		FString S;
		for (int32 i = 0; i < Total; ++i) { S += (i < Filled) ? TEXT("*") : TEXT("-"); }
		return S;
	}
}
