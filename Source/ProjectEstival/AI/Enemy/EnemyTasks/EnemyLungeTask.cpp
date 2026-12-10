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
		FVector Dir = InstanceData.Player->GetActorLocation() - InstanceData.StartingLocation;
		Dir.Z = 0.0f;
		
		const float Dist = Dir.Size();
		
		if (Dist <= KINDA_SMALL_NUMBER) return EStateTreeRunStatus::Failed;
		
		const FVector DirNorm = Dir / Dist;
		InstanceData.Enemy->SetActorRotation(DirNorm.Rotation());
		
		InstanceData.TargetLocation = InstanceData.Player->GetActorLocation() - (DirNorm * InstanceData.LungeOffset);
	}
	else
	{
		return EStateTreeRunStatus::Failed;
	}
	
	if (!InstanceData.Enemy->TryActivateAbility(InstanceData.AbilityTag)) return EStateTreeRunStatus::Failed;
	
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnemyLungeTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FEnemyLungeTaskInstanceData& InstanceData = Context.GetInstanceData<FEnemyLungeTaskInstanceData>(*this);
	
	if (!InstanceData.Enemy) return EStateTreeRunStatus::Failed;
	
	if (InstanceData.DashDuration <= KINDA_SMALL_NUMBER) return EStateTreeRunStatus::Failed;
	
	if (InstanceData.WaitTime <= 0.0f)
	{
		InstanceData.ElapsedTime += DeltaTime;
	
		float Alpha = FMath::Clamp(InstanceData.ElapsedTime / InstanceData.DashDuration, 0.0f, 1.0f);
	
		FVector NewLocation = FMath::Lerp(InstanceData.StartingLocation, InstanceData.TargetLocation, Alpha);
		NewLocation.Z = InstanceData.Enemy->GetActorLocation().Z;
		
		InstanceData.Enemy->SetActorLocation(NewLocation, true);
		
		if (Alpha >= 1.0f && !InstanceData.Enemy->GetLoadout()->IsBusy())
		{
			return EStateTreeRunStatus::Succeeded;
		}
	}
	else
	{
		InstanceData.WaitTime -= DeltaTime;
	}	
	
	return EStateTreeRunStatus::Running;
}
