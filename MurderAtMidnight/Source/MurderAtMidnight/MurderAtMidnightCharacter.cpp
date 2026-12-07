// Copyright Epic Games, Inc. All Rights Reserved.

#include "MurderAtMidnightCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MurderAtMidnight.h"
#include "MurderAtMidnightGameState.h"
#include "MurderAtMidnightInteractableComponent.h"
#include "MurderAtMidnightInventoryComponent.h"
#include "MurderAtMidnightPlayerController.h"

AMurderAtMidnightCharacter::AMurderAtMidnightCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	Inventory = CreateDefaultSubobject<UMurderAtMidnightInventoryComponent>(TEXT("Inventory"));
	BodyHold = CreateDefaultSubobject<UMurderAtMidnightInteractableComponent>(TEXT("BodyHold"));
	BodyHold->Configure(EMurderAtMidnightInteractKind::LockedContainer, NAME_None, NAME_None);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
}

void AMurderAtMidnightCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMurderAtMidnightCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMurderAtMidnightCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMurderAtMidnightCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMurderAtMidnightCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMurderAtMidnightCharacter::LookInput);
	}
	else
	{
		UE_LOG(LogMurderAtMidnight, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}

	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AMurderAtMidnightCharacter::UsePressed);
	PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &AMurderAtMidnightCharacter::DropPressed);
	PlayerInputComponent->BindKey(EKeys::G, IE_Released, this, &AMurderAtMidnightCharacter::DropReleased);
	PlayerInputComponent->BindKey(EKeys::K, IE_Pressed, this, &AMurderAtMidnightCharacter::KillPressed);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AMurderAtMidnightCharacter::PrimaryClickPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AMurderAtMidnightCharacter::SecondaryClickPressed);
	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &AMurderAtMidnightCharacter::SelectSlotOne);
	PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AMurderAtMidnightCharacter::SelectSlotTwo);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AMurderAtMidnightCharacter::SelectSlotThree);
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AMurderAtMidnightCharacter::CycleSlotUp);
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AMurderAtMidnightCharacter::CycleSlotDown);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AMurderAtMidnightCharacter::QuestPressed);
	PlayerInputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &AMurderAtMidnightCharacter::RotateHeldPressed);
	PlayerInputComponent->BindKey(EKeys::MiddleMouseButton, IE_Released, this, &AMurderAtMidnightCharacter::RotateHeldReleased);
	PlayerInputComponent->BindKey(EKeys::Hyphen, IE_Pressed, this, &AMurderAtMidnightCharacter::DistanceCloser);
	PlayerInputComponent->BindKey(EKeys::Equals, IE_Pressed, this, &AMurderAtMidnightCharacter::DistanceFarther);
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &AMurderAtMidnightCharacter::VotePressed);
	PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &AMurderAtMidnightCharacter::SkipPhasePressed);
}

void AMurderAtMidnightCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BodyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		BodyMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->InitialPushForceFactor = 0.0f;
		Movement->PushForceFactor = 0.0f;
		Movement->bScalePushForceToVelocity = false;
	}

}

void AMurderAtMidnightCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseCarriedObjects();
	Super::EndPlay(EndPlayReason);
}

void AMurderAtMidnightCharacter::ReleaseCarriedObjects()
{
	if (!HasAuthority() || bCarriedReleased)
	{
		return;
	}

	bCarriedReleased = true;
	if (Inventory)
	{
		Inventory->ReleaseAll(this);
	}
}


void AMurderAtMidnightCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AMurderAtMidnightCharacter::LookInput(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (bTurningHeldObject)
	{
		if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
		{
			MatchController->RequestRotateHeld(LookAxisVector.X, LookAxisVector.Y);
		}
		return;
	}

	DoAim(LookAxisVector.X, LookAxisVector.Y);
}

void AMurderAtMidnightCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AMurderAtMidnightCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AMurderAtMidnightCharacter::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void AMurderAtMidnightCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

void AMurderAtMidnightCharacter::UsePressed()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestUse();
	}
}

void AMurderAtMidnightCharacter::DropPressed()
{
	DropPressedAt = FPlatformTime::Seconds();
}

void AMurderAtMidnightCharacter::DropReleased()
{
	if (DropPressedAt < 0.0)
	{
		return;
	}

	const bool bThrow = FPlatformTime::Seconds() - DropPressedAt >= ThrowHoldThreshold;
	DropPressedAt = -1.0;
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestReleaseHeld(bThrow);
	}
}

void AMurderAtMidnightCharacter::SelectSlotOne()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestSelectSlot(0);
	}
}

void AMurderAtMidnightCharacter::SelectSlotTwo()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestSelectSlot(1);
	}
}

void AMurderAtMidnightCharacter::SelectSlotThree()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestSelectSlot(2);
	}
}

void AMurderAtMidnightCharacter::CycleSlotUp()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestCycleSlot(1);
	}
}

void AMurderAtMidnightCharacter::CycleSlotDown()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestCycleSlot(-1);
	}
}

void AMurderAtMidnightCharacter::QuestPressed()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestToggleQuest();
	}
}

void AMurderAtMidnightCharacter::RotateHeldPressed()
{
	bTurningHeldObject = true;
}

void AMurderAtMidnightCharacter::RotateHeldReleased()
{
	bTurningHeldObject = false;
}

void AMurderAtMidnightCharacter::DistanceCloser()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestAdjustDistance(-15.0f);
	}
}

void AMurderAtMidnightCharacter::DistanceFarther()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestAdjustDistance(15.0f);
	}
}

void AMurderAtMidnightCharacter::ToggleZoom()
{
	UCameraComponent* Camera = GetFirstPersonCameraComponent();
	if (!IsLocallyControlled() || !Camera)
	{
		return;
	}

	if (!bZoomSaved)
	{
		SavedFieldOfView = Camera->bEnableFirstPersonFieldOfView ? Camera->FirstPersonFieldOfView : Camera->FieldOfView;
		bZoomSaved = true;
	}

	bZoomed = !bZoomed;
	const float Next = bZoomed ? ZoomedFieldOfView : SavedFieldOfView;
	Camera->SetFieldOfView(Next);
	Camera->FirstPersonFieldOfView = Next;
}

void AMurderAtMidnightCharacter::KillPressed()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		const AMurderAtMidnightGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<AMurderAtMidnightGameState>() : nullptr;
		if (MatchState && MatchState->bVoteOpen)
		{
			MatchController->RequestCastVote();
		}
	}
}

void AMurderAtMidnightCharacter::PrimaryClickPressed()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		const AMurderAtMidnightGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<AMurderAtMidnightGameState>() : nullptr;
		if (MatchState && MatchState->bVoteOpen)
		{
			MatchController->RequestCastVote();
			return;
		}

		MatchController->RequestUseHeld();
	}
}

void AMurderAtMidnightCharacter::SecondaryClickPressed()
{
	ToggleZoom();
}

void AMurderAtMidnightCharacter::VotePressed()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestVote();
	}
}

void AMurderAtMidnightCharacter::SkipPhasePressed()
{
	if (AMurderAtMidnightPlayerController* MatchController = Cast<AMurderAtMidnightPlayerController>(GetController()))
	{
		MatchController->RequestSkipPhase();
	}
}

float AMurderAtMidnightCharacter::GetPickupDelay(float MassKg) const
{
	const float Alpha = FMath::Clamp(MassKg / FMath::Max(HeavyMassKg, 1.0f), 0.0f, 1.0f);
	return FMath::Lerp(LightPickupSeconds, HeavyPickupSeconds, Alpha);
}

float AMurderAtMidnightCharacter::GetThrowSpeed(float MassKg, float HoldSeconds) const
{
	const float MassAlpha = FMath::Clamp(MassKg / FMath::Max(HeavyMassKg, 1.0f), 0.0f, 1.0f);
	const float WeightSpeed = FMath::Lerp(LightThrowSpeed, HeavyThrowSpeed, MassAlpha);
	const float Span = FMath::Max(MaxThrowHoldSeconds - MinThrowHoldSeconds, 0.01f);
	const float Charge = FMath::Clamp((HoldSeconds - MinThrowHoldSeconds) / Span, 0.0f, 1.0f);
	return WeightSpeed * FMath::Lerp(MinThrowScale, 1.0f, Charge);
}

void AMurderAtMidnightCharacter::ApplyCarryMass(float MassKg)
{
	ClearCarryMass();

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement)
	{
		return;
	}

	SavedMaxWalkSpeed = Movement->MaxWalkSpeed;
	bCarrySlowApplied = true;
	const float Alpha = FMath::Clamp(MassKg / FMath::Max(HeavyMassKg, 1.0f), 0.0f, 1.0f);
	Movement->MaxWalkSpeed = SavedMaxWalkSpeed * FMath::Lerp(1.0f, SlowestWalkScale, Alpha);
}

void AMurderAtMidnightCharacter::ClearCarryMass()
{
	if (!bCarrySlowApplied)
	{
		return;
	}

	bCarrySlowApplied = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = SavedMaxWalkSpeed;
	}
}

void AMurderAtMidnightCharacter::ApplyDeadBody()
{
	if (bDeadBodyApplied)
	{
		return;
	}

	bDeadBodyApplied = true;
	ReleaseCarriedObjects();
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (FirstPersonCameraComponent)
	{
		FirstPersonCameraComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		FirstPersonCameraComponent->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform);
	}

	if (FirstPersonMesh)
	{
		FirstPersonMesh->SetVisibility(false, true);
	}

	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		BodyMesh->SetOwnerNoSee(false);
		BodyMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		BodyMesh->SetCollisionProfileName(TEXT("Ragdoll"));
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		BodyMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		BodyMesh->SetAllBodiesSimulatePhysics(true);
		BodyMesh->SetSimulatePhysics(true);
		BodyMesh->WakeAllRigidBodies();
		BodyMesh->bBlendPhysics = true;
	}

	if (BodyHold)
	{
		BodyHold->Configure(EMurderAtMidnightInteractKind::Pickup, TEXT("Body"), NAME_None);
	}
}
