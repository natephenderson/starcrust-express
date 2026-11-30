// Debug console command for screenshot runs: TlScript "cmd|cmd|wait 2.5|cmd" runs console commands in order with waits between them. Works from -ExecCmds before the map has loaded.
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CoreMisc.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	struct FTlScriptExec : public FSelfRegisteringExec
	{
		virtual bool Exec_Dev(UWorld* InWorld, const TCHAR* Cmd, FOutputDevice& Ar) override
		{
			if (!FParse::Command(&Cmd, TEXT("TlScript"))) { return false; }
			struct FRun { TArray<FString> Steps; int32 Next = 0; float Wait = 0.f; };
			TSharedRef<FRun> Run = MakeShared<FRun>();
			FString(Cmd).TrimQuotes().ParseIntoArray(Run->Steps, TEXT("|"));
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float Dt)
			{
				Run->Wait -= Dt;
				while (Run->Wait <= 0.f && Run->Next < Run->Steps.Num())
				{
					const FString Step = Run->Steps[Run->Next++].TrimStartAndEnd();
					if (Step.StartsWith(TEXT("wait "))) { Run->Wait = FCString::Atof(*Step.Mid(5)); continue; }
					if (!GEngine) { continue; }
					UWorld* World = GEngine->GetCurrentPlayWorld();
					if (!World && GEngine->GetWorldContexts().Num() > 0) { World = GEngine->GetWorldContexts()[0].World(); }
					APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
					if (PC) { PC->ConsoleCommand(Step); } else { GEngine->Exec(World, *Step); }
				}
				return Run->Next < Run->Steps.Num();
			}));
			return true;
		}
	};
	FTlScriptExec GTlScriptExec;
}
