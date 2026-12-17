#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "EnemyLungeTask.generated.h"

class AEnemyAIController;
class AEstivalBaseCharacter;
class AEnemyBaseCharacter;

USTRUCT(BlueprintType)
struct FEnemyLungeTaskInstanceData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AEnemyBaseCharacter> Enemy;
	
	UPROPERTY(EditAnywhere, Category = "Parameter")
	TObjectPtr<AEstivalBaseCharacter> Player;
	
	UPROPERTY(EditAnywhere, Category = "Parameter", meta=(Categories="Ability."))
	FGameplayTag AbilityTag;
	
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float LungeOffset = 100.f;
	
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float DashDuration = 0.7f;
	
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float WaitTime = 0.0f;
	
	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;
	
	UPROPERTY()
	FVector StartingLocation = FVector::ZeroVector;

	UPROPERTY()
	float ElapsedTime = 0.0f;
};

USTRUCT(BlueprintType)
struct FEnemyLungeTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	
	using FInstanceDataType = FEnemyLungeTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	
protected:

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};