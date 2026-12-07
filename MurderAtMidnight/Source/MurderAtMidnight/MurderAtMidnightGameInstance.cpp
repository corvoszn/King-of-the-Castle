// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightGameInstance.h"

#include "MurderAtMidnightGameState.h"

UMurderAtMidnightGameInstance::UMurderAtMidnightGameInstance()
{
}

void UMurderAtMidnightGameInstance::Init()
{
	Super::Init();
	FrontState = EMurderAtMidnightFrontState::MainMenu;
	LocalMemberId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
}

void UMurderAtMidnightGameInstance::SetFrontState(EMurderAtMidnightFrontState NewState)
{
	FrontState = NewState;
}

void UMurderAtMidnightGameInstance::SetLobbyStatus(const FString& Line)
{
	LobbyStatus = Line;
}

void UMurderAtMidnightGameInstance::SetAwaitingLobby(bool bAwaiting)
{
	bAwaitingLobby = bAwaiting;
}

void UMurderAtMidnightGameInstance::NotifyLocalPlayerReady(UWorld* World)
{
	const AMurderAtMidnightGameState* MatchState = World ? World->GetGameState<AMurderAtMidnightGameState>() : nullptr;
	if (MatchState && MatchState->Phase != EMurderAtMidnightPhase::WaitingForPlayers)
	{
		FrontState = EMurderAtMidnightFrontState::InMatch;
		bAwaitingLobby = false;
	}
}
