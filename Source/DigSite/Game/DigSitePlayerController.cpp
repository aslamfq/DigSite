// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#include "Game/DigSitePlayerController.h"

#include "Blueprint/UserWidget.h"
#include "DigSite.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Game/DigSiteGameMode.h"
#include "Game/DigSiteGameState.h"
#include "UI/DigSiteHUDWidget.h"

void ADigSitePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			InputSubsystem->AddMappingContext(DefaultMappingContext, /*Priority*/ 0);
		}
		else
		{
			UE_LOG(LogDigSite, Warning, TEXT("%s has no DefaultMappingContext; controls will not work."), *GetName());
		}
	}

	if (HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UDigSiteHUDWidget>(this, HUDWidgetClass);
		HUDWidget->AddToViewport();
		HUDWidget->ObservePawn(GetPawn());
	}
	else
	{
		UE_LOG(LogDigSite, Warning, TEXT("%s has no HUDWidgetClass; the HUD is hidden."), *GetName());
	}
}

void ADigSitePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent); EnhancedInput && RestartAction)
	{
		EnhancedInput->BindAction(RestartAction, ETriggerEvent::Started, this, &ADigSitePlayerController::HandleRestart);
	}
}

void ADigSitePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (HUDWidget)
	{
		HUDWidget->ObservePawn(InPawn);
	}
}

void ADigSitePlayerController::HandleRestart()
{
	const ADigSiteGameState* State = GetWorld()->GetGameState<ADigSiteGameState>();
	if (State && State->IsRoundInProgress())
	{
		return;
	}

	if (ADigSiteGameMode* GameMode = GetWorld()->GetAuthGameMode<ADigSiteGameMode>())
	{
		GameMode->RestartRound();
	}
}
