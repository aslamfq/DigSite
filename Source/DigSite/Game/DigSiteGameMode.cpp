// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Game/DigSiteGameMode.h"

#include "DigSite.h"
#include "Digging/DumpZone.h"
#include "EngineUtils.h"
#include "Excavator/ExcavatorPawn.h"
#include "Game/DigSiteGameState.h"
#include "Game/DigSitePlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace DigSiteGameModeConstants
{
	constexpr float CountdownIntervalSeconds = 1.f;
}

ADigSiteGameMode::ADigSiteGameMode()
{
	DefaultPawnClass = AExcavatorPawn::StaticClass();
	PlayerControllerClass = ADigSitePlayerController::StaticClass();
	GameStateClass = ADigSiteGameState::StaticClass();
}

void ADigSiteGameMode::BeginPlay()
{
	Super::BeginPlay();

	int32 DumpZoneCount = 0;
	for (TActorIterator<ADumpZone> It(GetWorld()); It; ++It)
	{
		It->OnLoadReceived.AddDynamic(this, &ADigSiteGameMode::HandleLoadReceived);
		++DumpZoneCount;
	}
	if (DumpZoneCount == 0)
	{
		UE_LOG(LogDigSite, Warning, TEXT("No ADumpZone in the level; the round cannot be won."));
	}

	if (ADigSiteGameState* State = GetDigSiteGameState())
	{
		State->StartRound(TargetScore, RoundDurationSeconds);
		GetWorldTimerManager().SetTimer(CountdownTimerHandle, this, &ADigSiteGameMode::HandleCountdownTick,
			DigSiteGameModeConstants::CountdownIntervalSeconds, /*bLoop*/ true);
	}
}

void ADigSiteGameMode::HandleLoadReceived(int32 CellCount, int32 Points)
{
	ADigSiteGameState* State = GetDigSiteGameState();
	if (!State || !State->IsRoundInProgress())
	{
		return;
	}

	State->AddScore(Points);
	if (State->GetScore() >= State->GetTargetScore())
	{
		EndRound(/*bWon*/ true);
	}
}

void ADigSiteGameMode::HandleCountdownTick()
{
	ADigSiteGameState* State = GetDigSiteGameState();
	if (!State || !State->IsRoundInProgress())
	{
		return;
	}

	State->SetSecondsRemaining(State->GetSecondsRemaining() - 1);
	if (State->GetSecondsRemaining() == 0)
	{
		EndRound(/*bWon*/ false);
	}
}

void ADigSiteGameMode::EndRound(bool bWon)
{
	GetWorldTimerManager().ClearTimer(CountdownTimerHandle);

	// Freeze the machines; player controllers keep their own input so restart still works.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		if (PlayerController && PlayerController->GetPawn())
		{
			PlayerController->GetPawn()->DisableInput(PlayerController);
		}
	}

	if (ADigSiteGameState* State = GetDigSiteGameState())
	{
		State->SetRoundState(bWon ? EDigSiteRoundState::Won : EDigSiteRoundState::Lost);
	}
}

void ADigSiteGameMode::RestartRound()
{
	UGameplayStatics::OpenLevel(this, FName(UGameplayStatics::GetCurrentLevelName(this)));
}

ADigSiteGameState* ADigSiteGameMode::GetDigSiteGameState() const
{
	return GetGameState<ADigSiteGameState>();
}
