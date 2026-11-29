#include "EnemyLungeTask.h"
#include "StateTreeExecutionContext.h"
#include "AI/Enemy/EnemyBaseCharacter.h"

EStateTreeRunStatus FEnemyLungeTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FEnemyLungeTaskInstanceData& InstanceData = Context.GetInstanceData<FEnemyLungeTaskInstanceData>(*this);
	
	if (!InstanceData.Enemy) return EStateTreeRunStatus::Failed;
	
	InstanceData.StartingLocation = InstanceData.Enemy->GetActorLocation();
	InstanceData.ElapsedTime = 0.0f;
	
	if (InstanceData.Player)
	{
		InstanceData.TargetLocation = InstanceData.Player->GetActorLocation();
	}
	else
	{
		return EStateTreeRunStatus::Failed;
	}
	
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnemyLungeTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FEnemyLungeTaskInstanceData& InstanceData = Context.GetInstanceData<FEnemyLungeTaskInstanceData>(*this);
	
	if (!InstanceData.Enemy) return EStateTreeRunStatus::Failed;
	
	InstanceData.ElapsedTime += DeltaTime;
	
	if (InstanceData.DashDuration <= KINDA_SMALL_NUMBER) return EStateTreeRunStatus::Failed;
	
	float Alpha = FMath::Clamp(InstanceData.ElapsedTime / InstanceData.DashDuration, 0.0f, 1.0f);
	
	FVector NewLocation = FMath::Lerp(InstanceData.StartingLocation, InstanceData.TargetLocation, Alpha);
	
	FHitResult HitResult;
	InstanceData.Enemy->SetActorLocation(NewLocation, false);
	
	if (Alpha >= 1.0f)
	{
		InstanceData.Enemy->TryActivateAbility(InstanceData.AbilityTag);
		
		return EStateTreeRunStatus::Succeeded;
	}

	return EStateTreeRunStatus::Running;
}
