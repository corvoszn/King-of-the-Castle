// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MurderAtMidnightPiano.generated.h"

class AMurderAtMidnightCharacter;
class UBoxComponent;
class UPrimitiveComponent;

/** A piano. E on a named key plays that pitch while the player stands in the reach box. */
UCLASS(meta = (DisplayName = "Piano"))
class MURDERATMIDNIGHT_API AMurderAtMidnightPiano : public AActor
{
	GENERATED_BODY()

public:
	AMurderAtMidnightPiano();

	/** The actor that was hit, or an actor it is attached to. */
	static AMurderAtMidnightPiano* FindFromActor(AActor* HitActor);

	/**
	 * Server only. One press of E.
	 * Returns false when the crosshair is not on one of this piano's keys.
	 */
	bool ServerPressKey(AMurderAtMidnightCharacter* Who, UPrimitiveComponent* HitComponent, FString& OutMessage);

protected:
	virtual void BeginPlay() override;

private:
	void CollectKeys();
	void RegisterKey(UPrimitiveComponent* Key, int32 Pitch);
	bool FindPitch(const UPrimitiveComponent* HitComponent, int32& OutPitch) const;
	static bool ResolvePitch(const AActor* Actor, const UPrimitiveComponent* Component, int32& OutPitch);
	static bool ParsePitch(const FString& Name, int32& OutPitch);

	UPROPERTY(VisibleAnywhere, Category = "Piano")
	TObjectPtr<USceneComponent> Root;

	/** Standing area. The player has to be inside it to play. Move and scale this in the level. */
	UPROPERTY(VisibleAnywhere, Category = "Piano")
	TObjectPtr<UBoxComponent> Reach;

	/** Server only. Hit component to pitch. Not replicated. */
	TMap<TObjectPtr<UPrimitiveComponent>, int32> KeyPitches;

	/** Server only. Recent pitches for the player who pressed the keys. Not replicated. */
	TMap<TObjectPtr<APlayerController>, TArray<int32>> PlayedNotes;

	bool bKeysCollected = false;
};
