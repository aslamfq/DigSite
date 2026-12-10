// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/ExcavatorTuningData.h"
#include "ExcavatorArmComponent.generated.h"

class USceneComponent;

/** The four rotating joints of the excavator, from the chassis outwards. */
UENUM(BlueprintType)
enum class EExcavatorJoint : uint8
{
	Swing,
	Boom,
	Arm,
	Bucket,
	Count UMETA(Hidden)
};
ENUM_RANGE_BY_COUNT(EExcavatorJoint, EExcavatorJoint::Count);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnExcavatorJointMoved, EExcavatorJoint, Joint, float, NewAngle);

/** Runtime state for one joint: the pivot it rotates, its limits and its current angle. */
USTRUCT()
struct FExcavatorJointState
{
	GENERATED_BODY()

	/** Scene component rotated by this joint. Everything attached below it follows. */
	UPROPERTY(VisibleInstanceOnly, Category = "Joint")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleInstanceOnly, Category = "Joint")
	FExcavatorJointTuning Tuning;

	/** Current angle relative to the parent part, in degrees. */
	UPROPERTY(VisibleInstanceOnly, Category = "Joint")
	float Angle = 0.f;
};

/**
 * Drives the swing, boom, arm and bucket joints kinematically. Each joint is a
 * pivot scene component; input moves it at the tuned speed and the result is
 * clamped to the tuned limits. The component never ticks: the owning pawn calls
 * DriveJoint from its input events, which fire every frame only while held.
 */
UCLASS(ClassGroup = (DigSite), meta = (BlueprintSpawnableComponent))
class DIGSITE_API UExcavatorArmComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UExcavatorArmComponent();

	/** Assigns the pivot for each joint, copies the tuning and snaps every joint to its start angle. */
	void Initialize(USceneComponent* SwingPivot, USceneComponent* BoomPivot, USceneComponent* ArmPivot,
		USceneComponent* BucketPivot, const UExcavatorTuningData& TuningData);

	/** Moves a joint for one frame. Input is clamped to [-1, 1] and scaled by the joint's speed. */
	UFUNCTION(BlueprintCallable, Category = "Excavator|Arm")
	void DriveJoint(EExcavatorJoint Joint, float Input, float DeltaSeconds);

	/** Current angle of a joint relative to its parent part, in degrees. */
	UFUNCTION(BlueprintPure, Category = "Excavator|Arm")
	float GetJointAngle(EExcavatorJoint Joint) const;

	/** Fires whenever a joint actually moves (not when it is held against a limit). */
	UPROPERTY(BlueprintAssignable, Category = "Excavator|Arm")
	FOnExcavatorJointMoved OnJointMoved;

private:
	static void ApplyRotation(EExcavatorJoint Joint, const FExcavatorJointState& State);

	/** Indexed by EExcavatorJoint. */
	UPROPERTY(VisibleInstanceOnly, Category = "Excavator|Arm")
	TArray<FExcavatorJointState> Joints;
};
