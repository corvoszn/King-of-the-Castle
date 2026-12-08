// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MurderAtMidnightGameState.h"
#include "MurderAtMidnightGameMode.generated.h"

class APawn;
class AMurderAtMidnightPlayerController;
class AMurderAtMidnightPlayerSpawn;
class AMurderAtMidnightPlayerState;

/**
 *  Server-only authority for a shared first-person session.
 *  The server owns the lobby, spawns, and a kill request.
 *  Roles, agendas, votes, and the evening clock are not part of this class.
 */
UCLASS(abstract)
class AMurderAtMidnightGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMurderAtMidnightGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Server only. A living player is close to another living player and has asked to kill them. */
	bool TryMurder(AMurderAtMidnightPlayerController* Attacker, AMurderAtMidnightPlayerController* Victim, FString& OutMessage);

	/** Server only. The host asks to leave the lobby and begin the session. */
	bool StartEvening(AMurderAtMidnightPlayerController* Who, FString& OutMessage, bool bTestSkip = false);

	/** Server only. Opens a lobby. An empty display name takes a username from the pool. */
	bool HostLobby(AMurderAtMidnightPlayerController* Who, const FString& MemberId, const FString& RequestedName, FString& OutMessage);

	/** Server only. Joins the open lobby when the code matches. */
	bool JoinLobby(AMurderAtMidnightPlayerController* Who, const FString& MemberId, const FString& Code, const FString& RequestedName, FString& OutMessage);

	/** Server only. Leaves the lobby. The host closing it sends everyone back. */
	void LeaveLobby(AMurderAtMidnightPlayerController* Who, const FString& MemberId, FString& OutMessage);

	/** Server only. Adds one placeholder username. The host asks for this. */
	bool SimulateJoin(AMurderAtMidnightPlayerController* Who, FString& OutMessage);

	/** Server only. Removes one placeholder username. The host asks for this. */
	bool SimulateLeave(AMurderAtMidnightPlayerController* Who, FString& OutMessage);

protected:
	/** Players allowed in one session. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1", ClampMax = "8"))
	int32 MaxPlayers = 8;

private:
	bool bEveningStarted = false;
	int32 NextGuestNumber = 0;

	void AssignPublicName(APlayerController* Controller);
	void PublishLobby();
	bool IsLobbyHost(const APlayerController* Who) const;
	FString MakeInviteCode() const;
	FString TakeUsername(const TArray<FMurderAtMidnightLobbyMember>& Members, const FString& RequestedName, FString& OutMessage) const;
	void ApplyMember(APlayerController* Who, const FMurderAtMidnightLobbyMember& Member);
	void ClearMember(APlayerController* Who);
	AMurderAtMidnightPlayerState* FindMemberState(const FString& MemberId) const;
	void TellLobby(bool bInLobby, const FString& Message);
	void SpawnLobbyTestPlayers();
	void DespawnTestPlayer(const FString& MemberId);
	AMurderAtMidnightPlayerSpawn* FindSpawnBySlot(int32 SlotNumber) const;
	void ClaimSpawn(AMurderAtMidnightPlayerSpawn* Spawn);
	void ReleaseSpawn(AMurderAtMidnightPlayerSpawn* Spawn);
	void GatherPlayers(TArray<AMurderAtMidnightPlayerController*>& OutPlayers) const;
	void MarkAlive(AController* Controller);

	TArray<TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>> UsedSpawns;

	/** Bodies spawned for lobby test players. Server only. Not replicated as a list. The pawns themselves replicate. */
	TMap<FString, TWeakObjectPtr<APawn>> TestPawns;
	TMap<FString, TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>> TestSpawns;
};
