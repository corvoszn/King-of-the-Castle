// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightInventoryWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "MurderAtMidnightInventoryComponent.h"
#include "MurderAtMidnightPlayerController.h"
#include "Engine/Texture2D.h"

void UMurderAtMidnightInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ResolveNamedWidgets();
	EnsureFallback();
}

void UMurderAtMidnightInventoryWidget::ResolveNamedWidgets()
{
	if (!WidgetTree)
	{
		return;
	}

	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		const FString Name = Widget->GetName();
		auto Matches = [&Name](const TCHAR* Expected)
		{
			return Name.Equals(Expected, ESearchCase::IgnoreCase);
		};

		if (UBorder* Border = Cast<UBorder>(Widget))
		{
			if (Matches(TEXT("Slot1"))) { Slot1 = Border; }
			else if (Matches(TEXT("Slot2"))) { Slot2 = Border; }
			else if (Matches(TEXT("Slot3"))) { Slot3 = Border; }
			else if (Matches(TEXT("QuestSlot"))) { QuestSlot = Border; }
		}
		else if (UImage* Image = Cast<UImage>(Widget))
		{
			if (Matches(TEXT("Slot1Icon"))) { Slot1Icon = Image; }
			else if (Matches(TEXT("Slot2Icon"))) { Slot2Icon = Image; }
			else if (Matches(TEXT("Slot3Icon"))) { Slot3Icon = Image; }
			else if (Matches(TEXT("QuestIcon"))) { QuestIcon = Image; }
		}
	});
}

void UMurderAtMidnightInventoryWidget::EnsureFallback()
{
	if (Slot1 || !WidgetTree)
	{
		return;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InventoryRow"));
	WidgetTree->RootWidget = Row;

	auto MakeBox = [this, Row](const TCHAR* BorderName, const TCHAR* IconName, TObjectPtr<UBorder>& OutBorder, TObjectPtr<UImage>& OutIcon)
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(72.0f);
		Size->SetHeightOverride(72.0f);
		OutBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), BorderName);
		OutIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), IconName);
		OutBorder->SetContent(OutIcon);
		Size->SetContent(OutBorder);
		if (UHorizontalBoxSlot* Slot = Row->AddChildToHorizontalBox(Size))
		{
			Slot->SetPadding(FMargin(6.0f));
		}
	};

	MakeBox(TEXT("Slot1"), TEXT("Slot1Icon"), Slot1, Slot1Icon);
	MakeBox(TEXT("Slot2"), TEXT("Slot2Icon"), Slot2, Slot2Icon);
	MakeBox(TEXT("Slot3"), TEXT("Slot3Icon"), Slot3, Slot3Icon);
	MakeBox(TEXT("QuestSlot"), TEXT("QuestIcon"), QuestSlot, QuestIcon);
}

void UMurderAtMidnightInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AMurderAtMidnightPlayerController* Controller = GetOwningPlayer<AMurderAtMidnightPlayerController>())
	{
		if (AMurderAtMidnightCharacter* Body = Cast<AMurderAtMidnightCharacter>(Controller->GetPawn()))
		{
			RefreshFrom(Body->GetInventory());
		}
	}
}

void UMurderAtMidnightInventoryWidget::NativeDestruct()
{
	if (BoundInventory)
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UMurderAtMidnightInventoryWidget::HandleInventoryChanged);
		BoundInventory = nullptr;
	}
	Super::NativeDestruct();
}

void UMurderAtMidnightInventoryWidget::RefreshFrom(UMurderAtMidnightInventoryComponent* Inventory)
{
	if (BoundInventory && BoundInventory != Inventory)
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UMurderAtMidnightInventoryWidget::HandleInventoryChanged);
		BoundInventory = nullptr;
	}

	if (Inventory && BoundInventory != Inventory)
	{
		BoundInventory = Inventory;
		Inventory->OnInventoryChanged.AddDynamic(this, &UMurderAtMidnightInventoryWidget::HandleInventoryChanged);
	}

	HandleInventoryChanged();
}

void UMurderAtMidnightInventoryWidget::HandleInventoryChanged()
{
	if (!BoundInventory)
	{
		return;
	}

	const int32 Selected = BoundInventory->IsShowingQuest() ? INDEX_NONE : BoundInventory->GetSelectedSlot();
	UBorder* Frames[] = { Slot1, Slot2, Slot3 };
	TObjectPtr<UImage>* Icons[] = { &Slot1Icon, &Slot2Icon, &Slot3Icon };
	for (int32 Index = 0; Index < UMurderAtMidnightInventoryComponent::SlotCount; ++Index)
	{
		UMurderAtMidnightInteractableComponent* Item = BoundInventory->GetSlot(Index);
		ApplyFrame(Frames[Index], *Icons[Index], Index == Selected, Item ? Item->GetIcon() : nullptr);
	}

	UMurderAtMidnightInteractableComponent* Trophy = BoundInventory->GetQuestTrophy();
	ApplyFrame(QuestSlot, QuestIcon, BoundInventory->IsShowingQuest(), Trophy ? Trophy->GetIcon() : nullptr);
	if (QuestSlot)
	{
		QuestSlot->SetVisibility(Trophy ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UMurderAtMidnightInventoryWidget::RememberFrame(UBorder* Frame)
{
	if (!Frame || OriginalBrushes.Contains(Frame))
	{
		return;
	}

	OriginalBrushes.Add(Frame, Frame->Background);
	OriginalColours.Add(Frame, Frame->GetBrushColor());
}

UImage* UMurderAtMidnightInventoryWidget::EnsureSlotIcon(UBorder* Frame, TObjectPtr<UImage>& SlotIcon)
{
	if (!Frame || !WidgetTree)
	{
		return SlotIcon;
	}

	if (UImage* ContentImage = Cast<UImage>(Frame->GetContent()))
	{
		SlotIcon = ContentImage;
		return ContentImage;
	}

	UImage* Icon = SlotIcon;
	if (!Icon)
	{
		Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		SlotIcon = Icon;
	}
	else if (Icon->GetParent() != Frame)
	{
		Icon->RemoveFromParent();
	}

	if (Frame->GetContent() != Icon)
	{
		Frame->SetContent(Icon);
	}

	if (UBorderSlot* BorderSlot = Cast<UBorderSlot>(Icon->Slot))
	{
		BorderSlot->SetHorizontalAlignment(HAlign_Fill);
		BorderSlot->SetVerticalAlignment(VAlign_Fill);
		BorderSlot->SetPadding(FMargin(4.0f));
	}

	return Icon;
}

void UMurderAtMidnightInventoryWidget::ApplyFrame(UBorder* Frame, TObjectPtr<UImage>& SlotIcon, bool bSelected, UTexture2D* Picture)
{
	if (Frame)
	{
		RememberFrame(Frame);
		FSlateBrush Brush = OriginalBrushes.FindChecked(Frame);
		if (Picture)
		{
			Picture->SetForceMipLevelsToBeResident(30.0f);
			Picture->WaitForStreaming();
			Brush.SetResourceObject(Picture);
			Brush.ImageSize = FVector2D(FMath::Max(Picture->GetSizeX(), 32), FMath::Max(Picture->GetSizeY(), 32));
			Brush.TintColor = FSlateColor(FLinearColor::White);
			Frame->SetBrushColor(FLinearColor::White);
		}
		else
		{
			Brush.TintColor = FSlateColor(OriginalBrushes.FindChecked(Frame).TintColor.GetSpecifiedColor());
			Frame->SetBrushColor(OriginalColours.FindChecked(Frame));
		}

		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.CornerRadii = FVector4(0.0, 0.0, 0.0, 0.0);
		Brush.OutlineSettings.Width = bSelected ? RimThickness : 0.0f;
		Brush.OutlineSettings.Color = FSlateColor(bSelected ? SelectedColour : FLinearColor::Transparent);
		Frame->SetBrush(Brush);
		Frame->SetPadding(FMargin(RimThickness));
	}

	if (UImage* Icon = SlotIcon.Get())
	{
		Icon->SetVisibility(ESlateVisibility::Collapsed);
	}
}
