#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Containers/Ticker.h"
#include "MenuFlow.h"
#include "MenuHost.generated.h"

class AHUD;
class APlayerController;
class ATunnelTrack;
class UMenuScreenWidget;
class UMenuToastWidget;
class ACrustBucketPawn;

/**
 * Puts the right menu widget on screen for the flow's current screen (T-106). One per HUD. It also:
 *  - shows the confirm dialog on top and the Saved / Bought toasts,
 *  - plays the 3-2-1-Go countdown on a tunnel map after a Launch and tells the flow when it is over,
 *  - turns the pawn's Pause request into FMenuFlow::Pause,
 *  - applies the saved Options that exist in the game (Invert Y, master volume).
 * Null outside a real game (no game instance), so the headless tests never see it.
 */
UCLASS()
class TEST_API UMenuHost : public UObject
{
	GENERATED_BODY()

public:
	static UMenuHost* Create(AHUD* Owner);
	void Shutdown();

private:
	bool Tick(float DeltaSeconds);
	void OnPauseRequested();
	void BindPawn();
	void ShowScreen(EMenuScreen Screen);
	void SetUiMode(bool bUi);
	void ApplyOptions();
	/** Tunnel map, no menu up: the player must be able to fly. Re-applies game-only input, re-possesses the ship and re-adds its mapping context, each with an error log. */
	void EnsurePlayable();
	void UpdateCountdown(FMenuFlow& Flow, float DeltaSeconds);
	void UpdateToasts(FMenuFlow& Flow, float DeltaSeconds);
	void UpdateConfirm(FMenuFlow& Flow);
	ATunnelTrack* FindTrack() const;

	TWeakObjectPtr<APlayerController> PC;
	TWeakObjectPtr<ACrustBucketPawn> BoundPawn;
	UPROPERTY(Transient) TObjectPtr<UMenuScreenWidget> Active;
	UPROPERTY(Transient) TObjectPtr<UMenuScreenWidget> ConfirmWidget;
	UPROPERTY(Transient) TObjectPtr<UMenuToastWidget> ToastWidget;
	UPROPERTY(Transient) TObjectPtr<UMenuToastWidget> CountdownWidget;

	FTSTicker::FDelegateHandle TickHandle;
	FDelegateHandle PauseHandle;
	bool bTunnelMap = false;
	bool bUiMode = false;
	bool bHaveShown = false;
	bool bLoggedPlayable = false;
	bool bLoggedNoPawn = false;
	bool bLoggedNoMapping = false;
	EMenuScreen Shown = EMenuScreen::Title;
	bool bCountdownOn = false;
	float CountdownT = 0.f;
	int32 LastCountdownStep = -1;
	float ToastLeft = 0.f;
	TArray<FString> ToastQueue;
	FString OptionsSignature;
};
