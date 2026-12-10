// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "DigSiteGameState.generated.h"

UENUM(BlueprintType)
enum class EDigSiteRoundState : uint8
{
	WaitingToStart,
	InProgress,
	Won,
	Lost
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnScoreChanged, int32, Score, int32, TargetScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeRemainingChanged, int32, SecondsRemaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundStateChanged, EDigSiteRoundState, NewState);

/**
 * Holds the round's observable state: score, target, time left and win/lose.
 * The game mode writes it; the HUD and anything else read it and bind to its
 * delegates. Single-player, so nothing is replicated.
 */
UCLASS()
class DIGSITE_API ADigSiteGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Round")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintPure, Category = "Round")
	int32 GetTargetScore() const { return TargetScore; }

	UFUNCTION(BlueprintPure, Category = "Round")
	int32 GetSecondsRemaining() const { return SecondsRemaining; }

	UFUNCTION(BlueprintPure, Category = "Round")
	EDigSiteRoundState GetRoundState() const { return RoundState; }

	UFUNCTION(BlueprintPure, Category = "Round")
	bool IsRoundInProgress() const { return RoundState == EDigSiteRoundState::InProgress; }

	/** Resets score, sets target and time, and moves to InProgress. */
	void StartRound(int32 InTargetScore, int32 InSeconds);
	void AddScore(int32 Points);
	void SetSecondsRemaining(int32 InSeconds);
	void SetRoundState(EDigSiteRoundState NewState);

	UPROPERTY(BlueprintAssignable, Category = "Round")
	FOnScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category = "Round")
	FOnTimeRemainingChanged OnTimeRemainingChanged;

	UPROPERTY(BlueprintAssignable, Category = "Round")
	FOnRoundStateChanged OnRoundStateChanged;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Round")
	int32 Score = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Round")
	int32 TargetScore = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Round")
	int32 SecondsRemaining = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Round")
	EDigSiteRoundState RoundState = EDigSiteRoundState::WaitingToStart;
};
