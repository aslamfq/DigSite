// Copyright (c) 2026 Aslam Afiq. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DigSitePlayerController.generated.h"

class UDigSiteHUDWidget;
class UInputAction;
class UInputMappingContext;

/**
 * Adds the input mapping context, creates the HUD and handles restart.
 * Restart is bound here, not on the pawn, so it still works after the round
 * ends and the pawn's input is disabled.
 */
UCLASS()
class DIGSITE_API ADigSitePlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	/** Keyboard and gamepad mappings for every DigSite action. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Bool action: reloads the level once the round is over. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RestartAction;

	/** Blueprint layout subclass of UDigSiteHUDWidget. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UDigSiteHUDWidget> HUDWidgetClass;

private:
	void HandleRestart();

	UPROPERTY(Transient)
	TObjectPtr<UDigSiteHUDWidget> HUDWidget;
};
