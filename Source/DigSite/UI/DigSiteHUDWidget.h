// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Game/DigSiteGameState.h"
#include "DigSiteHUDWidget.generated.h"

class UBucketComponent;
class UProgressBar;
class UTextBlock;

/**
 * HUD logic in C++, layout in a Blueprint subclass. The subclass must contain
 * widgets with the BindWidget names below. Updates are pushed by delegates
 * (game state and bucket), so there is no per-frame binding or Tick.
 */
UCLASS(Abstract)
class DIGSITE_API UDigSiteHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Switches the bucket readout to the given pawn's bucket. Safe to call with null. */
	void ObservePawn(APawn* Pawn);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BucketFillBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BucketText;

	/** Shown when the round ends. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RoundMessageText;

private:
	UFUNCTION()
	void HandleScoreChanged(int32 Score, int32 TargetScore);

	UFUNCTION()
	void HandleTimeRemainingChanged(int32 SecondsRemaining);

	UFUNCTION()
	void HandleRoundStateChanged(EDigSiteRoundState NewState);

	UFUNCTION()
	void HandleBucketLoadChanged(int32 Load, int32 Capacity);

	TWeakObjectPtr<ADigSiteGameState> ObservedGameState;
	TWeakObjectPtr<UBucketComponent> ObservedBucket;
};
