// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MurderAtMidnightGameState.generated.h"

/** One person in the lobby. Every client receives this. */
USTRUCT(BlueprintType)
struct FMurderAtMidnightLobbyMember
{
	GENERATED_BODY()

	/** Machine id now. A platform id later. */
	UPROPERTY(BlueprintReadOnly, Category = "Lobby")
	FString MemberId;

	/** Username shown in the list. A platform name can be written here later. */
	UPROPERTY(BlueprintReadOnly, Category = "Lobby")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Lobby")
	bool bHost = false;

	/** Placeholder member. There is no pawn for this row. */
	UPROPERTY(BlueprintReadOnly, Category = "Lobby")
	bool bSimulated = false;

	UPROPERTY(BlueprintReadOnly, Category = "Lobby")
	FName CharacterId;
};

/**
 * Public session facts. Replicated to every player.
 * The GameMode is the only writer.
 */
UCLASS()
class MURDERATMIDNIGHT_API AMurderAtMidnightGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AMurderAtMidnightGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Invite code for the open lobby. Every client receives this. Empty when no lobby is open. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	FString LobbyCode;

	/** Whether a lobby is open. Every client receives this. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	bool bLobbyOpen = false;

	/** The host has started the session. Every client receives this. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	bool bSessionStarted = false;

	/** Usernames in the lobby, host included. Every client receives this. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	TArray<FMurderAtMidnightLobbyMember> LobbyMembers;
};
