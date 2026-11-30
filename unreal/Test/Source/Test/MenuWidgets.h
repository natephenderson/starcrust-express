#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/EditableTextBox.h"
#include "MenuFlow.h"
#include "MenuWidgets.generated.h"

class UVerticalBox;
class UScrollBox;
class UBorder;

/** A button that runs a C++ action when clicked (A / Enter / left mouse). */
UCLASS()
class TEST_API UMenuButton : public UButton
{
	GENERATED_BODY()
public:
	TFunction<void()> Action;
	FLinearColor Base = FLinearColor::White;
	UFUNCTION() void Fire() { if (Action) { Action(); } }
};

/** A 0..1 slider that calls back on every change. */
UCLASS()
class TEST_API UMenuSlider : public USlider
{
	GENERATED_BODY()
public:
	TFunction<void(float)> OnChanged;
	/** Called when the drag ends (mouse or pad capture end): the Options screen saves here. */
	TFunction<void()> OnCommit;
	UFUNCTION() void Changed(float V) { if (OnChanged) { OnChanged(V); } }
	UFUNCTION() void Released() { if (OnCommit) { OnCommit(); } }
};

/** A text box that remembers what was typed and can submit on Enter. */
UCLASS()
class TEST_API UMenuTextBox : public UEditableTextBox
{
	GENERATED_BODY()
public:
	FString Draft;
	TFunction<void()> OnEnter;
	UFUNCTION() void Typed(const FText& T) { Draft = T.ToString(); }
	UFUNCTION() void Committed(const FText& T, ETextCommit::Type How) { Draft = T.ToString(); if (How == ETextCommit::OnEnter && OnEnter) { OnEnter(); } }
};

/** One line of a menu screen description. The screens describe themselves as nodes; the base builds (and rebuilds) the widgets. */
struct FMenuNode
{
	enum class EKind : uint8 { Title, Heading, Body, Dim, Accent, Header, Spacer, Button, Slider, Input };
	EKind Kind = EKind::Body;
	FString Text;
	bool bEnabled = true;
	/** Button: put it on the same row as the previous button. */
	bool bInline = false;
	/** Button: an active tab (drawn orange). */
	bool bActive = false;
	bool bDefaultFocus = false;
	float Value = 0.f;
	TFunction<void()> Action;
	TFunction<void(float)> OnValue;
	/** Slider: the drag ended. */
	TFunction<void()> OnCommit;
	/** Input: submit on Enter. */
	TFunction<void()> OnEnter;
};

/**
 * Base of every menu screen (T-106). Subclasses describe themselves in Compose() from the FMenuFlow views and call its actions;
 * the base turns the description into widgets (when it changes), tracks focus (gamepad D-pad and A, mouse, keyboard) and sends B / Esc to Back.
 * The WBP_* widget blueprints are thin subclasses of these classes.
 */
UCLASS(Abstract)
class TEST_API UMenuScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The flow of this game; null without a game instance. */
	FMenuFlow* GetFlow() const;
	/** Gives the first (or the last focused) button the focus. */
	void RestoreFocus();
	/** Scrim opacity: opaque on the title map, translucent over the tunnel. */
	void SetScrimAlpha(float Alpha);
	/** Rebuilds now, whatever the description says. */
	void ForceRefresh();
	/** True while this screen takes input (the toast does not). */
	virtual bool WantsInput() const { return true; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

	/** Describes the screen from the flow views. */
	virtual void Compose(TArray<FMenuNode>& Out) {}
	/** B / Esc / Backspace. */
	virtual bool HandleBack();
	virtual bool IsBackKey(const FKey& Key) const;
	virtual float ColumnWidth() const { return 1100.f; }
	virtual bool CentreVertically() const { return false; }
	/** Space above the column on a top-aligned screen (the Saved toast sits below the wallet header band). */
	virtual float TopPadding() const { return 32.f; }

	/** The wallet header every menu screen shows. */
	void AddHeader(TArray<FMenuNode>& Out) const;

	static FMenuNode MakeText(FMenuNode::EKind Kind, const FString& InText);
	static FMenuNode MakeButton(const FString& Label, TFunction<void()> Action, bool bEnabled = true, bool bInline = false);

	UPROPERTY(Transient) TObjectPtr<UBorder> Scrim;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> Scroll;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> Column;
	UPROPERTY(Transient) TArray<TObjectPtr<UMenuButton>> Buttons;
	UPROPERTY(Transient) TArray<TObjectPtr<UMenuTextBox>> Inputs;

	/** The text typed in the first Input of the screen. */
	FString GetInputText() const;

private:
	void Rebuild(const TArray<FMenuNode>& Nodes);
	void PaintButtons();
	int32 FocusedButtonIndex() const;

	FString LastSignature;
	int32 LastFocusIndex = 0;
	int32 DefaultFocusIndex = 0;
	bool bBuiltOnce = false;
	bool bFocusInput = false;
	int32 PendingFocusFrames = 0;
	float ScrimAlpha = 0.94f;
};

// ------------------------------------------------------------------------------------------------ the screens (one blueprint each)

UCLASS() class TEST_API UMenuTitleWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; virtual float ColumnWidth() const override { return 700.f; } virtual bool CentreVertically() const override { return true; } };
UCLASS() class TEST_API UMenuNamePromptWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; virtual float ColumnWidth() const override { return 700.f; } virtual bool CentreVertically() const override { return true; } };
UCLASS() class TEST_API UMenuRouteMapWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; };
UCLASS() class TEST_API UMenuOrderCardWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; virtual float ColumnWidth() const override { return 800.f; } virtual bool CentreVertically() const override { return true; } };
UCLASS() class TEST_API UMenuGarageWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; virtual float ColumnWidth() const override { return 1300.f; } };
UCLASS() class TEST_API UMenuProfileWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; };
UCLASS() class TEST_API UMenuPauseWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual bool IsBackKey(const FKey& Key) const override; virtual void Compose(TArray<FMenuNode>& Out) override; virtual float ColumnWidth() const override { return 600.f; } virtual bool CentreVertically() const override { return true; } };
UCLASS() class TEST_API UMenuOptionsWidget : public UMenuScreenWidget { GENERATED_BODY() protected: virtual void Compose(TArray<FMenuNode>& Out) override; virtual float ColumnWidth() const override { return 800.f; } virtual bool CentreVertically() const override { return true; } };

/** The delivery report after a delivery, and the fail screen after a fail (same widget: both end with one choice). */
UCLASS()
class TEST_API UMenuPayoutWidget : public UMenuScreenWidget
{
	GENERATED_BODY()
protected:
	virtual void NativeConstruct() override;
	virtual void Compose(TArray<FMenuNode>& Out) override;
	virtual bool HandleBack() override { return false; }
	virtual float ColumnWidth() const override { return 800.f; }
	virtual bool CentreVertically() const override { return true; }
private:
	double StartedAt = 0.0;
	bool bSkipped = false;
	/** Seconds between payout lines. */
	static constexpr double LineSec = 0.55;
};

/** The yes / no dialog on top of a screen (erase save, quit, quit run, buy). */
UCLASS()
class TEST_API UMenuConfirmWidget : public UMenuScreenWidget
{
	GENERATED_BODY()
protected:
	virtual void Compose(TArray<FMenuNode>& Out) override;
	virtual float ColumnWidth() const override { return 700.f; }
	virtual bool CentreVertically() const override { return true; }
};

/** A line at the top of the screen that never takes input (Saved, Game Loaded, Bought, Equipped), or the big countdown number. */
UCLASS()
class TEST_API UMenuToastWidget : public UMenuScreenWidget
{
	GENERATED_BODY()
public:
	void SetMessage(const FString& InText, bool bInBig = false);
	virtual bool WantsInput() const override { return false; }
protected:
	virtual void Compose(TArray<FMenuNode>& Out) override;
	virtual bool HandleBack() override { return false; }
	virtual float ColumnWidth() const override { return 600.f; }
	virtual bool CentreVertically() const override { return bBig; }
	virtual float TopPadding() const override { return 110.f; }
private:
	FString Message;
	bool bBig = false;
};
