// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Systems/Mike/Combat/Abilities/AbilityBody.h"
#include "SetMontageEffect.generated.h"

UCLASS(DisplayName = "Set Montage Section")
class PROJECTESTIVAL_API USetMontageEffect : public UAbilityEffect
{
	GENERATED_BODY()
	
public:
	virtual void Execute_Implementation(const FAbilityContext& Context) const override;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Play Montage Effect")
	FName MontageSection;
};
