// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/GameModeBase.h"
#include "MurderAtMidnightGameState.h"
#include "MurderAtMidnightGameMode.generated.h"

class APawn;
class AMurderAtMidnightPlayerController;
class AMurderAtMidnightPlayerSpawn;
class AMurderAtMidnightPlayerState;

/** How many of this row's conditions have to happen. */
UENUM(BlueprintType)
enum class EMurderAtMidnightAgendaPolicy : uint8
{
	Any UMETA(DisplayName = "Any"),
	All UMETA(DisplayName = "All"),
	InOrder UMETA(DisplayName = "In order")
};

/** One outcome that can satisfy an agenda row. */
UENUM(BlueprintType)
enum class EMurderAtMidnightAgendaConditionKind : uint8
{
	PlaceObject UMETA(DisplayName = "Place an object"),
	EnterPlace UMETA(DisplayName = "Enter a place"),
	UnlockWithItem UMETA(DisplayName = "Unlock with an item"),
	PlayPattern UMETA(DisplayName = "Play a pattern"),
	AcquireItem UMETA(DisplayName = "Acquire an item")
};

USTRUCT(BlueprintType)
struct FMurderAtMidnightAgendaCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda")
	EMurderAtMidnightAgendaConditionKind Kind = EMurderAtMidnightAgendaConditionKind::EnterPlace;

	/** Place an object, unlock with an item, or acquire an item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda", meta = (EditCondition = "Kind == EMurderAtMidnightAgendaConditionKind::PlaceObject || Kind == EMurderAtMidnightAgendaConditionKind::UnlockWithItem || Kind == EMurderAtMidnightAgendaConditionKind::AcquireItem", EditConditionHides))
	FName ItemId;

	/** Place an object, or enter a place. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda", meta = (EditCondition = "Kind == EMurderAtMidnightAgendaConditionKind::PlaceObject || Kind == EMurderAtMidnightAgendaConditionKind::EnterPlace", EditConditionHides))
	FName PlaceId;

	/** Play a pattern. Semitone jumps from the first note. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda", meta = (EditCondition = "Kind == EMurderAtMidnightAgendaConditionKind::PlayPattern", EditConditionHides))
	TArray<int32> SemitoneOffsets;
};

/** One sentence in the agenda table. The row name is the id. */
USTRUCT(BlueprintType)
struct FMurderAtMidnightAgendaRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda")
	FText AgendaText;

	/** Any: one condition is enough. All: every condition. In order: the next condition only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda")
	EMurderAtMidnightAgendaPolicy Policy = EMurderAtMidnightAgendaPolicy::Any;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda")
	TArray<FMurderAtMidnightAgendaCondition> Conditions;

	/** Shown only to this guest, after they have held this agenda long enough. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda")
	FText Hint;

	/** Seconds before the hint. 0 uses the match default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Agenda", meta = (ClampMin = "0.0"))
	float HintDelaySeconds = 0.0f;
};

/** One quest as this guest is playing it. Server memory only. */
struct FMurderAtMidnightQuestRuntime
{
	FString Title;
	FString Body;
	FString Reward;
	FString Hint;
	EMurderAtMidnightAgendaPolicy Policy = EMurderAtMidnightAgendaPolicy::Any;
	TArray<FMurderAtMidnightAgendaCondition> Conditions;
	TArray<uint8> ConditionMet;
	int32 NextCondition = 0;
	EMurderAtMidnightPhase AvailableAt = EMurderAtMidnightPhase::Arrival;
	double StartedAt = 0.0;
	float HintDelaySeconds = 45.0f;
	bool bAvailable = false;
	bool bHintSent = false;
	bool bComplete = false;
};

/** The evening dealt to one guest. The grand quest is the win. Clues are optional. */
struct FMurderAtMidnightAssignedAgenda
{
	FMurderAtMidnightQuestRuntime Grand;
	TArray<FMurderAtMidnightQuestRuntime> Clues;
	FName ScenarioName;
};

/**
 *  Server-only match authority for a first person game.
 *  This step advances the public phase and clock, keeps each player's agenda, and assigns roles.
 *  It also checks the evening result and the Final Hunt.
 *  Public facts are written onto the GameState. Private facts go to one PlayerController.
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

	/** Server only. Assigns an agenda if this player does not have one, then tells that controller. */
	void SendPrivateAgenda(AMurderAtMidnightPlayerController* Controller);

	/** Server only. Repeats this player's role. The client does not choose it. */
	void SendPrivateRole(AMurderAtMidnightPlayerController* Controller);

	/** Server only. The killer is close to a living player and has asked to kill them. */
	bool TryMurder(AMurderAtMidnightPlayerController* Attacker, AMurderAtMidnightPlayerController* Victim, FString& OutMessage);

	/** Server only. This player put ItemId down inside PlaceId. */
	UFUNCTION(BlueprintCallable, Category = "Agenda")
	void NotifyItemPlaced(AMurderAtMidnightPlayerController* Who, FName InItemId, FName InPlaceId);

	/** Server only. A dropped object with this item id is inside this place. Every current row that asks for that pair can finish. */
	UFUNCTION(BlueprintCallable, Category = "Agenda")
	void NotifyItemInPlace(FName InItemId, FName InPlaceId);

	/** Server only. This player unlocked something with InItemId. */
	UFUNCTION(BlueprintCallable, Category = "Agenda")
	void NotifyUnlockWithItem(AMurderAtMidnightPlayerController* Who, FName InItemId);

	/** Server only. This player entered InPlaceId. */
	UFUNCTION(BlueprintCallable, Category = "Agenda")
	void NotifyEnteredPlace(AMurderAtMidnightPlayerController* Who, FName InPlaceId);

	/** Server only. This player played these semitone jumps, measured from their first note. */
	UFUNCTION(BlueprintCallable, Category = "Agenda")
	void NotifyPlayedPattern(AMurderAtMidnightPlayerController* Who, const TArray<int32>& Offsets);

	/** Server only. Recent key pitches from one player. A pattern condition uses the latest jumps. */
	void NotifyPlayedNotes(AMurderAtMidnightPlayerController* Who, const TArray<int32>& Pitches);

	/** Server only. This player picked up InItemId. Only that player's quests can finish. */
	void NotifyItemAcquired(AMurderAtMidnightPlayerController* Who, FName InItemId);

	/** True when the chosen scenario turned this placement on. Empty ids are handled by the actor. */
	bool IsQuestPlacementActive(FName PlacementId) const;

	/** Server only. During a gathering, a living player asks to open a vote. */
	bool TryCallVote(AMurderAtMidnightPlayerController* Who, FString& OutMessage);

	/** Server only. A living player names a living player while a vote is open. */
	bool TryCastVote(AMurderAtMidnightPlayerController* Who, AMurderAtMidnightPlayerController* Accused, FString& OutMessage);

	/** Server only. Testing shortcut. From the lobby this starts the evening. Then Arrival, Dinner, Garden, and midnight. */
	void SkipToNextPhase();

	/** Server only. Pins one scenario asset name for the evening. An empty name clears the pin. */
	void SetTestAgenda(AMurderAtMidnightPlayerController* Who, const FString& RowName);

	/** Server only. The host asks to leave the lobby and begin Arrival. Characters are dealt here. */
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
	/** Real-time length of Arrival, in seconds. Exposed so Blueprint can tune it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1.0"))
	float ArrivalDurationSeconds = 120.0f;

	/** Real-time length of Dinner, in seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1.0"))
	float DinnerDurationSeconds = 120.0f;

	/** Real-time length of the Garden party, in seconds. Midnight is checked when this ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1.0"))
	float GardenDurationSeconds = 120.0f;

	/** Real-time length of the Final Hunt, in seconds. The target wins if this runs out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1.0"))
	float HuntDurationSeconds = 90.0f;

	/** Players allowed in one match, including the killer. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1", ClampMax = "8"))
	int32 MaxPlayers = 8;

	/** Seconds before an unfinished quest sends its hint. A quest can set its own. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match", meta = (ClampMin = "1.0"))
	float AgendaHintDelaySeconds = 45.0f;

	/** Scenario asset name. Empty picks one. While set, this player is a guest and the evening uses that scenario. */
	UPROPERTY(EditDefaultsOnly, Category = "Match", meta = (DisplayName = "Test Scenario"))
	FName TestAgendaRowId;

private:
	FTimerHandle PhaseTimer;
	FTimerHandle AgendaHintTimer;

	/** The agenda dealt to each guest. Server memory only. Not a replicated property. */
	TMap<TObjectPtr<AMurderAtMidnightPlayerController>, FMurderAtMidnightAssignedAgenda> AssignedAgendas;

	/** The killer. Server memory only. Not a replicated property. */
	TObjectPtr<AMurderAtMidnightPlayerController> Killer;

	/** The player the test agenda is pinned to. Server memory only. Empty uses the local player. */
	TObjectPtr<AMurderAtMidnightPlayerController> TestAgendaPlayer;

	/** The killer's targets. Server memory only. Not a replicated property. */
	TArray<TObjectPtr<AMurderAtMidnightPlayerController>> Targets;

	bool bRolesAssigned = false;
	bool bEveningStarted = false;
	int32 NextGuestNumber = 0;
	int32 SessionSeed = 0;
	FName SelectedPlacementId;
	FName LastScenarioName;

	/** Ballots for the open vote. Server memory only. Not a replicated property. */
	TMap<TObjectPtr<AMurderAtMidnightPlayerController>, TObjectPtr<AMurderAtMidnightPlayerController>> Ballots;

	/** The open vote is the midnight vote. A failed midnight vote is a killer win. */
	bool bMidnightVote = false;

	void AssignPublicName(APlayerController* Controller);
	void PublishLobby();
	void AssignSessionCharacters();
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
	void AssignAgendas();
	void RefreshQuestPlacements();
	void RevealQuestsForPhase();
	class UMurderAtMidnightScenarioProfile* FindScenario(FName ScenarioName) const;
	class UMurderAtMidnightScenarioProfile* ChooseScenario(FRandomStream& Stream) const;
	void FillQuest(FMurderAtMidnightQuestRuntime& Quest, const class UMurderAtMidnightQuestDefinition* Definition, const FText& Reward, EMurderAtMidnightPhase AvailableAt, bool bAvailable) const;
	FString ComposeAgendaText(const FMurderAtMidnightAssignedAgenda& Assigned) const;
	FString ComposeAgendaHint(const FMurderAtMidnightAssignedAgenda& Assigned) const;
	bool PhaseHasReached(EMurderAtMidnightPhase Current, EMurderAtMidnightPhase Needed) const;
	FName FindAgendaRowId(const FString& Typed) const;
	AMurderAtMidnightPlayerController* ResolveTestAgendaPlayer(const TArray<AMurderAtMidnightPlayerController*>& Players) const;
	bool MoveKillerOff(AMurderAtMidnightPlayerController* Guest);
	bool IsValidCondition(const FMurderAtMidnightAgendaCondition& Condition) const;
	bool IsLiveCondition(const FMurderAtMidnightQuestRuntime& Quest, int32 Index) const;
	bool MarkQuestCondition(FMurderAtMidnightQuestRuntime& Quest, int32 Index) const;
	void ApplyOutcome(AMurderAtMidnightPlayerController* Who, EMurderAtMidnightAgendaConditionKind Kind, FName InItemId, FName InPlaceId, const TArray<int32>* Offsets, const TArray<int32>* Pitches);
	void NotePlacement(AMurderAtMidnightPlayerController* Who, FName InItemId, FName InPlaceId);
	void CheckAgendaHints();
	void TryAssignRoles();
	int32 TargetCountForLobby(int32 PlayerCount) const;
	void GatherPlayers(TArray<AMurderAtMidnightPlayerController*>& OutPlayers) const;
	void MarkAlive(AController* Controller);

	void StartPhase(EMurderAtMidnightPhase NewPhase);
	void AdvancePhase();
	void OnHuntTimer();
	void StartHunt();
	void ConsiderLastPair(const AMurderAtMidnightPlayerController* AlreadyGone = nullptr);
	bool IsLivingTarget(const AMurderAtMidnightPlayerController* Controller) const;
	void CheckEveningResult();
	void CheckAgendaWin();
	void OpenVote(bool bAtMidnight);
	void ResolveVoteIfReady();
	void EndMatch(EMurderAtMidnightMatchResult Result, const FString& Announcement);
	void TellPlayers(const FString& Message);
	bool IsAlive(const AMurderAtMidnightPlayerController* Controller) const;
	int32 CountLiving() const;
	bool AllAgendasComplete() const;
	bool HasLivingTarget() const;
	bool IsGathering(EMurderAtMidnightPhase Phase) const;
	float GetPhaseDuration(EMurderAtMidnightPhase Phase) const;

	TArray<TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>> UsedSpawns;

	/** Bodies spawned for lobby test players. Server only. Not replicated as a list. The pawns themselves replicate. */
	TMap<FString, TWeakObjectPtr<APawn>> TestPawns;
	TMap<FString, TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>> TestSpawns;
};
