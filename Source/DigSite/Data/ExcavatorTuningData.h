// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ExcavatorTuningData.generated.h"

/** Angle range and rotation speed for one excavator joint (swing, boom, arm or bucket). */
USTRUCT(BlueprintType)
struct DIGSITE_API FExcavatorJointTuning
{
	GENERATED_BODY()

	FExcavatorJointTuning() = default;
	FExcavatorJointTuning(bool bInLimitAngle, float InMinAngle, float InMaxAngle, float InStartAngle, float InSpeed);

	/** Whether MinAngle and MaxAngle are enforced. The cab swing is normally unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint")
	bool bLimitAngle = true;

	/** Lowest allowed angle, relative to the parent part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint", meta = (Units = "Degrees", EditCondition = "bLimitAngle"))
	float MinAngle = -45.f;

	/** Highest allowed angle, relative to the parent part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint", meta = (Units = "Degrees", EditCondition = "bLimitAngle"))
	float MaxAngle = 45.f;

	/** Angle the joint is set to when the excavator spawns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint", meta = (Units = "Degrees"))
	float StartAngle = 0.f;

	/** Rotation speed at full input. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint", meta = (Units = "DegreesPerSecond", ClampMin = "0"))
	float Speed = 30.f;

	/** Clamps to [MinAngle, MaxAngle] when limited, otherwise wraps to (-180, 180]. */
	float ConstrainAngle(float Angle) const;
};

/**
 * Every tuning value for the excavator in one asset: joint limits and speeds,
 * drive speeds and bucket behaviour. Designers duplicate this asset to make a
 * heavier or faster machine without touching code.
 */
UCLASS(BlueprintType)
class DIGSITE_API UExcavatorTuningData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UExcavatorTuningData();

	/** Upper structure rotation around the vertical axis. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Joints")
	FExcavatorJointTuning Swing;

	/** Boom pitch relative to the upper structure. Positive raises the boom. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Joints")
	FExcavatorJointTuning Boom;

	/** Arm (dipper) pitch relative to the boom. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Joints")
	FExcavatorJointTuning Arm;

	/** Bucket pitch relative to the arm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Joints")
	FExcavatorJointTuning Bucket;

	/** Top speed driving forwards. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drive", meta = (Units = "CentimetersPerSecond", ClampMin = "0"))
	float MaxForwardSpeed = 300.f;

	/** Top speed driving backwards. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drive", meta = (Units = "CentimetersPerSecond", ClampMin = "0"))
	float MaxReverseSpeed = 200.f;

	/** Turn rate at full input when counter-rotating the tracks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drive", meta = (Units = "DegreesPerSecond", ClampMin = "0"))
	float TurnRate = 35.f;

	/** How many soil cells the bucket holds when full. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bucket", meta = (ClampMin = "1"))
	int32 BucketCapacity = 12;

	/**
	 * How far the bucket opening must tip away from facing straight up before the
	 * load falls out. Below this angle the bucket can dig; above it, it empties.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bucket", meta = (Units = "Degrees", ClampMin = "0", ClampMax = "180"))
	float DumpTiltAngle = 120.f;
};
