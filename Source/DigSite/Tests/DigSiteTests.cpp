// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

// Headless automation tests for the core rules. Run from the editor's Session
// Frontend (filter "DigSite") or the command line; see README.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SceneComponent.h"
#include "Data/ExcavatorTuningData.h"
#include "Digging/DiggableGround.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Digging/BucketComponent.h"
#include "Excavator/ExcavatorArmComponent.h"
#include "Excavator/ExcavatorPawn.h"

namespace DigSiteTests
{
	constexpr uint32 TestFlags = EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float LargeDeltaSeconds = 100.f;

	/** Owns a throwaway game world for the lifetime of a test. */
	struct FScopedTestWorld
	{
		explicit FScopedTestWorld(bool bBeginPlay = false)
		{
			World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			if (bBeginPlay)
			{
				// No game mode here, so begin play through the world settings directly.
				World->InitializeActorsForPlay(FURL());
				World->GetWorldSettings()->NotifyBeginPlay();
			}
		}

		~FScopedTestWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(/*bInformEngineOfWorld*/ false);
		}

		UWorld* World = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJointTuningConstrainTest, "DigSite.Excavator.JointTuningConstrain", DigSiteTests::TestFlags)

bool FJointTuningConstrainTest::RunTest(const FString& Parameters)
{
	const FExcavatorJointTuning Limited(true, -30.f, 60.f, 0.f, 10.f);
	TestEqual(TEXT("Clamps above max"), Limited.ConstrainAngle(90.f), 60.f);
	TestEqual(TEXT("Clamps below min"), Limited.ConstrainAngle(-90.f), -30.f);
	TestEqual(TEXT("Leaves in-range angles"), Limited.ConstrainAngle(15.f), 15.f);

	const FExcavatorJointTuning Unlimited(false, 0.f, 0.f, 0.f, 10.f);
	TestEqual(TEXT("Unlimited joints wrap"), Unlimited.ConstrainAngle(270.f), -90.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmDriveJointTest, "DigSite.Excavator.ArmDriveJoint", DigSiteTests::TestFlags)

bool FArmDriveJointTest::RunTest(const FString& Parameters)
{
	UExcavatorArmComponent* Arm = NewObject<UExcavatorArmComponent>();
	USceneComponent* Swing = NewObject<USceneComponent>();
	USceneComponent* Boom = NewObject<USceneComponent>();
	USceneComponent* ArmPivot = NewObject<USceneComponent>();
	USceneComponent* Bucket = NewObject<USceneComponent>();
	const UExcavatorTuningData& Tuning = *GetDefault<UExcavatorTuningData>();

	Arm->Initialize(Swing, Boom, ArmPivot, Bucket, Tuning);
	TestEqual(TEXT("Boom starts at its start angle"), Arm->GetJointAngle(EExcavatorJoint::Boom), Tuning.Boom.StartAngle);

	constexpr float OneSecond = 1.f;
	Arm->DriveJoint(EExcavatorJoint::Boom, 1.f, OneSecond);
	TestEqual(TEXT("Boom moves at its tuned speed"), Arm->GetJointAngle(EExcavatorJoint::Boom), Tuning.Boom.StartAngle + Tuning.Boom.Speed);

	Arm->DriveJoint(EExcavatorJoint::Boom, 1.f, DigSiteTests::LargeDeltaSeconds);
	TestEqual(TEXT("Boom stops at its max angle"), Arm->GetJointAngle(EExcavatorJoint::Boom), Tuning.Boom.MaxAngle);
	TestEqual(TEXT("Pivot follows the joint"), Boom->GetRelativeRotation().Pitch, static_cast<double>(Tuning.Boom.MaxAngle));

	Arm->DriveJoint(EExcavatorJoint::Bucket, -5.f, DigSiteTests::LargeDeltaSeconds);
	TestEqual(TEXT("Input is clamped and bucket stops at its min angle"), Arm->GetJointAngle(EExcavatorJoint::Bucket), Tuning.Bucket.MinAngle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiggableGroundDigTest, "DigSite.Digging.DigCellsInBox", DigSiteTests::TestFlags)

bool FDiggableGroundDigTest::RunTest(const FString& Parameters)
{
	DigSiteTests::FScopedTestWorld TestWorld;
	ADiggableGround* Ground = TestWorld.World->SpawnActor<ADiggableGround>();
	if (!TestNotNull(TEXT("Ground spawned"), Ground))
	{
		return false;
	}

	// Default grid: 16 x 16 x 4 cells of 50 cm, centred on X/Y, from Z = 0 to 200.
	const int32 StartCells = Ground->GetRemainingCellCount();
	TestEqual(TEXT("Grid is full"), StartCells, 16 * 16 * 4);

	// A box over the centre of the top layer covers a 2 x 2 x 1 block of cell centres.
	const FTransform TopCentre(FVector(0.f, 0.f, 175.f));
	const FVector SmallExtent(60.f, 60.f, 30.f);
	TestEqual(TEXT("Digs the cells inside the box"), Ground->DigCellsInBox(TopCentre, SmallExtent, 100), 4);
	TestEqual(TEXT("Dug cells are gone"), Ground->DigCellsInBox(TopCentre, SmallExtent, 100), 0);

	// A wider box covers 4 x 4 x 1 centres, 4 already dug, but capacity allows only 5.
	const FVector WideExtent(110.f, 110.f, 30.f);
	TestEqual(TEXT("Respects the cell limit"), Ground->DigCellsInBox(TopCentre, WideExtent, 5), 5);
	TestEqual(TEXT("Remaining count tracks digs"), Ground->GetRemainingCellCount(), StartCells - 9);

	const FTransform FarAway(FVector(5000.f, 0.f, 0.f));
	TestEqual(TEXT("Boxes outside the grid dig nothing"), Ground->DigCellsInBox(FarAway, WideExtent, 100), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBucketDigAndSpillTest, "DigSite.Digging.BucketDigAndSpill", DigSiteTests::TestFlags)

bool FBucketDigAndSpillTest::RunTest(const FString& Parameters)
{
	DigSiteTests::FScopedTestWorld TestWorld(/*bBeginPlay*/ true);
	AExcavatorPawn* Excavator = TestWorld.World->SpawnActor<AExcavatorPawn>();
	if (!TestNotNull(TEXT("Excavator spawned"), Excavator))
	{
		return false;
	}
	UBucketComponent* Bucket = Excavator->GetBucket();

	// Put the top soil layer around the bucket; the overlap alone should start digging.
	constexpr float TopLayerCentreHeight = 175.f;
	const FVector GroundLocation = Bucket->GetComponentLocation() - FVector(0.f, 0.f, TopLayerCentreHeight);
	ADiggableGround* Ground = TestWorld.World->SpawnActor<ADiggableGround>(GroundLocation, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Ground spawned"), Ground))
	{
		return false;
	}

	TestFalse(TEXT("Bucket starts upright"), Bucket->IsTipped());
	TestTrue(TEXT("Overlapping the ground fills the bucket"), Bucket->GetLoad() > 0);
	TestEqual(TEXT("Ground lost what the bucket gained"), Ground->GetDugCellCount(), Bucket->GetLoad());

	// Tipping the bucket away from any dump zone spills the load.
	Excavator->GetArmComponent()->DriveJoint(EExcavatorJoint::Bucket, -1.f, DigSiteTests::LargeDeltaSeconds);
	TestTrue(TEXT("Bucket is tipped at its min angle"), Bucket->IsTipped());
	TestEqual(TEXT("Tipping empties the bucket"), Bucket->GetLoad(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
