// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightNetDriver.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

bool UMurderAtMidnightNetDriver::InitListen(FNetworkNotify* InNotify, FURL& LocalURL, bool bReuseAddressAndPort, FString& Error)
{
	bool bSignedIn = false;
	if (IOnlineSubsystem* Online = Online::GetSubsystem(FindWorld(), TEXT("EOS")))
	{
		if (IOnlineIdentityPtr Identity = Online->GetIdentityInterface())
		{
			bSignedIn = Identity->GetLoginStatus(0) == ELoginStatus::LoggedIn;
		}
	}

	if (!bSignedIn && !LocalURL.HasOption(TEXT("bUseIPSockets")))
	{
		LocalURL.AddOption(TEXT("bUseIPSockets"));
	}

	return Super::InitListen(InNotify, LocalURL, bReuseAddressAndPort, Error);
}
