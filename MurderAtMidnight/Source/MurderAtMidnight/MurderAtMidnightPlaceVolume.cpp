// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightPlaceVolume.h"
#include "Components/BoxComponent.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightInteractableComponent.h"

AMurderAtMidnightPlaceVolume::AMurderAtMidnightPlaceVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	SetRootComponent(Volume);
	Volume->SetBoxExtent(FVector(40.0f, 40.0f, 30.0f));
	Volume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Volume->SetCollisionObjectType(ECC_WorldDynamic);
	Volume->SetCollisionResponseToAllChannels(ECR_Ignore);
	Volume->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Volume->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Volume->SetGenerateOverlapEvents(true);
	Volume->SetHiddenInGame(true);
	Volume->SetVisibility(true);
	Volume->ShapeColor = FColor(80, 180, 90);
}

void AMurderAtMidnightPlaceVolume::BeginPlay()
{
	Super::BeginPlay();

	if (!Volume)
	{
		return;
	}

	Volume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Volume->SetCollisionObjectType(ECC_WorldDynamic);
	Volume->SetCollisionResponseToAllChannels(ECR_Ignore);
	Volume->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Volume->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Volume->SetGenerateOverlapEvents(true);

	if (HasAuthority())
	{
		Volume->OnComponentBeginOverlap.AddDynamic(this, &AMurderAtMidnightPlaceVolume::OnVolumeOverlap);
	}
}

void AMurderAtMidnightPlaceVolume::OnVolumeOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || !OtherActor || OtherActor == this || PlaceId.IsNone())
	{
		return;
	}

	const UMurderAtMidnightInteractableComponent* Interactable = OtherActor->FindComponentByClass<UMurderAtMidnightInteractableComponent>();
	if (!Interactable || Interactable->IsCarried() || !Interactable->WasReleased() || Interactable->GetItemId().IsNone())
	{
		return;
	}

	if (AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr)
	{
		MatchMode->NotifyItemInPlace(Interactable->GetItemId(), PlaceId);
	}
}

bool AMurderAtMidnightPlaceVolume::ContainsPoint(const FVector& Point) const
{
	if (!Volume)
	{
		return false;
	}

	const FVector Local = Volume->GetComponentTransform().InverseTransformPosition(Point);
	const FVector Extent = Volume->GetScaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X
		&& FMath::Abs(Local.Y) <= Extent.Y
		&& FMath::Abs(Local.Z) <= Extent.Z;
}
