// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/Texture2D.h"
#include "MurderAtMidnightCharacter.h"
#include "MurderAtMidnightInteractableComponent.generated.h"

UENUM()
enum class EMurderAtMidnightInteractKind : uint8
{
	Pickup,
	LockedContainer,
	Weapon,
	/** A world clue. The quest trophy is separate and is never picked up with E. */
	Quest UMETA(DisplayName = "Quest")
};

/** Where a carried object sits. A stored object that is not held uses None and is hidden. */
UENUM()
enum class EMurderAtMidnightCarrySlot : uint8
{
	None,
	Telekinetic,
	Hand
};

/**
 * One world object a player can use.
 * Pickup and locked container share this component.
 * Open, carried, and who is holding it replicate to everyone. The server is the only writer.
 */
UCLASS(ClassGroup = (Match), meta = (BlueprintSpawnableComponent))
class MURDERATMIDNIGHT_API UMurderAtMidnightInteractableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMurderAtMidnightInteractableComponent();

	void Configure(EMurderAtMidnightInteractKind InKind, FName InItemId, FName InRequiredItemId);

	EMurderAtMidnightCarrySlot GetCarrySlot() const { return CarrySlot; }
	bool IsInHand() const { return CarrySlot == EMurderAtMidnightCarrySlot::Hand; }
	bool IsTelekinetic() const { return CarrySlot == EMurderAtMidnightCarrySlot::Telekinetic; }
	bool CanStore() const;
	bool CanThrow() const { return bCanThrow && !bQuestTrophy; }
	bool IsQuestTrophy() const { return bQuestTrophy; }
	void MarkQuestTrophy();
	class UTexture2D* GetIcon() const { return Icon; }

	/** Server only. Float this object in front of the player. */
	void BeginTelekineticHold(AMurderAtMidnightCharacter* Who);

	/** Server only. Attach this object to the right hand. */
	void BeginHandHold(AMurderAtMidnightCharacter* Who);

	/** Server only. Hide a stored object. Other players do not see it. */
	void HideForInventory(AMurderAtMidnightCharacter* Who);

	/** Server only. Queue a camera-relative yaw and pitch while it is floating. Roll is not applied. */
	void AddHoldRotation(float Yaw, float Pitch);

	/** Server only. Change the float distance, clamped to the object's limits. */
	void AddHoldDistance(float Delta);

	/** Item-specific use. The weapon kill is decided by the controller before this runs. */
	UFUNCTION(BlueprintNativeEvent, Category = "Interact")
	void UseItem(AMurderAtMidnightCharacter* Who);

	/** Attach the actor to the carrier's right hand. Safe to call on the client. */
	void ApplyHandAttachment();

	bool IsCarried() const { return bCarried; }
	bool IsOpen() const { return bOpen; }
	bool IsHoldPending() const { return bHoldPending; }
	bool IsHeldInView() const { return bHeldInView; }
	bool IsPhysicsHeld() const { return bPhysicsHeld; }
	bool CanBeCarried() const
	{
		return !bQuestTrophy && (Kind == EMurderAtMidnightInteractKind::Pickup
			|| Kind == EMurderAtMidnightInteractKind::Weapon
			|| Kind == EMurderAtMidnightInteractKind::Quest);
	}
	bool IsRagdollBody() const;
	bool IsWeapon() const { return Kind == EMurderAtMidnightInteractKind::Weapon; }
	bool IsQuestItem() const { return Kind == EMurderAtMidnightInteractKind::Quest; }
	EMurderAtMidnightInteractKind GetKind() const { return Kind; }
	bool IsBloody() const { return bBloody; }
	FName GetItemId() const { return ItemId; }
	FName GetRequiredItemId() const { return RequiredItemId; }
	bool WasReleased() const { return bWasReleased; }
	AMurderAtMidnightCharacter* GetCarrier() const { return Carrier; }

	/** Server only. Pickup or unlock, after the controller has already checked range. */
	bool ServerInteract(AMurderAtMidnightCharacter* Who, FString& OutMessage);

	/** Server only. Put a carried pickup back in the world. A quest item refuses unless the release is forced. */
	bool ServerDrop(AMurderAtMidnightCharacter* Who, const FVector& WorldLocation, FString& OutMessage, bool bAllowQuestItem = false);

	/** Server only. Launch a carried pickup along the aim. Speed comes from its weight and how long the click was held. */
	bool ServerThrow(AMurderAtMidnightCharacter* Who, const FVector& AimDirection, float HoldSeconds, FString& OutMessage);

	/** Server only. Move a carried pickup into another person's hands. */
	bool ServerGive(AMurderAtMidnightCharacter* Giver, AMurderAtMidnightCharacter* Receiver, FString& OutMessage);

	/** Server only. The weapon was used. This stores that fact and nothing about who did it. */
	void ServerMarkBloody();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	UFUNCTION()
	void OnRep_State();

private:
	/** Push applied to a loose object this one is pressed against. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	float BumpForce = 20000.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Interact")
	EMurderAtMidnightInteractKind Kind = EMurderAtMidnightInteractKind::Pickup;

	/** Picture drawn in this object's inventory slot. Empty uses a plain fill. */
	UPROPERTY(EditAnywhere, Category = "Interact")
	TObjectPtr<UTexture2D> Icon;

	/** Right-hand position, added to the hand socket. Centimetres. */
	UPROPERTY(EditAnywhere, Category = "Hold")
	FVector HandOffset = FVector::ZeroVector;

	/** Right-hand rotation, added to the hand socket. Degrees. */
	UPROPERTY(EditAnywhere, Category = "Hold")
	FRotator HandRotation = FRotator::ZeroRotator;

	/** When false, right mouse does not turn this object. The hold still keeps the rotation it had when grabbed. */
	UPROPERTY(EditAnywhere, Category = "Hold|Rotation")
	bool bAllowPhysicalRotation = true;

	/** Degrees applied per unit of mouse movement. */
	UPROPERTY(EditAnywhere, Category = "Hold|Rotation", meta = (ClampMin = "0"))
	float RotationSensitivity = 6.0f;

	/** How quickly the constraint target follows the requested rotation. */
	UPROPERTY(EditAnywhere, Category = "Hold|Rotation", meta = (ClampMin = "0"))
	float RotationSmoothing = 8.0f;

	/** Fastest this object may turn while held, in degrees per second. Extra mouse movement past this is ignored. */
	UPROPERTY(EditAnywhere, Category = "Hold|Rotation", meta = (ClampMin = "1", DisplayName = "Rotation Speed"))
	float MaxAngularVelocity = 540.0f;

	UPROPERTY(EditAnywhere, Category = "Hold|Physics", meta = (ClampMin = "0"))
	float HoldLinearStiffness = 8000.0f;

	UPROPERTY(EditAnywhere, Category = "Hold|Physics", meta = (ClampMin = "0"))
	float HoldLinearDamping = 1200.0f;

	UPROPERTY(EditAnywhere, Category = "Hold|Physics", meta = (ClampMin = "0"))
	float HoldAngularStiffness = 12000.0f;

	UPROPERTY(EditAnywhere, Category = "Hold|Physics", meta = (ClampMin = "0"))
	float HoldAngularDamping = 1500.0f;

	UPROPERTY(EditAnywhere, Category = "Hold|Physics", meta = (ClampMin = "0"))
	float HoldInterpolationSpeed = 12.0f;

	/** When false, 1, 2, and 3 will not store this object. A body leaves this off. */
	UPROPERTY(EditAnywhere, Category = "Interact")
	bool bCanStore = true;

	UPROPERTY(EditAnywhere, Category = "Interact")
	bool bCanThrow = true;

	bool bQuestTrophy = false;

	/** Replicated float distance. Everyone sees the same hold. */
	UPROPERTY(Replicated)
	float CurrentHoldDistance = 55.0f;

	/** This object's own name. A quest condition acquires this id. Salt for the stew. Leave the cabinet key as CabinetKey. */
	UPROPERTY(EditAnywhere, Category = "Interact")
	FName ItemId;

	/** What the carrier must already have. Used by a locked container. Empty means nothing is required. */
	UPROPERTY(EditAnywhere, Category = "Interact")
	FName RequiredItemId;

	/** True when a person is holding this pickup. Everyone receives this. */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	bool bCarried = false;

	/** True when this container has been unlocked. Everyone receives this. */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	bool bOpen = false;

	/** True after this weapon has been used. Everyone receives this. It does not store who used it. */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	bool bBloody = false;

	/** Who is holding this pickup. Everyone receives this. Null when it is on the floor. */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	TObjectPtr<AMurderAtMidnightCharacter> Carrier;

	/** True once the object is in the hold pose. False during the pickup delay. Everyone receives this. */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	bool bHeldInView = false;

	/** Front, left hand, or right hand. None when it is loose or pocketed. Everyone receives this. */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	EMurderAtMidnightCarrySlot CarrySlot = EMurderAtMidnightCarrySlot::None;

	/** Rotation relative to the holder's view, captured when the hold starts. Everyone receives this. */
	UPROPERTY(Replicated)
	FRotator HoldRelativeRotation = FRotator::ZeroRotator;

	void AttachToCarrier();
	void ReleaseAt(const FVector& WorldLocation);
	void ApplyVisual() const;
	void StartHold(AMurderAtMidnightCharacter* Who);
	void StopHold(AMurderAtMidnightCharacter* Who);
	void ReleaseThrown(AMurderAtMidnightCharacter* Who, const FVector& Velocity);
	void PlaceAtHold();
	void ReleasePhysicsHold();
	void UpdatePhysicsHold(float DeltaTime);
	bool GrabWithPhysics(AMurderAtMidnightCharacter* Who, UPrimitiveComponent* Body);
	void MoveClearOfWorld(const FVector& Desired);
	void LeaveTheHolder(AMurderAtMidnightCharacter* Who);
	void StopCarriedMotion(UPrimitiveComponent* Body) const;
	void FinishSettledDrop(AActor* OwnerActor);
	bool IsClearOfHolder(const AActor* OwnerActor) const;
	void CancelPendingPickup(AMurderAtMidnightCharacter* Who, const FString& Message);
	UPrimitiveComponent* FindHoldBody() const;
	float ReadCarryMass(UPrimitiveComponent* Body) const;
	FVector GetHoldPoint() const;
	FRotator GetHoldRotation() const;
	void IgnoreHolder(AMurderAtMidnightCharacter* Who);
	void RestoreHolder();
	void KeepPlayersOff() const;
	void PullRagdollToHold();
	void LaunchRagdoll(const FVector& Velocity);

	bool bHoldPending = false;
	bool bPendingHand = false;
	bool bPendingLeft = false;

	/** Server only. Set when this object is dropped or thrown, so a place box can see the landing. */
	bool bWasReleased = false;
	bool bSettlingDrop = false;
	int32 SettleFrames = 0;
	FVector SettledDropLocation = FVector::ZeroVector;
	float HoldPendingUntil = 0.0f;
	float CarryMass = 0.0f;
	bool bRestorePhysicsOnDrop = false;
	bool bPhysicsHeld = false;
	float PendingYaw = 0.0f;
	float PendingPitch = 0.0f;
	FQuat DesiredHoldRotation = FQuat::Identity;
	FQuat SmoothedHoldRotation = FQuat::Identity;

	/** Server only. This object was simulating when it was loose, so a later drop turns simulation back on. */
	bool bLoosePhysics = false;

	/** Parts whose pawn collision was turned off for the hold, so it can be put back. */
	TArray<TObjectPtr<UPrimitiveComponent>> IgnoredParts;

	TArray<TEnumAsByte<ECollisionResponse>> SavedPawnResponses;

	TWeakObjectPtr<AMurderAtMidnightCharacter> IgnoredHolder;
};
