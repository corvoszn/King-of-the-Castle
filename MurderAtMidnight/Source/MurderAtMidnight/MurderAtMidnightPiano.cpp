// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightPiano.h"

#include "MurderAtMidnight.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightGameMode.h"
#include "MurderAtMidnightPlayerController.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
	constexpr int32 MaxRememberedNotes = 64;
}

AMurderAtMidnightPiano::AMurderAtMidnightPiano()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);

	Reach = CreateDefaultSubobject<UBoxComponent>(TEXT("Reach"));
	Reach->SetMobility(EComponentMobility::Static);
	Reach->SetupAttachment(Root);
	Reach->SetBoxExtent(FVector(90.0f, 140.0f, 100.0f));
	Reach->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Reach->SetCollisionObjectType(ECC_WorldDynamic);
	Reach->SetCollisionResponseToAllChannels(ECR_Ignore);
	Reach->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Reach->SetGenerateOverlapEvents(true);
	Reach->SetHiddenInGame(true);
	Reach->SetVisibility(true);
	Reach->ShapeColor = FColor(70, 120, 200);
}

void AMurderAtMidnightPiano::BeginPlay()
{
	Super::BeginPlay();

	if (Reach)
	{
		Reach->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Reach->SetCollisionObjectType(ECC_WorldDynamic);
		Reach->SetCollisionResponseToAllChannels(ECR_Ignore);
		Reach->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		Reach->SetGenerateOverlapEvents(true);
		Reach->UpdateOverlaps();
	}

	if (HasAuthority())
	{
		CollectKeys();
	}
}

AMurderAtMidnightPiano* AMurderAtMidnightPiano::FindFromActor(AActor* HitActor)
{
	for (AActor* Current = HitActor; Current; Current = Current->GetAttachParentActor())
	{
		if (AMurderAtMidnightPiano* Piano = Cast<AMurderAtMidnightPiano>(Current))
		{
			return Piano;
		}
	}

	return nullptr;
}

bool AMurderAtMidnightPiano::ServerPressKey(AMurderAtMidnightCharacter* Who, UPrimitiveComponent* HitComponent, FString& OutMessage)
{
	if (!HasAuthority() || !Who || !HitComponent)
	{
		return false;
	}

	CollectKeys();

	int32 Pitch = 0;
	if (!FindPitch(HitComponent, Pitch))
	{
		return false;
	}

	if (!Reach || !Reach->IsOverlappingActor(Who))
	{
		OutMessage = TEXT("You are too far from the piano.");
		return true;
	}

	AMurderAtMidnightPlayerController* Player = Cast<AMurderAtMidnightPlayerController>(Who->GetController());
	if (!Player)
	{
		return true;
	}

	TArray<int32>& Played = PlayedNotes.FindOrAdd(Player);
	Played.Add(Pitch);
	if (Played.Num() > MaxRememberedNotes)
	{
		Played.RemoveAt(0, Played.Num() - MaxRememberedNotes);
	}

	if (AMurderAtMidnightGameMode* MatchMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMurderAtMidnightGameMode>() : nullptr)
	{
		MatchMode->NotifyPlayedNotes(Player, Played);
	}

	OutMessage = FString::Printf(TEXT("Key_%d"), Pitch);
	UE_LOG(LogMurderAtMidnight, Log, TEXT("%s played %s."), *GetNameSafe(Player), *OutMessage);
	return true;
}

void AMurderAtMidnightPiano::CollectKeys()
{
	if (bKeysCollected)
	{
		return;
	}

	bKeysCollected = true;
	KeyPitches.Reset();

	TArray<AActor*> Actors;
	Actors.Add(this);
	GetAttachedActors(Actors, false, true);

	for (AActor* Actor : Actors)
	{
		if (!Actor)
		{
			continue;
		}

		TInlineComponentArray<UPrimitiveComponent*> Components;
		Actor->GetComponents(Components);
		for (UPrimitiveComponent* Component : Components)
		{
			if (!Component || Component == Reach)
			{
				continue;
			}

			int32 Pitch = 0;
			if (ResolvePitch(Actor, Component, Pitch))
			{
				RegisterKey(Component, Pitch);
			}
			else
			{
				Component->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			}
		}
	}

	UE_LOG(LogMurderAtMidnight, Log, TEXT("Piano %s found %d keys."), *GetName(), KeyPitches.Num());
}

bool AMurderAtMidnightPiano::FindPitch(const UPrimitiveComponent* HitComponent, int32& OutPitch) const
{
	if (!HitComponent)
	{
		return false;
	}

	if (const int32* Direct = KeyPitches.Find(HitComponent))
	{
		OutPitch = *Direct;
		return true;
	}

	for (const USceneComponent* Current = HitComponent->GetAttachParent(); Current; Current = Current->GetAttachParent())
	{
		const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Current);
		if (Primitive)
		{
			if (const int32* ParentPitch = KeyPitches.Find(Primitive))
			{
				OutPitch = *ParentPitch;
				return true;
			}
		}
	}

	const AActor* HitOwner = HitComponent->GetOwner();
	for (const TPair<TObjectPtr<UPrimitiveComponent>, int32>& Pair : KeyPitches)
	{
		if (Pair.Key && Pair.Key->GetOwner() == HitOwner)
		{
			OutPitch = Pair.Value;
			return true;
		}
	}

	return false;
}

void AMurderAtMidnightPiano::RegisterKey(UPrimitiveComponent* Key, int32 Pitch)
{
	if (!Key)
	{
		return;
	}

	if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Key))
	{
		if (UStaticMesh* StaticMesh = Mesh->GetStaticMesh())
		{
			if (UBodySetup* Body = StaticMesh->GetBodySetup())
			{
				Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
			}
		}
	}

	Key->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Key->SetCollisionResponseToAllChannels(ECR_Ignore);
	Key->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	KeyPitches.Add(Key, Pitch);
}

bool AMurderAtMidnightPiano::ResolvePitch(const AActor* Actor, const UPrimitiveComponent* Component, int32& OutPitch)
{
	if (!Component)
	{
		return false;
	}

	if (ParsePitch(Component->GetName(), OutPitch))
	{
		return true;
	}

	if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Component))
	{
		if (const UStaticMesh* StaticMesh = Mesh->GetStaticMesh())
		{
			if (ParsePitch(StaticMesh->GetName(), OutPitch))
			{
				return true;
			}
		}
	}

	if (Actor && ParsePitch(Actor->GetName(), OutPitch))
	{
		return true;
	}

#if WITH_EDITOR
	if (Actor && ParsePitch(Actor->GetActorLabel(), OutPitch))
	{
		return true;
	}
#endif

	return false;
}

bool AMurderAtMidnightPiano::ParsePitch(const FString& Name, int32& OutPitch)
{
	const FString Marker = TEXT("PianoKey_");
	const int32 At = Name.Find(Marker, ESearchCase::IgnoreCase, ESearchDir::FromStart);
	if (At == INDEX_NONE)
	{
		return false;
	}

	const int32 FirstDigit = At + Marker.Len();
	if (FirstDigit >= Name.Len() || !FChar::IsDigit(Name[FirstDigit]))
	{
		return false;
	}

	int32 End = FirstDigit;
	while (End < Name.Len() && FChar::IsDigit(Name[End]))
	{
		++End;
	}

	OutPitch = FCString::Atoi(*Name.Mid(FirstDigit, End - FirstDigit));
	return OutPitch > 0;
}
