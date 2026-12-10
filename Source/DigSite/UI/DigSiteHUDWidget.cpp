// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "UI/DigSiteHUDWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Digging/BucketComponent.h"
#include "Engine/World.h"
#include "Excavator/ExcavatorPawn.h"

#define LOCTEXT_NAMESPACE "DigSiteHUD"

namespace DigSiteHUDConstants
{
	constexpr int32 SecondsPerMinute = 60;
}

void UDigSiteHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RoundMessageText->SetVisibility(ESlateVisibility::Collapsed);

	if (ADigSiteGameState* State = GetWorld()->GetGameState<ADigSiteGameState>())
	{
		ObservedGameState = State;
		State->OnScoreChanged.AddDynamic(this, &UDigSiteHUDWidget::HandleScoreChanged);
		State->OnTimeRemainingChanged.AddDynamic(this, &UDigSiteHUDWidget::HandleTimeRemainingChanged);
		State->OnRoundStateChanged.AddDynamic(this, &UDigSiteHUDWidget::HandleRoundStateChanged);

		// Pull the current values once; delegates only report changes.
		HandleScoreChanged(State->GetScore(), State->GetTargetScore());
		HandleTimeRemainingChanged(State->GetSecondsRemaining());
		HandleRoundStateChanged(State->GetRoundState());
	}

	ObservePawn(GetOwningPlayerPawn());
}

void UDigSiteHUDWidget::NativeDestruct()
{
	if (ADigSiteGameState* State = ObservedGameState.Get())
	{
		State->OnScoreChanged.RemoveAll(this);
		State->OnTimeRemainingChanged.RemoveAll(this);
		State->OnRoundStateChanged.RemoveAll(this);
	}
	ObservePawn(nullptr);

	Super::NativeDestruct();
}

void UDigSiteHUDWidget::ObservePawn(APawn* Pawn)
{
	const AExcavatorPawn* Excavator = Cast<AExcavatorPawn>(Pawn);
	UBucketComponent* NewBucket = Excavator ? Excavator->GetBucket() : nullptr;
	if (NewBucket == ObservedBucket.Get())
	{
		return;
	}

	if (UBucketComponent* OldBucket = ObservedBucket.Get())
	{
		OldBucket->OnLoadChanged.RemoveAll(this);
	}

	ObservedBucket = NewBucket;
	if (NewBucket)
	{
		NewBucket->OnLoadChanged.AddDynamic(this, &UDigSiteHUDWidget::HandleBucketLoadChanged);
		HandleBucketLoadChanged(NewBucket->GetLoad(), NewBucket->GetCapacity());
	}
}

void UDigSiteHUDWidget::HandleScoreChanged(int32 Score, int32 TargetScore)
{
	ScoreText->SetText(FText::Format(LOCTEXT("Score", "Score {0} / {1}"), FText::AsNumber(Score), FText::AsNumber(TargetScore)));
}

void UDigSiteHUDWidget::HandleTimeRemainingChanged(int32 SecondsRemaining)
{
	const int32 Minutes = SecondsRemaining / DigSiteHUDConstants::SecondsPerMinute;
	const int32 Seconds = SecondsRemaining % DigSiteHUDConstants::SecondsPerMinute;
	TimeText->SetText(FText::FromString(FString::Printf(TEXT("%d:%02d"), Minutes, Seconds)));
}

void UDigSiteHUDWidget::HandleRoundStateChanged(EDigSiteRoundState NewState)
{
	switch (NewState)
	{
	case EDigSiteRoundState::Won:
		RoundMessageText->SetText(LOCTEXT("Won", "Target reached!\nPress Enter / Start to play again"));
		RoundMessageText->SetVisibility(ESlateVisibility::HitTestInvisible);
		break;
	case EDigSiteRoundState::Lost:
		RoundMessageText->SetText(LOCTEXT("Lost", "Time's up!\nPress Enter / Start to try again"));
		RoundMessageText->SetVisibility(ESlateVisibility::HitTestInvisible);
		break;
	default:
		RoundMessageText->SetVisibility(ESlateVisibility::Collapsed);
		break;
	}
}

void UDigSiteHUDWidget::HandleBucketLoadChanged(int32 Load, int32 Capacity)
{
	BucketFillBar->SetPercent(Capacity > 0 ? static_cast<float>(Load) / static_cast<float>(Capacity) : 0.f);
	BucketText->SetText(FText::Format(LOCTEXT("Bucket", "Bucket {0} / {1}"), FText::AsNumber(Load), FText::AsNumber(Capacity)));
}

#undef LOCTEXT_NAMESPACE
