// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MurderAtMidnightInventoryComponent.generated.h"

class AMurderAtMidnightCharacter;
class UMurderAtMidnightInteractableComponent;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMurderAtMidnightInventoryChanged);

/**
 * Three private slots, one held object, and one quest trophy.
 * Slot contents replicate to the owner only. The held object is public because it is visible.
 * Only the server writes the list.
 */
UCLASS(ClassGroup = (Match), meta = (BlueprintSpawnableComponent))
class MURDERATMIDNIGHT_API UMurderAtMidnightInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 3;

	UMurderAtMidnightInventoryComponent();

	bool HasItem(FName ItemId) const;
	FString GetCarriedLabel() const;

	UMurderAtMidnightInteractableComponent* GetSlot(int32 Index) const;
	int32 GetSelectedSlot() const { return SelectedSlot; }
	UMurderAtMidnightInteractableComponent* GetHeld() const { return HeldObject; }
	bool IsHeldTelekinetic() const { return bHeldIsTelekinetic; }
	UMurderAtMidnightInteractableComponent* GetQuestTrophy() const { return QuestTrophy; }
	bool IsShowingQuest() const { return bShowingQuest; }
	int32 SlotOf(const UMurderAtMidnightInteractableComponent* Object) const;

	/** Server only. World E. The object floats, and no slot is selected. */
	bool AcquireWorldObject(AMurderAtMidnightCharacter* Who, UMurderAtMidnightInteractableComponent* Object, FString& OutMessage);

	/** Server only. E on a quest item. It goes straight into the quest slot. */
	bool AcquireQuestItem(AMurderAtMidnightCharacter* Who, UMurderAtMidnightInteractableComponent* Object, FString& OutMessage);

	/** Server only. Keys 1, 2, 3 and the wheel. Stores a floating world object, or equips a slot. */
	bool SelectSlot(AMurderAtMidnightCharacter* Who, int32 Index, FString& OutMessage);

	/** Server only. E with nothing valid under the crosshair. Takes a slotted object back out into telekinetic hold. */
	bool UnstoreHeld(AMurderAtMidnightCharacter* Who, FString& OutMessage);

	/** Server only. */
	bool DropHeld(AMurderAtMidnightCharacter* Who, const FVector& WorldLocation, FString& OutMessage);

	/** Server only. */
	bool ThrowHeld(AMurderAtMidnightCharacter* Who, const FVector& AimDirection, float HoldSeconds, FString& OutMessage);

	/** Server only. Q. Shows or hides the quest trophy in the right hand. */
	bool ToggleQuestTrophy(AMurderAtMidnightCharacter* Who, FString& OutMessage);

	/** Server only. Awarded when the grand quest is completed. */
	bool GiveQuestTrophy(AMurderAtMidnightCharacter* Who, UMurderAtMidnightInteractableComponent* Trophy);

	/** Server only. Drops ordinary objects. The trophy stays owned. */
	void ReleaseAll(AMurderAtMidnightCharacter* Who);

	/** Server only. A pickup that never finished no longer counts as held. */
	void ForgetHeld(UMurderAtMidnightInteractableComponent* Object);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FMurderAtMidnightInventoryChanged OnInventoryChanged;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Inventory();

	void BroadcastChange();
	bool IsUnstoredHold() const;
	void StowHeldToItsSlot(AMurderAtMidnightCharacter* Who);
	void HideTrophy(AMurderAtMidnightCharacter* Who);
	void ClearHeld();
	FVector DropPoint(AMurderAtMidnightCharacter* Who) const;

	/** Owner only. Empty entries are empty slots. */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	TArray<TObjectPtr<UMurderAtMidnightInteractableComponent>> Slots;

	/** Owner only. -1 is the neutral state, with no green outline. */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	int32 SelectedSlot = -1;

	/** Owner only. */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	TObjectPtr<UMurderAtMidnightInteractableComponent> QuestTrophy;

	/** Owner only. */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	bool bShowingQuest = false;

	/** Everyone. The object in the hand or floating in front. Null when it is only stored. */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	TObjectPtr<UMurderAtMidnightInteractableComponent> HeldObject;

	/** Everyone. True when Held Object is in telekinetic hold. */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	bool bHeldIsTelekinetic = false;
};
