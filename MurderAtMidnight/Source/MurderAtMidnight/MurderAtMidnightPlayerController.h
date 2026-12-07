// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/PlayerController.h"
#include "MurderAtMidnightPlayerController.generated.h"

class UInputMappingContext;
class UMurderAtMidnightLobbyWidget;
class UMurderAtMidnightPhaseWidget;
class UUserWidget;

/**
 *  First person Player Controller.
 *  Manages the input mapping context and the camera manager.
 *  Private match messages will be sent to this controller only.
 */
UCLASS(abstract, config="Game")
class MURDERATMIDNIGHT_API AMurderAtMidnightPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	/** Constructor */
	AMurderAtMidnightPlayerController();

	/** Host an EOS lobby. HostMatch local keeps the address listen server. */
	UFUNCTION(Exec)
	void HostMatch(const FString& Mode = TEXT(""));

	/** Join the EOS lobby. JoinMatch 127.0.0.1 still connects by address. */
	UFUNCTION(Exec)
	void JoinMatch(const FString& Address = TEXT(""));

	void HostFromMenu();
	void OpenJoinFromMenu();
	void JoinFromMenu(const FString& Entry);
	void CloseJoinFromMenu();
	void OpenOptionsFromMenu();
	void CloseOptionsFromMenu();
	void LeaveFromMenu();
	void SimulateJoinFromMenu();
	void SimulateLeaveFromMenu();
	void StartFromMenu();
	void QuitFromMenu();

	/** The server's answer to a host, join, or leave. */
	UFUNCTION(Client, Reliable)
	void ClientLobbyResult(bool bInLobby, const FString& Message);

	/** Mouse and a frozen pawn while a lobby screen is up. */
	void EnterMenuView();

	/** The match widget, and the pawn can move again. */
	void EnterMatchView();

	/** Line on this machine only. Used for host and join status. */
	void ShowLocalStatus(const FString& Line);

	virtual void ReceivedPlayer() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Local input. E. Interact, pick up, or toggle the held object's mode. */
	void RequestUse();

	/** Local input. Keys 1, 2, and 3. Index is 0, 1, or 2. */
	void RequestSelectSlot(int32 Index);

	/** Local input. Mouse wheel. Positive moves toward slot 3. */
	void RequestCycleSlot(int32 Direction);

	/** Local input. G released. A short press drops. A long press throws. */
	void RequestReleaseHeld(bool bThrow);

	/** Local input. Left click. Uses the object in the right hand, or punches. */
	void RequestUseHeld();

	/** Local input. Q. Shows or hides the quest trophy. */
	void RequestToggleQuest();

	/** Local input. Middle mouse turns the floating object instead of the camera. */
	void RequestRotateHeld(float Yaw, float Pitch);

	/** Local input. Minus and equals change how far a floating object sits. */
	void RequestAdjustDistance(float Delta);

	/** Local input. Asks the server to call a vote. */
	void RequestVote();

	/** Local input. Asks the server to skip to the next evening stage. Testing only. */
	void RequestSkipPhase();

	/** Pins one agenda row by its table name. TestAgenda with no name clears the pin. */
	UFUNCTION(Exec)
	void TestAgenda(const FString& RowName = TEXT(""));

	/** Local input. Asks the server to name the living player being looked at. */
	void RequestCastVote();

	const FString& GetVoteChoice() const { return VoteChoice; }

	const FString& GetLastInteractMessage() const { return LastInteractMessage; }

	/** Full volume inside this distance. Centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Voice")
	float VoiceFullVolumeDistance = 200.f;

	/** Silent past this distance. Centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Voice")
	float VoiceHearDistance = 1200.f;

	bool HasAgenda() const { return !PrivateAgenda.IsEmpty(); }
	bool IsAgendaComplete() const { return bAgendaComplete; }
	const FString& GetPrivateAgenda() const { return PrivateAgenda; }
	const FString& GetPrivateAgendaHint() const { return PrivateAgendaHint; }
	bool HasRole() const { return bRoleReceived; }
	bool IsKiller() const { return bIsKiller; }
	const FString& GetTargetNames() const { return TargetNames; }

	/** This player's agenda, whether it is done, and the current hint. Sent only to this controller. */
	UFUNCTION(Client, Reliable)
	void ClientReceiveAgendaState(const FString& AgendaText, bool bInComplete, const FString& Hint);

	/** This player's role. Sent only to this controller. Target names are included for the killer. */
	UFUNCTION(Client, Reliable)
	void ClientReceiveRole(bool bInIsKiller, const FString& InTargetNames);

	/** Result of this player's last request. Sent only to this controller. */
	UFUNCTION(Client, Reliable)
	void ClientInteractMessage(const FString& Message);

	/** This player's own vote line. Sent only to this controller. */
	UFUNCTION(Client, Reliable)
	void ClientReceiveVoteChoice(const FString& Line);

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	void ShowPhaseWidget();
	virtual void OnPossess(APawn* InPawn) override;

	/** Widget Blueprint that draws the match text. Empty uses the plain phase widget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMurderAtMidnightPhaseWidget> PhaseWidgetClass;

	/** Widget Blueprint that draws the three slots and the quest box. Empty uses the plain inventory widget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UMurderAtMidnightInventoryWidget> InventoryWidgetClass;

	void ShowInventoryWidget();

	/** Three slots and the quest box. Created for the local player only. */
	UPROPERTY()
	TObjectPtr<class UMurderAtMidnightInventoryWidget> InventoryWidget;

	/** Phase and countdown. Created for the local player only. */
	UPROPERTY()
	TObjectPtr<UMurderAtMidnightPhaseWidget> PhaseWidget;

	/** Widget Blueprint for the load screen and the menu. Empty uses the plain lobby widget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMurderAtMidnightLobbyWidget> LobbyWidgetClass;

	/** Load screen, menu, character, and lobby. Created for the local player only. */
	UPROPERTY()
	TObjectPtr<UMurderAtMidnightLobbyWidget> LobbyWidget;

	void ShowLobbyWidget();

	bool bMenuView = false;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	UFUNCTION(Server, Reliable)
	void ServerRequestInteract(FVector ViewStart, FVector ViewAim);

	UFUNCTION(Server, Reliable)
	void ServerRequestUse(FVector ViewStart, FVector ViewAim);

	UFUNCTION(Server, Reliable)
	void ServerRequestSelectSlot(int32 Index);

	UFUNCTION(Server, Reliable)
	void ServerRequestCycleSlot(int32 Direction);

	UFUNCTION(Server, Reliable)
	void ServerRequestReleaseHeld(bool bThrow, FVector ViewAim);

	UFUNCTION(Server, Reliable)
	void ServerRequestUseHeld(FVector ViewStart, FVector ViewAim);

	UFUNCTION(Server, Reliable)
	void ServerRequestToggleQuest();

	UFUNCTION(Server, Reliable)
	void ServerRequestRotateHeld(FRotator Delta);

	UFUNCTION(Server, Reliable)
	void ServerRequestAdjustDistance(float Delta);

	UFUNCTION(Server, Reliable)
	void ServerRequestKill(FVector ViewStart, FVector ViewAim);

	UFUNCTION(Server, Reliable)
	void ServerRequestVote();

	UFUNCTION(Server, Reliable)
	void ServerRequestSkipPhase();

	UFUNCTION(Server, Reliable)
	void ServerRequestTestAgenda(const FString& RowName);

	UFUNCTION(Server, Reliable)
	void ServerRequestStartEvening();

	UFUNCTION(Server, Reliable)
	void ServerHostLobby(const FString& MemberId);

	UFUNCTION(Server, Reliable)
	void ServerJoinLobby(const FString& MemberId, const FString& Code);

	UFUNCTION(Server, Reliable)
	void ServerLeaveLobby(const FString& MemberId);

	UFUNCTION(Server, Reliable)
	void ServerSimulateJoin();

	UFUNCTION(Server, Reliable)
	void ServerSimulateLeave();

	UFUNCTION(Server, Reliable)
	void ServerRequestCastVote(FVector ViewStart, FVector ViewAim);

	/** Asks the server to repeat this player's own agenda. The client does not choose the text. */
	UFUNCTION(Server, Reliable)
	void ServerRequestPrivateAgenda();

	bool TraceAlongView(const FVector& ViewStart, const FVector& ViewAim, FHitResult& OutHit, float MaxDistance = 400.0f);

	/** A thin trace down the crosshair. Piano keys use this so a neighbouring key does not win. */
	bool TracePianoKey(const FVector& ViewStart, const FVector& ViewAim, FHitResult& OutHit, float MaxDistance = 400.0f);

	bool IsDead() const;

	/** Not replicated. Filled by ClientInteractMessage. */
	FString LastInteractMessage;

	/** Not replicated. Filled by ClientReceiveAgendaState. */
	FString PrivateAgenda;

	/** Not replicated. Filled by ClientReceiveAgendaState. */
	bool bAgendaComplete = false;

	/** Not replicated. The current step hint, once the server decides it is due. */
	FString PrivateAgendaHint;

	/** Not replicated. Filled by ClientReceiveRole. */
	bool bRoleReceived = false;

	/** Not replicated. Filled by ClientReceiveRole. */
	bool bIsKiller = false;

	/** Not replicated. Killer target names. Filled by ClientReceiveRole. */
	FString TargetNames;

	/** Not replicated. Filled by ClientReceiveVoteChoice. */
	FString VoteChoice;

	/** Local only. The last time a rotation request was sent. */
	double LastRotateSentAt = -1.0;

	FTimerHandle VoiceTimer;
	TMap<FString, float> LastVoiceVolumes;

	void UpdateProximityVoice();

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;
};
