// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightGameState.h"
#include "MurderAtMidnightQuest.generated.h"

/** A sentence and the outcomes that finish it. Grand quests and clue quests share this. */
UCLASS(BlueprintType, Abstract)
class MURDERATMIDNIGHT_API UMurderAtMidnightQuestDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = true))
	FText Body;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	EMurderAtMidnightAgendaPolicy Policy = EMurderAtMidnightAgendaPolicy::Any;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FMurderAtMidnightAgendaCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = true))
	FText Hint;

	/** Seconds before the hint. 0 uses the match default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "0.0"))
	float HintDelaySeconds = 0.0f;
};

/** The guests' win. One of these is chosen for the evening through a scenario. */
UCLASS(BlueprintType, meta = (DisplayName = "Grand Quest"))
class MURDERATMIDNIGHT_API UMurderAtMidnightGrandQuest : public UMurderAtMidnightQuestDefinition
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("GrandQuest"), GetFName());
	}
};

/** Optional. Finishing it does not finish the grand quest. The reward sentence lives on the scenario. */
UCLASS(BlueprintType, meta = (DisplayName = "Clue Quest"))
class MURDERATMIDNIGHT_API UMurderAtMidnightClueQuest : public UMurderAtMidnightQuestDefinition
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("ClueQuest"), GetFName());
	}
};

/** One legal spot for this scenario's target. The server picks one of these for the evening. */
USTRUCT(BlueprintType)
struct FMurderAtMidnightPlacementOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	FName PlacementId;

	/** For the author. Players do not see this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario", meta = (MultiLine = true))
	FText Note;
};

/** A clue template plus the sentence this scenario reveals when that player finishes it. */
USTRUCT(BlueprintType)
struct FMurderAtMidnightScenarioClue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	TObjectPtr<UMurderAtMidnightClueQuest> Clue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario", meta = (MultiLine = true))
	FText Reward;

	/** The clue is hidden until the evening reaches this phase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	EMurderAtMidnightPhase AvailableAt = EMurderAtMidnightPhase::Arrival;
};

/**
 * One valid evening: a grand quest, the places it may use, and the clues that may help.
 * Do not mix placements from one scenario with rewards from another.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Scenario Profile"))
class MURDERATMIDNIGHT_API UMurderAtMidnightScenarioProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	TObjectPtr<UMurderAtMidnightGrandQuest> GrandQuest;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	TArray<FMurderAtMidnightPlacementOption> Placements;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	TArray<FMurderAtMidnightScenarioClue> Clues;

	/** Higher is more likely. 0 is never chosen unless it is the only scenario. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario", meta = (ClampMin = "0"))
	int32 Weight = 1;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("Scenario"), GetFName());
	}
};
