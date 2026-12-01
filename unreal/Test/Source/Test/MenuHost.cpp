#include "MenuHost.h"
#include "StarcrustAudio.h"
#include "GraphicsSettings.h"
#include "MenuWidgets.h"
#include "MenuFlowSubsystem.h"
#include "MenuText.h"
#include "CrustBucketPawn.h"
#include "ProfileStore.h"
#include "StarcrustSaveGame.h"
#include "TunnelTrack.h"
#include "Blueprint/UserWidget.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Test.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"

namespace
{
	/** The widget blueprint of a screen (a thin subclass of the C++ screen), falling back to the C++ class when the asset is missing. */
	TSubclassOf<UMenuScreenWidget> ScreenClass(EMenuScreen Screen, bool bTunnelMap)
	{
		const TCHAR* Path = nullptr;
		UClass* Native = nullptr;
		switch (Screen)
		{
		case EMenuScreen::Title: Path = TEXT("/Game/UI/WBP_Title.WBP_Title_C"); Native = UMenuTitleWidget::StaticClass(); break;
		case EMenuScreen::NamePrompt: Path = TEXT("/Game/UI/WBP_NamePrompt.WBP_NamePrompt_C"); Native = UMenuNamePromptWidget::StaticClass(); break;
		case EMenuScreen::RouteMap: Path = TEXT("/Game/UI/WBP_RouteMap.WBP_RouteMap_C"); Native = UMenuRouteMapWidget::StaticClass(); break;
		case EMenuScreen::OrderCard: Path = TEXT("/Game/UI/WBP_OrderCard.WBP_OrderCard_C"); Native = UMenuOrderCardWidget::StaticClass(); break;
		case EMenuScreen::Payout:
		case EMenuScreen::FailScreen: Path = TEXT("/Game/UI/WBP_Payout.WBP_Payout_C"); Native = UMenuPayoutWidget::StaticClass(); break;
		case EMenuScreen::Garage: Path = TEXT("/Game/UI/WBP_Garage.WBP_Garage_C"); Native = UMenuGarageWidget::StaticClass(); break;
		case EMenuScreen::Profile: Path = TEXT("/Game/UI/WBP_Profile.WBP_Profile_C"); Native = UMenuProfileWidget::StaticClass(); break;
		case EMenuScreen::Pause: Path = TEXT("/Game/UI/WBP_Pause.WBP_Pause_C"); Native = UMenuPauseWidget::StaticClass(); break;
		case EMenuScreen::Options: Path = TEXT("/Game/UI/WBP_Options.WBP_Options_C"); Native = UMenuOptionsWidget::StaticClass(); break;
		default: return nullptr;
		}
		// The title map shows the menu screens; the tunnel map shows the ones that belong to a run.
		const bool bRunScreen = Screen == EMenuScreen::Payout || Screen == EMenuScreen::FailScreen || Screen == EMenuScreen::Pause;
		if (bRunScreen != bTunnelMap && Screen != EMenuScreen::Options) { return nullptr; }
		UClass* Loaded = LoadClass<UMenuScreenWidget>(nullptr, Path);
		return Loaded ? Loaded : Native;
	}

	TSubclassOf<UMenuScreenWidget> AuxClass(bool bConfirm)
	{
		UClass* Loaded = LoadClass<UMenuScreenWidget>(nullptr, bConfirm ? TEXT("/Game/UI/WBP_Confirm.WBP_Confirm_C") : TEXT("/Game/UI/WBP_Toast.WBP_Toast_C"));
		if (Loaded) { return Loaded; }
		return bConfirm ? UMenuConfirmWidget::StaticClass() : UMenuToastWidget::StaticClass();
	}
}

UMenuHost* UMenuHost::Create(AHUD* Owner)
{
	UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld() || !UMenuFlowSubsystem::Get(Owner)) { return nullptr; }
	UMenuHost* H = NewObject<UMenuHost>(Owner);
	H->PC = Owner->GetOwningPlayerController();
	H->bTunnelMap = H->FindTrack() != nullptr;
	if (H->bTunnelMap)
	{
		// Arriving from a menu (UI-only input, focus on a widget of the old map): a new level never resets the input mode on its own, so
		// the ship would ignore the keyboard. Game-only is applied unconditionally here, whatever the HUD, font or audio did.
		H->bUiMode = true;
		H->SetUiMode(false);
		UE_LOG(LogTest, Log, TEXT("MenuHost: tunnel map, input mode set to GameOnly (pawn %s)"), H->PC.IsValid() && H->PC->GetPawn() ? *H->PC->GetPawn()->GetName() : TEXT("none yet"));
	}
	H->TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(H, &UMenuHost::Tick));
	return H;
}

void UMenuHost::Shutdown()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	if (ACrustBucketPawn* P = BoundPawn.Get()) { P->OnPauseRequested.Remove(PauseHandle); }
	for (UMenuScreenWidget* W : { Active.Get(), ConfirmWidget.Get(), static_cast<UMenuScreenWidget*>(ToastWidget.Get()), static_cast<UMenuScreenWidget*>(CountdownWidget.Get()) })
	{
		if (W) { W->RemoveFromParent(); }
	}
	Active = nullptr;
	ConfirmWidget = nullptr;
	ToastWidget = nullptr;
	CountdownWidget = nullptr;
}

ATunnelTrack* UMenuHost::FindTrack() const
{
	UWorld* World = GetWorld();
	if (!World) { return nullptr; }
	for (TActorIterator<ATunnelTrack> It(World); It; ++It) { return *It; }
	return nullptr;
}

void UMenuHost::BindPawn()
{
	APlayerController* Controller = PC.Get();
	ACrustBucketPawn* Pawn = Controller ? Cast<ACrustBucketPawn>(Controller->GetPawn()) : nullptr;
	if (!Pawn || BoundPawn.Get() == Pawn) { return; }
	if (ACrustBucketPawn* Old = BoundPawn.Get()) { Old->OnPauseRequested.Remove(PauseHandle); }
	BoundPawn = Pawn;
	PauseHandle = Pawn->OnPauseRequested.AddUObject(this, &UMenuHost::OnPauseRequested);
	FMenuFlow::ApplySettingsToPawn(*Pawn, FProfileStore::Get().Settings);   // run start: the saved options reach the new pawn
}

void UMenuHost::OnPauseRequested()
{
	if (UMenuFlowSubsystem* S = UMenuFlowSubsystem::Get(this)) { S->GetFlow().Pause(); }
}

void UMenuHost::SetUiMode(bool bUi)
{
	APlayerController* Controller = PC.Get();
	if (!Controller || bUiMode == bUi) { return; }
	bUiMode = bUi;
	if (bUi)
	{
		FInputModeUIOnly Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Controller->SetInputMode(Mode);
		Controller->SetShowMouseCursor(true);
	}
	else
	{
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->SetShowMouseCursor(false);
	}
}

void UMenuHost::ShowScreen(EMenuScreen Screen)
{
	APlayerController* Controller = PC.Get();
	if (!Controller) { return; }
	if (bHaveShown && Shown == Screen && (Active != nullptr || !ScreenClass(Screen, bTunnelMap))) { return; }
	bHaveShown = true;
	Shown = Screen;
	if (Active) { Active->RemoveFromParent(); Active = nullptr; }
	TSubclassOf<UMenuScreenWidget> Class = ScreenClass(Screen, bTunnelMap);
	if (!Class) { if (!ConfirmWidget) { SetUiMode(false); } return; }
	Active = CreateWidget<UMenuScreenWidget>(Controller, Class);
	if (!Active) { return; }
	Active->SetScrimAlpha(Screen == EMenuScreen::Payout ? 0.97f : (bTunnelMap ? 0.78f : 0.97f));
	Active->AddToViewport(10);
	SetUiMode(true);
}

void UMenuHost::UpdateConfirm(FMenuFlow& Flow)
{
	APlayerController* Controller = PC.Get();
	const bool bWant = Flow.GetConfirm() != EMenuConfirm::None;
	if (bWant && !ConfirmWidget && Controller)
	{
		ConfirmWidget = CreateWidget<UMenuScreenWidget>(Controller, AuxClass(true));
		if (ConfirmWidget)
		{
			ConfirmWidget->SetScrimAlpha(0.8f);
			ConfirmWidget->AddToViewport(20);
			SetUiMode(true);
		}
	}
	else if (!bWant && ConfirmWidget)
	{
		ConfirmWidget->RemoveFromParent();
		ConfirmWidget = nullptr;
		if (Active) { Active->RestoreFocus(); }
	}
}

void UMenuHost::UpdateToasts(FMenuFlow& Flow, float DeltaSeconds)
{
	APlayerController* Controller = PC.Get();
	if (!Controller) { return; }
	for (const FMenuToast& T : Flow.GetToasts())
	{
		ToastQueue.Add(T.ArgUiId.IsNone() ? MenuText::Get(T.UiId) : MenuText::Fmt(T.UiId, { { TEXT("{Item}"), MenuText::Get(T.ArgUiId) } }));
	}
	Flow.ClearToasts();
	if (ToastLeft > 0.f) { ToastLeft -= DeltaSeconds; }
	if (ToastLeft <= 0.f)
	{
		if (ToastQueue.Num() > 0)
		{
			if (!ToastWidget)
			{
				ToastWidget = Cast<UMenuToastWidget>(CreateWidget<UMenuScreenWidget>(Controller, AuxClass(false)));
				if (ToastWidget) { ToastWidget->AddToViewport(30); }
			}
			if (ToastWidget) { ToastWidget->SetMessage(ToastQueue[0]); }
			ToastQueue.RemoveAt(0);
			ToastLeft = 1.8f;
		}
		else if (ToastWidget)
		{
			ToastWidget->SetMessage(FString());
		}
	}
}

void UMenuHost::UpdateCountdown(FMenuFlow& Flow, float DeltaSeconds)
{
	APlayerController* Controller = PC.Get();
	if (Flow.GetScreen() != EMenuScreen::Countdown || !bTunnelMap || !Controller)
	{
		if (CountdownWidget) { CountdownWidget->SetMessage(FString()); }
		bCountdownOn = false;
		return;
	}
	ATunnelTrack* Track = FindTrack();
	if (!bCountdownOn)
	{
		bCountdownOn = true;
		CountdownT = 0.f;
		LastCountdownStep = -1;
		if (Track) { Track->SetRunPaused(true); }
		if (!CountdownWidget)
		{
			CountdownWidget = Cast<UMenuToastWidget>(CreateWidget<UMenuScreenWidget>(Controller, AuxClass(false)));
			if (CountdownWidget) { CountdownWidget->AddToViewport(25); }
		}
	}
	CountdownT += DeltaSeconds;
	constexpr float StepSec = 0.8f;
	const int32 Step = FMath::FloorToInt(CountdownT / StepSec);
	if (Step >= 4)
	{
		if (CountdownWidget) { CountdownWidget->SetMessage(FString()); }
		if (Track) { Track->SetRunPaused(false); }
		bCountdownOn = false;
		Flow.NotifyCountdownFinished();
		return;
	}
	static const TCHAR* const Ids[4] = { TEXT("UI_HUD_COUNTDOWN_3"), TEXT("UI_HUD_COUNTDOWN_2"), TEXT("UI_HUD_COUNTDOWN_1"), TEXT("UI_HUD_COUNTDOWN_GO") };
	if (CountdownWidget) { CountdownWidget->SetMessage(MenuText::Get(Ids[Step]), true); }
	if (Step != LastCountdownStep)
	{
		LastCountdownStep = Step;
		Flow.NotifyCountdownStep(3 - Step);   // 3, 2, 1 beep; Step 3 is GO (0)
	}
}

void UMenuHost::ApplyOptions()
{
	const FStarcrustSettings& S = FProfileStore::Get().Settings;
	const FString Sig = FString::Printf(TEXT("%.3f|%.3f|%d|%d|%d|%d|%d|%d"), S.MusicVolume, S.EffectsVolume, S.bInvertY ? 1 : 0, S.bReticleNudge ? 1 : 0, S.bBulletTime ? 1 : 0,
		static_cast<int32>(S.GraphicsPreset), S.bVSync ? 1 : 0, S.FrameCapFps);
	if (Sig == OptionsSignature) { return; }
	OptionsSignature = Sig;
	// Music and Effects Volume drive their sound classes (T-116); Invert Y flips the reticle stick.
	FStarcrustAudio::ApplySettings(S);
	GraphicsRules::Apply(S);   // T-143: the saved Graphics preset, VSync and frame cap
	if (ACrustBucketPawn* P = BoundPawn.Get()) { FMenuFlow::ApplySettingsToPawn(*P, S); }
}

void UMenuHost::EnsurePlayable()
{
	APlayerController* Controller = PC.Get();
	if (!Controller) { return; }
	ACrustBucketPawn* Pawn = Cast<ACrustBucketPawn>(Controller->GetPawn());
	if (!Pawn)
	{
		for (TActorIterator<ACrustBucketPawn> It(GetWorld()); It; ++It) { Pawn = *It; break; }
		if (!Pawn)
		{
			if (!bLoggedNoPawn) { bLoggedNoPawn = true; UE_LOG(LogTest, Error, TEXT("MenuHost: tunnel map has no ship pawn to possess")); }
			return;
		}
		UE_LOG(LogTest, Error, TEXT("MenuHost: controller did not possess the ship; possessing %s now"), *Pawn->GetName());
		Controller->Possess(Pawn);
		BindPawn();
	}
	if (!Pawn->IsInputMapped())
	{
		if (!bLoggedNoMapping) { bLoggedNoMapping = true; UE_LOG(LogTest, Error, TEXT("MenuHost: ship input mapping context was not active; adding it")); }
		if (!Pawn->EnsureInputMapped() && Pawn->InputComponent == nullptr)
		{
			// Input component never created: re-possess so the pawn rebuilds it.
			Controller->UnPossess();
			Controller->Possess(Pawn);
		}
		SetUiMode(true);   // make the next SetUiMode(false) re-apply game-only
		SetUiMode(false);
	}
	else if (!bLoggedPlayable)
	{
		bLoggedPlayable = true;
		UE_LOG(LogTest, Log, TEXT("MenuHost: playable: pawn %s possessed, input mapping active, game-only input"), *Pawn->GetName());
	}
}

bool UMenuHost::Tick(float DeltaSeconds)
{
	UMenuFlowSubsystem* Sub = UMenuFlowSubsystem::Get(this);
	if (!Sub || !PC.IsValid()) { return true; }
	FMenuFlow& Flow = Sub->GetFlow();
	BindPawn();
	ApplyOptions();
	UpdateCountdown(Flow, DeltaSeconds);
	ShowScreen(Flow.GetScreen());
	UpdateConfirm(Flow);
	UpdateToasts(Flow, DeltaSeconds);
	if (!Active && !ConfirmWidget)
	{
		SetUiMode(false);
		if (bTunnelMap) { EnsurePlayable(); }
	}
	return true;
}
