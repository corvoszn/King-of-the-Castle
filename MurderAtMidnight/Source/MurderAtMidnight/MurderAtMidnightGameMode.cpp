// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightGameMode.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "MurderAtMidnightPlayerSpawn.h"
#include "GameFramework/PlayerState.h"
#include "MurderAtMidnight.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightInventoryComponent.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "MurderAtMidnightHUD.h"
#include "MurderAtMidnightPlayerController.h"
#include "MurderAtMidnightPlayerState.h"
#include "MurderAtMidnightQuest.h"
#include "MurderAtMidnightQuestPlacement.h"
#include "MurderAtMidnightQuestTrophy.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

namespace
{
	void GatherScenarios(TArray<UMurderAtMidnightScenarioProfile*>& Out)
	{
		Out.Reset();
		FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
		FARFilter Filter;
		Filter.ClassPaths.Add(UMurderAtMidnightScenarioProfile::StaticClass()->GetClassPathName());
		Filter.bRecursiveClasses = true;
		TArray<FAssetData> Assets;
		Module.Get().GetAssets(Filter, Assets);
		for (const FAssetData& Asset : Assets)
		{
			UMurderAtMidnightScenarioProfile* Profile = Cast<UMurderAtMidnightScenarioProfile>(Asset.GetAsset());
			if (Profile && Profile->GrandQuest)
			{
				Out.Add(Profile);
			}
		}
	}

	bool PatternMatches(const TArray<int32>& Expected, const TArray<int32>& Pitches)
	{
		const int32 Count = Expected.Num();
		if (Count <= 0 || Pitches.Num() < Count)
		{
			return false;
		}

		const int32 Origin = Pitches[Pitches.Num() - Count];
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Pitches[Pitches.Num() - Count + Index] - Origin != Expected[Index])
			{
				return false;
			}
		}
		return true;
	}
}

AMurderAtMidnightGameMode::AMurderAtMidnightGameMode()
{
	GameStateClass = AMurderAtMidnightGameState::StaticClass();
	PlayerStateClass = AMurderAtMidnightPlayerState::StaticClass();
	HUDClass = AMurderAtMidnightHUD::StaticClass();
}

void AMurderAtMidnightGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	// The first-person Blueprint was saved before these classes existed, so its defaults still
	// point at Unreal's empty game state. Set them on the live match before that state is spawned.
	GameStateClass = AMurderAtMidnightGameState::StaticClass();
	PlayerStateClass = AMurderAtMidnightPlayerState::StaticClass();
	HUDClass = AMurderAtMidnightHUD::StaticClass();

	Super::InitGame(MapName, Options, ErrorMessage);
}

AActor* AMurderAtMidnightGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}

	TArray<AMurderAtMidnightPlayerSpawn*> Spawns;
	for (TActorIterator<AMurderAtMidnightPlayerSpawn> It(World); It; ++It)
	{
		if (*It)
		{
			Spawns.Add(*It);
		}
	}

	Spawns.Sort([](const AMurderAtMidnightPlayerSpawn& A, const AMurderAtMidnightPlayerSpawn& B)
	{
		return A.GetSlot() < B.GetSlot();
	});

	if (Spawns.Num() > 0)
	{
		UsedSpawns.RemoveAll([](const TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>& Spawn)
		{
			return !Spawn.IsValid();
		});

		for (AMurderAtMidnightPlayerSpawn* Spawn : Spawns)
		{
			const bool bUsed = UsedSpawns.ContainsByPredicate([Spawn](const TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>& Used)
			{
				return Used.Get() == Spawn;
			});
			if (!bUsed)
			{
				UsedSpawns.Add(Spawn);
				UE_LOG(LogMurderAtMidnight, Display, TEXT("%s is using spawn slot %d."), *GetNameSafe(Player), Spawn->GetSlot());
				return Spawn;
			}
		}

		return Spawns[UsedSpawns.Num() % Spawns.Num()];
	}

	if (AActor* DefaultStart = Super::ChoosePlayerStart_Implementation(Player))
	{
		return DefaultStart;
	}

	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (*It)
		{
			return *It;
		}
	}

	return nullptr;
}

void AMurderAtMidnightGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimer);
		World->GetTimerManager().ClearTimer(AgendaHintTimer);
	}

	Super::EndPlay(EndPlayReason);
}

void AMurderAtMidnightGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	if (!ErrorMessage.IsEmpty())
	{
		return;
	}

	if (GetNumPlayers() >= MaxPlayers)
	{
		ErrorMessage = TEXT("The manor is full.");
	}
}

void AMurderAtMidnightGameMode::Logout(AController* Exiting)
{
	UWorld* World = GetWorld();
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	AMurderAtMidnightPlayerController* ExitingPlayer = Cast<AMurderAtMidnightPlayerController>(Exiting);
	const bool bMatchOpen = HasAuthority()
		&& bRolesAssigned
		&& World
		&& !World->bIsTearingDown
		&& MatchState
		&& MatchState->MatchResult == EMurderAtMidnightMatchResult::None
		&& ExitingPlayer;

	if (bMatchOpen)
	{
		Targets.RemoveAll([ExitingPlayer](const TObjectPtr<AMurderAtMidnightPlayerController>& Target)
		{
			return !Target || Target == ExitingPlayer;
		});
		AssignedAgendas.Remove(ExitingPlayer);

		if (ExitingPlayer == Killer)
		{
			EndMatch(EMurderAtMidnightMatchResult::GuestsWin, TEXT("The killer is gone."));
		}
		else
		{
			CheckAgendaWin();
			ConsiderLastPair(ExitingPlayer);
		}
	}

	Super::Logout(Exiting);
}

void AMurderAtMidnightGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	AssignPublicName(NewPlayer);

	if (!bEveningStarted)
	{
		return;
	}

	AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(NewPlayer);
	SendPrivateAgenda(MatchController);
	TryAssignRoles();
	if (bRolesAssigned)
	{
		MarkAlive(NewPlayer);
		AssignAgendas();
	}
	SendPrivateRole(MatchController);
}

void AMurderAtMidnightGameMode::PublishLobby()
{
	if (AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>())
	{
		MatchState->ForceNetUpdate();
	}
}

FString AMurderAtMidnightGameMode::MakeInviteCode() const
{
	const TCHAR* Alphabet = TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
	const int32 AlphabetLength = FCString::Strlen(Alphabet);
	FString Code;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Code.AppendChar(Alphabet[FMath::RandRange(0, AlphabetLength - 1)]);
	}
	return Code;
}

FString AMurderAtMidnightGameMode::TakeUsername(const TArray<FMurderAtMidnightLobbyMember>& Members, const FString& RequestedName, FString& OutMessage) const
{
	const TCHAR* Pool[] = {
		TEXT("Ash"), TEXT("Blake"), TEXT("Casey"), TEXT("Drew"),
		TEXT("Ellis"), TEXT("Frankie"), TEXT("Gray"), TEXT("Harper")
	};

	auto Taken = [&Members](const FString& Name)
	{
		for (const FMurderAtMidnightLobbyMember& Member : Members)
		{
			if (Member.DisplayName.Equals(Name, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	};

	const FString Trimmed = RequestedName.TrimStartAndEnd();
	if (!Trimmed.IsEmpty())
	{
		if (Taken(Trimmed))
		{
			OutMessage = TEXT("That username is already in the lobby.");
			return FString();
		}
		return Trimmed;
	}

	TArray<FString> Free;
	for (const TCHAR* Name : Pool)
	{
		if (!Taken(Name))
		{
			Free.Add(Name);
		}
	}
	if (Free.Num() == 0)
	{
		OutMessage = TEXT("The lobby is full.");
		return FString();
	}
	return Free[FMath::RandRange(0, Free.Num() - 1)];
}

void AMurderAtMidnightGameMode::ApplyMember(APlayerController* Who, const FMurderAtMidnightLobbyMember& Member)
{
	AMurderAtMidnightPlayerState* State = Who ? Who->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	if (!State)
	{
		return;
	}

	State->SetLobbyMemberId(Member.MemberId);
	State->SetLobbyHost(Member.bHost);
	State->SetPlayerName(Member.DisplayName);
}

void AMurderAtMidnightGameMode::ClearMember(APlayerController* Who)
{
	AMurderAtMidnightPlayerState* State = Who ? Who->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	if (!State)
	{
		return;
	}

	State->SetLobbyMemberId(FString());
	State->SetLobbyHost(false);
}

AMurderAtMidnightPlayerState* AMurderAtMidnightGameMode::FindMemberState(const FString& MemberId) const
{
	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		AMurderAtMidnightPlayerState* State = Player ? Player->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
		if (State && State->LobbyMemberId == MemberId)
		{
			return State;
		}
	}
	return nullptr;
}

bool AMurderAtMidnightGameMode::IsLobbyHost(const APlayerController* Who) const
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	const AMurderAtMidnightPlayerState* State = Who ? Who->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	if (!MatchState || !State || State->LobbyMemberId.IsEmpty())
	{
		return false;
	}

	for (const FMurderAtMidnightLobbyMember& Member : MatchState->LobbyMembers)
	{
		if (Member.MemberId == State->LobbyMemberId && Member.bHost)
		{
			return true;
		}
	}
	return false;
}

void AMurderAtMidnightGameMode::TellLobby(bool bInLobby, const FString& Message)
{
	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player)
		{
			Player->ClientLobbyResult(bInLobby, Message);
		}
	}
}

void AMurderAtMidnightGameMode::AssignSessionCharacters()
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !MatchState)
	{
		return;
	}

	TArray<FName> Pool = {
		TEXT("Ada"), TEXT("Basil"), TEXT("Clara"), TEXT("Dorian"),
		TEXT("Esme"), TEXT("Felix"), TEXT("Greta"), TEXT("Hugo")
	};
	for (int32 Index = Pool.Num() - 1; Index > 0; --Index)
	{
		Pool.Swap(Index, FMath::RandRange(0, Index));
	}

	TArray<FMurderAtMidnightLobbyMember> Members = MatchState->LobbyMembers;
	int32 Next = 0;
	for (FMurderAtMidnightLobbyMember& Member : Members)
	{
		if (Member.bSimulated || Next >= Pool.Num())
		{
			continue;
		}

		Member.CharacterId = Pool[Next++];
		if (AMurderAtMidnightPlayerState* State = FindMemberState(Member.MemberId))
		{
			State->SetCharacterId(Member.CharacterId);
		}
	}

	MatchState->LobbyMembers = Members;
	PublishLobby();
}

bool AMurderAtMidnightGameMode::HostLobby(AMurderAtMidnightPlayerController* Who, const FString& MemberId, const FString& RequestedName, FString& OutMessage)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !MatchState || !Who || MemberId.IsEmpty())
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}
	if (bEveningStarted)
	{
		OutMessage = TEXT("The evening has already started.");
		return false;
	}
	if (MatchState->bLobbyOpen)
	{
		for (const FMurderAtMidnightLobbyMember& Member : MatchState->LobbyMembers)
		{
			if (Member.MemberId == MemberId)
			{
				OutMessage = TEXT("You are already in the lobby.");
				return true;
			}
		}
		OutMessage = TEXT("A lobby is already open. Join it with the invite code.");
		return false;
	}

	FString NameError;
	const FString Username = TakeUsername(MatchState->LobbyMembers, RequestedName, NameError);
	if (Username.IsEmpty())
	{
		OutMessage = NameError;
		return false;
	}

	FMurderAtMidnightLobbyMember Host;
	Host.MemberId = MemberId;
	Host.DisplayName = Username;
	Host.bHost = true;
	MatchState->LobbyMembers = { Host };
	MatchState->LobbyCode = MakeInviteCode();
	MatchState->bLobbyOpen = true;
	ApplyMember(Who, Host);
	PublishLobby();
	OutMessage = FString::Printf(TEXT("Lobby open. Invite code %s."), *MatchState->LobbyCode);
	return true;
}

bool AMurderAtMidnightGameMode::JoinLobby(AMurderAtMidnightPlayerController* Who, const FString& MemberId, const FString& Code, const FString& RequestedName, FString& OutMessage)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	const FString Entered = Code.TrimStartAndEnd();
	if (!HasAuthority() || !MatchState || !Who || MemberId.IsEmpty())
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}
	if (bEveningStarted)
	{
		OutMessage = TEXT("The evening has already started.");
		return false;
	}
	if (!MatchState->bLobbyOpen || Entered.IsEmpty() || !Entered.Equals(MatchState->LobbyCode, ESearchCase::IgnoreCase))
	{
		OutMessage = TEXT("That invite code does not match a lobby.");
		return false;
	}

	for (const FMurderAtMidnightLobbyMember& Member : MatchState->LobbyMembers)
	{
		if (Member.MemberId == MemberId)
		{
			OutMessage = TEXT("You are already in the lobby.");
			return true;
		}
	}
	if (MatchState->LobbyMembers.Num() >= MaxPlayers)
	{
		OutMessage = TEXT("The lobby is full.");
		return false;
	}

	FString NameError;
	const FString Username = TakeUsername(MatchState->LobbyMembers, RequestedName, NameError);
	if (Username.IsEmpty())
	{
		OutMessage = NameError;
		return false;
	}

	FMurderAtMidnightLobbyMember Joiner;
	Joiner.MemberId = MemberId;
	Joiner.DisplayName = Username;
	TArray<FMurderAtMidnightLobbyMember> Members = MatchState->LobbyMembers;
	Members.Add(Joiner);
	MatchState->LobbyMembers = Members;
	ApplyMember(Who, Joiner);
	PublishLobby();
	OutMessage = FString::Printf(TEXT("Joined %s."), *Username);
	return true;
}

void AMurderAtMidnightGameMode::LeaveLobby(AMurderAtMidnightPlayerController* Who, const FString& MemberId, FString& OutMessage)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !MatchState || MemberId.IsEmpty() || !MatchState->bLobbyOpen)
	{
		OutMessage = TEXT("There is no lobby to leave.");
		return;
	}

	bool bWasHost = false;
	TArray<FMurderAtMidnightLobbyMember> Members;
	for (const FMurderAtMidnightLobbyMember& Member : MatchState->LobbyMembers)
	{
		if (Member.MemberId == MemberId)
		{
			bWasHost = Member.bHost;
			continue;
		}
		Members.Add(Member);
	}

	ClearMember(Who);
	if (bWasHost)
	{
		for (const FMurderAtMidnightLobbyMember& Member : MatchState->LobbyMembers)
		{
			if (Member.bSimulated)
			{
				DespawnTestPlayer(Member.MemberId);
			}
		}
		MatchState->LobbyMembers.Empty();
		MatchState->LobbyCode.Empty();
		MatchState->bLobbyOpen = false;
		TArray<AMurderAtMidnightPlayerController*> Players;
		GatherPlayers(Players);
		for (AMurderAtMidnightPlayerController* Player : Players)
		{
			ClearMember(Player);
		}
		PublishLobby();
		TellLobby(false, TEXT("The host left the lobby."));
		return;
	}

	MatchState->LobbyMembers = Members;
	PublishLobby();
	OutMessage = TEXT("You left the lobby.");
}

bool AMurderAtMidnightGameMode::SimulateJoin(AMurderAtMidnightPlayerController* Who, FString& OutMessage)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !MatchState || !MatchState->bLobbyOpen)
	{
		OutMessage = TEXT("Open a lobby first.");
		return false;
	}
	if (!IsLobbyHost(Who))
	{
		OutMessage = TEXT("Only the host can add a test player.");
		return false;
	}
	if (MatchState->LobbyMembers.Num() >= MaxPlayers)
	{
		OutMessage = TEXT("The lobby is full.");
		return false;
	}

	FString NameError;
	const FString Username = TakeUsername(MatchState->LobbyMembers, FString(), NameError);
	if (Username.IsEmpty())
	{
		OutMessage = NameError;
		return false;
	}

	FMurderAtMidnightLobbyMember Test;
	Test.MemberId = FString::Printf(TEXT("sim-%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	Test.DisplayName = Username;
	Test.bSimulated = true;
	TArray<FMurderAtMidnightLobbyMember> Members = MatchState->LobbyMembers;
	Members.Add(Test);
	MatchState->LobbyMembers = Members;
	PublishLobby();
	OutMessage = FString::Printf(TEXT("%s joined."), *Username);
	return true;
}

bool AMurderAtMidnightGameMode::SimulateLeave(AMurderAtMidnightPlayerController* Who, FString& OutMessage)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !MatchState || !MatchState->bLobbyOpen)
	{
		OutMessage = TEXT("Open a lobby first.");
		return false;
	}
	if (!IsLobbyHost(Who))
	{
		OutMessage = TEXT("Only the host can remove a test player.");
		return false;
	}

	TArray<FMurderAtMidnightLobbyMember> Members = MatchState->LobbyMembers;
	int32 RemoveAt = INDEX_NONE;
	for (int32 Index = Members.Num() - 1; Index >= 0; --Index)
	{
		if (Members[Index].bSimulated)
		{
			RemoveAt = Index;
			break;
		}
	}
	if (RemoveAt == INDEX_NONE)
	{
		OutMessage = TEXT("No test player to remove.");
		return false;
	}

	const FString Username = Members[RemoveAt].DisplayName;
	const FString MemberId = Members[RemoveAt].MemberId;
	DespawnTestPlayer(MemberId);
	Members.RemoveAt(RemoveAt);
	MatchState->LobbyMembers = Members;
	PublishLobby();
	OutMessage = FString::Printf(TEXT("%s left."), *Username);
	return true;
}

AMurderAtMidnightPlayerSpawn* AMurderAtMidnightGameMode::FindSpawnBySlot(int32 SlotNumber) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AMurderAtMidnightPlayerSpawn> It(World); It; ++It)
	{
		if (*It && It->GetSlot() == SlotNumber)
		{
			return *It;
		}
	}
	return nullptr;
}

void AMurderAtMidnightGameMode::ClaimSpawn(AMurderAtMidnightPlayerSpawn* Spawn)
{
	if (!Spawn)
	{
		return;
	}

	const bool bUsed = UsedSpawns.ContainsByPredicate([Spawn](const TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>& Used)
	{
		return Used.Get() == Spawn;
	});
	if (!bUsed)
	{
		UsedSpawns.Add(Spawn);
	}
}

void AMurderAtMidnightGameMode::ReleaseSpawn(AMurderAtMidnightPlayerSpawn* Spawn)
{
	if (!Spawn)
	{
		return;
	}

	UsedSpawns.RemoveAll([Spawn](const TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>& Used)
	{
		return Used.Get() == Spawn;
	});
}

void AMurderAtMidnightGameMode::DespawnTestPlayer(const FString& MemberId)
{
	if (TWeakObjectPtr<APawn>* Found = TestPawns.Find(MemberId))
	{
		if (APawn* Body = Found->Get())
		{
			if (AController* Controller = Body->GetController())
			{
				Controller->Destroy();
			}
			if (IsValid(Body))
			{
				Body->Destroy();
			}
		}
	}
	TestPawns.Remove(MemberId);

	if (TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>* FoundSpawn = TestSpawns.Find(MemberId))
	{
		ReleaseSpawn(FoundSpawn->Get());
	}
	TestSpawns.Remove(MemberId);
}

void AMurderAtMidnightGameMode::SpawnLobbyTestPlayers()
{
	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!World || !MatchState)
	{
		return;
	}
	UClass* PawnClass = DefaultPawnClass;
	if (!PawnClass)
	{
		TArray<AMurderAtMidnightPlayerController*> Players;
		GatherPlayers(Players);
		for (AMurderAtMidnightPlayerController* Player : Players)
		{
			if (Player && Player->GetPawn())
			{
				PawnClass = Player->GetPawn()->GetClass();
				break;
			}
		}
	}
	if (!PawnClass)
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("No pawn class is set, so test players were not spawned."));
		return;
	}

	const TArray<FMurderAtMidnightLobbyMember>& Members = MatchState->LobbyMembers;
	for (int32 Index = 0; Index < Members.Num(); ++Index)
	{
		const FMurderAtMidnightLobbyMember& Member = Members[Index];
		if (!Member.bSimulated || TestPawns.Contains(Member.MemberId))
		{
			continue;
		}

		const int32 SlotNumber = Index + 1;
		AMurderAtMidnightPlayerSpawn* Marker = FindSpawnBySlot(SlotNumber);
		if (!Marker)
		{
			UE_LOG(LogMurderAtMidnight, Warning, TEXT("%s has no Player Spawn for slot %d."), *Member.DisplayName, SlotNumber);
			continue;
		}

		const bool bUsed = UsedSpawns.ContainsByPredicate([Marker](const TWeakObjectPtr<AMurderAtMidnightPlayerSpawn>& Used)
		{
			return Used.Get() == Marker;
		});
		if (bUsed)
		{
			UE_LOG(LogMurderAtMidnight, Warning, TEXT("Spawn slot %d is already taken, so %s was not placed."), SlotNumber, *Member.DisplayName);
			continue;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		APawn* Body = World->SpawnActor<APawn>(PawnClass, Marker->GetActorLocation(), Marker->GetActorRotation(), Params);
		if (!Body)
		{
			UE_LOG(LogMurderAtMidnight, Warning, TEXT("Could not spawn %s on slot %d."), *Member.DisplayName, SlotNumber);
			continue;
		}

		UClass* ControllerClass = nullptr;
		if (PlayerControllerClass && !PlayerControllerClass->HasAnyClassFlags(CLASS_Abstract))
		{
			ControllerClass = PlayerControllerClass;
		}
		else
		{
			TArray<AMurderAtMidnightPlayerController*> Players;
			GatherPlayers(Players);
			for (AMurderAtMidnightPlayerController* Player : Players)
			{
				if (Player)
				{
					ControllerClass = Player->GetClass();
					break;
				}
			}
		}

		AMurderAtMidnightPlayerController* Controller = ControllerClass
			? World->SpawnActor<AMurderAtMidnightPlayerController>(ControllerClass, Marker->GetActorLocation(), Marker->GetActorRotation(), Params)
			: nullptr;
		if (Controller)
		{
			if (AMurderAtMidnightPlayerState* State = Controller->GetPlayerState<AMurderAtMidnightPlayerState>())
			{
				State->SetPlayerName(Member.DisplayName);
				State->SetLobbyMemberId(Member.MemberId);
			}
			Controller->Possess(Body);
			Body->SetActorLocationAndRotation(Marker->GetActorLocation(), Marker->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		}

		ClaimSpawn(Marker);
		TestPawns.Add(Member.MemberId, Body);
		TestSpawns.Add(Member.MemberId, Marker);
		UE_LOG(LogMurderAtMidnight, Display, TEXT("%s is using spawn slot %d."), *Member.DisplayName, SlotNumber);
	}
}

bool AMurderAtMidnightGameMode::StartEvening(AMurderAtMidnightPlayerController* Who, FString& OutMessage, bool bTestSkip)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (bEveningStarted)
	{
		OutMessage = TEXT("The evening has already started.");
		return false;
	}

	if (!bTestSkip)
	{
		const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
		if (!MatchState || !MatchState->bLobbyOpen)
		{
			OutMessage = TEXT("Open a lobby first.");
			return false;
		}
		if (!IsLobbyHost(Who))
		{
			OutMessage = TEXT("Only the host can start the game.");
			return false;
		}
	}

	SpawnLobbyTestPlayers();
	AssignSessionCharacters();
	bEveningStarted = true;
	StartPhase(EMurderAtMidnightPhase::Arrival);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AgendaHintTimer,
			this,
			&AMurderAtMidnightGameMode::CheckAgendaHints,
			1.0f,
			true);
	}
	TryAssignRoles();
	OutMessage = TEXT("The evening has started.");
	TellPlayers(OutMessage);
	if (const AMurderAtMidnightGameState* StartedState = GetGameState<AMurderAtMidnightGameState>())
	{
		for (const FMurderAtMidnightLobbyMember& Member : StartedState->LobbyMembers)
		{
			if (Member.bSimulated || Member.CharacterId.IsNone())
			{
				continue;
			}

			const AMurderAtMidnightPlayerState* MemberState = FindMemberState(Member.MemberId);
			AMurderAtMidnightPlayerController* MemberOwner = MemberState
				? Cast<AMurderAtMidnightPlayerController>(MemberState->GetOwner())
				: nullptr;
			if (MemberOwner)
			{
				MemberOwner->ClientInteractMessage(FString::Printf(TEXT("The evening has started. You are %s."), *Member.CharacterId.ToString()));
			}
		}
	}
	return true;
}

void AMurderAtMidnightGameMode::AssignPublicName(APlayerController* Controller)
{
	AMurderAtMidnightPlayerState* State = Controller ? Controller->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	if (!State || !State->LobbyMemberId.IsEmpty() || !State->CharacterId.IsNone() || State->GetPlayerName().StartsWith(TEXT("Guest ")))
	{
		return;
	}

	++NextGuestNumber;
	State->SetPlayerName(FString::Printf(TEXT("Guest %d"), NextGuestNumber));
}

void AMurderAtMidnightGameMode::GatherPlayers(TArray<AMurderAtMidnightPlayerController*>& OutPlayers) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(It->Get()))
		{
			OutPlayers.Add(Controller);
		}
	}
}

int32 AMurderAtMidnightGameMode::TargetCountForLobby(int32 PlayerCount) const
{
	// Killing every target leaves the killer and two guests who were never targets.
	// Two or three players cannot spare that pair, so a test lobby still has one target.
	const int32 Count = PlayerCount >= 4 ? PlayerCount - 3 : 1;
	return FMath::Clamp(Count, 0, FMath::Max(0, PlayerCount - 1));
}

void AMurderAtMidnightGameMode::TryAssignRoles()
{
	if (!HasAuthority() || bRolesAssigned)
	{
		return;
	}

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	if (Players.Num() < 2)
	{
		return;
	}

	if (!TestAgendaRowId.IsNone() && !FindScenario(TestAgendaRowId))
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("Test scenario %s was not found. The evening will choose one."), *TestAgendaRowId.ToString());
		TestAgendaRowId = NAME_None;
		TestAgendaPlayer = nullptr;
	}

	AMurderAtMidnightPlayerController* Pinned = ResolveTestAgendaPlayer(Players);
	if (Pinned)
	{
		Players.Remove(Pinned);
	}
	else if (!TestAgendaRowId.IsNone())
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("Test agenda %s is set, but no player is pinned. The evening will shuffle."), *TestAgendaRowId.ToString());
	}

	for (int32 Index = Players.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = FMath::RandRange(0, Index);
		Players.Swap(Index, SwapIndex);
	}

	if (Players.Num() == 0)
	{
		return;
	}

	Killer = Players[0];
	TArray<AMurderAtMidnightPlayerController*> Candidates;
	for (int32 Index = 1; Index < Players.Num(); ++Index)
	{
		Candidates.Add(Players[Index]);
	}
	if (Pinned)
	{
		Candidates.Add(Pinned);
		Players.Add(Pinned);
	}

	for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = FMath::RandRange(0, Index);
		Candidates.Swap(Index, SwapIndex);
	}

	Targets.Reset();
	const int32 TargetCount = TargetCountForLobby(Players.Num());
	for (int32 Index = 0; Index < TargetCount && Index < Candidates.Num(); ++Index)
	{
		Targets.Add(Candidates[Index]);
	}

	AssignAgendas();
	bRolesAssigned = true;
	UE_LOG(LogMurderAtMidnight, Log, TEXT("Assigned roles for %d players."), Players.Num());

	for (AMurderAtMidnightPlayerController* Controller : Players)
	{
		MarkAlive(Controller);
		SendPrivateRole(Controller);
		SendPrivateAgenda(Controller);
	}
}

void AMurderAtMidnightGameMode::MarkAlive(AController* Controller)
{
	AMurderAtMidnightPlayerState* State = Controller ? Controller->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	if (State && State->LifeState == EMurderAtMidnightLifeState::InLobby)
	{
		State->SetLifeState(EMurderAtMidnightLifeState::Alive);
	}
}

void AMurderAtMidnightGameMode::SendPrivateRole(AMurderAtMidnightPlayerController* Controller)
{
	if (!HasAuthority() || !Controller || !bRolesAssigned)
	{
		return;
	}

	if (Controller == Killer)
	{
		FString TargetNames;
		for (const TObjectPtr<AMurderAtMidnightPlayerController>& Target : Targets)
		{
			if (!Target)
			{
				continue;
			}

			const AMurderAtMidnightPlayerState* State = Target->GetPlayerState<AMurderAtMidnightPlayerState>();
			if (State && State->LifeState == EMurderAtMidnightLifeState::Dead)
			{
				continue;
			}

			const FString Name = State ? State->GetPlayerName() : TEXT("a guest");
			if (!TargetNames.IsEmpty())
			{
				TargetNames += TEXT(", ");
			}
			TargetNames += Name;
		}

		if (TargetNames.IsEmpty())
		{
			TargetNames = TEXT("none");
		}

		Controller->ClientReceiveRole(true, TargetNames);
	}
	else
	{
		Controller->ClientReceiveRole(false, FString());
	}

	UE_LOG(LogMurderAtMidnight, Log, TEXT("Sent a private role to %s."), *GetNameSafe(Controller));
}

bool AMurderAtMidnightGameMode::TryMurder(AMurderAtMidnightPlayerController* Attacker, AMurderAtMidnightPlayerController* Victim, FString& OutMessage)
{
	if (!HasAuthority() || !bRolesAssigned || !Attacker || !Victim || Attacker == Victim)
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}

	if (Attacker != Killer)
	{
		OutMessage = TEXT("You cannot do that.");
		return false;
	}

	AMurderAtMidnightPlayerState* AttackerState = Attacker->GetPlayerState<AMurderAtMidnightPlayerState>();
	AMurderAtMidnightPlayerState* VictimState = Victim->GetPlayerState<AMurderAtMidnightPlayerState>();
	if (!AttackerState || AttackerState->LifeState != EMurderAtMidnightLifeState::Alive || !VictimState)
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}

	if (VictimState->LifeState != EMurderAtMidnightLifeState::Alive)
	{
		OutMessage = TEXT("They are already dead.");
		return false;
	}

	const bool bWasTarget = Targets.RemoveAll([Victim, VictimState](const TObjectPtr<AMurderAtMidnightPlayerController>& Target)
	{
		if (!Target)
		{
			return true;
		}

		const AMurderAtMidnightPlayerState* TargetState = Target->GetPlayerState<AMurderAtMidnightPlayerState>();
		return Target == Victim || TargetState == VictimState;
	}) > 0;
	VictimState->SetLifeState(EMurderAtMidnightLifeState::Dead);
	Victim->SetIgnoreMoveInput(true);
	Victim->ClientInteractMessage(TEXT("You are dead."));

	const FString VictimName = VictimState->GetPlayerName();
	OutMessage = bWasTarget
		? FString::Printf(TEXT("%s is dead. They were a target."), *VictimName)
		: FString::Printf(TEXT("%s is dead. They were not a target."), *VictimName);

	SendPrivateRole(Attacker);
	UE_LOG(LogMurderAtMidnight, Log, TEXT("%s is dead."), *VictimName);
	if (CountLiving() == 1 && IsAlive(Killer))
	{
		const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
		const bool bDuringHunt = MatchState && MatchState->Phase == EMurderAtMidnightPhase::Hunt;
		EndMatch(
			EMurderAtMidnightMatchResult::KillerWins,
			bDuringHunt ? TEXT("The killer caught the last target.") : TEXT("Only the killer is left."));
	}
	else
	{
		ConsiderLastPair();
	}
	return true;
}

void AMurderAtMidnightGameMode::FillQuest(FMurderAtMidnightQuestRuntime& Quest, const UMurderAtMidnightQuestDefinition* Definition, const FText& Reward, EMurderAtMidnightPhase AvailableAt, bool bAvailable) const
{
	Quest = FMurderAtMidnightQuestRuntime();
	if (!Definition)
	{
		return;
	}

	Quest.Title = Definition->Title.ToString();
	Quest.Body = Definition->Body.ToString();
	Quest.Reward = Reward.ToString();
	Quest.Hint = Definition->Hint.ToString();
	Quest.Policy = Definition->Policy;
	Quest.AvailableAt = AvailableAt;
	Quest.bAvailable = bAvailable;
	Quest.HintDelaySeconds = Definition->HintDelaySeconds > 0.0f ? Definition->HintDelaySeconds : AgendaHintDelaySeconds;
	Quest.StartedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	for (const FMurderAtMidnightAgendaCondition& Condition : Definition->Conditions)
	{
		if (IsValidCondition(Condition))
		{
			Quest.Conditions.Add(Condition);
		}
	}
	Quest.ConditionMet.Init(0, Quest.Conditions.Num());
}

FString AMurderAtMidnightGameMode::ComposeAgendaText(const FMurderAtMidnightAssignedAgenda& Assigned) const
{
	FString Text = Assigned.Grand.Title;
	if (!Assigned.Grand.Body.IsEmpty())
	{
		Text += TEXT("\n");
		Text += Assigned.Grand.Body;
	}

	for (const FMurderAtMidnightQuestRuntime& Clue : Assigned.Clues)
	{
		if (!Clue.bAvailable || Clue.Title.IsEmpty())
		{
			continue;
		}

		Text += TEXT("\n\n");
		Text += Clue.Title;
		if (!Clue.Body.IsEmpty())
		{
			Text += TEXT("\n");
			Text += Clue.Body;
		}
		if (Clue.bComplete && !Clue.Reward.IsEmpty())
		{
			Text += TEXT("\n");
			Text += Clue.Reward;
		}
	}

	return Text;
}

FString AMurderAtMidnightGameMode::ComposeAgendaHint(const FMurderAtMidnightAssignedAgenda& Assigned) const
{
	FString Hint;
	auto Append = [&Hint](const FMurderAtMidnightQuestRuntime& Quest)
	{
		if (!Quest.bAvailable || Quest.bComplete || !Quest.bHintSent || Quest.Hint.IsEmpty())
		{
			return;
		}
		if (!Hint.IsEmpty())
		{
			Hint += TEXT("\n");
		}
		Hint += Quest.Hint;
	};

	Append(Assigned.Grand);
	for (const FMurderAtMidnightQuestRuntime& Clue : Assigned.Clues)
	{
		Append(Clue);
	}
	return Hint;
}

bool AMurderAtMidnightGameMode::PhaseHasReached(EMurderAtMidnightPhase Current, EMurderAtMidnightPhase Needed) const
{
	auto Rank = [](EMurderAtMidnightPhase Phase)
	{
		switch (Phase)
		{
		case EMurderAtMidnightPhase::Arrival: return 1;
		case EMurderAtMidnightPhase::Dinner: return 2;
		case EMurderAtMidnightPhase::Garden: return 3;
		case EMurderAtMidnightPhase::Resolution: return 4;
		case EMurderAtMidnightPhase::Hunt: return 5;
		default: return 0;
		}
	};
	return Rank(Current) >= Rank(Needed);
}

bool AMurderAtMidnightGameMode::IsValidCondition(const FMurderAtMidnightAgendaCondition& Condition) const
{
	switch (Condition.Kind)
	{
	case EMurderAtMidnightAgendaConditionKind::PlaceObject:
		return !Condition.ItemId.IsNone() && !Condition.PlaceId.IsNone();
	case EMurderAtMidnightAgendaConditionKind::EnterPlace:
		return !Condition.PlaceId.IsNone();
	case EMurderAtMidnightAgendaConditionKind::UnlockWithItem:
		return !Condition.ItemId.IsNone();
	case EMurderAtMidnightAgendaConditionKind::PlayPattern:
		return Condition.SemitoneOffsets.Num() > 0;
	case EMurderAtMidnightAgendaConditionKind::AcquireItem:
		return !Condition.ItemId.IsNone();
	default:
		return false;
	}
}

bool AMurderAtMidnightGameMode::IsLiveCondition(const FMurderAtMidnightQuestRuntime& Quest, int32 Index) const
{
	if (!Quest.bAvailable || Quest.bComplete || !Quest.Conditions.IsValidIndex(Index))
	{
		return false;
	}

	switch (Quest.Policy)
	{
	case EMurderAtMidnightAgendaPolicy::All:
		return Quest.ConditionMet.IsValidIndex(Index) && Quest.ConditionMet[Index] == 0;
	case EMurderAtMidnightAgendaPolicy::InOrder:
		return Index == Quest.NextCondition;
	case EMurderAtMidnightAgendaPolicy::Any:
	default:
		return true;
	}
}

bool AMurderAtMidnightGameMode::MarkQuestCondition(FMurderAtMidnightQuestRuntime& Quest, int32 Index) const
{
	if (!IsLiveCondition(Quest, Index))
	{
		return false;
	}

	if (Quest.Policy == EMurderAtMidnightAgendaPolicy::Any)
	{
		Quest.bComplete = true;
		return true;
	}

	if (Quest.Policy == EMurderAtMidnightAgendaPolicy::InOrder)
	{
		Quest.NextCondition = Index + 1;
		Quest.bComplete = Quest.NextCondition >= Quest.Conditions.Num();
		return true;
	}

	Quest.ConditionMet[Index] = 1;
	for (const uint8 Met : Quest.ConditionMet)
	{
		if (Met == 0)
		{
			return true;
		}
	}

	Quest.bComplete = true;
	return true;
}

void AMurderAtMidnightGameMode::ApplyOutcome(AMurderAtMidnightPlayerController* Who, EMurderAtMidnightAgendaConditionKind Kind, FName InItemId, FName InPlaceId, const TArray<int32>* Offsets, const TArray<int32>* Pitches)
{
	FMurderAtMidnightAssignedAgenda* Assigned = AssignedAgendas.Find(Who);
	if (!Assigned)
	{
		return;
	}

	auto Matches = [&](const FMurderAtMidnightAgendaCondition& Condition)
	{
		if (Condition.Kind != Kind)
		{
			return false;
		}

		switch (Kind)
		{
		case EMurderAtMidnightAgendaConditionKind::PlaceObject:
			return Condition.ItemId == InItemId && Condition.PlaceId == InPlaceId;
		case EMurderAtMidnightAgendaConditionKind::EnterPlace:
			return Condition.PlaceId == InPlaceId;
		case EMurderAtMidnightAgendaConditionKind::UnlockWithItem:
		case EMurderAtMidnightAgendaConditionKind::AcquireItem:
			return Condition.ItemId == InItemId;
		case EMurderAtMidnightAgendaConditionKind::PlayPattern:
			if (Offsets)
			{
				return Condition.SemitoneOffsets == *Offsets;
			}
			return Pitches && PatternMatches(Condition.SemitoneOffsets, *Pitches);
		default:
			return false;
		}
	};

	auto Walk = [&](FMurderAtMidnightQuestRuntime& Quest)
	{
		if (!Quest.bAvailable || Quest.bComplete)
		{
			return false;
		}

		bool bChanged = false;
		for (int32 Index = 0; Index < Quest.Conditions.Num(); ++Index)
		{
			if (!Matches(Quest.Conditions[Index]))
			{
				continue;
			}
			if (MarkQuestCondition(Quest, Index))
			{
				bChanged = true;
				if (Quest.bComplete)
				{
					break;
				}
			}
		}
		return bChanged;
	};

	const bool bGrandChanged = Walk(Assigned->Grand);
	bool bClueChanged = false;
	for (FMurderAtMidnightQuestRuntime& Clue : Assigned->Clues)
	{
		bClueChanged |= Walk(Clue);
	}

	if (bGrandChanged || bClueChanged)
	{
		SendPrivateAgenda(Who);
	}
	if (bGrandChanged && Assigned->Grand.bComplete)
	{
		UE_LOG(LogMurderAtMidnight, Log, TEXT("%s finished the grand quest."), *GetNameSafe(Who));
		if (AMurderAtMidnightCharacter* Body = Cast<AMurderAtMidnightCharacter>(Who->GetPawn()))
		{
			if (UMurderAtMidnightInventoryComponent* Inventory = Body->GetInventory())
			{
				if (!Inventory->GetQuestTrophy() && GetWorld())
				{
					FActorSpawnParameters Params;
					Params.Owner = Body;
					Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					if (AMurderAtMidnightQuestTrophy* Trophy = GetWorld()->SpawnActor<AMurderAtMidnightQuestTrophy>(Body->GetActorLocation(), Body->GetActorRotation(), Params))
					{
						if (UMurderAtMidnightInteractableComponent* Item = Trophy->GetInteractable())
						{
							Item->Configure(EMurderAtMidnightInteractKind::Quest, FName(TEXT("QuestTrophy")), NAME_None);
							Inventory->GiveQuestTrophy(Body, Item);
						}
					}
				}
			}
		}
		Who->ClientInteractMessage(TEXT("You completed the grand quest."));
		CheckAgendaWin();
	}
}

void AMurderAtMidnightGameMode::NotePlacement(AMurderAtMidnightPlayerController* Who, FName InItemId, FName InPlaceId)
{
	if (!Who || InItemId.IsNone() || InPlaceId.IsNone())
	{
		return;
	}

	ApplyOutcome(Who, EMurderAtMidnightAgendaConditionKind::PlaceObject, InItemId, InPlaceId, nullptr, nullptr);
}

bool AMurderAtMidnightGameMode::IsQuestPlacementActive(FName PlacementId) const
{
	return !PlacementId.IsNone() && PlacementId == SelectedPlacementId;
}

void AMurderAtMidnightGameMode::RefreshQuestPlacements()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 Matches = 0;
	for (TActorIterator<AMurderAtMidnightQuestPlacement> It(World); It; ++It)
	{
		const bool bNamedMatch = IsQuestPlacementActive(It->GetPlacementId());
		const bool bActive = It->GetPlacementId().IsNone() || bNamedMatch;
		if (bNamedMatch)
		{
			++Matches;
		}
		It->ApplyActive(bActive);
	}

	if (!SelectedPlacementId.IsNone() && Matches == 0)
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("No quest placement uses %s, so nothing spawns for this evening."), *SelectedPlacementId.ToString());
	}
}

void AMurderAtMidnightGameMode::RevealQuestsForPhase()
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!MatchState)
	{
		return;
	}

	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	for (TPair<TObjectPtr<AMurderAtMidnightPlayerController>, FMurderAtMidnightAssignedAgenda>& Pair : AssignedAgendas)
	{
		bool bRevealed = false;
		for (FMurderAtMidnightQuestRuntime& Clue : Pair.Value.Clues)
		{
			if (!Clue.bAvailable && PhaseHasReached(MatchState->Phase, Clue.AvailableAt))
			{
				Clue.bAvailable = true;
				Clue.StartedAt = Now;
				bRevealed = true;
			}
		}
		if (bRevealed && Pair.Key)
		{
			SendPrivateAgenda(Pair.Key);
		}
	}
}

UMurderAtMidnightScenarioProfile* AMurderAtMidnightGameMode::FindScenario(FName ScenarioName) const
{
	if (ScenarioName.IsNone())
	{
		return nullptr;
	}

	TArray<UMurderAtMidnightScenarioProfile*> Scenarios;
	GatherScenarios(Scenarios);
	for (UMurderAtMidnightScenarioProfile* Scenario : Scenarios)
	{
		if (Scenario && Scenario->GetFName().ToString().Equals(ScenarioName.ToString(), ESearchCase::IgnoreCase))
		{
			return Scenario;
		}
	}
	return nullptr;
}

UMurderAtMidnightScenarioProfile* AMurderAtMidnightGameMode::ChooseScenario(FRandomStream& Stream) const
{
	if (!TestAgendaRowId.IsNone())
	{
		if (UMurderAtMidnightScenarioProfile* Pinned = FindScenario(TestAgendaRowId))
		{
			return Pinned;
		}
	}

	TArray<UMurderAtMidnightScenarioProfile*> Scenarios;
	GatherScenarios(Scenarios);
	if (Scenarios.Num() == 0)
	{
		return nullptr;
	}

	TArray<UMurderAtMidnightScenarioProfile*> Pool = Scenarios;
	if (Pool.Num() > 1 && !LastScenarioName.IsNone())
	{
		Pool.RemoveAll([this](const UMurderAtMidnightScenarioProfile* Scenario)
		{
			return Scenario && Scenario->GetFName() == LastScenarioName;
		});
		if (Pool.Num() == 0)
		{
			Pool = Scenarios;
		}
	}

	int32 TotalWeight = 0;
	for (const UMurderAtMidnightScenarioProfile* Scenario : Pool)
	{
		TotalWeight += Scenario ? FMath::Max(0, Scenario->Weight) : 0;
	}
	if (TotalWeight <= 0)
	{
		return Pool[Stream.RandRange(0, Pool.Num() - 1)];
	}

	int32 Roll = Stream.RandRange(1, TotalWeight);
	for (UMurderAtMidnightScenarioProfile* Scenario : Pool)
	{
		Roll -= Scenario ? FMath::Max(0, Scenario->Weight) : 0;
		if (Roll <= 0)
		{
			return Scenario;
		}
	}
	return Pool.Last();
}

void AMurderAtMidnightGameMode::AssignAgendas()
{
	if (!HasAuthority() || !Killer)
	{
		return;
	}

	AssignedAgendas.Reset();
	SelectedPlacementId = NAME_None;

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);

	SessionSeed = FMath::Rand();
	FRandomStream Stream(SessionSeed);
	UMurderAtMidnightScenarioProfile* Scenario = ChooseScenario(Stream);
	if (!Scenario || !Scenario->GrandQuest)
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("No scenario with a grand quest was found. Guests have no quest."));
		for (AMurderAtMidnightPlayerController* Player : Players)
		{
			SendPrivateAgenda(Player);
		}
		RefreshQuestPlacements();
		return;
	}

	if (Scenario->Placements.Num() > 0)
	{
		const int32 Index = Stream.RandRange(0, Scenario->Placements.Num() - 1);
		SelectedPlacementId = Scenario->Placements[Index].PlacementId;
	}

	LastScenarioName = Scenario->GetFName();
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	const EMurderAtMidnightPhase Phase = MatchState ? MatchState->Phase : EMurderAtMidnightPhase::Arrival;
	UE_LOG(LogMurderAtMidnight, Log, TEXT("Scenario %s, seed %d, placement %s."),
		*Scenario->GetName(), SessionSeed, *SelectedPlacementId.ToString());

	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (!Player || Player == Killer)
		{
			SendPrivateAgenda(Player);
			continue;
		}

		FMurderAtMidnightAssignedAgenda Assigned;
		Assigned.ScenarioName = Scenario->GetFName();
		FillQuest(Assigned.Grand, Scenario->GrandQuest, FText::GetEmpty(), EMurderAtMidnightPhase::Arrival, true);
		if (Assigned.Grand.Conditions.Num() == 0)
		{
			UE_LOG(LogMurderAtMidnight, Warning, TEXT("Grand quest %s has no usable condition."), *GetNameSafe(Scenario->GrandQuest));
		}

		for (const FMurderAtMidnightScenarioClue& Entry : Scenario->Clues)
		{
			if (!Entry.Clue)
			{
				continue;
			}

			FMurderAtMidnightQuestRuntime Clue;
			const bool bAvailable = PhaseHasReached(Phase, Entry.AvailableAt);
			FillQuest(Clue, Entry.Clue, Entry.Reward, Entry.AvailableAt, bAvailable);
			Assigned.Clues.Add(Clue);
		}

		AssignedAgendas.Add(Player, Assigned);
		SendPrivateAgenda(Player);
	}

	RefreshQuestPlacements();
}

FName AMurderAtMidnightGameMode::FindAgendaRowId(const FString& Typed) const
{
	if (UMurderAtMidnightScenarioProfile* Scenario = FindScenario(FName(*Typed)))
	{
		return Scenario->GetFName();
	}
	return NAME_None;
}

AMurderAtMidnightPlayerController* AMurderAtMidnightGameMode::ResolveTestAgendaPlayer(const TArray<AMurderAtMidnightPlayerController*>& Players) const
{
	if (TestAgendaRowId.IsNone())
	{
		return nullptr;
	}

	if (TestAgendaPlayer && Players.Contains(TestAgendaPlayer))
	{
		return TestAgendaPlayer;
	}

	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player && Player->IsLocalController())
		{
			return Player;
		}
	}

	return nullptr;
}

bool AMurderAtMidnightGameMode::MoveKillerOff(AMurderAtMidnightPlayerController* Guest)
{
	if (!Guest || Guest != Killer)
	{
		return Guest != nullptr;
	}

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	Players.Remove(Guest);

	AMurderAtMidnightPlayerController* NewKiller = nullptr;
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (IsAlive(Player))
		{
			NewKiller = Player;
			break;
		}
	}
	if (!NewKiller && Players.Num() > 0)
	{
		NewKiller = Players[0];
	}
	if (!NewKiller)
	{
		return false;
	}

	AssignedAgendas.Remove(NewKiller);
	Killer = NewKiller;

	TArray<AMurderAtMidnightPlayerController*> Everyone;
	GatherPlayers(Everyone);
	TArray<AMurderAtMidnightPlayerController*> Candidates;
	for (AMurderAtMidnightPlayerController* Player : Everyone)
	{
		if (Player && Player != Killer)
		{
			Candidates.Add(Player);
		}
	}
	for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = FMath::RandRange(0, Index);
		Candidates.Swap(Index, SwapIndex);
	}

	Targets.Reset();
	const int32 TargetCount = TargetCountForLobby(Everyone.Num());
	for (int32 Index = 0; Index < TargetCount && Index < Candidates.Num(); ++Index)
	{
		Targets.Add(Candidates[Index]);
	}

	for (AMurderAtMidnightPlayerController* Player : Everyone)
	{
		SendPrivateRole(Player);
	}
	SendPrivateAgenda(NewKiller);
	UE_LOG(LogMurderAtMidnight, Log, TEXT("%s is the killer so %s can test an agenda."), *GetNameSafe(NewKiller), *GetNameSafe(Guest));
	return true;
}

void AMurderAtMidnightGameMode::SetTestAgenda(AMurderAtMidnightPlayerController* Who, const FString& RowName)
{
	if (!HasAuthority() || !Who)
	{
		return;
	}

	const FString Typed = RowName.TrimStartAndEnd();
	FName RowId = NAME_None;
	if (!Typed.IsEmpty())
	{
		RowId = FindAgendaRowId(Typed);
		if (RowId.IsNone())
		{
			Who->ClientInteractMessage(TEXT("That scenario is not in the project."));
			UE_LOG(LogMurderAtMidnight, Warning, TEXT("Test scenario %s was not found."), *Typed);
			return;
		}
	}

	TestAgendaRowId = RowId;
	TestAgendaPlayer = RowId.IsNone() ? nullptr : Who;

	if (!bRolesAssigned)
	{
		Who->ClientInteractMessage(RowId.IsNone()
			? TEXT("The evening will choose a scenario.")
			: FString::Printf(TEXT("The evening will use %s."), *RowId.ToString()));
		UE_LOG(LogMurderAtMidnight, Log, TEXT("Test scenario is %s."), RowId.IsNone() ? TEXT("cleared") : *RowId.ToString());
		return;
	}

	if (RowId.IsNone())
	{
		Who->ClientInteractMessage(TEXT("The next evening will choose a scenario."));
		UE_LOG(LogMurderAtMidnight, Log, TEXT("Test scenario is cleared."));
		return;
	}

	if (!MoveKillerOff(Who))
	{
		Who->ClientInteractMessage(TEXT("Add another player before pinning a scenario."));
		return;
	}

	AssignAgendas();
	Who->ClientInteractMessage(FString::Printf(TEXT("The evening is using %s."), *RowId.ToString()));
	UE_LOG(LogMurderAtMidnight, Log, TEXT("Pinned scenario %s."), *RowId.ToString());
}

void AMurderAtMidnightGameMode::SendPrivateAgenda(AMurderAtMidnightPlayerController* Controller)
{
	if (!HasAuthority() || !Controller)
	{
		return;
	}

	if (const FMurderAtMidnightAssignedAgenda* Assigned = AssignedAgendas.Find(Controller))
	{
		Controller->ClientReceiveAgendaState(ComposeAgendaText(*Assigned), Assigned->Grand.bComplete, ComposeAgendaHint(*Assigned));
		UE_LOG(LogMurderAtMidnight, Log, TEXT("Sent a private agenda to %s."), *GetNameSafe(Controller));
		return;
	}

	Controller->ClientReceiveAgendaState(FString(), false, FString());
}

void AMurderAtMidnightGameMode::NotifyItemPlaced(AMurderAtMidnightPlayerController* Who, FName InItemId, FName InPlaceId)
{
	if (!HasAuthority() || !Who)
	{
		return;
	}

	NotePlacement(Who, InItemId, InPlaceId);
}

void AMurderAtMidnightGameMode::NotifyItemInPlace(FName InItemId, FName InPlaceId)
{
	if (!HasAuthority() || InItemId.IsNone() || InPlaceId.IsNone())
	{
		return;
	}

	TArray<AMurderAtMidnightPlayerController*> Guests;
	for (const TPair<TObjectPtr<AMurderAtMidnightPlayerController>, FMurderAtMidnightAssignedAgenda>& Pair : AssignedAgendas)
	{
		if (Pair.Key)
		{
			Guests.Add(Pair.Key);
		}
	}

	for (AMurderAtMidnightPlayerController* Who : Guests)
	{
		NotePlacement(Who, InItemId, InPlaceId);
	}
}

void AMurderAtMidnightGameMode::NotifyUnlockWithItem(AMurderAtMidnightPlayerController* Who, FName InItemId)
{
	if (!HasAuthority() || !Who || InItemId.IsNone())
	{
		return;
	}

	ApplyOutcome(Who, EMurderAtMidnightAgendaConditionKind::UnlockWithItem, InItemId, NAME_None, nullptr, nullptr);
}

void AMurderAtMidnightGameMode::NotifyEnteredPlace(AMurderAtMidnightPlayerController* Who, FName InPlaceId)
{
	if (!HasAuthority() || !Who || InPlaceId.IsNone())
	{
		return;
	}

	ApplyOutcome(Who, EMurderAtMidnightAgendaConditionKind::EnterPlace, NAME_None, InPlaceId, nullptr, nullptr);
}

void AMurderAtMidnightGameMode::NotifyPlayedPattern(AMurderAtMidnightPlayerController* Who, const TArray<int32>& Offsets)
{
	if (!HasAuthority() || !Who || Offsets.Num() == 0)
	{
		return;
	}

	ApplyOutcome(Who, EMurderAtMidnightAgendaConditionKind::PlayPattern, NAME_None, NAME_None, &Offsets, nullptr);
}

void AMurderAtMidnightGameMode::NotifyPlayedNotes(AMurderAtMidnightPlayerController* Who, const TArray<int32>& Pitches)
{
	if (!HasAuthority() || !Who || Pitches.Num() == 0)
	{
		return;
	}

	ApplyOutcome(Who, EMurderAtMidnightAgendaConditionKind::PlayPattern, NAME_None, NAME_None, nullptr, &Pitches);
}

void AMurderAtMidnightGameMode::NotifyItemAcquired(AMurderAtMidnightPlayerController* Who, FName InItemId)
{
	if (!HasAuthority() || !Who || InItemId.IsNone())
	{
		return;
	}

	ApplyOutcome(Who, EMurderAtMidnightAgendaConditionKind::AcquireItem, InItemId, NAME_None, nullptr, nullptr);
}

void AMurderAtMidnightGameMode::CheckAgendaHints()
{
	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	for (TPair<TObjectPtr<AMurderAtMidnightPlayerController>, FMurderAtMidnightAssignedAgenda>& Pair : AssignedAgendas)
	{
		FMurderAtMidnightAssignedAgenda& Agenda = Pair.Value;
		if (!Pair.Key)
		{
			continue;
		}

		bool bSent = false;
		auto Consider = [&](FMurderAtMidnightQuestRuntime& Quest)
		{
			if (!Quest.bAvailable || Quest.bComplete || Quest.bHintSent || Quest.Hint.IsEmpty())
			{
				return;
			}
			if (Now - Quest.StartedAt < Quest.HintDelaySeconds)
			{
				return;
			}
			Quest.bHintSent = true;
			bSent = true;
		};

		Consider(Agenda.Grand);
		for (FMurderAtMidnightQuestRuntime& Clue : Agenda.Clues)
		{
			Consider(Clue);
		}
		if (bSent)
		{
			SendPrivateAgenda(Pair.Key);
			UE_LOG(LogMurderAtMidnight, Log, TEXT("Sent a private agenda hint."));
		}
	}
}

bool AMurderAtMidnightGameMode::IsAlive(const AMurderAtMidnightPlayerController* Controller) const
{
	const AMurderAtMidnightPlayerState* State = Controller ? Controller->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	return State && State->LifeState == EMurderAtMidnightLifeState::Alive;
}

int32 AMurderAtMidnightGameMode::CountLiving() const
{
	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	int32 Living = 0;
	for (const AMurderAtMidnightPlayerController* Player : Players)
	{
		if (IsAlive(Player))
		{
			Living++;
		}
	}
	return Living;
}

bool AMurderAtMidnightGameMode::AllAgendasComplete() const
{
	if (AssignedAgendas.Num() == 0)
	{
		return false;
	}

	for (const TPair<TObjectPtr<AMurderAtMidnightPlayerController>, FMurderAtMidnightAssignedAgenda>& Pair : AssignedAgendas)
	{
		if (!Pair.Value.Grand.bComplete)
		{
			return false;
		}
	}
	return true;
}

bool AMurderAtMidnightGameMode::HasLivingTarget() const
{
	for (const TObjectPtr<AMurderAtMidnightPlayerController>& Target : Targets)
	{
		if (IsAlive(Target))
		{
			return true;
		}
	}
	return false;
}

bool AMurderAtMidnightGameMode::IsGathering(EMurderAtMidnightPhase Phase) const
{
	return Phase == EMurderAtMidnightPhase::Arrival
		|| Phase == EMurderAtMidnightPhase::Dinner
		|| Phase == EMurderAtMidnightPhase::Garden;
}

void AMurderAtMidnightGameMode::TellPlayers(const FString& Message)
{
	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player)
		{
			Player->ClientInteractMessage(Message);
		}
	}
}

void AMurderAtMidnightGameMode::EndMatch(EMurderAtMidnightMatchResult Result, const FString& Announcement)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	UWorld* World = GetWorld();
	if (!HasAuthority() || !MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		return;
	}

	if (World)
	{
		World->GetTimerManager().ClearTimer(PhaseTimer);
	}

	Ballots.Empty();
	bMidnightVote = false;
	MatchState->FrozenClockMinute = MatchState->GetClockMinute();
	MatchState->MatchResult = Result;
	MatchState->bVoteOpen = false;
	MatchState->bVoteLocked = false;
	MatchState->Phase = EMurderAtMidnightPhase::Ended;
	MatchState->PhaseEndsAtServerTime = 0.0;
	MatchState->ForceNetUpdate();
	TellPlayers(Announcement);
	UE_LOG(LogMurderAtMidnight, Log, TEXT("Match ended: %s"), *Announcement);
}

void AMurderAtMidnightGameMode::CheckAgendaWin()
{
	if (AllAgendasComplete())
	{
		EndMatch(EMurderAtMidnightMatchResult::GuestsWin, TEXT("Every agenda is finished."));
	}
}

void AMurderAtMidnightGameMode::OpenVote(bool bAtMidnight)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		return;
	}

	Ballots.Empty();
	bMidnightVote = bAtMidnight;
	MatchState->bVoteOpen = true;
	MatchState->bVoteLocked = false;
	MatchState->ForceNetUpdate();
	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player)
		{
			Player->ClientReceiveVoteChoice(FString());
		}
	}

	TellPlayers(TEXT("A vote is open. Look at a living player and click."));
}

void AMurderAtMidnightGameMode::ResolveVoteIfReady()
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!MatchState || !MatchState->bVoteOpen)
	{
		return;
	}

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	TArray<AMurderAtMidnightPlayerController*> Living;
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (IsAlive(Player))
		{
			Living.Add(Player);
		}
	}

	if (Living.Num() == 0)
	{
		return;
	}

	for (AMurderAtMidnightPlayerController* Player : Living)
	{
		if (!Ballots.Contains(Player))
		{
			return;
		}
	}

	int32 VotesForKiller = 0;
	for (AMurderAtMidnightPlayerController* Player : Living)
	{
		const TObjectPtr<AMurderAtMidnightPlayerController>* Choice = Ballots.Find(Player);
		if (Choice && *Choice == Killer)
		{
			VotesForKiller++;
		}
	}

	const bool bMajority = VotesForKiller * 2 > Living.Num();
	Ballots.Empty();
	MatchState->bVoteOpen = false;

	if (bMajority)
	{
		EndMatch(EMurderAtMidnightMatchResult::GuestsWin, TEXT("The vote named the killer."));
		return;
	}

	if (bMidnightVote)
	{
		EndMatch(EMurderAtMidnightMatchResult::KillerWins, TEXT("The killer wins."));
		return;
	}

	bMidnightVote = false;
	MatchState->bVoteLocked = true;
	MatchState->ForceNetUpdate();
	TellPlayers(TEXT("The vote changed nothing."));
}

bool AMurderAtMidnightGameMode::TryCallVote(AMurderAtMidnightPlayerController* Who, FString& OutMessage)
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !Who || !MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}

	if (!IsAlive(Who))
	{
		OutMessage = TEXT("You cannot vote.");
		return false;
	}

	if (MatchState->bVoteOpen)
	{
		OutMessage = TEXT("A vote is already open.");
		return false;
	}

	if (MatchState->Phase == EMurderAtMidnightPhase::Hunt)
	{
		OutMessage = TEXT("Voting is closed.");
		return false;
	}

	if (MatchState->Phase == EMurderAtMidnightPhase::Resolution)
	{
		OutMessage = TEXT("The midnight vote cannot be called.");
		return false;
	}

	if (!IsGathering(MatchState->Phase))
	{
		OutMessage = TEXT("A vote waits for a gathering.");
		return false;
	}

	if (MatchState->bVoteLocked)
	{
		OutMessage = TEXT("Voting is locked until the next gathering.");
		return false;
	}

	if (CountLiving() < 2)
	{
		OutMessage = TEXT("Not enough living players to vote.");
		return false;
	}

	OpenVote(false);
	OutMessage = TEXT("You called a vote.");
	return true;
}

bool AMurderAtMidnightGameMode::TryCastVote(AMurderAtMidnightPlayerController* Who, AMurderAtMidnightPlayerController* Accused, FString& OutMessage)
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !Who || !Accused || !MatchState || !MatchState->bVoteOpen)
	{
		OutMessage = TEXT("No vote is open.");
		return false;
	}

	if (!IsAlive(Who) || !IsAlive(Accused))
	{
		OutMessage = TEXT("Look at a living player.");
		return false;
	}

	Ballots.Add(Who, Accused);
	const AMurderAtMidnightPlayerState* AccusedState = Accused->GetPlayerState<AMurderAtMidnightPlayerState>();
	const FString AccusedName = AccusedState ? AccusedState->GetPlayerName() : TEXT("someone");
	const FString ChoiceLine = FString::Printf(TEXT("You voted for: %s"), *AccusedName);
	Who->ClientReceiveVoteChoice(ChoiceLine);
	OutMessage = ChoiceLine;
	ResolveVoteIfReady();
	return true;
}

void AMurderAtMidnightGameMode::CheckEveningResult()
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !bRolesAssigned || !MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		return;
	}

	if (AllAgendasComplete())
	{
		EndMatch(EMurderAtMidnightMatchResult::GuestsWin, TEXT("Every agenda is finished."));
		return;
	}

	if (HasLivingTarget())
	{
		EndMatch(EMurderAtMidnightMatchResult::GuestsWin, TEXT("A target is still alive at midnight."));
		return;
	}

	if (CountLiving() >= 3)
	{
		OpenVote(true);
	}
}

void AMurderAtMidnightGameMode::StartPhase(EMurderAtMidnightPhase NewPhase)
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	UWorld* World = GetWorld();
	if (!MatchState || !World)
	{
		return;
	}

	Ballots.Empty();
	bMidnightVote = false;
	MatchState->bVoteOpen = false;
	MatchState->bVoteLocked = false;

	MatchState->Phase = NewPhase;
	MatchState->FrozenClockMinute = -1;
	const float Duration = GetPhaseDuration(NewPhase);
	const double Now = MatchState->GetServerWorldTimeSeconds();
	MatchState->PhaseStartedAtServerTime = Now;
	MatchState->PhaseDurationSeconds = Duration;
	MatchState->PhaseEndsAtServerTime = Duration > 0.0f ? Now + Duration : 0.0;
	MatchState->ForceNetUpdate();
	UE_LOG(LogMurderAtMidnight, Log, TEXT("Phase is now %d for %.0f seconds."), static_cast<int32>(NewPhase), Duration);

	World->GetTimerManager().ClearTimer(PhaseTimer);
	if (NewPhase == EMurderAtMidnightPhase::Hunt && Duration > 0.0f)
	{
		World->GetTimerManager().SetTimer(PhaseTimer, this, &AMurderAtMidnightGameMode::OnHuntTimer, Duration, false);
	}
	else if (Duration > 0.0f)
	{
		World->GetTimerManager().SetTimer(PhaseTimer, this, &AMurderAtMidnightGameMode::AdvancePhase, Duration, false);
	}

	if (NewPhase == EMurderAtMidnightPhase::Resolution)
	{
		CheckEveningResult();
	}

	RevealQuestsForPhase();
}

void AMurderAtMidnightGameMode::OnHuntTimer()
{
	EndMatch(EMurderAtMidnightMatchResult::GuestsWin, TEXT("The last target survived."));
}

void AMurderAtMidnightGameMode::StartHunt()
{
	AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		return;
	}

	if (MatchState->Phase == EMurderAtMidnightPhase::Hunt)
	{
		return;
	}

	const int32 EveningMinute = MatchState->GetClockMinute();
	StartPhase(EMurderAtMidnightPhase::Hunt);
	MatchState->FrozenClockMinute = EveningMinute;
	MatchState->ForceNetUpdate();

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player)
		{
			Player->ClientReceiveVoteChoice(FString());
		}
	}

	TellPlayers(TEXT("Only two living players remain."));
}

void AMurderAtMidnightGameMode::ConsiderLastPair(const AMurderAtMidnightPlayerController* AlreadyGone)
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!HasAuthority() || !bRolesAssigned || !MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		return;
	}

	if (MatchState->Phase == EMurderAtMidnightPhase::Hunt)
	{
		return;
	}

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	TArray<AMurderAtMidnightPlayerController*> Living;
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player != AlreadyGone && IsAlive(Player))
		{
			Living.Add(Player);
		}
	}

	if (Living.Num() != 2 || !Living.Contains(Killer))
	{
		return;
	}

	AMurderAtMidnightPlayerController* Guest = Living[0] == Killer ? Living[1] : Living[0];
	if (IsLivingTarget(Guest))
	{
		StartHunt();
		return;
	}

	EndMatch(EMurderAtMidnightMatchResult::KillerWins, TEXT("The last guest was never a target."));
}

bool AMurderAtMidnightGameMode::IsLivingTarget(const AMurderAtMidnightPlayerController* Controller) const
{
	return IsAlive(Controller) && Targets.Contains(Controller);
}

void AMurderAtMidnightGameMode::SkipToNextPhase()
{
	if (!HasAuthority())
	{
		return;
	}

	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!MatchState || MatchState->MatchResult != EMurderAtMidnightMatchResult::None)
	{
		return;
	}

	if (MatchState->Phase == EMurderAtMidnightPhase::WaitingForPlayers)
	{
		FString Message;
		StartEvening(nullptr, Message, true);
		return;
	}

	AdvancePhase();
}

void AMurderAtMidnightGameMode::AdvancePhase()
{
	const AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>();
	if (!MatchState)
	{
		return;
	}

	switch (MatchState->Phase)
	{
	case EMurderAtMidnightPhase::Arrival:
		StartPhase(EMurderAtMidnightPhase::Dinner);
		break;
	case EMurderAtMidnightPhase::Dinner:
		StartPhase(EMurderAtMidnightPhase::Garden);
		break;
	case EMurderAtMidnightPhase::Garden:
		StartPhase(EMurderAtMidnightPhase::Resolution);
		break;
	default:
		break;
	}
}

float AMurderAtMidnightGameMode::GetPhaseDuration(EMurderAtMidnightPhase Phase) const
{
	switch (Phase)
	{
	case EMurderAtMidnightPhase::Arrival: return ArrivalDurationSeconds;
	case EMurderAtMidnightPhase::Dinner: return DinnerDurationSeconds;
	case EMurderAtMidnightPhase::Garden: return GardenDurationSeconds;
	case EMurderAtMidnightPhase::Hunt: return HuntDurationSeconds;
	default: return 0.0f;
	}
}
