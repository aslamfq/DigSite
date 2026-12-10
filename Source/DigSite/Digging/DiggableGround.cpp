// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Digging/DiggableGround.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace DiggableGroundConstants
{
	/** Engine basic shapes are 100 cm across at scale 1. */
	constexpr float EngineShapeSize = 100.f;
	constexpr float CubicCentimetersPerCubicMeter = 1000000.f;
	const FName ColorParameterName(TEXT("Color"));
}

ADiggableGround::ADiggableGround()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	DigVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("DigVolume"));
	DigVolume->SetupAttachment(Root);
	DigVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DigVolume->SetCollisionObjectType(ECC_WorldStatic);
	DigVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	DigVolume->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap); // the bucket
	DigVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);           // the chassis
	DigVolume->SetGenerateOverlapEvents(true);

	CellInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CellInstances"));
	CellInstances->SetupAttachment(Root);
	CellInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CellInstances->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		CellInstances->SetStaticMesh(CubeMesh.Object);
	}
}

void ADiggableGround::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildGrid();
}

void ADiggableGround::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Level-loaded actors skip OnConstruction at runtime, so build the grid state here.
	// This runs before initial overlaps and BeginPlay, so no dig can be undone by it.
	BuildGrid();
}

void ADiggableGround::BuildGrid()
{
	const FVector GridExtent = FVector(GridSize) * CellSize * 0.5f;
	DigVolume->SetBoxExtent(GridExtent);
	DigVolume->SetRelativeLocation(FVector(0.f, 0.f, GridExtent.Z));

	if (!SoilMaterial)
	{
		SoilMaterial = CellInstances->CreateDynamicMaterialInstance(0);
	}
	if (SoilMaterial)
	{
		SoilMaterial->SetVectorParameterValue(DiggableGroundConstants::ColorParameterName, SoilColor);
	}

	const FVector CellScale(CellSize * CellVisualScale / DiggableGroundConstants::EngineShapeSize);

	TArray<FTransform> Transforms;
	Transforms.Reserve(GetTotalCellCount());
	for (int32 Z = 0; Z < GridSize.Z; ++Z)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			for (int32 X = 0; X < GridSize.X; ++X)
			{
				Transforms.Emplace(FQuat::Identity, GetCellCenter(X, Y, Z), CellScale);
			}
		}
	}

	CellInstances->ClearInstances();
	CellInstances->AddInstances(Transforms, /*bShouldReturnIndices*/ false);

	CellAlive.Init(true, GetTotalCellCount());
	RemainingCellCount = GetTotalCellCount();
}

int32 ADiggableGround::DigCellsInBox(const FTransform& BoxTransform, const FVector& BoxExtent, int32 MaxCells)
{
	if (MaxCells <= 0 || RemainingCellCount == 0 || CellAlive.Num() != GetTotalCellCount())
	{
		return 0;
	}

	// Work in actor space so the grid maths stays axis-aligned.
	const FTransform BoxToActor = BoxTransform.GetRelativeTransform(GetActorTransform());
	const FBox BoxBoundsInActor = FBox(-BoxExtent, BoxExtent).TransformBy(BoxToActor);

	// Narrow the search to the cells under the box's bounds instead of the whole grid.
	const FVector GridMin = GetGridMin();
	auto ToCell = [this](double Coord, double Min, int32 Count)
	{
		return FMath::Clamp(FMath::FloorToInt32((Coord - Min) / CellSize), 0, Count - 1);
	};
	const FBox GridBounds(GridMin, GridMin + FVector(GridSize) * CellSize);
	if (!GridBounds.Intersect(BoxBoundsInActor))
	{
		return 0;
	}

	const FIntVector MinCell(
		ToCell(BoxBoundsInActor.Min.X, GridMin.X, GridSize.X),
		ToCell(BoxBoundsInActor.Min.Y, GridMin.Y, GridSize.Y),
		ToCell(BoxBoundsInActor.Min.Z, GridMin.Z, GridSize.Z));
	const FIntVector MaxCell(
		ToCell(BoxBoundsInActor.Max.X, GridMin.X, GridSize.X),
		ToCell(BoxBoundsInActor.Max.Y, GridMin.Y, GridSize.Y),
		ToCell(BoxBoundsInActor.Max.Z, GridMin.Z, GridSize.Z));

	const FTransform HiddenCell(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	int32 Removed = 0;

	// Top layer first, so the bucket skims soil off the surface.
	for (int32 Z = MaxCell.Z; Z >= MinCell.Z && Removed < MaxCells; --Z)
	{
		for (int32 Y = MinCell.Y; Y <= MaxCell.Y && Removed < MaxCells; ++Y)
		{
			for (int32 X = MinCell.X; X <= MaxCell.X && Removed < MaxCells; ++X)
			{
				const int32 Index = GetCellIndex(X, Y, Z);
				if (!CellAlive[Index])
				{
					continue;
				}

				const FVector CenterInBox = BoxToActor.InverseTransformPosition(GetCellCenter(X, Y, Z));
				if (FMath::Abs(CenterInBox.X) > BoxExtent.X
					|| FMath::Abs(CenterInBox.Y) > BoxExtent.Y
					|| FMath::Abs(CenterInBox.Z) > BoxExtent.Z)
				{
					continue;
				}

				CellAlive[Index] = false;
				CellInstances->UpdateInstanceTransform(Index, HiddenCell, /*bWorldSpace*/ false,
					/*bMarkRenderStateDirty*/ false, /*bTeleport*/ true);
				++Removed;
			}
		}
	}

	if (Removed > 0)
	{
		CellInstances->MarkRenderStateDirty();
		RemainingCellCount -= Removed;
		OnCellsDug.Broadcast(Removed, RemainingCellCount);
	}

	return Removed;
}

bool ADiggableGround::IsDigVolume(const UPrimitiveComponent* Component) const
{
	return Component != nullptr && Component == DigVolume;
}

float ADiggableGround::GetDugVolumeCubicMeters() const
{
	const float CellVolume = CellSize * CellSize * CellSize / DiggableGroundConstants::CubicCentimetersPerCubicMeter;
	return GetDugCellCount() * CellVolume;
}

FVector ADiggableGround::GetCellCenter(int32 X, int32 Y, int32 Z) const
{
	return GetGridMin() + (FVector(X, Y, Z) + FVector(0.5f)) * CellSize;
}

FVector ADiggableGround::GetGridMin() const
{
	return FVector(-GridSize.X * CellSize * 0.5f, -GridSize.Y * CellSize * 0.5f, 0.f);
}
