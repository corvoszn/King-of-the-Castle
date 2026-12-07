// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MurderAtMidnightHUD.generated.h"

/** Present so the game mode has a HUD class. The phase clock is the on-screen widget, not this HUD. */
UCLASS()
class MURDERATMIDNIGHT_API AMurderAtMidnightHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
