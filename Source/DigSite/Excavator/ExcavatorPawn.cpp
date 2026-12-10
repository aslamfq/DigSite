// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Excavator/ExcavatorPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/ExcavatorTuningData.h"
#include "DigSite.h"
#include "Digging/BucketComponent.h"
#include "EnhancedInputComponent.h"
#include "Excavator/ExcavatorArmComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

/** Placeholder machine dimensions in centimetres. Swap the meshes for art; keep the pivots. */
namespace ExcavatorLayout
{
	constexpr float EngineShapeSize = 100.f;
	const FName ColorParameterName(TEXT("Color"));

	const FVector ChassisExtent(220.f, 160.f, 45.f);
	const FVector TrackSize(460.f, 90.f, 100.f);
	constexpr float TrackOffsetY = 125.f;

	const FVector SwingPivotLocation(0.f, 0.f, 45.f);
	const FVector UpperBodySize(320.f, 260.f, 90.f);
	const FVector UpperBodyLocation(-30.f, 0.f, 45.f);
	const FVector CabSize(130.f, 100.f, 150.f);
	const FVector CabLocation(60.f, 75.f, 165.f);

	const FVector BoomPivotLocation(130.f, -35.f, 90.f);
	constexpr float BoomLength = 500.f;
	constexpr float BoomThickness = 50.f;
	constexpr float ArmLength = 350.f;
	constexpr float ArmThickness = 40.f;

	/** Bucket and its catch box share a centre so the box matches what the player sees. */
	const FVector BucketSize(110.f, 110.f, 70.f);
	const FVector BucketCenter(55.f, 0.f, 0.f);
	constexpr float LoadMaxHeight = 40.f;

	const FVector CameraBoomLocation(0.f, 0.f, 250.f);
	const FRotator CameraBoomRotation(-25.f, 0.f, 0.f);
	constexpr float CameraDistance = 1600.f;
	constexpr float CameraLagSpeed = 8.f;
}

AExcavatorPawn::AExcavatorPawn()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* const Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;

	// Visual parts never collide; the chassis box and the bucket sensor do all the physics queries.
	auto MakeMesh = [this, Cube](FName Name, USceneComponent* Parent, const FVector& Size, const FVector& Location)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Parent);
		Mesh->SetStaticMesh(Cube);
		Mesh->SetRelativeLocation(Location);
		Mesh->SetRelativeScale3D(Size / ExcavatorLayout::EngineShapeSize);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		return Mesh;
	};

	Chassis = CreateDefaultSubobject<UBoxComponent>(TEXT("Chassis"));
	SetRootComponent(Chassis);
	Chassis->SetBoxExtent(ExcavatorLayout::ChassisExtent);
	Chassis->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Chassis->SetGenerateOverlapEvents(false);

	LeftTrack = MakeMesh(TEXT("LeftTrack"), Chassis, ExcavatorLayout::TrackSize, FVector(0.f, -ExcavatorLayout::TrackOffsetY, 0.f));
	RightTrack = MakeMesh(TEXT("RightTrack"), Chassis, ExcavatorLayout::TrackSize, FVector(0.f, ExcavatorLayout::TrackOffsetY, 0.f));

	SwingPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SwingPivot"));
	SwingPivot->SetupAttachment(Chassis);
	SwingPivot->SetRelativeLocation(ExcavatorLayout::SwingPivotLocation);

	UpperBody = MakeMesh(TEXT("UpperBody"), SwingPivot, ExcavatorLayout::UpperBodySize, ExcavatorLayout::UpperBodyLocation);
	Cab = MakeMesh(TEXT("Cab"), SwingPivot, ExcavatorLayout::CabSize, ExcavatorLayout::CabLocation);

	BoomPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BoomPivot"));
	BoomPivot->SetupAttachment(SwingPivot);
	BoomPivot->SetRelativeLocation(ExcavatorLayout::BoomPivotLocation);
	BoomMesh = MakeMesh(TEXT("BoomMesh"), BoomPivot,
		FVector(ExcavatorLayout::BoomLength, ExcavatorLayout::BoomThickness, ExcavatorLayout::BoomThickness),
		FVector(ExcavatorLayout::BoomLength * 0.5f, 0.f, 0.f));

	ArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ArmPivot"));
	ArmPivot->SetupAttachment(BoomPivot);
	ArmPivot->SetRelativeLocation(FVector(ExcavatorLayout::BoomLength, 0.f, 0.f));
	ArmMesh = MakeMesh(TEXT("ArmMesh"), ArmPivot,
		FVector(ExcavatorLayout::ArmLength, ExcavatorLayout::ArmThickness, ExcavatorLayout::ArmThickness),
		FVector(ExcavatorLayout::ArmLength * 0.5f, 0.f, 0.f));

	BucketPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BucketPivot"));
	BucketPivot->SetupAttachment(ArmPivot);
	BucketPivot->SetRelativeLocation(FVector(ExcavatorLayout::ArmLength, 0.f, 0.f));
	BucketMesh = MakeMesh(TEXT("BucketMesh"), BucketPivot, ExcavatorLayout::BucketSize, ExcavatorLayout::BucketCenter);

	Bucket = CreateDefaultSubobject<UBucketComponent>(TEXT("Bucket"));
	Bucket->SetupAttachment(BucketPivot);
	Bucket->SetRelativeLocation(ExcavatorLayout::BucketCenter);
	Bucket->SetBoxExtent(ExcavatorLayout::BucketSize * 0.5f);

	// Load sits on the bucket's open (+Z) face and grows upwards as it fills.
	LoadMesh = MakeMesh(TEXT("LoadMesh"), Bucket,
		FVector(ExcavatorLayout::BucketSize.X, ExcavatorLayout::BucketSize.Y, ExcavatorLayout::LoadMaxHeight),
		FVector(0.f, 0.f, ExcavatorLayout::BucketSize.Z * 0.5f));
	LoadMesh->SetVisibility(false);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(SwingPivot);
	CameraBoom->SetRelativeLocation(ExcavatorLayout::CameraBoomLocation);
	CameraBoom->SetRelativeRotation(ExcavatorLayout::CameraBoomRotation);
	CameraBoom->TargetArmLength = ExcavatorLayout::CameraDistance;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraLagSpeed = ExcavatorLayout::CameraLagSpeed;
	CameraBoom->CameraRotationLagSpeed = ExcavatorLayout::CameraLagSpeed;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	ArmComponent = CreateDefaultSubobject<UExcavatorArmComponent>(TEXT("ArmComponent"));
}

void AExcavatorPawn::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Runs in the editor too, so the Blueprint viewport shows the start pose and colours.
	ApplyTuning();
	ApplyColors();
}

void AExcavatorPawn::BeginPlay()
{
	Super::BeginPlay();

	if (!TuningData)
	{
		UE_LOG(LogDigSite, Warning, TEXT("%s has no TuningData asset; using class defaults."), *GetName());
	}

	Bucket->OnLoadChanged.AddDynamic(this, &AExcavatorPawn::HandleBucketLoadChanged);
	SnapToGround();
}

const UExcavatorTuningData& AExcavatorPawn::GetTuning() const
{
	return TuningData ? *TuningData : *GetDefault<UExcavatorTuningData>();
}

void AExcavatorPawn::ApplyTuning()
{
	const UExcavatorTuningData& Tuning = GetTuning();
	ArmComponent->Initialize(SwingPivot, BoomPivot, ArmPivot, BucketPivot, Tuning);
	Bucket->Configure(Tuning.BucketCapacity, Tuning.DumpTiltAngle);
}

void AExcavatorPawn::ApplyColors()
{
	auto Tint = [](UStaticMeshComponent* Mesh, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(ExcavatorLayout::ColorParameterName, Color);
		}
	};

	for (UStaticMeshComponent* Mesh : { UpperBody.Get(), Cab.Get(), BoomMesh.Get(), ArmMesh.Get(), BucketMesh.Get() })
	{
		Tint(Mesh, BodyColor);
	}
	Tint(LeftTrack, TrackColor);
	Tint(RightTrack, TrackColor);
	Tint(LoadMesh, LoadColor);
}

void AExcavatorPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogDigSite, Error, TEXT("%s needs an EnhancedInputComponent; check DefaultInput.ini."), *GetName());
		return;
	}

	// Triggered fires every frame while an axis is held, so movement needs no Tick.
	auto Bind = [this, EnhancedInput](const UInputAction* Action, void (AExcavatorPawn::*Handler)(const FInputActionValue&))
	{
		if (Action)
		{
			EnhancedInput->BindAction(Action, ETriggerEvent::Triggered, this, Handler);
		}
		else
		{
			UE_LOG(LogDigSite, Warning, TEXT("%s has an unassigned input action."), *GetName());
		}
	};

	Bind(DriveAction, &AExcavatorPawn::HandleDrive);
	Bind(SwingAction, &AExcavatorPawn::HandleSwing);
	Bind(BoomAction, &AExcavatorPawn::HandleBoom);
	Bind(ArmAction, &AExcavatorPawn::HandleArm);
	Bind(BucketAction, &AExcavatorPawn::HandleBucket);
}

void AExcavatorPawn::HandleDrive(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	const UExcavatorTuningData& Tuning = GetTuning();
	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();

	const float Turn = FMath::Clamp(Input.X, -1.f, 1.f);
	if (!FMath::IsNearlyZero(Turn))
	{
		AddActorWorldRotation(FRotator(0.f, Turn * Tuning.TurnRate * DeltaSeconds, 0.f), /*bSweep*/ true);
	}

	const float Throttle = FMath::Clamp(Input.Y, -1.f, 1.f);
	const float Speed = Throttle * (Throttle >= 0.f ? Tuning.MaxForwardSpeed : Tuning.MaxReverseSpeed);
	if (!FMath::IsNearlyZero(Speed))
	{
		AddActorWorldOffset(GetActorForwardVector() * Speed * DeltaSeconds, /*bSweep*/ true);
		SnapToGround();
	}
}

void AExcavatorPawn::HandleSwing(const FInputActionValue& Value)
{
	ArmComponent->DriveJoint(EExcavatorJoint::Swing, Value.Get<float>(), GetWorld()->GetDeltaSeconds());
}

void AExcavatorPawn::HandleBoom(const FInputActionValue& Value)
{
	ArmComponent->DriveJoint(EExcavatorJoint::Boom, Value.Get<float>(), GetWorld()->GetDeltaSeconds());
}

void AExcavatorPawn::HandleArm(const FInputActionValue& Value)
{
	ArmComponent->DriveJoint(EExcavatorJoint::Arm, Value.Get<float>(), GetWorld()->GetDeltaSeconds());
}

void AExcavatorPawn::HandleBucket(const FInputActionValue& Value)
{
	ArmComponent->DriveJoint(EExcavatorJoint::Bucket, Value.Get<float>(), GetWorld()->GetDeltaSeconds());
}

void AExcavatorPawn::HandleBucketLoadChanged(int32 Load, int32 Capacity)
{
	const float Fill = Bucket->GetFillFraction();
	LoadMesh->SetVisibility(Load > 0);

	FVector Scale = LoadMesh->GetRelativeScale3D();
	Scale.Z = Fill * ExcavatorLayout::LoadMaxHeight / ExcavatorLayout::EngineShapeSize;
	LoadMesh->SetRelativeScale3D(Scale);

	// Keep the bottom of the load on the bucket's open face as it grows.
	LoadMesh->SetRelativeLocation(FVector(0.f, 0.f, (ExcavatorLayout::BucketSize.Z + Fill * ExcavatorLayout::LoadMaxHeight) * 0.5f));
}

void AExcavatorPawn::SnapToGround()
{
	const FVector Location = GetActorLocation();
	const FVector Start = Location + FVector::UpVector * GroundTraceDistance;
	const FVector End = Location - FVector::UpVector * GroundTraceDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ExcavatorGroundSnap), /*bTraceComplex*/ false, this);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		const float RestingZ = Hit.ImpactPoint.Z + Chassis->GetScaledBoxExtent().Z + GroundClearance;
		SetActorLocation(FVector(Location.X, Location.Y, RestingZ));
	}
}
