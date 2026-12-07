// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MurderAtMidnightLobbyWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UWidget;

/**
 * Shows one menu screen at a time. A Widget Blueprint owns the layout.
 * The plain layout is used only when those named parts were not supplied.
 * This widget sends requests. It does not decide lobby membership or characters.
 */
UCLASS()
class MURDERATMIDNIGHT_API UMurderAtMidnightLobbyWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void RefreshNow();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MenuRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> JoinRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> OptionsRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RoomRoot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CodeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlayerListText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> HostButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> JoinButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OptionsButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ConfirmJoinButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> JoinBackButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> CodeEntry;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OptionsBackButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> LeaveButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> StartButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> TestJoinButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> TestLeaveButton;

private:
	FTimerHandle RefreshTimer;

	void BuildPlainLayout();
	void BindButton(UButton* Button, FName HandlerName);
	UButton* MakeButton(const FString& Label);
	UTextBlock* MakeText(const FString& Line);
	void ShowOnly(UWidget* Shown);

	UFUNCTION()
	void HandleHostClicked();

	UFUNCTION()
	void HandleJoinClicked();

	UFUNCTION()
	void HandleOptionsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleConfirmJoinClicked();

	UFUNCTION()
	void HandleJoinBackClicked();

	UFUNCTION()
	void HandleOptionsBackClicked();

	UFUNCTION()
	void HandleLeaveClicked();

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleTestJoinClicked();

	UFUNCTION()
	void HandleTestLeaveClicked();
};
