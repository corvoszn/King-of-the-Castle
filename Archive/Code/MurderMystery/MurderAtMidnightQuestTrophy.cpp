// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightQuestTrophy.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AMurderAtMidnightQuestTrophy::AMurderAtMidnightQuestTrophy()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded() && Mesh)
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.25f));
	}
}
