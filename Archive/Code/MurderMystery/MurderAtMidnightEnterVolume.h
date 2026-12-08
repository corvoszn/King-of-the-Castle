// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MurderAtMidnightEnterVolume.generated.h"

class UBoxComponent;

/** A box in the level. A player who walks into it can finish an Enter a place agenda. */
UCLASS(meta = (DisplayName = "Enter Volume"))
class MURDERATMIDNIGHT_API AMurderAtMidnightEnterVolume : public AActor
{
	GENERATED_BODY()

public:
	AMurderAtMidnightEnterVolume();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnVolumeOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Place")
	TObjectPtr<UBoxComponent> Volume;

	/** Must match the agenda condition's Place Id. */
	UPROPERTY(EditAnywhere, Category = "Place")
	FName PlaceId;
};
