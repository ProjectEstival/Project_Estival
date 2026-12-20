// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Systems/Maria/Pooling System/Poolable.h"
#include "EnemyBaseCharacter.generated.h"

class UStateTree;
class UAnimMontage;
class ULootDropComponent;

UCLASS()
class PROJECTESTIVAL_API AEnemyBaseCharacter : public AEstivalBaseCharacter, public IPoolable
{
	GENERATED_BODY()

public: 

	AEnemyBaseCharacter(const FObjectInitializer& ObjectInitializer);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI State Tree")
	TObjectPtr<UStateTree> StateTreeAsset;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI Animaions")
	UAnimMontage* HitMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI Animaions")
	UAnimMontage* DeathMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI Resources")
	FGameplayTag HealthTag;
	
	// christina
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<ULootDropComponent> LootDrop;
	
	virtual void BeginPlay() override;
	
	UFUNCTION()
	void Dead();
	
	UFUNCTION()
	void DeathAnim();
	
	virtual void OnAcquired_Implementation() override;
	virtual void OnReleased_Implementation() override;

private:
	
	UFUNCTION()
	void HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);
	
};