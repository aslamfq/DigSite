// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Digging/DumpZone.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace DumpZoneLayout
{
	constexpr float EngineShapeSize = 100.f;
	const FName ColorParameterName(TEXT("Color"));

	// Truck sizes in centimetres. The bed is open-topped in spirit; a solid box keeps it simple.
	const FVector BedSize(450.f, 250.f, 120.f);
	const FVector BedLocation(0.f, 0.f, 110.f);
	const FVector CabSize(160.f, 250.f, 260.f);
	const FVector CabLocation(320.f, 0.f, 180.f);

	/** The receive volume sits above the bed, tall enough to catch a bucket held high. */
	const FVector ReceiveExtent(240.f, 140.f, 200.f);
	const FVector ReceiveLocation(0.f, 0.f, 370.f);
}

ADumpZone::ADumpZone()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	ReceiveVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("ReceiveVolume"));
	ReceiveVolume->SetupAttachment(Root);
	ReceiveVolume->SetBoxExtent(DumpZoneLayout::ReceiveExtent);
	ReceiveVolume->SetRelativeLocation(DumpZoneLayout::ReceiveLocation);
	ReceiveVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ReceiveVolume->SetCollisionObjectType(ECC_WorldStatic);
	ReceiveVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	ReceiveVolume->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	ReceiveVolume->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* const Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;

	auto MakeBodyPart = [this, Cube](FName Name, const FVector& Size, const FVector& Location)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Root);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Size / DumpZoneLayout::EngineShapeSize);
		Part->SetStaticMesh(Cube);
		// Solid to the excavator only; the bucket and ground traces pass through.
		Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Part->SetCollisionObjectType(ECC_WorldStatic);
		Part->SetCollisionResponseToAllChannels(ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Part->SetGenerateOverlapEvents(false);
		return Part;
	};

	BedMesh = MakeBodyPart(TEXT("BedMesh"), DumpZoneLayout::BedSize, DumpZoneLayout::BedLocation);
	CabMesh = MakeBodyPart(TEXT("CabMesh"), DumpZoneLayout::CabSize, DumpZoneLayout::CabLocation);
}

void ADumpZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	for (UStaticMeshComponent* Part : { BedMesh.Get(), CabMesh.Get() })
	{
		if (UMaterialInstanceDynamic* Material = Part->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(DumpZoneLayout::ColorParameterName, BodyColor);
		}
	}
}

int32 ADumpZone::ReceiveLoad(int32 CellCount)
{
	if (CellCount <= 0)
	{
		return 0;
	}

	const int32 Points = CellCount * PointsPerCell;
	OnLoadReceived.Broadcast(CellCount, Points);
	return Points;
}

bool ADumpZone::IsReceiveVolume(const UPrimitiveComponent* Component) const
{
	return Component != nullptr && Component == ReceiveVolume;
}
