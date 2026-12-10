// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiggableGround.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCellsDug, int32, CellsDug, int32, CellsRemaining);

/**
 * A block of soil made of cube cells, drawn with one instanced static mesh.
 * The bucket asks it to remove the cells inside the bucket's box; removed
 * cells are collapsed to zero scale so instance indices never shift.
 *
 * DigVolume is the only collider: the bucket overlaps it to start digging and
 * it blocks the excavator chassis so the machine digs from the edge.
 */
UCLASS()
class DIGSITE_API ADiggableGround : public AActor
{
	GENERATED_BODY()

public:
	ADiggableGround();

	virtual void OnConstruction(const FTransform& Transform) override;

	/**
	 * Removes up to MaxCells cells whose centres lie inside an oriented box,
	 * top layer first. BoxTransform must be unscaled (scale goes in BoxExtent).
	 * @return Number of cells removed.
	 */
	int32 DigCellsInBox(const FTransform& BoxTransform, const FVector& BoxExtent, int32 MaxCells);

	/** True if Component is this ground's dig volume. */
	bool IsDigVolume(const UPrimitiveComponent* Component) const;

	UFUNCTION(BlueprintPure, Category = "Digging")
	int32 GetRemainingCellCount() const { return RemainingCellCount; }

	UFUNCTION(BlueprintPure, Category = "Digging")
	int32 GetDugCellCount() const { return GetTotalCellCount() - RemainingCellCount; }

	/** Total volume dug so far, in cubic metres. */
	UFUNCTION(BlueprintPure, Category = "Digging")
	float GetDugVolumeCubicMeters() const;

	/** Fires after each dig that removed at least one cell. */
	UPROPERTY(BlueprintAssignable, Category = "Digging")
	FOnCellsDug OnCellsDug;

protected:
	virtual void PostInitializeComponents() override;

	/** Number of cells along X, Y and Z (Z is depth). */
	UPROPERTY(EditAnywhere, Category = "Digging", meta = (ClampMin = "1", ClampMax = "64"))
	FIntVector GridSize = FIntVector(16, 16, 4);

	/** Edge length of one cube cell. */
	UPROPERTY(EditAnywhere, Category = "Digging", meta = (Units = "Centimeters", ClampMin = "10"))
	float CellSize = 50.f;

	/** Visual size of a cell relative to CellSize; below 1 leaves a gap so the grid reads clearly. */
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (ClampMin = "0.5", ClampMax = "1"))
	float CellVisualScale = 0.96f;

	UPROPERTY(EditAnywhere, Category = "Appearance")
	FLinearColor SoilColor = FLinearColor(0.25f, 0.15f, 0.07f);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> DigVolume;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> CellInstances;

private:
	void BuildGrid();
	int32 GetTotalCellCount() const { return GridSize.X * GridSize.Y * GridSize.Z; }
	int32 GetCellIndex(int32 X, int32 Y, int32 Z) const { return X + GridSize.X * (Y + GridSize.Y * Z); }

	/** Centre of a cell in actor space. The grid is centred on X/Y and sits on Z = 0. */
	FVector GetCellCenter(int32 X, int32 Y, int32 Z) const;

	/** Actor-space corner of cell (0, 0, 0). */
	FVector GetGridMin() const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SoilMaterial;

	/** One bit per cell; false once dug. */
	TBitArray<> CellAlive;

	int32 RemainingCellCount = 0;
};
