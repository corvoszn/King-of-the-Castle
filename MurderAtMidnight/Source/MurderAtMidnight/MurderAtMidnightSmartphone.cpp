// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightSmartphone.h"
#include "Components/StaticMeshComponent.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "UObject/ConstructorHelpers.h"

AMurderAtMidnightSmartphone::AMurderAtMidnightSmartphone()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (BoxMesh.Succeeded() && Mesh)
	{
		Mesh->SetStaticMesh(BoxMesh.Object);
	}

	if (Mesh)
	{
		Mesh->SetRelativeScale3D(FVector(0.15f, 0.72f, 0.04f));
		Mesh->SetSimulatePhysics(true);
		Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	if (Interactable)
	{
		Interactable->Configure(EMurderAtMidnightInteractKind::Pickup, FName(TEXT("Smartphone")), NAME_None);
	}
}
