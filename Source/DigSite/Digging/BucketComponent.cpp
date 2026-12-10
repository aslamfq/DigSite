// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Digging/BucketComponent.h"

#include "DigSite.h"
#include "Digging/DiggableGround.h"
#include "Digging/DumpZone.h"

UBucketComponent::UBucketComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// Overlap-only sensor: sees world-static volumes (ground, dump zones), never blocks anything.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionObjectType(ECC_WorldDynamic);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
	SetGenerateOverlapEvents(true);
}

void UBucketComponent::Configure(int32 InCapacity, float InDumpTiltDegrees)
{
	Capacity = FMath::Max(1, InCapacity);
	DumpTiltCosine = FMath::Cos(FMath::DegreesToRadians(InDumpTiltDegrees));
	SetLoad(FMath::Min(Load, Capacity));
}

float UBucketComponent::GetFillFraction() const
{
	return static_cast<float>(Load) / static_cast<float>(Capacity);
}

bool UBucketComponent::IsTipped() const
{
	return FVector::DotProduct(GetUpVector(), FVector::UpVector) < DumpTiltCosine;
}

void UBucketComponent::BeginPlay()
{
	Super::BeginPlay();

	OnComponentBeginOverlap.AddDynamic(this, &UBucketComponent::HandleBeginOverlap);
	OnComponentEndOverlap.AddDynamic(this, &UBucketComponent::HandleEndOverlap);

	// Fires whenever this component moves, including when a parent joint rotates.
	TransformUpdatedHandle = TransformUpdated.AddUObject(this, &UBucketComponent::HandleTransformUpdated);
}

void UBucketComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TransformUpdated.Remove(TransformUpdatedHandle);
	Super::EndPlay(EndPlayReason);
}

void UBucketComponent::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ADiggableGround* Ground = Cast<ADiggableGround>(OtherActor); Ground && Ground->IsDigVolume(OtherComp))
	{
		OverlappedGround = Ground;
	}
	else if (ADumpZone* DumpZone = Cast<ADumpZone>(OtherActor); DumpZone && DumpZone->IsReceiveVolume(OtherComp))
	{
		OverlappedDumpZone = DumpZone;
	}

	// Overlaps are resolved after the move that caused them, so evaluate now rather than wait for the next move.
	EvaluateBucket();
}

void UBucketComponent::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OverlappedGround.Get() == OtherActor)
	{
		OverlappedGround.Reset();
	}
	else if (OverlappedDumpZone.Get() == OtherActor)
	{
		OverlappedDumpZone.Reset();
	}
}

void UBucketComponent::HandleTransformUpdated(USceneComponent* UpdatedComponent, EUpdateTransformFlags UpdateFlags,
	ETeleportType Teleport)
{
	EvaluateBucket();
}

void UBucketComponent::EvaluateBucket()
{
	if (IsTipped())
	{
		if (Load > 0)
		{
			Empty();
		}
		return;
	}

	if (ADiggableGround* Ground = OverlappedGround.Get(); Ground && Load < Capacity)
	{
		Dig(*Ground);
	}
}

void UBucketComponent::Dig(ADiggableGround& Ground)
{
	// The ground wants an unscaled transform; the scaled extent carries the size.
	const FTransform BoxTransform(GetComponentQuat(), GetComponentLocation());
	const int32 Dug = Ground.DigCellsInBox(BoxTransform, GetScaledBoxExtent(), Capacity - Load);
	if (Dug > 0)
	{
		SetLoad(Load + Dug);
	}
}

void UBucketComponent::Empty()
{
	const int32 Emptied = Load;
	ADumpZone* DumpZone = OverlappedDumpZone.Get();
	if (DumpZone)
	{
		DumpZone->ReceiveLoad(Emptied);
	}
	else
	{
		UE_LOG(LogDigSite, Verbose, TEXT("%s spilled %d cells outside a dump zone."), *GetName(), Emptied);
	}

	SetLoad(0);
	OnEmptied.Broadcast(Emptied, DumpZone != nullptr);
}

void UBucketComponent::SetLoad(int32 NewLoad)
{
	if (NewLoad == Load)
	{
		return;
	}

	Load = NewLoad;
	OnLoadChanged.Broadcast(Load, Capacity);
}
