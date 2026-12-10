// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DumpZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLoadReceived, int32, CellCount, int32, Points);

/**
 * A placeholder dump truck. Tipping a loaded bucket inside ReceiveVolume hands
 * the load over; the zone converts it to points and announces it. The game mode
 * listens for that announcement, so the zone knows nothing about scoring rules
 * beyond its own points-per-cell value.
 */
UCLASS()
class DIGSITE_API ADumpZone : public AActor
{
	GENERATED_BODY()

public:
	ADumpZone();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Accepts a bucket load and broadcasts OnLoadReceived. Returns the points awarded. */
	int32 ReceiveLoad(int32 CellCount);

	/** True if Component is this zone's receive volume. */
	bool IsReceiveVolume(const UPrimitiveComponent* Component) const;

	UPROPERTY(BlueprintAssignable, Category = "Dump Zone")
	FOnLoadReceived OnLoadReceived;

protected:
	/** Points awarded for each soil cell dumped here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dump Zone", meta = (ClampMin = "0"))
	int32 PointsPerCell = 10;

	UPROPERTY(EditAnywhere, Category = "Appearance")
	FLinearColor BodyColor = FLinearColor(0.05f, 0.2f, 0.6f);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	/** The bucket must be inside this box when it tips to score. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> ReceiveVolume;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BedMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CabMesh;
};
