// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightGameState.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "MurderAtMidnightPlayerSpawn.h"
#include "GameFramework/PlayerState.h"
#include "MurderAtMidnight.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightHUD.h"
#include "MurderAtMidnightPlayerController.h"
#include "MurderAtMidnightPlayerState.h"
#include "GameFramework/Pawn.h"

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
	Super::Logout(Exiting);
}

void AMurderAtMidnightGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	AssignPublicName(NewPlayer);

	if (bEveningStarted)
	{
		MarkAlive(NewPlayer);
	}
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
	bEveningStarted = true;
	if (AMurderAtMidnightGameState* MatchState = GetGameState<AMurderAtMidnightGameState>())
	{
		MatchState->bSessionStarted = true;
		PublishLobby();
	}

	TArray<AMurderAtMidnightPlayerController*> Players;
	GatherPlayers(Players);
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		MarkAlive(Player);
	}

	OutMessage = TEXT("The session has started.");
	for (AMurderAtMidnightPlayerController* Player : Players)
	{
		if (Player)
		{
			Player->ClientInteractMessage(OutMessage);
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

void AMurderAtMidnightGameMode::MarkAlive(AController* Controller)
{
	AMurderAtMidnightPlayerState* State = Controller ? Controller->GetPlayerState<AMurderAtMidnightPlayerState>() : nullptr;
	if (State && State->LifeState == EMurderAtMidnightLifeState::InLobby)
	{
		State->SetLifeState(EMurderAtMidnightLifeState::Alive);
	}
}

bool AMurderAtMidnightGameMode::TryMurder(AMurderAtMidnightPlayerController* Attacker, AMurderAtMidnightPlayerController* Victim, FString& OutMessage)
{
	if (!HasAuthority() || !bEveningStarted || !Attacker || !Victim || Attacker == Victim)
	{
		OutMessage = TEXT("The server refused that.");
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

	VictimState->SetLifeState(EMurderAtMidnightLifeState::Dead);
	Victim->SetIgnoreMoveInput(true);
	Victim->ClientInteractMessage(TEXT("You are dead."));

	const FString VictimName = VictimState->GetPlayerName();
	OutMessage = FString::Printf(TEXT("%s is dead."), *VictimName);
	UE_LOG(LogMurderAtMidnight, Log, TEXT("%s is dead."), *VictimName);
	return true;
}
