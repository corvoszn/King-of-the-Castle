// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MurderAtMidnightQuestPlacement.generated.h"

class UArrowComponent;
class UStaticMeshComponent;

/**
 * An editor marker for one quest spot.
 * The marker itself is hidden during play. When the evening chooses this Placement Id,
 * the server spawns Spawn Actor at the marker.
 * Leave Placement Id empty and the actor spawns every evening.
 */
UCLASS(meta = (DisplayName = "Quest Placement"))
class MURDERATMIDNIGHT_API AMurderAtMidnightQuestPlacement : public AActor
{
	GENERATED_BODY()

public:
	AMurderAtMidnightQuestPlacement();

	FName GetPlacementId() const { return PlacementId; }
	void ApplyActive(bool bActive);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Quest")
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(VisibleAnywhere, Category = "Quest")
	TObjectPtr<UArrowComponent> Arrow;

	/** Matches a placement id on the scenario. Empty means this spot is used every evening. */
	UPROPERTY(EditAnywhere, Category = "Quest")
	FName PlacementId;

	/** Spawned at this marker when the spot is in play. Set this to BP_Egg. */
	UPROPERTY(EditAnywhere, Category = "Quest")
	TSubclassOf<AActor> SpawnActor;

	/** Written onto the spawned object's pickup, when set. The quest acquires this item id. */
	UPROPERTY(EditAnywhere, Category = "Quest")
	FName ItemId;

	UPROPERTY(Transient)
	TObjectPtr<AActor> SpawnedActor;

	void SpawnChosenActor();
	void ClearSpawnedActor();
};
