// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightHUD.h"
#include "Engine/Canvas.h"

void AMurderAtMidnightHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float Size = 4.0f;
	const float X = Canvas->SizeX * 0.5f - Size * 0.5f;
	const float Y = Canvas->SizeY * 0.5f - Size * 0.5f;
	DrawRect(FLinearColor::White, X, Y, Size, Size);
}
