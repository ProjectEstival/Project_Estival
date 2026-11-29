#include "EnemyUseAbility.h"
#include "StateTreeExecutionContext.h"
#include "AI/Enemy/EnemyBaseCharacter.h"


EStateTreeRunStatus FEnemyUseAbility::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FEnemyUseAbilityTaskInstanceData& InstanceData = Context.GetInstanceData<FEnemyUseAbilityTaskInstanceData>(*this);
	if (!IsValid(InstanceData.Enemy))
	{
		return EStateTreeRunStatus::Failed;
	}
	
	AEnemyBaseCharacter* EnemyChar = Cast<AEnemyBaseCharacter>(InstanceData.Enemy);
	if (!EnemyChar || !InstanceData.AbilityTag.IsValid())
	{
		return EStateTreeRunStatus::Failed;
	}
	
	const bool bActivated = EnemyChar->TryActivateAbility(InstanceData.AbilityTag);
	
	return bActivated ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

