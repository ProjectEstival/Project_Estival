// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GameplayTagContainer.h"
#include "Perception/AIPerceptionTypes.h"
#include "EnemyAIController.generated.h"

class UStateTreeAIComponent;
class UAIPerceptionComponent;
class AEstivalBaseCharacter;
class UAnimMontage;

UCLASS()
class PROJECTESTIVAL_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()
	
public:

	AEnemyAIController(const FObjectInitializer& ObjectInitializer);
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "AI Senses")
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComp;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "AI State Tree")
	TObjectPtr<UStateTreeAIComponent> StateTree;
	
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Targets")
	TObjectPtr<AEstivalBaseCharacter> PlayerRef;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Timers")
	float CheckDistTimer = 2.0f;
	
	UPROPERTY()
	TArray<AEstivalBaseCharacter*> Players;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Tags", meta = (Categories = "AI.Enemy.StateTree.ReEvaluateChaseTarget"))
	FGameplayTag ReEvaluateChaseTargetTag;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Tags", meta = (Categories = "AI.Enemy.StateTree.ChangeToDefence"))
	FGameplayTag ChangeToDefence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Team")
	FGenericTeamId TeamID = 1;
	
	void PoolAcquired();
	
	void PoolReleased();
	
protected:
	
	virtual void BeginPlay() override;
	
	void OnPossess(APawn* InPawn) override;
	
	void OnUnPossess() override;
	
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	
	virtual FGenericTeamId GetGenericTeamId() const override;
	
	FTimerHandle CheckDistanceTimerHandle;
	
private:
	
	UFUNCTION()
	void OnTargetSensorUpdated(AActor* Actor, FAIStimulus Stimulus);
	
	UFUNCTION()
	void OnTargetSensorForgot(AActor* Actor);
	
	UFUNCTION()
	void DistCheck();

	UFUNCTION()
	void Damaged(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);
	
	UFUNCTION()
	void Initialize();
	
};
