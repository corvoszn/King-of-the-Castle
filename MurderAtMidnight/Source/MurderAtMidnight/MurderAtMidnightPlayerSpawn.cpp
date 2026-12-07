// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightPlayerSpawn.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"

AMurderAtMidnightPlayerSpawn::AMurderAtMidnightPlayerSpawn()
{
	PrimaryActorTick.bCanEverTick = false;
	SetIsSpatiallyLoaded(false);

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	Arrow->SetupAttachment(Root);
	Arrow->SetArrowColor(FLinearColor(0.2f, 0.85f, 0.35f));
	Arrow->ArrowLength = 120.0f;
	Arrow->ArrowSize = 2.0f;
}
