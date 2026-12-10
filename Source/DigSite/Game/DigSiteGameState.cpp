// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Game/DigSiteGameState.h"

void ADigSiteGameState::StartRound(int32 InTargetScore, int32 InSeconds)
{
	Score = 0;
	TargetScore = InTargetScore;
	OnScoreChanged.Broadcast(Score, TargetScore);
	SetSecondsRemaining(InSeconds);
	SetRoundState(EDigSiteRoundState::InProgress);
}

void ADigSiteGameState::AddScore(int32 Points)
{
	if (Points == 0)
	{
		return;
	}

	Score += Points;
	OnScoreChanged.Broadcast(Score, TargetScore);
}

void ADigSiteGameState::SetSecondsRemaining(int32 InSeconds)
{
	SecondsRemaining = FMath::Max(0, InSeconds);
	OnTimeRemainingChanged.Broadcast(SecondsRemaining);
}

void ADigSiteGameState::SetRoundState(EDigSiteRoundState NewState)
{
	if (NewState == RoundState)
	{
		return;
	}

	RoundState = NewState;
	OnRoundStateChanged.Broadcast(RoundState);
}
