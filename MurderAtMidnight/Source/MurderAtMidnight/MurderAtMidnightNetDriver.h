// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "NetDriverEOS.h"
#include "MurderAtMidnightNetDriver.generated.h"

/** Uses an IP listen server until this play session has signed into EOS. */
UCLASS()
class UMurderAtMidnightNetDriver : public UNetDriverEOS
{
	GENERATED_BODY()

public:
	virtual bool InitListen(FNetworkNotify* InNotify, FURL& LocalURL, bool bReuseAddressAndPort, FString& Error) override;
};
