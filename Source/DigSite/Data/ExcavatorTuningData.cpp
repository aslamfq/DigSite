// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Data/ExcavatorTuningData.h"

FExcavatorJointTuning::FExcavatorJointTuning(bool bInLimitAngle, float InMinAngle, float InMaxAngle, float InStartAngle, float InSpeed)
	: bLimitAngle(bInLimitAngle)
	, MinAngle(InMinAngle)
	, MaxAngle(InMaxAngle)
	, StartAngle(InStartAngle)
	, Speed(InSpeed)
{
}

float FExcavatorJointTuning::ConstrainAngle(float Angle) const
{
	return bLimitAngle ? FMath::Clamp(Angle, MinAngle, MaxAngle) : FRotator::NormalizeAxis(Angle);
}

UExcavatorTuningData::UExcavatorTuningData()
	// Defaults describe a mid-sized machine; a data asset overrides them per excavator.
	//                bLimit  Min      Max    Start   Speed
	: Swing (false,   0.f,     0.f,    0.f,   40.f)
	, Boom  (true,  -30.f,    60.f,   20.f,   25.f)
	, Arm   (true, -150.f,   -30.f, -100.f,   35.f)
	, Bucket(true, -130.f,    80.f,   40.f,   60.f)
{
}
