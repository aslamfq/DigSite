// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DigSiteGameMode.generated.h"

class ADigSiteGameState;

/**
 * Round rules: a countdown, a target score, and win/lose. Scores loads by
 * listening to every dump zone in the level rather than being called by them.
 * The countdown is a one-second timer, not Tick.
 */
UCLASS()
class DIGSITE_API ADigSiteGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADigSiteGameMode();

	/** Reloads the current level to play again. */
	UFUNCTION(BlueprintCallable, Category = "Round")
	void RestartRound();

protected:
	virtual void BeginPlay() override;

	/** Length of a round. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Round", meta = (ClampMin = "1"))
	int32 RoundDurationSeconds = 180;

	/** Score needed to win before time runs out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Round", meta = (ClampMin = "1"))
	int32 TargetScore = 1200;

private:
	UFUNCTION()
	void HandleLoadReceived(int32 CellCount, int32 Points);

	void HandleCountdownTick();
	void EndRound(bool bWon);

	ADigSiteGameState* GetDigSiteGameState() const;

	FTimerHandle CountdownTimerHandle;
};
