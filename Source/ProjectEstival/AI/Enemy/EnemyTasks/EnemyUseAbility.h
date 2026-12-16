#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "EnemyUseAbility.generated.h"

class AEnemyBaseCharacter;
class UAnimMontage;
class UAbilityDefinition;

USTRUCT()
struct FEnemyUseAbilityTaskInstanceData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AEnemyBaseCharacter> Enemy;
	
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(Categories="Ability."))
	FGameplayTag AbilityTag;
};

USTRUCT()
struct FEnemyUseAbility : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	
	using FInstanceDataType = FEnemyUseAbilityTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	
public:
	
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
