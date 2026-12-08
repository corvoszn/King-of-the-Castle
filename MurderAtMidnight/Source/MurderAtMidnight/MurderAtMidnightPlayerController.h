// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/PlayerController.h"
#include "MurderAtMidnightPlayerController.generated.h"

class UInputMappingContext;
class UMurderAtMidnightLobbyWidget;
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

	/** Local input. Left click released while a floating object is held. HoldSeconds is how long the click lasted. */
	void RequestThrow(float HoldSeconds);

	/** Local input. Left click. Uses the object in the right hand, or punches. */
	void RequestUseHeld();

	/** Local input. Right mouse turns the floating object instead of the camera. Yaw and pitch are raw look deltas. */
	void RequestRotateHeld(float Yaw, float Pitch);

	/** Local input. Minus and equals change how far a floating object sits. */
	void RequestAdjustDistance(float Delta);

	const FString& GetLastInteractMessage() const { return LastInteractMessage; }

	/** Full volume inside this distance. Centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Voice")
	float VoiceFullVolumeDistance = 200.f;

	/** Silent past this distance. Centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Voice")
	float VoiceHearDistance = 1200.f;

	/** Result of this player's last request. Sent only to this controller. */
	UFUNCTION(Client, Reliable)
	void ClientInteractMessage(const FString& Message);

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

	virtual void OnPossess(APawn* InPawn) override;

	/** Widget Blueprint that draws the three slots. Empty uses the plain inventory widget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UMurderAtMidnightInventoryWidget> InventoryWidgetClass;

	void ShowInventoryWidget();

	/** Three slots. Created for the local player only. */
	UPROPERTY()
	TObjectPtr<class UMurderAtMidnightInventoryWidget> InventoryWidget;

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
	void ServerRequestThrow(float HoldSeconds, FVector ViewAim);

	UFUNCTION(Server, Reliable)
	void ServerRequestUseHeld(FVector ViewStart, FVector ViewAim);

	UFUNCTION(Server, Unreliable)
	void ServerRequestRotateHeld(float Yaw, float Pitch);

	UFUNCTION(Server, Reliable)
	void ServerRequestAdjustDistance(float Delta);

	UFUNCTION(Server, Reliable)
	void ServerRequestKill(FVector ViewStart, FVector ViewAim);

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

	bool TraceAlongView(const FVector& ViewStart, const FVector& ViewAim, FHitResult& OutHit, float MaxDistance = 400.0f);

	/** A thin trace down the crosshair. Piano keys use this so a neighbouring key does not win. */
	bool TracePianoKey(const FVector& ViewStart, const FVector& ViewAim, FHitResult& OutHit, float MaxDistance = 400.0f);

	bool IsDead() const;

	/** Not replicated. Filled by ClientInteractMessage. */
	FString LastInteractMessage;

	/** Local only. The last time a rotation request was sent. */
	double LastRotateSentAt = -1.0;

	FTimerHandle VoiceTimer;
	TMap<FString, float> LastVoiceVolumes;

	void UpdateProximityVoice();

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;
};
