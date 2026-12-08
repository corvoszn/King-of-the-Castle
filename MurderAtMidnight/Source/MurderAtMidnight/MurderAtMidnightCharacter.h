// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "MurderAtMidnightInventoryComponent.h"
#include "MurderAtMidnightCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UMurderAtMidnightInteractableComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class AMurderAtMidnightCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** Carried item ids. Replicated to every player. The server is the only writer. */
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UMurderAtMidnightInventoryComponent> Inventory;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;
	
public:
	AMurderAtMidnightCharacter();

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	void UsePressed();
	void DropPressed();
	void DropReleased();
	void PrimaryClickPressed();
	void PrimaryClickReleased();
	void SecondaryClickPressed();
	void SecondaryClickReleased();
	void SelectSlotOne();
	void SelectSlotTwo();
	void SelectSlotThree();
	void CycleSlotUp();
	void CycleSlotDown();
	void RotateHeldPressed();
	void RotateHeldReleased();
	void DistanceCloser();
	void DistanceFarther();

public:

	void ApplyDeadBody();

	/** Server only. Drops ordinary carried objects. The quest trophy stays owned. */
	void ReleaseCarriedObjects();

	/** Local camera only. Right click. */
	void ToggleZoom();

	bool IsTurningHeldObject() const { return bTurningHeldObject; }

private:
	bool bDeadBodyApplied = false;
	bool bCarriedReleased = false;
	bool bTurningHeldObject = false;
	bool bZoomed = false;
	bool bZoomSaved = false;
	float SavedFieldOfView = 70.0f;
	double ThrowPressedAt = -1.0;
	bool bThrowClickHeld = false;

protected:

	/** Set up input action bindings */
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

	/** Right-click field of view. The normal view is whatever the camera already uses. */
	UPROPERTY(EditAnywhere, Category = "Zoom", meta = (ClampMin = "10", ClampMax = "90"))
	float ZoomedFieldOfView = 40.0f;


public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	UMurderAtMidnightInventoryComponent* GetInventory() const { return Inventory; }

	UPhysicsHandleComponent* GetPhysicsHandle() const { return PhysicsHandle; }

	UMurderAtMidnightInteractableComponent* GetBodyHold() const { return BodyHold; }

	bool IsRagdoll() const { return bDeadBodyApplied; }

	/** Seconds before this mass is in the player's hand. */
	float GetPickupDelay(float MassKg) const;

	/** Launch speed for this mass after the click was held for HoldSeconds. The server calls this. */
	float GetThrowSpeed(float MassKg, float HoldSeconds) const;

	/** Slow walking while this mass is being carried. The server calls this. */
	void ApplyCarryMass(float MassKg);

	/** Put the walk speed back. The server calls this. */
	void ClearCarryMass();

	/** Centimetres in front of the view where a floating object starts. */
	float GetHoldDistance() const { return HoldDistance; }

	/** Centimetres above or below the view. Negative sits the object toward the chest. */
	float GetHoldHeight() const { return HoldHeight; }

	float GetMinHoldDistance() const { return MinHoldDistance; }
	float GetMaxHoldDistance() const { return MaxHoldDistance; }

private:
	/** Centimetres in front of the view. Every floating object starts here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float HoldDistance = 55.0f;

	/** Centimetres above or below the view. Negative sits the object toward the chest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold", meta = (AllowPrivateAccess = "true"))
	float HoldHeight = -35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold", meta = (AllowPrivateAccess = "true", ClampMin = "20"))
	float MinHoldDistance = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold", meta = (AllowPrivateAccess = "true", ClampMin = "40"))
	float MaxHoldDistance = 180.0f;

	/** Kilograms that count as a fully heavy carry. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carry", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	float HeavyMassKg = 20.0f;

	/** Walk speed at Heavy Mass Kg, as a fraction of normal. 0.5 is half speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carry", meta = (AllowPrivateAccess = "true", ClampMin = "0.1", ClampMax = "1"))
	float SlowestWalkScale = 0.5f;

	/** Pickup time for a weightless object, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carry", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float LightPickupSeconds = 0.05f;

	/** Pickup time at Heavy Mass Kg, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carry", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float HeavyPickupSeconds = 1.2f;

	/** Throw speed for a weightless object, in centimetres per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float LightThrowSpeed = 1600.0f;

	/** Throw speed at Heavy Mass Kg, in centimetres per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float HeavyThrowSpeed = 450.0f;

	/** A click this short, or shorter, is the shortest throw. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float MinThrowHoldSeconds = 0.0f;

	/** Holding the click this long is the farthest throw. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (AllowPrivateAccess = "true", ClampMin = "0.05"))
	float MaxThrowHoldSeconds = 0.85f;

	/** Shortest throw distance, as a fraction of the speed for that weight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (AllowPrivateAccess = "true", ClampMin = "0.05", ClampMax = "1"))
	float MinThrowScale = 0.35f;

	float SavedMaxWalkSpeed = 0.0f;
	bool bCarrySlowApplied = false;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UMurderAtMidnightInteractableComponent> BodyHold;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

};

