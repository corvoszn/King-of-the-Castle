// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightQuestPlacement.h"

#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "MurderAtMidnight.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "UObject/ConstructorHelpers.h"

AMurderAtMidnightQuestPlacement::AMurderAtMidnightQuestPlacement()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	SetRootComponent(Marker);
	Marker->SetMobility(EComponentMobility::Static);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetHiddenInGame(true);
	Marker->SetRelativeScale3D(FVector(0.2f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Marker->SetStaticMesh(Cube.Object);
	}

	Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	Arrow->SetupAttachment(Marker);
	Arrow->SetHiddenInGame(true);
	Arrow->ArrowColor = FColor(220, 180, 40);
	Arrow->ArrowSize = 1.5f;
}

void AMurderAtMidnightQuestPlacement::ClearSpawnedActor()
{
	if (SpawnedActor)
	{
		SpawnedActor->Destroy();
		SpawnedActor = nullptr;
	}
}

void AMurderAtMidnightQuestPlacement::SpawnChosenActor()
{
	if (SpawnedActor || !SpawnActor || !GetWorld())
	{
		return;
	}

	float Lift = 0.0f;
	if (const AActor* Defaults = SpawnActor->GetDefaultObject<AActor>())
	{
		if (const UStaticMeshComponent* Mesh = Defaults->FindComponentByClass<UStaticMeshComponent>())
		{
			if (const UStaticMesh* MeshAsset = Mesh->GetStaticMesh())
			{
				Lift = MeshAsset->GetBounds().BoxExtent.Z * Mesh->GetRelativeScale3D().Z;
			}
		}
	}

	const FTransform SpawnTransform(GetActorRotation(), GetActorLocation() + FVector(0.0f, 0.0f, Lift), FVector::OneVector);
	SpawnedActor = GetWorld()->SpawnActorDeferred<AActor>(SpawnActor, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!SpawnedActor)
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("Quest placement %s could not spawn %s."),
			*PlacementId.ToString(), *GetNameSafe(*SpawnActor));
		return;
	}

	SpawnedActor->SetReplicates(true);
	SpawnedActor->SetReplicateMovement(true);
	SpawnedActor->FinishSpawning(SpawnTransform);

		if (!ItemId.IsNone())
		{
			UMurderAtMidnightInteractableComponent* Interactable = SpawnedActor->FindComponentByClass<UMurderAtMidnightInteractableComponent>();
			if (!Interactable)
			{
				Interactable = NewObject<UMurderAtMidnightInteractableComponent>(SpawnedActor, TEXT("QuestInteractable"));
				Interactable->RegisterComponent();
				Interactable->Configure(EMurderAtMidnightInteractKind::Quest, ItemId, NAME_None);
			}
			else
			{
				Interactable->Configure(Interactable->GetKind(), ItemId, NAME_None);
			}
		}

	const FVector Where = SpawnedActor->GetActorLocation();
	UE_LOG(LogMurderAtMidnight, Log, TEXT("Quest placement %s spawned %s as %s at (%.0f, %.0f, %.0f)."),
		*PlacementId.ToString(), *GetNameSafe(SpawnedActor), *ItemId.ToString(), Where.X, Where.Y, Where.Z);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.0f, FColor::White,
			FString::Printf(TEXT("Spawned %s"), *GetNameSafe(SpawnedActor)));
	}
}

void AMurderAtMidnightQuestPlacement::ApplyActive(bool bActive)
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (!HasAuthority())
	{
		return;
	}

	if (!bActive)
	{
		ClearSpawnedActor();
		return;
	}

	if (!SpawnActor)
	{
		UE_LOG(LogMurderAtMidnight, Warning, TEXT("Quest placement %s is in play, but Spawn Actor is empty."), *PlacementId.ToString());
		return;
	}

	SpawnChosenActor();
}

void AMurderAtMidnightQuestPlacement::BeginPlay()
{
	Super::BeginPlay();

	bool bActive = PlacementId.IsNone();
	if (const UWorld* World = GetWorld())
	{
		if (const AMurderAtMidnightGameMode* Mode = World->GetAuthGameMode<AMurderAtMidnightGameMode>())
		{
			bActive = PlacementId.IsNone() || Mode->IsQuestPlacementActive(PlacementId);
		}
	}

	ApplyActive(bActive);
}

void AMurderAtMidnightQuestPlacement::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearSpawnedActor();
	Super::EndPlay(EndPlayReason);
}
