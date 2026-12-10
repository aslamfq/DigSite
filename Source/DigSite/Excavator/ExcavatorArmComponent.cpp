// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Excavator/ExcavatorArmComponent.h"

#include "Components/SceneComponent.h"

UExcavatorArmComponent::UExcavatorArmComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	Joints.SetNum(static_cast<int32>(EExcavatorJoint::Count));
}

void UExcavatorArmComponent::Initialize(USceneComponent* SwingPivot, USceneComponent* BoomPivot, USceneComponent* ArmPivot,
	USceneComponent* BucketPivot, const UExcavatorTuningData& TuningData)
{
	auto SetupJoint = [this](EExcavatorJoint Joint, USceneComponent* Pivot, const FExcavatorJointTuning& Tuning)
	{
		FExcavatorJointState& State = Joints[static_cast<int32>(Joint)];
		State.Pivot = Pivot;
		State.Tuning = Tuning;
		State.Angle = Tuning.ConstrainAngle(Tuning.StartAngle);
		ApplyRotation(Joint, State);
	};

	SetupJoint(EExcavatorJoint::Swing, SwingPivot, TuningData.Swing);
	SetupJoint(EExcavatorJoint::Boom, BoomPivot, TuningData.Boom);
	SetupJoint(EExcavatorJoint::Arm, ArmPivot, TuningData.Arm);
	SetupJoint(EExcavatorJoint::Bucket, BucketPivot, TuningData.Bucket);
}

void UExcavatorArmComponent::DriveJoint(EExcavatorJoint Joint, float Input, float DeltaSeconds)
{
	if (!Joints.IsValidIndex(static_cast<int32>(Joint)) || FMath::IsNearlyZero(Input))
	{
		return;
	}

	FExcavatorJointState& State = Joints[static_cast<int32>(Joint)];
	const float Delta = FMath::Clamp(Input, -1.f, 1.f) * State.Tuning.Speed * DeltaSeconds;
	const float NewAngle = State.Tuning.ConstrainAngle(State.Angle + Delta);

	// Held against a limit: nothing moved, so nothing to apply or announce.
	if (FMath::IsNearlyEqual(NewAngle, State.Angle))
	{
		return;
	}

	State.Angle = NewAngle;
	ApplyRotation(Joint, State);
	OnJointMoved.Broadcast(Joint, NewAngle);
}

float UExcavatorArmComponent::GetJointAngle(EExcavatorJoint Joint) const
{
	return Joints.IsValidIndex(static_cast<int32>(Joint)) ? Joints[static_cast<int32>(Joint)].Angle : 0.f;
}

void UExcavatorArmComponent::ApplyRotation(EExcavatorJoint Joint, const FExcavatorJointState& State)
{
	if (!State.Pivot)
	{
		return;
	}

	// The swing turns about the vertical axis; the boom, arm and bucket pitch in the arm's plane.
	const FRotator Rotation = (Joint == EExcavatorJoint::Swing)
		? FRotator(0.f, State.Angle, 0.f)
		: FRotator(State.Angle, 0.f, 0.f);

	State.Pivot->SetRelativeRotation(Rotation);
}
