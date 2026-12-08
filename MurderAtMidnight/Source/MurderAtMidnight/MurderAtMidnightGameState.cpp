// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightGameState.h"
#include "Net/UnrealNetwork.h"

AMurderAtMidnightGameState::AMurderAtMidnightGameState()
{
}

void AMurderAtMidnightGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMurderAtMidnightGameState, LobbyCode);
	DOREPLIFETIME(AMurderAtMidnightGameState, bLobbyOpen);
	DOREPLIFETIME(AMurderAtMidnightGameState, bSessionStarted);
	DOREPLIFETIME(AMurderAtMidnightGameState, LobbyMembers);
}
