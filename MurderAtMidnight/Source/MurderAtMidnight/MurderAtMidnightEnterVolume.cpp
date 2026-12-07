// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightEnterVolume.h"

#include "Components/BoxComponent.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightPlayerController.h"

AMurderAtMidnightEnterVolume::AMurderAtMidnightEnterVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	SetRootComponent(Volume);
	Volume->SetBoxExtent(FVector(80.0f, 80.0f, 120.0f));
	Volume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Volume->SetCollisionObjectType(ECC_WorldDynamic);
	Volume->SetCollisionResponseToAllChannels(ECR_Ignore);
	Volume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Volume->SetGenerateOverlapEvents(true);
	Volume->SetHiddenInGame(true);
	Volume->SetVisibility(true);
	Volume->ShapeColor = FColor(180, 140, 60);
	Volume->SetMobility(EComponentMobility::Static);
}

void AMurderAtMidnightEnterVolume::BeginPlay()
{
	Super::BeginPlay();

	if (!Volume)
	{
		return;
	}

	Volume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Volume->SetCollisionObjectType(ECC_WorldDynamic);
	Volume->SetCollisionResponseToAllChannels(ECR_Ignore);
	Volume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Volume->SetGenerateOverlapEvents(true);

	if (HasAuthority())
	{
		Volume->OnComponentBeginOverlap.AddDynamic(this, &AMurderAtMidnightEnterVolume::OnVolumeOverlap);
	}
}

void AMurderAtMidnightEnterVolume::OnVolumeOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || !OtherActor || OtherActor == this || PlaceId.IsNone())
	{
		return;
	}

	const AMurderAtMidnightCharacter* Character = Cast<AMurderAtMidnightCharacter>(OtherActor);
	AMurderAtMidnightPlayerController* Player = Character ? Cast<AMurderAtMidnightPlayerController>(Character->GetController()) : nullptr;
	if (!Player)
	{
		return;
	}

	if (AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr)
	{
		MatchMode->NotifyEnteredPlace(Player, PlaceId);
	}
}
