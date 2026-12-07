// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MurderAtMidnightPlayerState.generated.h"

/** Public life state. Every client receives this. The role and the agenda do not belong here. */
UENUM(BlueprintType)
enum class EMurderAtMidnightLifeState : uint8
{
	InLobby UMETA(DisplayName = "In Lobby"),
	Alive UMETA(DisplayName = "Alive"),
	Dead UMETA(DisplayName = "Dead"),
	Rat UMETA(DisplayName = "Rat")
};

/**
 * Public facts about one player. Replicated to every client, and kept when the body changes.
 * The display name is the built-in player name. The current body is the possessed pawn.
 * This class does not store the killer id, the target list, or an agenda.
 */
UCLASS()
class MURDERATMIDNIGHT_API AMurderAtMidnightPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMurderAtMidnightPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Whether this player is in the lobby, alive, dead, or a rat. Replicated to every client. */
	UPROPERTY(ReplicatedUsing = OnRep_LifeState, BlueprintReadOnly, Category = "Match")
	EMurderAtMidnightLifeState LifeState = EMurderAtMidnightLifeState::InLobby;

	/** Public guest dealt at the start of the evening. Every client receives this. It is not a role. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	FName CharacterId;

	/** This machine's id in the lobby list. Every client receives this. It is not a secret. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	FString LobbyMemberId;

	/** The lobby host. Every client receives this. It is not the killer. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Lobby")
	bool bLobbyHost = false;

	/** Server only. Writes the public life state. */
	void SetLifeState(EMurderAtMidnightLifeState NewState);

	/** Server only. Writes the public guest id. */
	void SetCharacterId(FName NewId);

	/** Server only. Writes this player's lobby member id. */
	void SetLobbyMemberId(const FString& NewId);

	/** Server only. Marks the player who is hosting this lobby. */
	void SetLobbyHost(bool bHost);

	UFUNCTION()
	void OnRep_LifeState();
};
