// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightLobbyWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "MurderAtMidnightGameInstance.h"
#include "MurderAtMidnightGameState.h"
#include "MurderAtMidnightPlayerController.h"
#include "MurderAtMidnightPlayerState.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"

namespace
{
	void SetShown(UWidget* Widget, bool bShown)
	{
		if (Widget)
		{
			Widget->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
	}

	FSlateFontInfo MenuFont(int32 Size)
	{
		return FCoreStyle::GetDefaultFontStyle("Regular", Size);
	}
}

void UMurderAtMidnightLobbyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!HostButton)
	{
		BuildPlainLayout();
	}

	BindButton(HostButton, TEXT("HandleHostClicked"));
	BindButton(JoinButton, TEXT("HandleJoinClicked"));
	BindButton(OptionsButton, TEXT("HandleOptionsClicked"));
	BindButton(QuitButton, TEXT("HandleQuitClicked"));
	BindButton(ConfirmJoinButton, TEXT("HandleConfirmJoinClicked"));
	BindButton(JoinBackButton, TEXT("HandleJoinBackClicked"));
	BindButton(OptionsBackButton, TEXT("HandleOptionsBackClicked"));
	BindButton(LeaveButton, TEXT("HandleLeaveClicked"));
	BindButton(StartButton, TEXT("HandleStartClicked"));
	BindButton(TestJoinButton, TEXT("HandleTestJoinClicked"));
	BindButton(TestLeaveButton, TEXT("HandleTestLeaveClicked"));

	if (UWorld* World = GetWorld())
	{
		if (World->IsGameWorld())
		{
			World->GetTimerManager().SetTimer(RefreshTimer, this, &UMurderAtMidnightLobbyWidget::RefreshNow, 0.1f, true);
		}
	}

	RefreshNow();
}

void UMurderAtMidnightLobbyWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}

	Super::NativeDestruct();
}

void UMurderAtMidnightLobbyWidget::BindButton(UButton* Button, FName HandlerName)
{
	if (!Button)
	{
		return;
	}

	FScriptDelegate Delegate;
	Delegate.BindUFunction(this, HandlerName);
	Button->OnClicked.Add(Delegate);
}

UTextBlock* UMurderAtMidnightLobbyWidget::MakeText(const FString& Line)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(FText::FromString(Line));
	Text->SetFont(MenuFont(18));
	Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	return Text;
}

UButton* UMurderAtMidnightLobbyWidget::MakeButton(const FString& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* Text = MakeText(Label);
	Text->SetJustification(ETextJustify::Center);
	Button->AddChild(Text);
	return Button;
}

void UMurderAtMidnightLobbyWidget::BuildPlainLayout()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Canvas;

	auto AddRoot = [this, Canvas](const FString& Title, TObjectPtr<UWidget>& OutRoot)
	{
		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.88f));
		Border->SetPadding(FMargin(28.0f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Border->SetContent(Box);
		if (!Title.IsEmpty())
		{
			UTextBlock* Heading = MakeText(Title);
			Heading->SetFont(MenuFont(28));
			Box->AddChildToVerticalBox(Heading);
		}
		if (UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Border))
		{
			Slot->SetAnchors(FAnchors(0.5f, 0.5f));
			Slot->SetAlignment(FVector2D(0.5f, 0.5f));
			Slot->SetAutoSize(true);
		}
		OutRoot = Border;
		return Box;
	};

	auto AddButton = [](UVerticalBox* Box, UButton* Button)
	{
		if (UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Button))
		{
			Slot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
			Slot->SetHorizontalAlignment(HAlign_Fill);
		}
	};

	UVerticalBox* MenuBox = AddRoot(TEXT("Murder at Midnight"), MenuRoot);
	HostButton = MakeButton(TEXT("Host Game"));
	JoinButton = MakeButton(TEXT("Join Game"));
	OptionsButton = MakeButton(TEXT("Options"));
	QuitButton = MakeButton(TEXT("Quit"));
	AddButton(MenuBox, HostButton);
	AddButton(MenuBox, JoinButton);
	AddButton(MenuBox, OptionsButton);
	AddButton(MenuBox, QuitButton);

	UVerticalBox* JoinBox = AddRoot(TEXT("Join Game"), JoinRoot);
	CodeEntry = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	CodeEntry->SetHintText(FText::FromString(TEXT("Invite code")));
	JoinBox->AddChildToVerticalBox(CodeEntry);
	ConfirmJoinButton = MakeButton(TEXT("Join"));
	JoinBackButton = MakeButton(TEXT("Back"));
	AddButton(JoinBox, ConfirmJoinButton);
	AddButton(JoinBox, JoinBackButton);

	UVerticalBox* OptionsBox = AddRoot(TEXT("Options"), OptionsRoot);
	OptionsBackButton = MakeButton(TEXT("Back"));
	AddButton(OptionsBox, OptionsBackButton);

	UVerticalBox* RoomBox = AddRoot(TEXT("Lobby"), RoomRoot);
	PlayerListText = MakeText(TEXT(""));
	RoomBox->AddChildToVerticalBox(PlayerListText);
	StartButton = MakeButton(TEXT("Start Game"));
	TestJoinButton = MakeButton(TEXT("Add Test Player"));
	TestLeaveButton = MakeButton(TEXT("Remove Test Player"));
	LeaveButton = MakeButton(TEXT("Quit"));
	AddButton(RoomBox, StartButton);
	AddButton(RoomBox, TestJoinButton);
	AddButton(RoomBox, TestLeaveButton);
	AddButton(RoomBox, LeaveButton);

	CodeText = MakeText(TEXT(""));
	CodeText->SetFont(MenuFont(20));
	if (UCanvasPanelSlot* CodeSlot = Canvas->AddChildToCanvas(CodeText))
	{
		CodeSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		CodeSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		CodeSlot->SetPosition(FVector2D(0.0f, -28.0f));
		CodeSlot->SetAutoSize(true);
	}

	StatusText = MakeText(TEXT(""));
	if (UCanvasPanelSlot* StatusSlot = Canvas->AddChildToCanvas(StatusText))
	{
		StatusSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		StatusSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		StatusSlot->SetPosition(FVector2D(0.0f, -64.0f));
		StatusSlot->SetAutoSize(true);
	}
}

void UMurderAtMidnightLobbyWidget::ShowOnly(UWidget* Shown)
{
	SetShown(MenuRoot, Shown == MenuRoot);
	SetShown(JoinRoot, Shown == JoinRoot);
	SetShown(OptionsRoot, Shown == OptionsRoot);
	SetShown(RoomRoot, Shown == RoomRoot);
}

void UMurderAtMidnightLobbyWidget::RefreshNow()
{
	UWorld* World = GetWorld();
	UMurderAtMidnightGameInstance* Instance = World ? Cast<UMurderAtMidnightGameInstance>(World->GetGameInstance()) : nullptr;
	AMurderAtMidnightGameState* MatchState = World ? World->GetGameState<AMurderAtMidnightGameState>() : nullptr;
	AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer());

	if (Instance && MatchState && MatchState->Phase != EMurderAtMidnightPhase::WaitingForPlayers)
	{
		Instance->SetAwaitingLobby(false);
		Instance->SetFrontState(EMurderAtMidnightFrontState::InMatch);
	}
	else if (Instance && Instance->GetFrontState() == EMurderAtMidnightFrontState::InLobby
		&& MatchState && !MatchState->bLobbyOpen && !Instance->IsAwaitingLobby())
	{
		Instance->SetFrontState(EMurderAtMidnightFrontState::MainMenu);
	}

	const EMurderAtMidnightFrontState Screen = Instance
		? Instance->GetFrontState()
		: EMurderAtMidnightFrontState::MainMenu;

	if (Screen == EMurderAtMidnightFrontState::InMatch)
	{
		ShowOnly(nullptr);
		SetShown(CodeText, false);
		SetShown(StatusText, false);
		SetVisibility(ESlateVisibility::Collapsed);
		if (Controller)
		{
			Controller->EnterMatchView();
		}
		return;
	}

	SetVisibility(ESlateVisibility::Visible);
	if (Controller)
	{
		Controller->EnterMenuView();
	}

	const bool bLobby = Screen == EMurderAtMidnightFrontState::InLobby;
	if (Screen == EMurderAtMidnightFrontState::Joining)
	{
		ShowOnly(JoinRoot);
	}
	else if (Screen == EMurderAtMidnightFrontState::Options)
	{
		ShowOnly(OptionsRoot);
	}
	else if (bLobby)
	{
		ShowOnly(RoomRoot);
	}
	else
	{
		ShowOnly(MenuRoot);
	}

	const AMurderAtMidnightPlayerState* LocalState = Controller
		? Controller->GetPlayerState<AMurderAtMidnightPlayerState>()
		: nullptr;
	const bool bHost = LocalState && LocalState->bLobbyHost;
	SetShown(StartButton, bLobby && bHost);
	SetShown(TestJoinButton, bLobby && bHost);
	SetShown(TestLeaveButton, bLobby && bHost);
	SetShown(CodeText, bLobby);

	if (StatusText)
	{
		const FString Message = Controller ? Controller->GetLastInteractMessage() : FString();
		const FString Fallback = Instance ? Instance->GetLobbyStatus() : FString();
		StatusText->SetText(FText::FromString(Message.IsEmpty() ? Fallback : Message));
	}

	if (CodeText)
	{
		const FString Code = MatchState ? MatchState->LobbyCode : FString();
		CodeText->SetText(Code.IsEmpty()
			? FText::GetEmpty()
			: FText::FromString(FString::Printf(TEXT("Invite code %s"), *Code)));
	}

	if (PlayerListText)
	{
		FString Lines;
		if (MatchState)
		{
			for (const FMurderAtMidnightLobbyMember& Member : MatchState->LobbyMembers)
			{
				FString Name = Member.DisplayName;
				if (Member.bHost)
				{
					Name += TEXT(" (host)");
				}
				if (!Lines.IsEmpty())
				{
					Lines += TEXT("\n");
				}
				Lines += Name;
			}
		}
		PlayerListText->SetText(FText::FromString(Lines));
	}
}

void UMurderAtMidnightLobbyWidget::HandleHostClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->HostFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleJoinClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->OpenJoinFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleOptionsClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->OpenOptionsFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleQuitClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->QuitFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleConfirmJoinClicked()
{
	AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer());
	if (!Controller)
	{
		return;
	}

	const FString Entry = CodeEntry ? CodeEntry->GetText().ToString() : FString();
	Controller->JoinFromMenu(Entry);
}

void UMurderAtMidnightLobbyWidget::HandleJoinBackClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->CloseJoinFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleOptionsBackClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->CloseOptionsFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleLeaveClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->LeaveFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleStartClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->StartFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleTestJoinClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->SimulateJoinFromMenu();
	}
}

void UMurderAtMidnightLobbyWidget::HandleTestLeaveClicked()
{
	if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(GetOwningPlayer()))
	{
		Controller->SimulateLeaveFromMenu();
	}
}
