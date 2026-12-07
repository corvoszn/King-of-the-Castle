// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightInventoryComponent.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "MurderAtMidnightPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"

UMurderAtMidnightInventoryComponent::UMurderAtMidnightInventoryComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
	Slots.SetNum(SlotCount);
}

bool UMurderAtMidnightInventoryComponent::HasItem(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return false;
	}

	for (const TObjectPtr<UMurderAtMidnightInteractableComponent>& Slot : Slots)
	{
		if (Slot && Slot->GetItemId() == ItemId)
		{
			return true;
		}
	}

	if (QuestTrophy && QuestTrophy->GetItemId() == ItemId)
	{
		return true;
	}

	return HeldObject && HeldObject->GetItemId() == ItemId;
}

FString UMurderAtMidnightInventoryComponent::GetCarriedLabel() const
{
	if (HeldObject && HeldObject->IsWeapon() && !bHeldIsTelekinetic)
	{
		return TEXT("a weapon");
	}

	if (HasItem(FName(TEXT("CabinetKey"))))
	{
		return TEXT("a key");
	}

	if (HeldObject && !HeldObject->GetItemId().IsNone())
	{
		return HeldObject->GetItemId().ToString();
	}

	return TEXT("nothing");
}

UMurderAtMidnightInteractableComponent* UMurderAtMidnightInventoryComponent::GetSlot(int32 Index) const
{
	return Slots.IsValidIndex(Index) ? Slots[Index].Get() : nullptr;
}

int32 UMurderAtMidnightInventoryComponent::SlotOf(const UMurderAtMidnightInteractableComponent* Object) const
{
	if (!Object)
	{
		return INDEX_NONE;
	}

	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Slots[Index] == Object)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

bool UMurderAtMidnightInventoryComponent::IsUnstoredHold() const
{
	return HeldObject && bHeldIsTelekinetic && SlotOf(HeldObject) == INDEX_NONE && !HeldObject->IsQuestTrophy();
}

void UMurderAtMidnightInventoryComponent::BroadcastChange()
{
	OnInventoryChanged.Broadcast();
}

void UMurderAtMidnightInventoryComponent::OnRep_Inventory()
{
	BroadcastChange();
}

void UMurderAtMidnightInventoryComponent::ClearHeld()
{
	HeldObject = nullptr;
	bHeldIsTelekinetic = false;
}

FVector UMurderAtMidnightInventoryComponent::DropPoint(AMurderAtMidnightCharacter* Who) const
{
	if (!Who)
	{
		return FVector::ZeroVector;
	}

	const FVector Aim = Who->GetControlRotation().Vector().GetSafeNormal2D();
	FVector Point = Who->GetActorLocation() + Aim * 120.0f;
	if (const UCapsuleComponent* Capsule = Who->GetCapsuleComponent())
	{
		Point.Z = Who->GetActorLocation().Z - Capsule->GetScaledCapsuleHalfHeight() + 36.0f;
	}
	return Point;
}

void UMurderAtMidnightInventoryComponent::HideTrophy(AMurderAtMidnightCharacter* Who)
{
	if (!bShowingQuest || !QuestTrophy)
	{
		bShowingQuest = false;
		return;
	}

	bShowingQuest = false;
	if (HeldObject == QuestTrophy)
	{
		ClearHeld();
	}
	QuestTrophy->HideForInventory(Who);
}

void UMurderAtMidnightInventoryComponent::StowHeldToItsSlot(AMurderAtMidnightCharacter* Who)
{
	if (!HeldObject || HeldObject->IsQuestTrophy())
	{
		return;
	}

	const int32 Index = SlotOf(HeldObject);
	UMurderAtMidnightInteractableComponent* Object = HeldObject;
	ClearHeld();
	if (Index != INDEX_NONE)
	{
		Object->HideForInventory(Who);
	}
}

bool UMurderAtMidnightInventoryComponent::AcquireWorldObject(AMurderAtMidnightCharacter* Who, UMurderAtMidnightInteractableComponent* Object, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !Object)
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}

	if (Object->IsQuestTrophy() || Object->IsCarried())
	{
		OutMessage = Object->IsCarried() ? TEXT("Someone is already holding that.") : TEXT("The server refused that.");
		return false;
	}

	if (!Object->GetItemId().IsNone())
	{
		for (const TObjectPtr<UMurderAtMidnightInteractableComponent>& Slot : Slots)
		{
			if (Slot && Slot->GetItemId() == Object->GetItemId())
			{
				OutMessage = TEXT("You already have that.");
				return false;
			}
		}
	}

	if (bShowingQuest)
	{
		HideTrophy(Who);
	}

	if (HeldObject && HeldObject != Object)
	{
		FString DropMessage;
		if (!DropHeld(Who, DropPoint(Who), DropMessage))
		{
			OutMessage = DropMessage;
			return false;
		}
	}

	SelectedSlot = -1;
	HeldObject = Object;
	bHeldIsTelekinetic = true;
	Object->BeginTelekineticHold(Who);
	BroadcastChange();

	if (!Object->GetItemId().IsNone())
	{
		if (AMurderAtMidnightGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr)
		{
			if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(Who->GetController()))
			{
				Mode->NotifyItemAcquired(Controller, Object->GetItemId());
			}
		}
	}

	OutMessage = Object->IsRagdollBody() ? TEXT("You picked up the body.") : TEXT("You picked it up.");
	return true;
}

bool UMurderAtMidnightInventoryComponent::AcquireQuestItem(AMurderAtMidnightCharacter* Who, UMurderAtMidnightInteractableComponent* Object, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !Object)
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}

	if (Object->IsQuestTrophy() || Object->IsCarried())
	{
		OutMessage = Object->IsCarried() ? TEXT("Someone is already holding that.") : TEXT("The server refused that.");
		return false;
	}

	if (QuestTrophy)
	{
		OutMessage = TEXT("You already have a quest item.");
		return false;
	}

	QuestTrophy = Object;
	Object->MarkQuestTrophy();
	Object->HideForInventory(Who);
	BroadcastChange();

	if (!Object->GetItemId().IsNone())
	{
		if (AMurderAtMidnightGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr)
		{
			if (AMurderAtMidnightPlayerController* Controller = Cast<AMurderAtMidnightPlayerController>(Who->GetController()))
			{
				Mode->NotifyItemAcquired(Controller, Object->GetItemId());
			}
		}
	}

	OutMessage = TEXT("You took the quest item.");
	return true;
}

bool UMurderAtMidnightInventoryComponent::SelectSlot(AMurderAtMidnightCharacter* Who, int32 Index, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !Slots.IsValidIndex(Index))
	{
		OutMessage = TEXT("The server refused that.");
		return false;
	}

	if (IsUnstoredHold())
	{
		UMurderAtMidnightInteractableComponent* Incoming = HeldObject;
		if (!Incoming->CanStore())
		{
			OutMessage = TEXT("That cannot be stored.");
			return false;
		}

		if (!Incoming->GetItemId().IsNone())
		{
			for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
			{
				if (SlotIndex != Index && Slots[SlotIndex] && Slots[SlotIndex]->GetItemId() == Incoming->GetItemId())
				{
					OutMessage = TEXT("You already have that.");
					return false;
				}
			}
		}

		UMurderAtMidnightInteractableComponent* Outgoing = Slots[Index];
		Slots[Index] = Incoming;
		SelectedSlot = Index;
		if (!Outgoing)
		{
			bHeldIsTelekinetic = false;
			Incoming->BeginHandHold(Who);
			OutMessage = TEXT("You stored it.");
		}
		else
		{
			HeldObject = Outgoing;
			bHeldIsTelekinetic = true;
			Incoming->HideForInventory(Who);
			Outgoing->BeginTelekineticHold(Who);
			OutMessage = TEXT("You swapped it.");
		}

		BroadcastChange();
		return true;
	}

	if (bShowingQuest)
	{
		HideTrophy(Who);
	}
	else
	{
		StowHeldToItsSlot(Who);
	}

	SelectedSlot = Index;
	if (UMurderAtMidnightInteractableComponent* Stored = Slots[Index])
	{
		HeldObject = Stored;
		bHeldIsTelekinetic = false;
		Stored->BeginHandHold(Who);
	}
	else
	{
		ClearHeld();
	}

	BroadcastChange();
	OutMessage = Slots[Index] ? TEXT("You took it in hand.") : TEXT("Empty hands.");
	return true;
}

bool UMurderAtMidnightInventoryComponent::UnstoreHeld(AMurderAtMidnightCharacter* Who, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !HeldObject)
	{
		OutMessage = TEXT("You are not holding anything.");
		return false;
	}

	if (HeldObject->IsQuestTrophy() || bShowingQuest)
	{
		OutMessage = TEXT("That stays in your hand.");
		return false;
	}

	const int32 Index = SlotOf(HeldObject);
	if (Index == INDEX_NONE)
	{
		OutMessage = TEXT("You are not holding anything.");
		return false;
	}

	Slots[Index] = nullptr;
	SelectedSlot = -1;
	bHeldIsTelekinetic = true;
	HeldObject->BeginTelekineticHold(Who);
	BroadcastChange();
	OutMessage = TEXT("You took it out.");
	return true;
}

bool UMurderAtMidnightInventoryComponent::DropHeld(AMurderAtMidnightCharacter* Who, const FVector& WorldLocation, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !HeldObject)
	{
		OutMessage = TEXT("You are not holding anything.");
		return false;
	}

	if (HeldObject->IsQuestTrophy())
	{
		OutMessage = TEXT("You cannot drop that.");
		return false;
	}

	UMurderAtMidnightInteractableComponent* Object = HeldObject;
	const int32 Index = SlotOf(Object);
	if (Index != INDEX_NONE)
	{
		Slots[Index] = nullptr;
	}
	ClearHeld();
	const bool bDropped = Object->ServerDrop(Who, WorldLocation, OutMessage);
	BroadcastChange();
	return bDropped;
}

bool UMurderAtMidnightInventoryComponent::ThrowHeld(AMurderAtMidnightCharacter* Who, const FVector& AimDirection, float HoldSeconds, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !HeldObject)
	{
		OutMessage = TEXT("You are not holding anything.");
		return false;
	}

	if (HeldObject->IsQuestTrophy() || !HeldObject->CanThrow())
	{
		OutMessage = TEXT("You cannot throw that.");
		return false;
	}

	UMurderAtMidnightInteractableComponent* Object = HeldObject;
	const int32 Index = SlotOf(Object);
	if (Index != INDEX_NONE)
	{
		Slots[Index] = nullptr;
	}
	ClearHeld();
	const bool bThrown = Object->ServerThrow(Who, AimDirection, HoldSeconds, OutMessage);
	BroadcastChange();
	return bThrown;
}

bool UMurderAtMidnightInventoryComponent::ToggleQuestTrophy(AMurderAtMidnightCharacter* Who, FString& OutMessage)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !QuestTrophy)
	{
		OutMessage = TEXT("You have no quest item.");
		return false;
	}

	if (bShowingQuest)
	{
		HideTrophy(Who);
		if (Slots.IsValidIndex(SelectedSlot) && Slots[SelectedSlot])
		{
			HeldObject = Slots[SelectedSlot];
			bHeldIsTelekinetic = false;
			HeldObject->BeginHandHold(Who);
		}
		OutMessage = TEXT("You put the quest item away.");
		BroadcastChange();
		return true;
	}

	if (IsUnstoredHold())
	{
		OutMessage = TEXT("Store what you are holding first.");
		return false;
	}

	StowHeldToItsSlot(Who);
	bShowingQuest = true;
	HeldObject = QuestTrophy;
	bHeldIsTelekinetic = false;
	QuestTrophy->BeginHandHold(Who);
	OutMessage = TEXT("You held out the quest item.");
	BroadcastChange();
	return true;
}

bool UMurderAtMidnightInventoryComponent::GiveQuestTrophy(AMurderAtMidnightCharacter* Who, UMurderAtMidnightInteractableComponent* Trophy)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who || !Trophy || QuestTrophy)
	{
		return false;
	}

	QuestTrophy = Trophy;
	Trophy->MarkQuestTrophy();
	Trophy->HideForInventory(Who);
	BroadcastChange();
	return true;
}

void UMurderAtMidnightInventoryComponent::ForgetHeld(UMurderAtMidnightInteractableComponent* Object)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Object || HeldObject != Object)
	{
		return;
	}

	ClearHeld();
	BroadcastChange();
}

void UMurderAtMidnightInventoryComponent::ReleaseAll(AMurderAtMidnightCharacter* Who)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Who)
	{
		return;
	}

	if (bShowingQuest)
	{
		HideTrophy(Who);
	}

	const FVector Point = DropPoint(Who);
	TArray<UMurderAtMidnightInteractableComponent*> Dropping;
	for (const TObjectPtr<UMurderAtMidnightInteractableComponent>& Slot : Slots)
	{
		if (Slot)
		{
			Dropping.Add(Slot);
		}
	}
	if (HeldObject && !HeldObject->IsQuestTrophy() && SlotOf(HeldObject) == INDEX_NONE)
	{
		Dropping.Add(HeldObject);
	}

	for (UMurderAtMidnightInteractableComponent* Object : Dropping)
	{
		const int32 Index = SlotOf(Object);
		if (Index != INDEX_NONE)
		{
			Slots[Index] = nullptr;
		}
		if (HeldObject == Object)
		{
			ClearHeld();
		}
		FString Message;
		Object->ServerDrop(Who, Point, Message, false);
	}

	BroadcastChange();
}

void UMurderAtMidnightInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UMurderAtMidnightInventoryComponent, Slots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMurderAtMidnightInventoryComponent, SelectedSlot, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMurderAtMidnightInventoryComponent, QuestTrophy, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMurderAtMidnightInventoryComponent, bShowingQuest, COND_OwnerOnly);
	DOREPLIFETIME(UMurderAtMidnightInventoryComponent, HeldObject);
	DOREPLIFETIME(UMurderAtMidnightInventoryComponent, bHeldIsTelekinetic);
}
