// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "BucketComponent.generated.h"

class ADiggableGround;
class ADumpZone;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBucketLoadChanged, int32, Load, int32, Capacity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBucketEmptied, int32, CellCount, bool, bScored);

/**
 * The bucket's catch volume. Its local +Z is the bucket opening.
 *
 * Event-driven, no Tick: it reacts to its own transform updates (from arm or
 * drive movement) and to overlap begin/end with the ground and dump zones.
 *  - Opening roughly upright and overlapping ground: scoops cells up to capacity.
 *  - Tipped past the dump angle: empties. Over a dump zone the load scores,
 *    anywhere else it is spilled and lost.
 */
UCLASS(ClassGroup = (DigSite), meta = (BlueprintSpawnableComponent))
class DIGSITE_API UBucketComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	UBucketComponent();

	/** Sets capacity and dump angle from tuning. Call before play or when tuning changes. */
	void Configure(int32 InCapacity, float InDumpTiltDegrees);

	UFUNCTION(BlueprintPure, Category = "Bucket")
	int32 GetLoad() const { return Load; }

	UFUNCTION(BlueprintPure, Category = "Bucket")
	int32 GetCapacity() const { return Capacity; }

	/** Load as a fraction of capacity, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Bucket")
	float GetFillFraction() const;

	/** True when the opening has tipped past the dump angle. */
	UFUNCTION(BlueprintPure, Category = "Bucket")
	bool IsTipped() const;

	UPROPERTY(BlueprintAssignable, Category = "Bucket")
	FOnBucketLoadChanged OnLoadChanged;

	UPROPERTY(BlueprintAssignable, Category = "Bucket")
	FOnBucketEmptied OnEmptied;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	void HandleTransformUpdated(USceneComponent* UpdatedComponent, EUpdateTransformFlags UpdateFlags, ETeleportType Teleport);

	/** Digs or empties depending on tilt and what the bucket is overlapping. */
	void EvaluateBucket();
	void Dig(ADiggableGround& Ground);
	void Empty();
	void SetLoad(int32 NewLoad);

	TWeakObjectPtr<ADiggableGround> OverlappedGround;
	TWeakObjectPtr<ADumpZone> OverlappedDumpZone;

	int32 Capacity = 1;
	int32 Load = 0;

	/** Cosine of the dump angle; the bucket is tipped when up-dot-up falls below it. */
	float DumpTiltCosine = 0.f;

	FDelegateHandle TransformUpdatedHandle;
};
