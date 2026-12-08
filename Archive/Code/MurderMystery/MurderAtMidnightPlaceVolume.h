// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MurderAtMidnightPlaceVolume.generated.h"

class UBoxComponent;

/** A box in the level. Letting go of an object inside it can finish a Place an object agenda. */
UCLASS(meta = (DisplayName = "Place Volume"))
class MURDERATMIDNIGHT_API AMurderAtMidnightPlaceVolume : public AActor
{
	GENERATED_BODY()

public:
	AMurderAtMidnightPlaceVolume();

	FName GetPlaceId() const { return PlaceId; }
	bool ContainsPoint(const FVector& Point) const;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnVolumeOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Place")
	TObjectPtr<UBoxComponent> Volume;

	/** Must match the agenda row's Place Id. The stew is StewPot. */
	UPROPERTY(EditAnywhere, Category = "Place")
	FName PlaceId;
};
