// Debug console command for screenshot runs: TlScript "cmd|cmd|wait 2.5|cmd" runs console commands in order with waits between them. Works from -ExecCmds before the map has loaded.
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CoreMisc.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MenuDebug.h"
#include "CrustBucketPawn.h"
#include "Test.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"

namespace
{
	struct FTlScriptExec : public FSelfRegisteringExec
	{
		virtual bool Exec_Dev(UWorld* InWorld, const TCHAR* Cmd, FOutputDevice& Ar) override
		{
			if (FParse::Command(&Cmd, TEXT("TlMenu")))
			{
				// Drives the menu flow from the console (packaged smoke runs): TlMenu start | submit Name | select 0 | launch ...
				const FString Result = UMenuDebugLibrary::MenuCommand(InWorld, FString(Cmd).TrimStartAndEnd());
				UE_LOG(LogTest, Log, TEXT("TlMenu %s -> %s"), Cmd, *Result);
				return true;
			}
			if (FParse::Command(&Cmd, TEXT("TlReport")))
			{
				// One log line with what the smoke test needs: ship transform, possession, input mapping, steer input, Slate focus.
				APlayerController* PC = InWorld ? UGameplayStatics::GetPlayerController(InWorld, 0) : nullptr;
				ACrustBucketPawn* Ship = nullptr;
				if (InWorld) { for (TActorIterator<ACrustBucketPawn> It(InWorld); It; ++It) { Ship = *It; break; } }
				const TSharedPtr<SWidget> Focus = FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetKeyboardFocusedWidget() : nullptr;
				const bool bViewportFocus = GEngine && GEngine->GameViewport && Focus.IsValid() && Focus == GEngine->GameViewport->GetGameViewportWidget();
				// T-169: where the view really is relative to the ship (the city camera once sat 300 m away, facing away).
				double CamDistM = -1.0, CamDot = -2.0;
				if (PC && PC->PlayerCameraManager && Ship)
				{
					const FMinimalViewInfo& V = PC->PlayerCameraManager->GetCameraCacheView();
					CamDistM = FVector::Dist(V.Location, Ship->GetActorLocation()) / 100.0;
					CamDot = FVector::DotProduct(V.Rotation.Vector(), (Ship->GetActorLocation() - V.Location).GetSafeNormal());
				}
				UE_LOG(LogTest, Log, TEXT("TlReport: map=%s ship=%s loc=%s rot=%s possessed=%d inputMapped=%d cursor=%d viewportFocused=%d focusWidget=%s camDistM=%.1f camDot=%.2f"),
					InWorld ? *InWorld->GetMapName() : TEXT("?"), Ship ? *Ship->GetName() : TEXT("none"),
					Ship ? *Ship->GetActorLocation().ToCompactString() : TEXT("-"), Ship ? *Ship->GetActorRotation().ToCompactString() : TEXT("-"),
					(PC && Ship && PC->GetPawn() == Ship) ? 1 : 0, (Ship && Ship->IsInputMapped()) ? 1 : 0, (PC && PC->bShowMouseCursor) ? 1 : 0,
					bViewportFocus ? 1 : 0, Focus.IsValid() ? *Focus->GetTypeAsString() : TEXT("none"), CamDistM, CamDot);
				return true;
			}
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
