#include "MenuWidgets.h"
#include "MenuFlowSubsystem.h"
#include "MenuText.h"
#include "MetaRules.h"
#include "ProfileStore.h"
#include "RunScoring.h"
#include "TunnelRegistry.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Blueprint/WidgetTree.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

using namespace MenuText;

namespace
{
	// Greybox palette: Plorzod orange and a dark purple.
	const FLinearColor Orange(1.f, 0.46f, 0.08f, 1.f);
	const FLinearColor OrangeHot(1.f, 0.62f, 0.22f, 1.f);
	const FLinearColor Purple(0.30f, 0.12f, 0.50f, 1.f);
	const FLinearColor PurpleHover(0.46f, 0.22f, 0.70f, 1.f);
	const FLinearColor Grey(0.16f, 0.14f, 0.2f, 1.f);
	const FLinearColor Cream(1.f, 0.95f, 0.85f, 1.f);
	const FLinearColor Lilac(0.78f, 0.7f, 0.92f, 1.f);

	using FArgs = TArray<TPair<FString, FString>>;

	FString Cheddar(int32 N) { return Num(N) + TEXT(" ") + Get(TEXT("UI_PAYOUT_CURRENCY")); }

	/** The next-level / current effect line of an upgrade (numbers from FMetaTuning). */
	FString UpgradeEffect(const FUpgradeRowView& R, int32 Level)
	{
		const FMetaTuning& T = FMetaRules::GetTuning();
		const float L = static_cast<float>(Level);
		FArgs A;
		switch (R.Id)
		{
		case EUpgradeId::Engine: A.Add({ TEXT("{Pct}"), Num(FMath::RoundToInt(T.EngineTopSpeedStep * L / T.EngineTopSpeedBase * 100.f)) }); break;
		case EUpgradeId::BoostTank: A.Add({ TEXT("{Sec}"), Dec(1.f / (T.BoostDrainBase + T.BoostDrainStep * L), 1) }); break;
		case EUpgradeId::Steering: A.Add({ TEXT("{Pct}"), Num(FMath::RoundToInt(T.TurnRateStep * L / T.TurnRateBase * 100.f)) }); break;
		case EUpgradeId::Brakes: A.Add({ TEXT("{Pct}"), Num(FMath::RoundToInt(T.BrakeDecelStep * L / T.BrakeDecelBase * 100.f)) }); break;
		case EUpgradeId::HullPlating: A.Add({ TEXT("{Hull}"), Num(FMath::RoundToInt(T.MaxHullBase + T.MaxHullStep * L)) }); break;
		case EUpgradeId::LaserCoil: A.Add({ TEXT("{Sec}"), Dec(T.LaserFullSecondsBase + T.LaserFullSecondsStep * L, 1) }); break;
		default: A.Add({ TEXT("{Meters}"), Num(FMath::RoundToInt((T.ScrapMagnetRadiusBase + T.ScrapMagnetRadiusStep * L) / 100.f)) }); break;
		}
		return Fmt(R.EffectUiId, A);
	}

	FString DifficultyText(ETunnelDifficulty D)
	{
		switch (D)
		{
		case ETunnelDifficulty::Easy: return Get(TEXT("UI_MENU_ROUTE_EASY"));
		case ETunnelDifficulty::Medium: return Get(TEXT("UI_MENU_ROUTE_MEDIUM"));
		default: return Get(TEXT("UI_MENU_ROUTE_HARD"));
		}
	}

	FName TunnelNameId(ETunnelId Id)
	{
		const FTunnelInfo* Info = FTunnelRegistry::Find(Id);
		return Info ? Info->NameUiId : NAME_None;
	}

	const TCHAR* GroupId(ECosmeticGroup G)
	{
		switch (G)
		{
		case ECosmeticGroup::Paint: return TEXT("UI_MENU_GARAGE_GROUP_PAINT");
		case ECosmeticGroup::Decal: return TEXT("UI_MENU_GARAGE_GROUP_DECAL");
		case ECosmeticGroup::Trail: return TEXT("UI_MENU_GARAGE_GROUP_TRAIL");
		case ECosmeticGroup::Topper: return TEXT("UI_MENU_GARAGE_GROUP_TOPPER");
		default: return TEXT("UI_MENU_GARAGE_GROUP_LASER");
		}
	}
}

// ------------------------------------------------------------------------------------------------ base

FMenuFlow* UMenuScreenWidget::GetFlow() const
{
	UMenuFlowSubsystem* S = UMenuFlowSubsystem::Get(this);
	return S ? &S->GetFlow() : nullptr;
}

FMenuNode UMenuScreenWidget::MakeText(FMenuNode::EKind Kind, const FString& InText)
{
	FMenuNode N;
	N.Kind = Kind;
	N.Text = InText;
	return N;
}

FMenuNode UMenuScreenWidget::MakeButton(const FString& Label, TFunction<void()> Action, bool bEnabled, bool bInline)
{
	FMenuNode N;
	N.Kind = FMenuNode::EKind::Button;
	N.Text = Label;
	N.Action = MoveTemp(Action);
	N.bEnabled = bEnabled;
	N.bInline = bInline;
	return N;
}

void UMenuScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree) { return; }

	Scrim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Scrim->SetBrushColor(WantsInput() ? FLinearColor(0.05f, 0.02f, 0.09f, ScrimAlpha) : FLinearColor(0.f, 0.f, 0.f, 0.f));
	Scrim->SetHorizontalAlignment(HAlign_Fill);
	Scrim->SetVerticalAlignment(VAlign_Fill);
	Scrim->SetPadding(FMargin(0.f));

	Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(ColumnWidth());
	Size->AddChild(Column);

	if (CentreVertically())
	{
		// Content in the middle of the screen (the toast and the dialogs put their line at the top or the middle).
		UVerticalBox* Frame = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		USpacer* Top = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		USpacer* Bottom = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		if (UVerticalBoxSlot* S = Frame->AddChildToVerticalBox(Top)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		if (UVerticalBoxSlot* S = Frame->AddChildToVerticalBox(Size)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); S->SetHorizontalAlignment(HAlign_Center); }
		if (UVerticalBoxSlot* S = Frame->AddChildToVerticalBox(Bottom)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		Scrim->SetContent(Frame);
	}
	else
	{
		Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
		Scroll->SetScrollBarVisibility(ESlateVisibility::Collapsed);
		if (UScrollBoxSlot* S = Cast<UScrollBoxSlot>(Scroll->AddChild(Size)))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetPadding(FMargin(0.f, TopPadding()));
		}
		Scrim->SetContent(Scroll);
	}
	WidgetTree->RootWidget = Scrim;
	if (!WantsInput()) { SetVisibility(ESlateVisibility::HitTestInvisible); }
}

void UMenuScreenWidget::SetScrimAlpha(float Alpha)
{
	ScrimAlpha = Alpha;
	if (Scrim && WantsInput()) { Scrim->SetBrushColor(FLinearColor(0.05f, 0.02f, 0.09f, ScrimAlpha)); }
}

void UMenuScreenWidget::ForceRefresh()
{
	LastSignature.Reset();
}

FString UMenuScreenWidget::GetInputText() const
{
	return Inputs.Num() > 0 && Inputs[0] ? Inputs[0]->Draft : FString();
}

bool UMenuScreenWidget::HandleBack()
{
	FMenuFlow* F = GetFlow();
	return F && F->Back();
}

bool UMenuScreenWidget::IsBackKey(const FKey& Key) const
{
	return Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right;
}

FReply UMenuScreenWidget::NativeOnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (WantsInput() && IsBackKey(InKeyEvent.GetKey()))
	{
		return HandleBack() ? FReply::Handled() : FReply::Unhandled();
	}
	return Super::NativeOnKeyDown(MyGeometry, InKeyEvent);
}

void UMenuScreenWidget::AddHeader(TArray<FMenuNode>& Out) const
{
	const FMenuFlow* F = GetFlow();
	if (!F) { return; }
	const FHeaderView H = F->GetHeader();
	FString Line = H.CourierName + TEXT(" - ") + Get(H.RankUiId);
	Line += TEXT("     ") + Get(TEXT("UI_MENU_CHEDDAR")) + TEXT(": ") + Num(H.Cheddar);
	Line += TEXT("     ") + Fmt(TEXT("UI_MENU_SCRAP_HOLD"), { { TEXT("{Scrap}"), Num(H.Scrap) } });
	Line += TEXT("     ") + Get(TEXT("UI_MENU_PROFILE_RATING")) + TEXT(": ") + Dec(H.Rating, 1);
	Line += TEXT("     ") + Fmt(TEXT("UI_MENU_ROUTE_TOTAL_STARS"), { { TEXT("{Have}"), Num(H.TotalStars) } });
	Out.Add(MakeText(FMenuNode::EKind::Header, Line));
}

int32 UMenuScreenWidget::FocusedButtonIndex() const
{
	for (int32 i = 0; i < Buttons.Num(); ++i)
	{
		if (Buttons[i] && (Buttons[i]->HasKeyboardFocus() || Buttons[i]->HasAnyUserFocus())) { return i; }
	}
	return INDEX_NONE;
}

void UMenuScreenWidget::RestoreFocus()
{
	if (!WantsInput()) { return; }
	APlayerController* PC = GetOwningPlayer();
	UWidget* Target = nullptr;
	if (Inputs.Num() > 0 && bFocusInput) { Target = Inputs[0]; }
	else if (Buttons.Num() > 0) { Target = Buttons[FMath::Clamp(LastFocusIndex, 0, Buttons.Num() - 1)]; }
	bFocusInput = false;
	if (!Target) { return; }
	if (PC) { Target->SetUserFocus(PC); }
	Target->SetKeyboardFocus();
}

void UMenuScreenWidget::PaintButtons()
{
	for (int32 i = 0; i < Buttons.Num(); ++i)
	{
		UMenuButton* B = Buttons[i];
		if (!B) { continue; }
		const bool bFocus = B->HasKeyboardFocus() || B->HasAnyUserFocus();
		const FLinearColor C = bFocus ? Orange : (B->IsHovered() ? PurpleHover : B->Base);
		B->SetBackgroundColor(C);
	}
}

void UMenuScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Column) { return; }

	TArray<FMenuNode> Nodes;
	Compose(Nodes);
	FString Sig;
	for (const FMenuNode& N : Nodes)
	{
		Sig += FString::Printf(TEXT("%d|%d%d%d|%s;"), static_cast<int32>(N.Kind), N.bEnabled ? 1 : 0, N.bInline ? 1 : 0, N.bActive ? 1 : 0, *N.Text);
	}
	if (!bBuiltOnce || Sig != LastSignature)
	{
		const bool bHadFocus = FocusedButtonIndex() != INDEX_NONE;
		const bool bFirst = !bBuiltOnce;
		LastSignature = Sig;
		Rebuild(Nodes);
		bBuiltOnce = true;
		if (bFirst) { LastFocusIndex = DefaultFocusIndex; }
		if (bFirst || bHadFocus) { PendingFocusFrames = 2; }
		bFocusInput = bFirst;
	}
	else if (!Nodes.IsEmpty())
	{
		// Keep the live callbacks fresh (they capture nothing that changes, but the slider values do).
	}

	const int32 F = FocusedButtonIndex();
	if (F != INDEX_NONE) { LastFocusIndex = F; }
	if (PendingFocusFrames > 0 && --PendingFocusFrames == 0) { RestoreFocus(); }
	PaintButtons();
}

void UMenuScreenWidget::Rebuild(const TArray<FMenuNode>& Nodes)
{
	Column->ClearChildren();
	Buttons.Reset();
	Inputs.Reset();
	DefaultFocusIndex = 0;
	UHorizontalBox* Row = nullptr;

	auto Label = [this](const FString& Str, int32 Size, const FLinearColor& Color, const TCHAR* Weight) -> UTextBlock*
	{
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Str));
		T->SetFont(FCoreStyle::GetDefaultFontStyle(Weight, Size));
		T->SetColorAndOpacity(FSlateColor(Color));
		T->SetAutoWrapText(true);
		return T;
	};
	auto AddRow = [this](UWidget* W, float Pad)
	{
		if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(W))
		{
			S->SetPadding(FMargin(0.f, Pad));
			S->SetHorizontalAlignment(HAlign_Fill);
		}
	};

	for (int32 i = 0; i < Nodes.Num(); ++i)
	{
		const FMenuNode& N = Nodes[i];
		switch (N.Kind)
		{
		case FMenuNode::EKind::Title:
		{
			UTextBlock* T = Label(N.Text, 64, Orange, TEXT("Bold"));
			T->SetJustification(ETextJustify::Center);
			AddRow(T, 8.f);
			break;
		}
		case FMenuNode::EKind::Heading: AddRow(Label(N.Text, 40, Orange, TEXT("Bold")), 10.f); break;
		case FMenuNode::EKind::Body: AddRow(Label(N.Text, 24, Cream, TEXT("Regular")), 4.f); break;
		case FMenuNode::EKind::Dim: AddRow(Label(N.Text, 20, Lilac, TEXT("Regular")), 4.f); break;
		case FMenuNode::EKind::Accent: AddRow(Label(N.Text, 26, OrangeHot, TEXT("Bold")), 6.f); break;
		case FMenuNode::EKind::Header:
		{
			UBorder* Band = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Band->SetBrushColor(Purple);
			Band->SetPadding(FMargin(16.f, 10.f));
			Band->SetContent(Label(N.Text, 22, Cream, TEXT("Bold")));
			AddRow(Band, 6.f);
			break;
		}
		case FMenuNode::EKind::Spacer:
		{
			USpacer* S = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
			S->SetSize(FVector2D(10.f, 22.f));
			AddRow(S, 0.f);
			break;
		}
		case FMenuNode::EKind::Button:
		{
			UMenuButton* B = WidgetTree->ConstructWidget<UMenuButton>(UMenuButton::StaticClass());
			B->Action = N.Action;
			B->Base = N.bActive ? Orange : (N.bEnabled ? Purple : Grey);
			B->OnClicked.AddDynamic(B, &UMenuButton::Fire);
			B->SetBackgroundColor(B->Base);
			UTextBlock* T = Label(N.Text, 26, N.bEnabled ? Cream : Lilac, TEXT("Bold"));
			T->SetAutoWrapText(false);   // a row never wraps mid-line: its line breaks are the explicit ones
			if (UButtonSlot* S = Cast<UButtonSlot>(B->AddChild(T)))
			{
				S->SetPadding(FMargin(20.f, 10.f));
				S->SetHorizontalAlignment(HAlign_Left);
			}
			if (N.bDefaultFocus) { DefaultFocusIndex = Buttons.Num(); }
			Buttons.Add(B);

			const bool bNextInline = Nodes.IsValidIndex(i + 1) && Nodes[i + 1].Kind == FMenuNode::EKind::Button && Nodes[i + 1].bInline;
			if (N.bInline || bNextInline)
			{
				if (!N.bInline || !Row)
				{
					Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
					AddRow(Row, 6.f);
				}
				if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(B)) { S->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f)); }
			}
			else
			{
				Row = nullptr;
				AddRow(B, 6.f);
			}
			break;
		}
		case FMenuNode::EKind::Slider:
		{
			AddRow(Label(N.Text, 24, Cream, TEXT("Regular")), 2.f);
			UMenuSlider* S = WidgetTree->ConstructWidget<UMenuSlider>(UMenuSlider::StaticClass());
			S->SetValue(N.Value);
			S->SetStepSize(0.05f);
			S->SetSliderBarColor(Purple);
			S->SetSliderHandleColor(Orange);
			S->OnChanged = N.OnValue;
			S->OnCommit = N.OnCommit;
			S->OnMouseCaptureEnd.AddDynamic(S, &UMenuSlider::Released);
			S->OnControllerCaptureEnd.AddDynamic(S, &UMenuSlider::Released);
			S->OnValueChanged.AddDynamic(S, &UMenuSlider::Changed);
			AddRow(S, 10.f);
			break;
		}
		case FMenuNode::EKind::Input:
		{
			UMenuTextBox* Box = WidgetTree->ConstructWidget<UMenuTextBox>(UMenuTextBox::StaticClass());
			Box->SetText(FText::FromString(N.Text));
			Box->Draft = N.Text;
			Box->OnEnter = N.OnEnter;
			Box->OnTextChanged.AddDynamic(Box, &UMenuTextBox::Typed);
			Box->OnTextCommitted.AddDynamic(Box, &UMenuTextBox::Committed);
			Inputs.Add(Box);
			AddRow(Box, 8.f);
			break;
		}
		}
	}
}

// ------------------------------------------------------------------------------------------------ Title and name prompt

void UMenuTitleWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	Out.Add(MakeText(FMenuNode::EKind::Title, Get(TEXT("UI_TITLE_GAME"))));
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_TITLE_SLOGAN"))));
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	const FName Msg = F->GetTitleMessageId();
	if (!Msg.IsNone()) { Out.Add(MakeText(FMenuNode::EKind::Accent, Get(Msg))); }
	for (const ETitleButton B : F->GetTitleButtons())
	{
		switch (B)
		{
		case ETitleButton::Continue: Out.Add(MakeButton(Get(TEXT("UI_TITLE_CONTINUE")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Continue(); } })); break;
		case ETitleButton::StartGame: Out.Add(MakeButton(Get(TEXT("UI_MENU_START")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->StartGame(); } })); break;
		case ETitleButton::NewGame: Out.Add(MakeButton(Get(TEXT("UI_TITLE_NEW_GAME")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->NewGame(false); } })); break;
		case ETitleButton::Options: Out.Add(MakeButton(Get(TEXT("UI_MENU_OPTIONS")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->OpenOptions(); } })); break;
		case ETitleButton::Quit: Out.Add(MakeButton(Get(TEXT("UI_MENU_QUIT")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->QuitGame(false); } })); break;
		}
	}
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_TITLE_CREDIT"))));
}

void UMenuNamePromptWidget::Compose(TArray<FMenuNode>& Out)
{
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_TITLE_NAME_PROMPT"))));
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_TITLE_NAME_HINT"))));
	FMenuNode In = MakeText(FMenuNode::EKind::Input, Get(TEXT("UI_TITLE_NAME_DEFAULT")));
	In.OnEnter = [this] { if (FMenuFlow* F = GetFlow()) { F->SubmitName(GetInputText()); } };
	Out.Add(In);
	Out.Add(MakeButton(Get(TEXT("UI_MENU_CONFIRM")), [this] { if (FMenuFlow* F = GetFlow()) { F->SubmitName(GetInputText()); } }));
	Out.Add(MakeButton(Get(TEXT("UI_MENU_BACK")), [this] { if (FMenuFlow* F = GetFlow()) { F->Back(); } }));
}

// ------------------------------------------------------------------------------------------------ Route map and Order card

void UMenuRouteMapWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	AddHeader(Out);
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_MENU_ROUTE_HEADER"))));
	const int32 Focus = F->GetRouteFocus();
	for (const FRouteCardView& C : F->GetRouteCards())
	{
		FString T = Get(C.NameUiId);
		if (!C.JunctionUiId.IsNone()) { T += TEXT("  (") + Get(C.JunctionUiId) + TEXT(")"); }
		T += TEXT("\n") + Get(C.DescUiId);
		if (C.bComingSoon)
		{
			T += TEXT("\n") + Get(TEXT("UI_MENU_ROUTE_SOON")) + TEXT(" - ") + Get(TEXT("UI_MENU_ROUTE_SOON_NOTE"));
		}
		else if (C.bLocked)
		{
			T += TEXT("\n") + Fmt(TEXT("UI_MENU_ROUTE_LOCKED_NEEDS"), { { TEXT("{Need}"), Num(C.NeedStars) }, { TEXT("{Have}"), Num(C.HaveStars) } });
		}
		else
		{
			T += TEXT("\n") + DifficultyText(C.Difficulty) + TEXT("   ") + Get(TEXT("UI_MENU_ROUTE_FARE")) + TEXT(": ") + Cheddar(C.Fare);
			if (C.BestStars > 0)
			{
				T += TEXT("\n") + Get(TEXT("UI_MENU_ROUTE_BEST_STARS")) + TEXT(": ") + Pips(C.BestStars, 5) + TEXT("   ") + Get(TEXT("UI_MENU_ROUTE_BEST_TIME")) + TEXT(": ")
					+ Fmt(TEXT("UI_MENU_ROUTE_BEST_TIME_VALUE"), { { TEXT("{Sec}"), Dec(C.BestTimeSec, 1) } });
			}
			else
			{
				T += TEXT("\n") + Get(TEXT("UI_MENU_ROUTE_NO_RECORD"));
			}
			if (C.bNew) { T += TEXT("   ") + Get(TEXT("UI_MENU_ROUTE_NEW")); }
		}
		const int32 Index = C.Index;
		FMenuNode B = MakeButton(T, [this, Index] { if (FMenuFlow* Fl = GetFlow()) { Fl->SelectCard(Index); } }, C.bCanOpen);
		B.bDefaultFocus = (Index == Focus);
		Out.Add(B);
	}
	const int32 Scrap = F->GetHeader().Scrap;
	if (Scrap > 0) { Out.Add(MakeText(FMenuNode::EKind::Accent, Fmt(TEXT("UI_MENU_ROUTE_SCRAP_REMINDER"), { { TEXT("{Scrap}"), Num(Scrap) } }))); }
	Out.Add(MakeButton(Get(TEXT("UI_MENU_ROUTE_GARAGE")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->OpenGarage(); } }));
	Out.Add(MakeButton(Get(TEXT("UI_MENU_ROUTE_PROFILE")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->OpenProfile(); } }, true, true));
	Out.Add(MakeButton(Get(TEXT("UI_MENU_OPTIONS")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->OpenOptions(); } }, true, true));
	Out.Add(MakeButton(Get(TEXT("UI_MENU_ROUTE_TO_TITLE")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Back(); } }, true, true));
}

void UMenuOrderCardWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	AddHeader(Out);
	const FOrderCardInfo C = F->GetOrderCard();
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_ORDER_TITLE"))));
	Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TunnelNameId(C.Tunnel))));
	Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_ORDER_CUSTOMER")) + TEXT(": ") + Get(C.CustomerUiId)));
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(C.QuirkUiId)));
	Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_ORDER_FARE")) + TEXT(": ") + Cheddar(C.Fare)));
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	FMenuNode L = MakeButton(Get(TEXT("UI_ORDER_LAUNCH")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Launch(); } });
	L.bDefaultFocus = true;
	Out.Add(L);
	Out.Add(MakeButton(Get(TEXT("UI_MENU_BACK")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Back(); } }));
}

// ------------------------------------------------------------------------------------------------ Payout and fail

void UMenuPayoutWidget::NativeConstruct()
{
	Super::NativeConstruct();
	StartedAt = FPlatformTime::Seconds();
	bSkipped = false;
}

void UMenuPayoutWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	if (F->GetScreen() == EMenuScreen::FailScreen)
	{
		const FFailView V = F->GetFailView();
		Out.Add(MakeText(FMenuNode::EKind::Title, Get(V.TitleUiId)));
		Out.Add(MakeText(FMenuNode::EKind::Dim, Get(V.SubUiId)));
		Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_REVIEW_STARS")) + TEXT(": ") + Pips(V.Stars, 5)));
		if (V.ScrapKept > 0) { Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_PAYOUT_FAIL_SCRAP_NOTE")))); }
		Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
		FMenuNode R = MakeButton(Get(TEXT("UI_FAIL_RETRY")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Retry(); } });
		R.bDefaultFocus = true;
		Out.Add(R);
		Out.Add(MakeButton(Get(TEXT("UI_FAIL_QUIT")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->ToRouteMap(); } }));
		return;
	}

	const FPayoutView V = F->GetPayoutView();
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_PAYOUT_TITLE"))));
	const int32 Total = V.Lines.Num();
	const int32 Shown = bSkipped ? Total : FMath::Min(Total, FMath::FloorToInt(static_cast<float>((FPlatformTime::Seconds() - StartedAt) / LineSec)) + 1);
	for (int32 i = 0; i < Shown; ++i)
	{
		const FPayoutLineView& L = V.Lines[i];
		FString Value;
		FMenuNode::EKind Kind = FMenuNode::EKind::Body;
		switch (L.Kind)
		{
		case EPayoutLine::Fare:
		case EPayoutLine::Tip: Value = Cheddar(FMath::RoundToInt(L.Value)); break;
		case EPayoutLine::Total: Value = Cheddar(FMath::RoundToInt(L.Value)); Kind = FMenuNode::EKind::Accent; break;
		case EPayoutLine::Multiplier: Value = Fmt(TEXT("UI_PAYOUT_MULT_VALUE"), { { TEXT("{Mult}"), Dec(L.Value, 2) } }); break;
		case EPayoutLine::Scrap: Value = Num(FMath::RoundToInt(L.Value)); break;
		case EPayoutLine::RatingUp:
		case EPayoutLine::RatingDown: Value = Dec(L.Value, 1); Kind = FMenuNode::EKind::Accent; break;
		case EPayoutLine::NewBest: Kind = FMenuNode::EKind::Accent; break;
		}
		Out.Add(MakeText(Kind, Value.IsEmpty() ? Get(L.LabelUiId) : Get(L.LabelUiId) + TEXT(":  ") + Value));
	}
	const bool bDone = Shown >= Total;
	if (bDone)
	{
		for (const ETunnelId Id : V.NewlyUnlocked) { Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_PAYOUT_UNLOCKED")) + TEXT(" ") + Get(TunnelNameId(Id)))); }
		Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_PAYOUT_WALLET")) + TEXT(": ") + Num(V.WalletCheddar)));
	}
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	FMenuNode C = MakeButton(Get(TEXT("UI_PAYOUT_CONTINUE")), [this]
	{
		FMenuFlow* Fl = GetFlow();
		if (!Fl) { return; }
		const FPayoutView P = Fl->GetPayoutView();
		const int32 Seen = FMath::FloorToInt(static_cast<float>((FPlatformTime::Seconds() - StartedAt) / LineSec)) + 1;
		if (!bSkipped && Seen < P.Lines.Num()) { bSkipped = true; return; }
		Fl->Advance();
	});
	C.bDefaultFocus = true;
	Out.Add(C);
}

// ------------------------------------------------------------------------------------------------ Garage

void UMenuGarageWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	AddHeader(Out);
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_MENU_GARAGE"))));
	const EGarageTab Tab = F->GetGarageTab();
	auto TabButton = [&](const FString& Label, EGarageTab T, bool bFirst)
	{
		FMenuNode B = MakeButton(Label, [this, T] { if (FMenuFlow* Fl = GetFlow()) { Fl->SetGarageTab(T); } }, true, !bFirst);
		B.bActive = (Tab == T);
		B.bDefaultFocus = B.bActive;
		Out.Add(B);
	};
	TabButton(Get(TEXT("UI_MENU_GARAGE_UPGRADES")), EGarageTab::Upgrades, true);
	TabButton(Get(TEXT("UI_MENU_GARAGE_PAINT")), EGarageTab::PaintAndParts, false);
	TabButton(Get(TEXT("UI_MENU_GARAGE_SCRAP")), EGarageTab::SellScrap, false);
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));

	if (Tab == EGarageTab::Upgrades)
	{
		for (const FUpgradeRowView& R : F->GetUpgradeRows())
		{
			FString T = Get(R.NameUiId) + TEXT("   ") + Pips(R.Level, R.MaxLevel) + TEXT("   ") + Fmt(TEXT("UI_MENU_GARAGE_LEVEL"), { { TEXT("{Level}"), Num(R.Level) } });
			if (R.bMaxed) { T += TEXT("\n") + Get(TEXT("UI_MENU_GARAGE_SOLD_OUT")); }
			else
			{
				T += TEXT("\n") + Get(TEXT("UI_MENU_GARAGE_NEXT")) + TEXT(": ") + UpgradeEffect(R, R.Level + 1);
				T += TEXT("\n") + Get(TEXT("UI_MENU_GARAGE_PRICE")) + TEXT(": ") + Cheddar(R.NextPrice) + TEXT("   [") + Get(TEXT("UI_MENU_GARAGE_BUY")) + TEXT("]");
			}
			const EUpgradeId Id = R.Id;
			Out.Add(MakeButton(T, [this, Id] { if (FMenuFlow* Fl = GetFlow()) { Fl->BuyUpgrade(Id); } }, R.bCanBuy));
			if (!R.bMaxed && !R.bCanBuy) { Out.Add(MakeText(FMenuNode::EKind::Dim, Fmt(TEXT("UI_MENU_GARAGE_NEED_MORE"), { { TEXT("{Need}"), Num(R.NeedMore) } }))); }
		}
	}
	else if (Tab == EGarageTab::PaintAndParts)
	{
		const ECosmeticGroup Groups[] = { ECosmeticGroup::Paint, ECosmeticGroup::Decal, ECosmeticGroup::Trail, ECosmeticGroup::Topper, ECosmeticGroup::LaserColour };
		for (const ECosmeticGroup G : Groups)
		{
			Out.Add(MakeText(FMenuNode::EKind::Accent, Get(GroupId(G))));
			for (const FItemRowView& R : F->GetItemRows(G))
			{
				FString State;
				switch (R.State)
				{
				case ECosmeticState::Equipped: State = Get(TEXT("UI_MENU_GARAGE_EQUIPPED")); break;
				case ECosmeticState::Owned: State = Get(TEXT("UI_MENU_GARAGE_OWNED")) + TEXT(" - ") + Get(TEXT("UI_MENU_GARAGE_EQUIP")); break;
				default: State = Get(TEXT("UI_MENU_GARAGE_BUY")); break;
				}
				FString T = Get(FMenuFlow::CosmeticNameUiId(R.Id));
				if (R.Price > 0) { T += TEXT("   ") + Cheddar(R.Price); }
				T += TEXT("   [") + State + TEXT("]");
				const FName Id = R.Id;
				const bool bBuy = R.State == ECosmeticState::Buy;
				const bool bOwned = R.State == ECosmeticState::Owned;
				FMenuNode B = MakeButton(T, [this, Id, bBuy, bOwned]
				{
					FMenuFlow* Fl = GetFlow();
					if (!Fl) { return; }
					if (bBuy) { Fl->BuyCosmetic(Id); } else if (bOwned) { Fl->Equip(Id); }
				}, bBuy ? R.bCanBuy : true);
				B.bActive = R.State == ECosmeticState::Equipped;
				Out.Add(B);
				if (bBuy && !R.bCanBuy) { Out.Add(MakeText(FMenuNode::EKind::Dim, Fmt(TEXT("UI_MENU_GARAGE_NEED_MORE"), { { TEXT("{Need}"), Num(R.NeedMore) } }))); }
			}
		}
	}
	else
	{
		const FSellView S = F->GetSellView();
		Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_MENU_GARAGE_SELL_TITLE"))));
		Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_MENU_GARAGE_SELL_RATE"))));
		Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_MENU_GARAGE_SCRAP_HAVE")) + TEXT(": ") + Num(S.Scrap)));
		if (!S.bEmpty) { Out.Add(MakeText(FMenuNode::EKind::Body, Fmt(TEXT("UI_MENU_GARAGE_SELL_VALUE"), { { TEXT("{Cheddar}"), Num(S.Value) } }))); }
		Out.Add(MakeButton(Get(TEXT("UI_MENU_GARAGE_SCRAP_SELL")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->SellScrap(); } }, !S.bEmpty));
		if (S.bHasResult) { Out.Add(MakeText(FMenuNode::EKind::Accent, Fmt(TEXT("UI_MENU_GARAGE_SELL_RESULT"), { { TEXT("{Scrap}"), Num(S.SoldScrap) }, { TEXT("{Cheddar}"), Num(S.SoldCheddar) } }))); }
		if (S.bEmpty) { Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_MENU_GARAGE_SELL_EMPTY")))); }
	}
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_MENU_GARAGE_NO_REFUNDS"))));
	Out.Add(MakeButton(Get(TEXT("UI_MENU_BACK")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Back(); } }));
}

// ------------------------------------------------------------------------------------------------ Profile

void UMenuProfileWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	AddHeader(Out);
	const FProfileView P = F->GetProfileView();
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_MENU_PROFILE"))));
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_MENU_PROFILE_NAME"))));
	FMenuNode In = MakeText(FMenuNode::EKind::Input, P.Name);
	In.OnEnter = [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->RenameCourier(GetInputText()); } };
	Out.Add(In);
	Out.Add(MakeButton(Get(TEXT("UI_MENU_PROFILE_RENAME")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->RenameCourier(GetInputText()); } }));
	Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_MENU_PROFILE_RANK")) + TEXT(": ") + Get(P.RankUiId)));
	FString Trend = P.Trend > 0 ? TEXT("+") : (P.Trend < 0 ? TEXT("-") : TEXT("="));
	Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_MENU_PROFILE_RATING")) + TEXT(": ") + Dec(P.Rating, 1) + TEXT("   ") + Get(TEXT("UI_MENU_PROFILE_TREND")) + TEXT(" ") + Trend));
	if (P.bTopRated) { Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_MENU_PROFILE_TOP_RATED")))); }
	if (P.bHrHat) { Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_MENU_PROFILE_HR_HAT")))); }
	Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_MENU_PROFILE_EARNED")) + TEXT(": ") + Num(P.TotalEarned)));
	if (P.NextRankNeed > 0) { Out.Add(MakeText(FMenuNode::EKind::Dim, Fmt(TEXT("UI_MENU_PROFILE_NEXT_RANK"), { { TEXT("{Need}"), Num(P.NextRankNeed) } }))); }

	auto ReviewLine = [](const FReviewRecord& R) -> FString
	{
		if (R.bPlaceholder) { return Get(TEXT("UI_MENU_PROFILE_STARTER")) + TEXT(": ") + Pips(R.Stars, 5); }
		return Fmt(TEXT("UI_MENU_PROFILE_REVIEW_LINE"), { { TEXT("{Tunnel}"), Get(TunnelNameId(R.Tunnel)) }, { TEXT("{Stars}"), Num(R.Stars) }, { TEXT("{Customer}"), Get(FRunScoring::CustomerUiId(R.Customer)) } });
	};
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_MENU_PROFILE_RECORDS"))));
	for (int32 i = 0; i < P.Tunnels.Num(); ++i)
	{
		const FTunnelRecord& T = P.Tunnels[i];
		FString Line = Get(TunnelNameId(static_cast<ETunnelId>(i))) + TEXT(":  ") + Pips(T.BestStars, 5) + TEXT("  ");
		Line += T.BestTimeSec > 0.f ? Fmt(TEXT("UI_MENU_ROUTE_BEST_TIME_VALUE"), { { TEXT("{Sec}"), Dec(T.BestTimeSec, 1) } }) : Get(TEXT("UI_MENU_ROUTE_NO_RECORD"));
		Line += TEXT("   ") + Get(TEXT("UI_MENU_PROFILE_DELIVERIES")) + TEXT(" ") + Num(T.Deliveries) + TEXT("   ") + Get(TEXT("UI_MENU_PROFILE_FAILS")) + TEXT(" ") + Num(T.Fails);
		Out.Add(MakeText(FMenuNode::EKind::Body, Line));
	}
	if (P.bHasBestWorst)
	{
		Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_MENU_PROFILE_BEST")) + TEXT(": ") + ReviewLine(P.Best)));
		Out.Add(MakeText(FMenuNode::EKind::Body, Get(TEXT("UI_MENU_PROFILE_WORST")) + TEXT(": ") + ReviewLine(P.Worst)));
	}
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	Out.Add(MakeText(FMenuNode::EKind::Accent, Get(TEXT("UI_MENU_PROFILE_HISTORY"))));
	bool bAnyReal = false;
	for (const FReviewRecord& R : P.Recent)
	{
		bAnyReal |= !R.bPlaceholder;
		Out.Add(MakeText(FMenuNode::EKind::Dim, Pips(R.Stars, 5) + TEXT("  ") + ReviewLine(R)));
	}
	if (!bAnyReal) { Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_MENU_PROFILE_NO_REVIEWS")))); }
	Out.Add(MakeButton(Get(TEXT("UI_MENU_BACK")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Back(); } }));
}

// ------------------------------------------------------------------------------------------------ Pause, Options, Confirm, Toast

bool UMenuPauseWidget::IsBackKey(const FKey& Key) const
{
	return Super::IsBackKey(Key) || Key == EKeys::Gamepad_Special_Right;
}

void UMenuPauseWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	Out.Add(MakeText(FMenuNode::EKind::Title, Get(TEXT("UI_PAUSE_TITLE"))));
	Out.Add(MakeText(FMenuNode::EKind::Dim, Get(TEXT("UI_PAUSE_NOTE"))));
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	for (const EPauseButton B : F->GetPauseButtons())
	{
		switch (B)
		{
		case EPauseButton::Resume: { FMenuNode N = MakeButton(Get(TEXT("UI_PAUSE_RESUME")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Resume(); } }); N.bDefaultFocus = true; Out.Add(N); break; }
		case EPauseButton::Retry: Out.Add(MakeButton(Get(TEXT("UI_PAUSE_RETRY")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Retry(); } })); break;
		case EPauseButton::Options: Out.Add(MakeButton(Get(TEXT("UI_PAUSE_OPTIONS")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->OpenOptions(); } })); break;
		case EPauseButton::QuitToRouteMap: Out.Add(MakeButton(Get(TEXT("UI_PAUSE_QUIT")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->QuitToRouteMap(false); } })); break;
		}
	}
}

void UMenuOptionsWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	Out.Add(MakeText(FMenuNode::EKind::Heading, Get(TEXT("UI_MENU_OPTIONS"))));
	auto SliderNode = [&](const TCHAR* LabelId, EMenuOption O)
	{
		FMenuNode N;
		N.Kind = FMenuNode::EKind::Slider;
		N.Text = Get(LabelId);
		N.Value = F->GetOption(O);
		N.OnValue = [this, O](float V) { if (FMenuFlow* Fl = GetFlow()) { Fl->SetOption(O, V, false); } };
		N.OnCommit = [this, O] { if (FMenuFlow* Fl = GetFlow()) { Fl->CommitOption(O); } };
		Out.Add(N);
	};
	auto Toggle = [&](const TCHAR* LabelId, EMenuOption O)
	{
		const bool bOn = F->GetOption(O) >= 0.5f;
		Out.Add(MakeButton(Get(LabelId) + TEXT(":  ") + Get(bOn ? TEXT("UI_OPT_ON") : TEXT("UI_OPT_OFF")), [this, O]
		{
			if (FMenuFlow* Fl = GetFlow()) { Fl->SetOption(O, Fl->GetOption(O) >= 0.5f ? 0.f : 1.f); }
		}));
	};
	SliderNode(TEXT("UI_OPT_MUSIC"), EMenuOption::MusicVolume);
	SliderNode(TEXT("UI_OPT_SFX"), EMenuOption::EffectsVolume);
	Toggle(TEXT("UI_OPT_INVERT_Y"), EMenuOption::InvertY);
	Toggle(TEXT("UI_OPT_RETICLE_NUDGE"), EMenuOption::ReticleNudge);
	Toggle(TEXT("UI_OPT_SLOWMO"), EMenuOption::BulletTime);
	Toggle(TEXT("UI_OPT_REDUCE_SHAKE"), EMenuOption::ReduceShake);
	Toggle(TEXT("UI_OPT_REDUCE_BLUR"), EMenuOption::ReduceBlur);
	// T-143: Graphics quality (cycles Low, Medium, High, Ultra), VSync, the frame rate cap (cycles Unlimited and the steps) and the performance overlay.
	{
		static const TCHAR* const PresetIds[4] = { TEXT("UI_OPT_PRESET_LOW"), TEXT("UI_OPT_PRESET_MEDIUM"), TEXT("UI_OPT_PRESET_HIGH"), TEXT("UI_OPT_PRESET_ULTRA") };
		const int32 Preset = FMath::Clamp(FMath::RoundToInt(F->GetOption(EMenuOption::GraphicsPreset)), 0, 3);
		Out.Add(MakeButton(Get(TEXT("UI_OPT_GRAPHICS")) + TEXT(":  ") + Get(PresetIds[Preset]), [this, Preset]
		{
			if (FMenuFlow* Fl = GetFlow()) { Fl->SetOption(EMenuOption::GraphicsPreset, static_cast<float>((Preset + 1) % 4)); }
		}));
		Toggle(TEXT("UI_OPT_VSYNC"), EMenuOption::VSync);
		static const int32 CapSteps[] = { 0, 30, 60, 90, 120, 144, 165, 240 };
		const int32 Cap = FMath::RoundToInt(F->GetOption(EMenuOption::FrameCap));
		const FString CapText = Cap <= 0 ? Get(TEXT("UI_OPT_FRAME_CAP_UNLIMITED")) : FString::FromInt(Cap);
		Out.Add(MakeButton(Get(TEXT("UI_OPT_FRAME_CAP")) + TEXT(":  ") + CapText, [this, Cap]
		{
			int32 Next = CapSteps[0];
			for (int32 i = 0; i < UE_ARRAY_COUNT(CapSteps); ++i) { if (CapSteps[i] > Cap) { Next = CapSteps[i]; break; } }
			if (FMenuFlow* Fl = GetFlow()) { Fl->SetOption(EMenuOption::FrameCap, static_cast<float>(Next)); }
		}));
		Toggle(TEXT("UI_OPT_PERF_OVERLAY"), EMenuOption::PerfOverlay);
	}
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	Out.Add(MakeButton(Get(TEXT("UI_MENU_BACK")), [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Back(); } }));
}

void UMenuConfirmWidget::Compose(TArray<FMenuNode>& Out)
{
	FMenuFlow* F = GetFlow();
	if (!F) { return; }
	FString Message, Yes, No = Get(TEXT("UI_MENU_CANCEL"));
	switch (F->GetConfirm())
	{
	case EMenuConfirm::EraseSave: Message = Get(TEXT("UI_TITLE_ERASE_CONFIRM")); Yes = Get(TEXT("UI_TITLE_ERASE_YES")); break;
	case EMenuConfirm::QuitGame: Message = Get(TEXT("UI_TITLE_QUIT_CONFIRM")); Yes = Get(TEXT("UI_MENU_YES")); No = Get(TEXT("UI_MENU_NO")); break;
	case EMenuConfirm::QuitRun: Message = Get(TEXT("UI_PAUSE_QUIT_CONFIRM")); Yes = Get(TEXT("UI_PAUSE_QUIT_YES")); break;
	case EMenuConfirm::BuyUpgrade:
	{
		FString Price;
		int32 Level = 1;
		for (const FUpgradeRowView& R : F->GetUpgradeRows())
		{
			if (R.Id == F->GetPendingUpgrade()) { Price = Num(R.NextPrice); Level = R.Level + 1; Message = Fmt(TEXT("UI_MENU_GARAGE_CONFIRM_UPGRADE"), { { TEXT("{Item}"), Get(R.NameUiId) }, { TEXT("{Level}"), Num(Level) }, { TEXT("{Price}"), Price } }); }
		}
		Yes = Get(TEXT("UI_MENU_GARAGE_CONFIRM_YES"));
		break;
	}
	case EMenuConfirm::BuyCosmetic:
	{
		FCosmeticDef Def;
		FMetaRules::FindCosmetic(F->GetPendingCosmetic(), Def);
		Message = Fmt(TEXT("UI_MENU_GARAGE_CONFIRM_ITEM"), { { TEXT("{Item}"), Get(FMenuFlow::CosmeticNameUiId(F->GetPendingCosmetic())) }, { TEXT("{Price}"), Num(Def.Price) } });
		Yes = Get(TEXT("UI_MENU_GARAGE_CONFIRM_YES"));
		break;
	}
	default: return;
	}
	Out.Add(MakeText(FMenuNode::EKind::Accent, Message));
	Out.Add(MakeText(FMenuNode::EKind::Spacer, FString()));
	Out.Add(MakeButton(Yes, [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Confirm(true); } }));
	FMenuNode NoButton = MakeButton(No, [this] { if (FMenuFlow* Fl = GetFlow()) { Fl->Confirm(false); } });
	NoButton.bDefaultFocus = true;
	Out.Add(NoButton);
}

void UMenuToastWidget::SetMessage(const FString& InText, bool bInBig)
{
	Message = InText;
	bBig = bInBig;
}

void UMenuToastWidget::Compose(TArray<FMenuNode>& Out)
{
	if (Message.IsEmpty()) { return; }
	Out.Add(MakeText(bBig ? FMenuNode::EKind::Title : FMenuNode::EKind::Accent, Message));
}
