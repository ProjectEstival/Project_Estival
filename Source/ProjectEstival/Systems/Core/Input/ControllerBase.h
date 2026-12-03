// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ControllerBase.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;
struct FInputKeyEventArgs;
class ULocalPlayer;
class ULoadout;

UCLASS(Abstract)
class PROJECTESTIVAL_API AControllerBase : public APlayerController {
	GENERATED_BODY()
	
protected:
	
	UPROPERTY(EditDefaultsOnly, Category = Input)
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;
	
	//setup
	virtual void SetupInputComponent() override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	/** Gives the possessed hero this player's upgrades: ability levels to its loadout, stat upgrades to its stats. */
	void PushUpgradeLevels() const;

	UFUNCTION()
	void HandleUpgradeLevelChanged(ULocalPlayer* ChangedPlayer, FName UpgradeId, int32 NewLevel);
	
	UFUNCTION()
	void HandleLoadoutChanged(ULoadout* OldLoadout, ULoadout* NewLoadout) {	PushUpgradeLevels(); }
};
