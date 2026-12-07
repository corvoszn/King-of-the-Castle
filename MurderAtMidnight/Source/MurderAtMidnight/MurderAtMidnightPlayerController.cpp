// Copyright Epic Games, Inc. All Rights Reserved.


#include "MurderAtMidnightPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "MurderAtMidnightCameraManager.h"
#include "MurderAtMidnightPhaseWidget.h"
#include "MurderAtMidnightInventoryWidget.h"
#include "MurderAtMidnightLobbyWidget.h"
#include "MurderAtMidnightGameInstance.h"
#include "Blueprint/UserWidget.h"
#include "MurderAtMidnight.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "MurderAtMidnightInventoryComponent.h"
#include "MurderAtMidnightPiano.h"
#include "MurderAtMidnightProp.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightPlayerState.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "MurderAtMidnightOnlineSubsystem.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EOSShared.h"
#include "IOnlineSubsystemEOS.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSubsystemEOSTypesPublic.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "VoiceChat.h"
#include "TimerManager.h"

namespace
{
	UMurderAtMidnightInteractableComponent* FindHeld(UWorld* World, AMurderAtMidnightCharacter* Who)
	{
		if (!World || !Who)
		{
			return nullptr;
		}

		for (TActorIterator<AMurderAtMidnightProp> It(World); It; ++It)
		{
			if (UMurderAtMidnightInteractableComponent* Interactable = It->GetInteractable())
			{
				if (Interactable->GetCarrier() == Who && Interactable->GetCarrySlot() == EMurderAtMidnightCarrySlot::Telekinetic)
				{
					return Interactable;
				}
			}
		}

		for (TActorIterator<AMurderAtMidnightCharacter> It(World); It; ++It)
		{
			if (UMurderAtMidnightInteractableComponent* Interactable = It->GetBodyHold())
			{
				if (Interactable->GetCarrier() == Who && Interactable->GetCarrySlot() == EMurderAtMidnightCarrySlot::Telekinetic)
				{
					return Interactable;
				}
			}
		}

		return nullptr;
	}

	UMurderAtMidnightInteractableComponent* FindCarriedWeapon(AMurderAtMidnightCharacter* Who)
	{
		UMurderAtMidnightInventoryComponent* Inventory = Who ? Who->GetInventory() : nullptr;
		if (!Inventory)
		{
			return nullptr;
		}

		UMurderAtMidnightInteractableComponent* Held = Inventory->GetHeld();
		if (Held && Held->IsWeapon() && Held->IsInHand() && !Inventory->IsHeldTelekinetic() && Held->GetCarrier() == Who && !Held->IsHoldPending())
		{
			return Held;
		}

		return nullptr;
	}

	FString MemberIdOf(const AMurderAtMidnightPlayerController* Controller)
	{
		const UMurderAtMidnightGameInstance* Instance = Controller
			? Cast<UMurderAtMidnightGameInstance>(Controller->GetGameInstance())
			: nullptr;
		return Instance ? Instance->GetLocalMemberId() : FString();
	}
}

AMurderAtMidnightPlayerController::AMurderAtMidnightPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AMurderAtMidnightCameraManager::StaticClass();
}

void AMurderAtMidnightPlayerController::HostMatch(const FString& Mode)
{
	if (!IsLocalController())
	{
		return;
	}

	if (Mode.Equals(TEXT("local"), ESearchCase::IgnoreCase))
	{
		if (UGameInstance* Instance = GetGameInstance())
		{
			if (UMurderAtMidnightOnlineSubsystem* Online = Instance->GetSubsystem<UMurderAtMidnightOnlineSubsystem>())
			{
				Online->HostLocal();
				return;
			}
		}

		ClientTravel(TEXT("/Game/FirstPerson/Lvl_FirstPerson?listen?bUseIPSockets"), TRAVEL_Absolute);
		return;
	}

	if (UGameInstance* Instance = GetGameInstance())
	{
		if (UMurderAtMidnightOnlineSubsystem* Online = Instance->GetSubsystem<UMurderAtMidnightOnlineSubsystem>())
		{
			Online->Host();
		}
	}
}

void AMurderAtMidnightPlayerController::JoinMatch(const FString& Address)
{
	if (!IsLocalController())
	{
		return;
	}

	if (!Address.IsEmpty())
	{
		ClientTravel(Address, TRAVEL_Absolute);
		return;
	}

	if (UGameInstance* Instance = GetGameInstance())
	{
		if (UMurderAtMidnightOnlineSubsystem* Online = Instance->GetSubsystem<UMurderAtMidnightOnlineSubsystem>())
		{
			Online->Join();
		}
	}
}

void AMurderAtMidnightPlayerController::ShowLocalStatus(const FString& Line)
{
	LastInteractMessage = Line;
}

void AMurderAtMidnightPlayerController::HostFromMenu()
{
	if (IsLocalController())
	{
		ServerHostLobby(MemberIdOf(this));
	}
}

void AMurderAtMidnightPlayerController::OpenJoinFromMenu()
{
	if (UMurderAtMidnightGameInstance* Instance = Cast<UMurderAtMidnightGameInstance>(GetGameInstance()))
	{
		Instance->SetFrontState(EMurderAtMidnightFrontState::Joining);
	}
	if (LobbyWidget)
	{
		LobbyWidget->RefreshNow();
	}
}

void AMurderAtMidnightPlayerController::JoinFromMenu(const FString& Entry)
{
	if (!IsLocalController())
	{
		return;
	}

	const FString Trimmed = Entry.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		ClientLobbyResult(false, TEXT("Enter an invite code."));
		return;
	}

	ServerJoinLobby(MemberIdOf(this), Trimmed);
}

void AMurderAtMidnightPlayerController::CloseJoinFromMenu()
{
	if (UMurderAtMidnightGameInstance* Instance = Cast<UMurderAtMidnightGameInstance>(GetGameInstance()))
	{
		Instance->SetFrontState(EMurderAtMidnightFrontState::MainMenu);
	}
	if (LobbyWidget)
	{
		LobbyWidget->RefreshNow();
	}
}

void AMurderAtMidnightPlayerController::OpenOptionsFromMenu()
{
	if (UMurderAtMidnightGameInstance* Instance = Cast<UMurderAtMidnightGameInstance>(GetGameInstance()))
	{
		Instance->SetFrontState(EMurderAtMidnightFrontState::Options);
	}
	if (LobbyWidget)
	{
		LobbyWidget->RefreshNow();
	}
}

void AMurderAtMidnightPlayerController::CloseOptionsFromMenu()
{
	CloseJoinFromMenu();
}

void AMurderAtMidnightPlayerController::LeaveFromMenu()
{
	if (IsLocalController())
	{
		ServerLeaveLobby(MemberIdOf(this));
	}
}

void AMurderAtMidnightPlayerController::SimulateJoinFromMenu()
{
	if (IsLocalController())
	{
		ServerSimulateJoin();
	}
}

void AMurderAtMidnightPlayerController::SimulateLeaveFromMenu()
{
	if (IsLocalController())
	{
		ServerSimulateLeave();
	}
}

void AMurderAtMidnightPlayerController::StartFromMenu()
{
	if (IsLocalController())
	{
		ServerRequestStartEvening();
	}
}

void AMurderAtMidnightPlayerController::QuitFromMenu()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AMurderAtMidnightPlayerController::ClientLobbyResult_Implementation(bool bInLobby, const FString& Message)
{
	LastInteractMessage = Message;
	if (UMurderAtMidnightGameInstance* Instance = Cast<UMurderAtMidnightGameInstance>(GetGameInstance()))
	{
		Instance->SetLobbyStatus(Message);
		Instance->SetAwaitingLobby(bInLobby);
		Instance->SetFrontState(bInLobby ? EMurderAtMidnightFrontState::InLobby : EMurderAtMidnightFrontState::MainMenu);
	}
	if (LobbyWidget)
	{
		LobbyWidget->RefreshNow();
	}
}

void AMurderAtMidnightPlayerController::EnterMenuView()
{
	if (!IsLocalController() || bMenuView)
	{
		return;
	}

	bMenuView = true;
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void AMurderAtMidnightPlayerController::EnterMatchView()
{
	if (!IsLocalController())
	{
		return;
	}

	ShowPhaseWidget();
	ShowInventoryWidget();
	if (!bMenuView)
	{
		return;
	}

	bMenuView = false;
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}

void AMurderAtMidnightPlayerController::ShowLobbyWidget()
{
	if (!IsLocalPlayerController() || LobbyWidget)
	{
		return;
	}

	const TSubclassOf<UMurderAtMidnightLobbyWidget> WidgetClass = LobbyWidgetClass
		? LobbyWidgetClass
		: TSubclassOf<UMurderAtMidnightLobbyWidget>(UMurderAtMidnightLobbyWidget::StaticClass());
	LobbyWidget = CreateWidget<UMurderAtMidnightLobbyWidget>(this, WidgetClass);
	if (LobbyWidget)
	{
		LobbyWidget->AddToViewport(1100);
	}
}

void AMurderAtMidnightPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();

	if (!IsLocalController())
	{
		return;
	}

	ShowLobbyWidget();
	if (UMurderAtMidnightGameInstance* Instance = Cast<UMurderAtMidnightGameInstance>(GetGameInstance()))
	{
		Instance->NotifyLocalPlayerReady(GetWorld());
	}

	if (LobbyWidget)
	{
		LobbyWidget->RefreshNow();
	}

	ServerRequestPrivateAgenda();
	GetWorldTimerManager().SetTimer(VoiceTimer, this, &AMurderAtMidnightPlayerController::UpdateProximityVoice, 0.1f, true);
}

void AMurderAtMidnightPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VoiceTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void AMurderAtMidnightPlayerController::UpdateProximityVoice()
{
	if (!IsLocalController())
	{
		return;
	}

	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld(), TEXT("EOS"));
	IOnlineIdentityPtr Identity = Subsystem ? Subsystem->GetIdentityInterface() : nullptr;
	IOnlineSubsystemEOS* Eos = static_cast<IOnlineSubsystemEOS*>(Subsystem);
	if (!Eos || !Identity.IsValid() || Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn)
	{
		return;
	}

	const FUniqueNetIdPtr LocalId = Identity->GetUniquePlayerId(0);
	if (!LocalId.IsValid() || LocalId->GetType() != FName(TEXT("EOS")))
	{
		return;
	}

	IVoiceChatUser* Voice = Eos->GetVoiceChatUserInterface(*LocalId);
	if (!Voice)
	{
		return;
	}

	const IUniqueNetIdEOS* LocalEosId = static_cast<const IUniqueNetIdEOS*>(LocalId.Get());
	const FString MyVoiceName = LexToString(LocalEosId->GetProductUserId());

	const AMurderAtMidnightPlayerState* MyState = GetPlayerState<AMurderAtMidnightPlayerState>();
	const bool bSilent = MyState && (MyState->LifeState == EMurderAtMidnightLifeState::Dead
		|| MyState->LifeState == EMurderAtMidnightLifeState::Rat);
	Voice->SetAudioInputDeviceMuted(bSilent);

	const APawn* MyPawn = GetPawn();
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	TMap<FString, FVector> Locations;
	if (GameState)
	{
		for (const APlayerState* OtherState : GameState->PlayerArray)
		{
			if (!OtherState || !OtherState->GetUniqueId().IsValid())
			{
				continue;
			}

			const FUniqueNetIdRepl& OtherId = OtherState->GetUniqueId();
			if (OtherId.GetUniqueNetId()->GetType() != FName(TEXT("EOS")))
			{
				continue;
			}

			const APawn* OtherPawn = OtherState->GetPawn();
			if (!OtherPawn)
			{
				continue;
			}

			const IUniqueNetIdEOS* OtherEosId = static_cast<const IUniqueNetIdEOS*>(OtherId.GetUniqueNetId().Get());
			Locations.Add(LexToString(OtherEosId->GetProductUserId()), OtherPawn->GetActorLocation());
		}
	}

	const float NearDistance = FMath::Min(VoiceFullVolumeDistance, VoiceHearDistance);
	const float FarDistance = FMath::Max(VoiceFullVolumeDistance, VoiceHearDistance);
	for (const FString& Channel : Voice->GetChannels())
	{
		for (const FString& Speaker : Voice->GetPlayersInChannel(Channel))
		{
			if (Speaker == MyVoiceName)
			{
				continue;
			}

			float Volume = 0.f;
			if (MyPawn)
			{
				if (const FVector* SpeakerLocation = Locations.Find(Speaker))
				{
					const float Distance = FVector::Dist(MyPawn->GetActorLocation(), *SpeakerLocation);
					Volume = FMath::GetMappedRangeValueClamped(
						FVector2D(NearDistance, FarDistance), FVector2D(1.f, 0.f), Distance);
				}
			}

			const float* Previous = LastVoiceVolumes.Find(Speaker);
			if (!Previous || !FMath::IsNearlyEqual(*Previous, Volume, 0.05f))
			{
				Voice->SetPlayerVolume(Speaker, Volume);
				LastVoiceVolumes.Add(Speaker, Volume);
			}
		}
	}
}

void AMurderAtMidnightPlayerController::ShowInventoryWidget()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	if (!InventoryWidget)
	{
		const TSubclassOf<UMurderAtMidnightInventoryWidget> WidgetClass = InventoryWidgetClass
			? InventoryWidgetClass
			: TSubclassOf<UMurderAtMidnightInventoryWidget>(UMurderAtMidnightInventoryWidget::StaticClass());
		InventoryWidget = CreateWidget<UMurderAtMidnightInventoryWidget>(this, WidgetClass);
		if (InventoryWidget)
		{
			InventoryWidget->AddToViewport(900);
		}
	}

	if (InventoryWidget)
	{
		if (AMurderAtMidnightCharacter* Body = Cast<AMurderAtMidnightCharacter>(GetPawn()))
		{
			InventoryWidget->RefreshFrom(Body->GetInventory());
		}
	}
}

void AMurderAtMidnightPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (IsLocalController() && InventoryWidget)
	{
		if (AMurderAtMidnightCharacter* Body = Cast<AMurderAtMidnightCharacter>(InPawn))
		{
			InventoryWidget->RefreshFrom(Body->GetInventory());
		}
	}
}

void AMurderAtMidnightPlayerController::ShowPhaseWidget()
{
	if (!IsLocalPlayerController() || PhaseWidget)
	{
		return;
	}

	const TSubclassOf<UMurderAtMidnightPhaseWidget> WidgetClass = PhaseWidgetClass
		? PhaseWidgetClass
		: TSubclassOf<UMurderAtMidnightPhaseWidget>(UMurderAtMidnightPhaseWidget::StaticClass());
	PhaseWidget = CreateWidget<UMurderAtMidnightPhaseWidget>(this, WidgetClass);
	if (PhaseWidget)
	{
		PhaseWidget->AddToViewport(1000);
	}
}

void AMurderAtMidnightPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		ShowLobbyWidget();
	}

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogMurderAtMidnight, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AMurderAtMidnightPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}

}

void AMurderAtMidnightPlayerController::RequestUse()
{
	if (!IsLocalController())
	{
		return;
	}

	FVector ViewStart = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetPlayerViewPoint(ViewStart, ViewRotation);
	ServerRequestUse(ViewStart, ViewRotation.Vector());
}

void AMurderAtMidnightPlayerController::RequestSelectSlot(int32 Index)
{
	if (IsLocalController())
	{
		ServerRequestSelectSlot(Index);
	}
}

void AMurderAtMidnightPlayerController::RequestCycleSlot(int32 Direction)
{
	if (IsLocalController())
	{
		ServerRequestCycleSlot(Direction);
	}
}

void AMurderAtMidnightPlayerController::RequestReleaseHeld(bool bThrow)
{
	if (!IsLocalController())
	{
		return;
	}

	FRotator ViewRotation = FRotator::ZeroRotator;
	FVector ViewStart = FVector::ZeroVector;
	GetPlayerViewPoint(ViewStart, ViewRotation);
	ServerRequestReleaseHeld(bThrow, ViewRotation.Vector());
}

void AMurderAtMidnightPlayerController::RequestUseHeld()
{
	if (!IsLocalController())
	{
		return;
	}

	FVector ViewStart = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetPlayerViewPoint(ViewStart, ViewRotation);
	ServerRequestUseHeld(ViewStart, ViewRotation.Vector());
}

void AMurderAtMidnightPlayerController::RequestToggleQuest()
{
	if (IsLocalController())
	{
		ServerRequestToggleQuest();
	}
}

void AMurderAtMidnightPlayerController::RequestRotateHeld(float Yaw, float Pitch)
{
	if (!IsLocalController() || (FMath::IsNearlyZero(Yaw) && FMath::IsNearlyZero(Pitch)))
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	if (LastRotateSentAt >= 0.0 && Now - LastRotateSentAt < 0.05)
	{
		return;
	}

	LastRotateSentAt = Now;
	ServerRequestRotateHeld(FRotator(Pitch * 4.0f, Yaw * 4.0f, 0.0f));
}

void AMurderAtMidnightPlayerController::RequestAdjustDistance(float Delta)
{
	if (IsLocalController())
	{
		ServerRequestAdjustDistance(Delta);
	}
}

void AMurderAtMidnightPlayerController::RequestVote()
{
	if (!IsLocalController())
	{
		return;
	}

	ServerRequestVote();
}

void AMurderAtMidnightPlayerController::RequestSkipPhase()
{
	if (!IsLocalController())
	{
		return;
	}

	ServerRequestSkipPhase();
}

void AMurderAtMidnightPlayerController::TestAgenda(const FString& RowName)
{
	if (!IsLocalController())
	{
		return;
	}

	ServerRequestTestAgenda(RowName);
}

void AMurderAtMidnightPlayerController::RequestCastVote()
{
	if (!IsLocalController())
	{
		return;
	}

	FVector ViewStart = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetPlayerViewPoint(ViewStart, ViewRotation);
	ServerRequestCastVote(ViewStart, ViewRotation.Vector());
}

bool AMurderAtMidnightPlayerController::IsDead() const
{
	const AMurderAtMidnightPlayerState* State = GetPlayerState<AMurderAtMidnightPlayerState>();
	return State && State->LifeState == EMurderAtMidnightLifeState::Dead;
}

bool AMurderAtMidnightPlayerController::TraceAlongView(const FVector& ViewStart, const FVector& ViewAim, FHitResult& OutHit, float MaxDistance)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UWorld* World = GetWorld();
	if (!Self || !World)
	{
		return false;
	}

	const FVector Eyes = Self->GetPawnViewLocation();
	const FVector Aim = ViewAim.GetSafeNormal();
	FVector Start = Eyes;
	if (!Aim.IsNearlyZero() && FVector::DistSquared(ViewStart, Eyes) <= FMath::Square(200.0f))
	{
		Start = ViewStart;
	}

	const FVector TraceAim = Aim.IsNearlyZero() ? GetControlRotation().Vector() : Aim;
	const FVector End = Start + TraceAim * MaxDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(Interact), false, Self);
	TArray<AActor*> Attached;
	Self->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);
	if (const UMurderAtMidnightInventoryComponent* Inventory = Self->GetInventory())
	{
		if (UMurderAtMidnightInteractableComponent* Held = Inventory->GetHeld())
		{
			if (Held->GetOwner())
			{
				Params.AddIgnoredActor(Held->GetOwner());
			}
		}
		for (int32 Index = 0; Index < UMurderAtMidnightInventoryComponent::SlotCount; ++Index)
		{
			if (UMurderAtMidnightInteractableComponent* Slot = Inventory->GetSlot(Index))
			{
				if (Slot->GetOwner())
				{
					Params.AddIgnoredActor(Slot->GetOwner());
				}
			}
		}
		if (UMurderAtMidnightInteractableComponent* Trophy = Inventory->GetQuestTrophy())
		{
			if (Trophy->GetOwner())
			{
				Params.AddIgnoredActor(Trophy->GetOwner());
			}
		}
	}

	const FCollisionShape SweepShape = FCollisionShape::MakeSphere(16.0f);
	return World->SweepSingleByChannel(OutHit, Start, End, FQuat::Identity, ECC_Visibility, SweepShape, Params);
}

bool AMurderAtMidnightPlayerController::TracePianoKey(const FVector& ViewStart, const FVector& ViewAim, FHitResult& OutHit, float MaxDistance)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UWorld* World = GetWorld();
	if (!Self || !World)
	{
		return false;
	}

	const FVector Eyes = Self->GetPawnViewLocation();
	const FVector Aim = ViewAim.GetSafeNormal();
	FVector Start = Eyes;
	if (!Aim.IsNearlyZero() && FVector::DistSquared(ViewStart, Eyes) <= FMath::Square(200.0f))
	{
		Start = ViewStart;
	}

	const FVector TraceAim = Aim.IsNearlyZero() ? GetControlRotation().Vector() : Aim;
	const FVector End = Start + TraceAim * MaxDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PianoKey), false, Self);
	Params.bTraceComplex = true;
	Params.bReturnFaceIndex = false;
	TArray<AActor*> Attached;
	Self->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	return World->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, Params);
}

void AMurderAtMidnightPlayerController::ServerRequestInteract_Implementation(FVector ViewStart, FVector ViewAim)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	if (!Self || IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	FHitResult Hit;
	if (!TraceAlongView(ViewStart, ViewAim, Hit) || !Hit.GetActor())
	{
		ClientInteractMessage(TEXT("Nothing there."));
		return;
	}

	FString Message;
	if (AMurderAtMidnightPiano* Piano = AMurderAtMidnightPiano::FindFromActor(Hit.GetActor()))
	{
		if (Piano->ServerPressKey(Self, Hit.GetComponent(), Message))
		{
			UE_LOG(LogMurderAtMidnight, Log, TEXT("%s tried to use something: %s"), *GetName(), *Message);
			ClientInteractMessage(Message);
			return;
		}
	}

	if (Cast<AMurderAtMidnightCharacter>(Hit.GetActor()))
	{
		Message = TEXT("Nothing there.");
	}
	else if (UMurderAtMidnightInteractableComponent* Interactable = Hit.GetActor()->FindComponentByClass<UMurderAtMidnightInteractableComponent>())
	{
		Interactable->ServerInteract(Self, Message);
	}
	else
	{
		Message = TEXT("Nothing there.");
	}

	UE_LOG(LogMurderAtMidnight, Log, TEXT("%s tried to use something: %s"), *GetName(), *Message);
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestUse_Implementation(FVector ViewStart, FVector ViewAim)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	if (!Self || IsDead() || !Self->GetInventory())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	UMurderAtMidnightInventoryComponent* Inventory = Self->GetInventory();
	UMurderAtMidnightInteractableComponent* Held = Inventory->GetHeld();
	FHitResult PianoHit;
	if (TracePianoKey(ViewStart, ViewAim, PianoHit))
	{
		if (AMurderAtMidnightPiano* Piano = AMurderAtMidnightPiano::FindFromActor(PianoHit.GetActor()))
		{
			FString Message;
			if (Held && !Held->IsQuestTrophy())
			{
				FRotator ViewRotation = FRotator::ZeroRotator;
				FVector ViewLocation = FVector::ZeroVector;
				GetPlayerViewPoint(ViewLocation, ViewRotation);
				Inventory->DropHeld(Self, Self->GetActorLocation() + ViewRotation.Vector().GetSafeNormal2D() * 120.0f, Message);
			}
			if (!Piano->ServerPressKey(Self, PianoHit.GetComponent(), Message))
			{
				Message = TEXT("That key did not register.");
			}
			ClientInteractMessage(Message);
			return;
		}
	}

	FHitResult Hit;
	const bool bHit = TraceAlongView(ViewStart, ViewAim, Hit) && Hit.GetActor() && Hit.GetActor() != Self;
	if (bHit)
	{
		if (AMurderAtMidnightCharacter* Other = Cast<AMurderAtMidnightCharacter>(Hit.GetActor()))
		{
			if (Other->IsRagdoll())
			{
				if (UMurderAtMidnightInteractableComponent* BodyHold = Other->GetBodyHold())
				{
					FString Message;
					BodyHold->ServerInteract(Self, Message);
					ClientInteractMessage(Message);
					return;
				}
			}
		}
		else if (UMurderAtMidnightInteractableComponent* Interactable = Hit.GetActor()->FindComponentByClass<UMurderAtMidnightInteractableComponent>())
		{
			FString Message;
			if (Interactable->CanBeCarried())
			{
				Interactable->ServerInteract(Self, Message);
				ClientInteractMessage(Message);
				return;
			}

			const FName Needed = Interactable->GetRequiredItemId();
			const bool bHasKey = Inventory->HasItem(Needed);
			if (bHasKey && Held && !Held->IsQuestTrophy() && Held->GetItemId() != Needed)
			{
				FString DropMessage;
				Inventory->DropHeld(Self, Self->GetActorLocation() + ViewAim.GetSafeNormal2D() * 120.0f, DropMessage);
			}
			Interactable->ServerInteract(Self, Message);
			ClientInteractMessage(Message);
			return;
		}
	}

	FString Message;
	if (!Inventory->UnstoreHeld(Self, Message))
	{
		const bool bQuest = Inventory->IsShowingQuest() || (Held && Held->IsQuestTrophy());
		if (!bQuest)
		{
			Message = TEXT("Nothing there.");
		}
	}
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestSelectSlot_Implementation(int32 Index)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	if (!Self || IsDead() || !Self->GetInventory())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	FString Message;
	Self->GetInventory()->SelectSlot(Self, Index, Message);
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestCycleSlot_Implementation(int32 Direction)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UMurderAtMidnightInventoryComponent* Inventory = Self ? Self->GetInventory() : nullptr;
	if (!Self || !Inventory || IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	const int32 Count = UMurderAtMidnightInventoryComponent::SlotCount;
	int32 Next = Inventory->GetSelectedSlot();
	if (Next < 0)
	{
		Next = Direction < 0 ? Count - 1 : 0;
	}
	else
	{
		Next = (Next + (Direction < 0 ? Count - 1 : 1)) % Count;
	}

	FString Message;
	Inventory->SelectSlot(Self, Next, Message);
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestReleaseHeld_Implementation(bool bThrow, FVector ViewAim)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UMurderAtMidnightInventoryComponent* Inventory = Self ? Self->GetInventory() : nullptr;
	if (!Self || !Inventory || IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	FString Message;
	if (bThrow)
	{
		Inventory->ThrowHeld(Self, ViewAim, 0.85f, Message);
	}
	else
	{
		const FVector Aim = ViewAim.GetSafeNormal2D();
		FVector DropLocation = Self->GetActorLocation() + Aim * 120.0f;
		if (const UCapsuleComponent* Capsule = Self->GetCapsuleComponent())
		{
			DropLocation.Z = Self->GetActorLocation().Z - Capsule->GetScaledCapsuleHalfHeight() + 36.0f;
		}
		Inventory->DropHeld(Self, DropLocation, Message);
	}

	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestUseHeld_Implementation(FVector ViewStart, FVector ViewAim)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UMurderAtMidnightInventoryComponent* Inventory = Self ? Self->GetInventory() : nullptr;
	if (!Self || !Inventory || IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	UMurderAtMidnightInteractableComponent* Held = Inventory->GetHeld();
	if (Held && Held->IsInHand() && !Inventory->IsHeldTelekinetic() && !Held->IsQuestTrophy())
	{
		if (Held->IsWeapon())
		{
			ServerRequestKill(ViewStart, ViewAim);
			return;
		}

		Held->UseItem(Self);
		ClientInteractMessage(TEXT("You used it."));
		return;
	}

	if (!Held)
	{
		ClientInteractMessage(TEXT("You swung."));
	}
}

void AMurderAtMidnightPlayerController::ServerRequestToggleQuest_Implementation()
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	if (!Self || IsDead() || !Self->GetInventory())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	FString Message;
	Self->GetInventory()->ToggleQuestTrophy(Self, Message);
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestRotateHeld_Implementation(FRotator Delta)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UMurderAtMidnightInventoryComponent* Inventory = Self ? Self->GetInventory() : nullptr;
	UMurderAtMidnightInteractableComponent* Held = Inventory ? Inventory->GetHeld() : nullptr;
	if (!Held || !Inventory->IsHeldTelekinetic())
	{
		return;
	}

	Held->AddHoldRotation(Delta);
}

void AMurderAtMidnightPlayerController::ServerRequestAdjustDistance_Implementation(float Delta)
{
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	UMurderAtMidnightInventoryComponent* Inventory = Self ? Self->GetInventory() : nullptr;
	UMurderAtMidnightInteractableComponent* Held = Inventory ? Inventory->GetHeld() : nullptr;
	if (!Held || !Inventory->IsHeldTelekinetic())
	{
		return;
	}

	Held->AddHoldDistance(Delta);
}

void AMurderAtMidnightPlayerController::ServerRequestKill_Implementation(FVector ViewStart, FVector ViewAim)
{
	if (IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	UWorld* World = GetWorld();
	AMurderAtMidnightGameMode* MatchMode = World ? World->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	AMurderAtMidnightCharacter* Self = Cast<AMurderAtMidnightCharacter>(GetPawn());
	if (!MatchMode || !Self)
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	UMurderAtMidnightInteractableComponent* Weapon = FindCarriedWeapon(Self);
	if (!Weapon)
	{
		ClientInteractMessage(TEXT("You need a weapon in your hand."));
		return;
	}

	FHitResult Hit;
	if (!TraceAlongView(ViewStart, ViewAim, Hit, 400.0f) || !Hit.GetActor())
	{
		ClientInteractMessage(TEXT("Nobody there."));
		return;
	}

	AMurderAtMidnightCharacter* VictimBody = Cast<AMurderAtMidnightCharacter>(Hit.GetActor());
	if (!VictimBody)
	{
		ClientInteractMessage(TEXT("Nobody there."));
		return;
	}

	AMurderAtMidnightPlayerController* Victim = nullptr;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		AMurderAtMidnightPlayerController* Candidate = Cast<AMurderAtMidnightPlayerController>(It->Get());
		if (Candidate && Candidate->GetPawn() == VictimBody)
		{
			Victim = Candidate;
			break;
		}
	}

	if (!Victim || Victim == this)
	{
		ClientInteractMessage(TEXT("Nobody there."));
		return;
	}

	if (FVector::DistSquared(Self->GetActorLocation(), VictimBody->GetActorLocation()) > FMath::Square(450.0f))
	{
		ClientInteractMessage(TEXT("They are too far away."));
		return;
	}

	FString Message;
	if (MatchMode->TryMurder(this, Victim, Message) && Weapon && Weapon->IsWeapon())
	{
		Weapon->ServerMarkBloody();
	}
	UE_LOG(LogMurderAtMidnight, Log, TEXT("A kill was requested."));
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestSkipPhase_Implementation()
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	MatchMode->SkipToNextPhase();
}

void AMurderAtMidnightPlayerController::ServerRequestTestAgenda_Implementation(const FString& RowName)
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	MatchMode->SetTestAgenda(this, RowName);
}

void AMurderAtMidnightPlayerController::ServerRequestStartEvening_Implementation()
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	FString Message;
	if (!MatchMode->StartEvening(this, Message))
	{
		ClientInteractMessage(Message);
	}
}

void AMurderAtMidnightPlayerController::ServerHostLobby_Implementation(const FString& MemberId)
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	FString Message;
	const bool bOpen = MatchMode->HostLobby(this, MemberId, FString(), Message);
	ClientLobbyResult(bOpen, Message);
}

void AMurderAtMidnightPlayerController::ServerJoinLobby_Implementation(const FString& MemberId, const FString& Code)
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	FString Message;
	const bool bJoined = MatchMode->JoinLobby(this, MemberId, Code, FString(), Message);
	ClientLobbyResult(bJoined, Message);
}

void AMurderAtMidnightPlayerController::ServerLeaveLobby_Implementation(const FString& MemberId)
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	FString Message;
	MatchMode->LeaveLobby(this, MemberId, Message);
	if (!Message.IsEmpty())
	{
		ClientLobbyResult(false, Message);
	}
}

void AMurderAtMidnightPlayerController::ServerSimulateJoin_Implementation()
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	FString Message;
	MatchMode->SimulateJoin(this, Message);
	if (!Message.IsEmpty())
	{
		ClientInteractMessage(Message);
	}
}

void AMurderAtMidnightPlayerController::ServerSimulateLeave_Implementation()
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode)
	{
		return;
	}

	FString Message;
	MatchMode->SimulateLeave(this, Message);
	if (!Message.IsEmpty())
	{
		ClientInteractMessage(Message);
	}
}

void AMurderAtMidnightPlayerController::ServerRequestVote_Implementation()
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode || IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	FString Message;
	MatchMode->TryCallVote(this, Message);
	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ServerRequestCastVote_Implementation(FVector ViewStart, FVector ViewAim)
{
	AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (!MatchMode || IsDead())
	{
		ClientInteractMessage(TEXT("The server refused that."));
		return;
	}

	FHitResult Hit;
	AMurderAtMidnightPlayerController* Accused = nullptr;
	if (TraceAlongView(ViewStart, ViewAim, Hit) && Hit.GetActor())
	{
		if (AMurderAtMidnightCharacter* Other = Cast<AMurderAtMidnightCharacter>(Hit.GetActor()))
		{
			Accused = Cast<AMurderAtMidnightPlayerController>(Other->GetController());
		}
	}

	FString Message;
	if (!Accused)
	{
		Message = TEXT("Look at a living player.");
	}
	else
	{
		MatchMode->TryCastVote(this, Accused, Message);
	}

	ClientInteractMessage(Message);
}

void AMurderAtMidnightPlayerController::ClientReceiveVoteChoice_Implementation(const FString& Line)
{
	VoteChoice = Line;
}

void AMurderAtMidnightPlayerController::ClientInteractMessage_Implementation(const FString& Message)
{
	LastInteractMessage = Message;
	if (GEngine && (Message.StartsWith(TEXT("Key_")) || Message.StartsWith(TEXT("You are too far")) || Message.StartsWith(TEXT("That key did not"))))
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::White, Message);
	}
}

void AMurderAtMidnightPlayerController::ServerRequestPrivateAgenda_Implementation()
{
	UWorld* World = GetWorld();
	AMurderAtMidnightGameMode* MatchMode = World ? World->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr;
	if (MatchMode)
	{
		MatchMode->SendPrivateAgenda(this);
		MatchMode->SendPrivateRole(this);
	}
}

void AMurderAtMidnightPlayerController::ClientReceiveAgendaState_Implementation(const FString& AgendaText, bool bInComplete, const FString& Hint)
{
	PrivateAgenda = AgendaText;
	bAgendaComplete = bInComplete;
	PrivateAgendaHint = Hint;
}

void AMurderAtMidnightPlayerController::ClientReceiveRole_Implementation(bool bInIsKiller, const FString& InTargetNames)
{
	bRoleReceived = true;
	bIsKiller = bInIsKiller;
	TargetNames = InTargetNames;
}

bool AMurderAtMidnightPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
