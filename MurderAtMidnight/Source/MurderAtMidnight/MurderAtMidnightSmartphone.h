// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MurderAtMidnightProp.h"
#include "MurderAtMidnightSmartphone.generated.h"

/** The pocket object each player starts with. The server owns it. */
UCLASS()
class MURDERATMIDNIGHT_API AMurderAtMidnightSmartphone : public AMurderAtMidnightProp
{
	GENERATED_BODY()

public:
	AMurderAtMidnightSmartphone();
};
