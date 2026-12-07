// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MurderAtMidnightPlayerSpawn.generated.h"

class UArrowComponent;

/**
 * A place a player can appear. Drag it in the level and set Slot.
 * Slot 1 is the first player, slot 2 the next, and so on.
 * The arrow is the way they face.
 */
UCLASS()
class MURDERATMIDNIGHT_API AMurderAtMidnightPlayerSpawn : public AActor
{
	GENERATED_BODY()

public:
	AMurderAtMidnightPlayerSpawn();

	int32 GetSlot() const { return Slot; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Spawn")
	TObjectPtr<UArrowComponent> Arrow;

	/** 1 is the first player. Use a different number for each spawn. */
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "1"))
	int32 Slot = 1;
};
