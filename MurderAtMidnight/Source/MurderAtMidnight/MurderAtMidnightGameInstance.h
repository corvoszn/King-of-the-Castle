// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MurderAtMidnightGameInstance.generated.h"

/** Local screen. This is not replicated. Each machine has its own. */
UENUM(BlueprintType)
enum class EMurderAtMidnightFrontState : uint8
{
	MainMenu UMETA(DisplayName = "Main Menu"),
	Joining UMETA(DisplayName = "Join"),
	Options UMETA(DisplayName = "Options"),
	InLobby UMETA(DisplayName = "Lobby"),
	InMatch UMETA(DisplayName = "Match")
};

/**
 * Lives on each machine for the whole session. It is not replicated.
 * It owns the menu screen and this machine's lobby member id.
 * The member list, the invite code, the killer, and agendas do not live here.
 */
UCLASS()
class MURDERATMIDNIGHT_API UMurderAtMidnightGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UMurderAtMidnightGameInstance();

	virtual void Init() override;

	UFUNCTION(BlueprintPure, Category = "Lobby")
	EMurderAtMidnightFrontState GetFrontState() const { return FrontState; }

	void SetFrontState(EMurderAtMidnightFrontState NewState);

	/** Stable id for this machine. Sent with host and join requests. Later this can be a platform id. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	const FString& GetLocalMemberId() const { return LocalMemberId; }

	void SetLobbyStatus(const FString& Line);
	const FString& GetLobbyStatus() const { return LobbyStatus; }

	void SetAwaitingLobby(bool bAwaiting);
	bool IsAwaitingLobby() const { return bAwaitingLobby; }

	/** The local player exists. A running evening opens the match. Otherwise the main menu stays. */
	void NotifyLocalPlayerReady(UWorld* World);

private:
	EMurderAtMidnightFrontState FrontState = EMurderAtMidnightFrontState::MainMenu;
	FString LocalMemberId;
	FString LobbyStatus;
	bool bAwaitingLobby = false;
};
