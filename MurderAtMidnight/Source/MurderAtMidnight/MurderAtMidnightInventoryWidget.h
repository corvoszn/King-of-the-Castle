// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MurderAtMidnightInventoryWidget.generated.h"

class UBorder;
class UImage;
class UMurderAtMidnightInventoryComponent;

/**
 * Three ordinary slots and a separate quest box.
 * A Widget Blueprint child owns the layout. These names are the ones it binds:
 * Slot1, Slot2, Slot3, Slot1Icon, Slot2Icon, Slot3Icon, QuestSlot, QuestIcon.
 * With no Blueprint, a plain strip is built so the match can still be played.
 */
UCLASS()
class MURDERATMIDNIGHT_API UMurderAtMidnightInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void RefreshFrom(UMurderAtMidnightInventoryComponent* Inventory);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Colour of the inner rim on the selected slot. The box fill stays as you painted it. */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	FLinearColor SelectedColour = FLinearColor(0.45f, 0.9f, 0.45f, 1.0f);

	/** Thickness of that rim, in slate units. */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "1"))
	float RimThickness = 3.0f;

private:
	UFUNCTION()
	void HandleInventoryChanged();

	void ResolveNamedWidgets();
	void EnsureFallback();
	void RememberFrame(UBorder* Frame);
	UImage* EnsureSlotIcon(UBorder* Frame, TObjectPtr<UImage>& SlotIcon);
	void ApplyFrame(UBorder* Frame, TObjectPtr<UImage>& SlotIcon, bool bSelected, class UTexture2D* Picture);

	TMap<TObjectPtr<UBorder>, FSlateBrush> OriginalBrushes;
	TMap<TObjectPtr<UBorder>, FLinearColor> OriginalColours;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Slot1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Slot2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Slot3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Slot1Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Slot2Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Slot3Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> QuestSlot;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> QuestIcon;

	UPROPERTY()
	TObjectPtr<UMurderAtMidnightInventoryComponent> BoundInventory;
};
