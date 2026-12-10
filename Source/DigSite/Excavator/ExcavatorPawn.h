// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ExcavatorPawn.generated.h"

class UBoxComponent;
class UBucketComponent;
class UCameraComponent;
class UExcavatorArmComponent;
class UExcavatorTuningData;
class UInputAction;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * A tracked excavator built from engine primitives.
 *
 * Component tree:
 *   Chassis (box, collision root)
 *     LeftTrack, RightTrack
 *     SwingPivot            <- swing joint (yaw)
 *       UpperBody, Cab, CameraBoom -> Camera
 *       BoomPivot           <- boom joint (pitch)
 *         ArmPivot          <- arm joint (pitch)
 *           BucketPivot     <- bucket joint (pitch)
 *             Bucket (UBucketComponent) -> LoadMesh
 *
 * The pawn owns input and visuals. Joint maths lives in UExcavatorArmComponent;
 * digging and dumping live in UBucketComponent. All numbers come from the tuning asset.
 */
UCLASS()
class DIGSITE_API AExcavatorPawn : public APawn
{
	GENERATED_BODY()

public:
	AExcavatorPawn();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "Excavator")
	UBucketComponent* GetBucket() const { return Bucket; }

	UFUNCTION(BlueprintPure, Category = "Excavator")
	UExcavatorArmComponent* GetArmComponent() const { return ArmComponent; }

	/** The assigned tuning asset, or the class defaults if none is assigned. */
	const UExcavatorTuningData& GetTuning() const;

protected:
	virtual void BeginPlay() override;

	/** All tuning values. Falls back to UExcavatorTuningData defaults when empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Excavator")
	TObjectPtr<UExcavatorTuningData> TuningData;

	/** Axis2D: X turns, Y drives forwards/backwards. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DriveAction;

	/** Axis1D: rotates the upper structure. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SwingAction;

	/** Axis1D: raises/lowers the boom. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BoomAction;

	/** Axis1D: extends/retracts the arm. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ArmAction;

	/** Axis1D: curls/opens the bucket. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BucketAction;

	UPROPERTY(EditAnywhere, Category = "Appearance")
	FLinearColor BodyColor = FLinearColor(0.9f, 0.6f, 0.05f);

	UPROPERTY(EditAnywhere, Category = "Appearance")
	FLinearColor TrackColor = FLinearColor(0.05f, 0.05f, 0.05f);

	UPROPERTY(EditAnywhere, Category = "Appearance")
	FLinearColor LoadColor = FLinearColor(0.25f, 0.15f, 0.07f);

	/** Gap kept between the chassis and the ground to avoid starting sweeps in penetration. */
	UPROPERTY(EditDefaultsOnly, Category = "Drive", meta = (Units = "Centimeters", ClampMin = "0"))
	float GroundClearance = 2.f;

	/** How far above and below the chassis to look for ground when snapping to it. */
	UPROPERTY(EditDefaultsOnly, Category = "Drive", meta = (Units = "Centimeters", ClampMin = "0"))
	float GroundTraceDistance = 500.f;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Chassis;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftTrack;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightTrack;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> SwingPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> UpperBody;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Cab;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BoomPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BoomMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> ArmPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ArmMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> BucketPivot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BucketMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBucketComponent> Bucket;

	/** Soil shown in the bucket; its height follows the fill level. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LoadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UExcavatorArmComponent> ArmComponent;

private:
	void HandleDrive(const FInputActionValue& Value);
	void HandleSwing(const FInputActionValue& Value);
	void HandleBoom(const FInputActionValue& Value);
	void HandleArm(const FInputActionValue& Value);
	void HandleBucket(const FInputActionValue& Value);

	UFUNCTION()
	void HandleBucketLoadChanged(int32 Load, int32 Capacity);

	/** Pushes tuning into the arm and bucket components. */
	void ApplyTuning();
	void ApplyColors();

	/** Keeps the chassis resting on whatever is below it. */
	void SnapToGround();
};
