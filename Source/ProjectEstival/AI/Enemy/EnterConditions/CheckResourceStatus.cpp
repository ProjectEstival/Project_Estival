#include "CheckResourceStatus.h"
#include "StateTreeExecutionContext.h"
#include "AI/Enemy/EnemyBaseCharacter.h"


bool FCheckResourceStatus::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FCheckResourceStatusInstanceData& InstanceData = Context.GetInstanceData(*this);
	
	if (!InstanceData.Enemy || !InstanceData.ResourceTag.IsValid()) return false;
	
	if (!InstanceData.Enemy->GetResources()) return false;
	
	float MaxResource = InstanceData.Enemy->GetResources()->GetMax(InstanceData.ResourceTag);
	float CurrentResource = InstanceData.Enemy->GetResources()->GetFloat(InstanceData.ResourceTag);
	
	if (MaxResource <= 0.0f) return false;

	const float CurrentResourceInPercentage = (CurrentResource / MaxResource) * 100.0f;
	
	switch (InstanceData.ComparisonType)
	{
	case EHPComparisonType::Equal:
		return FMath::IsNearlyEqual(CurrentResourceInPercentage, InstanceData.ResourceThreshold);
	case EHPComparisonType::NotEqual:
		return !FMath::IsNearlyEqual(CurrentResourceInPercentage, InstanceData.ResourceThreshold);
	case EHPComparisonType::Greater:
		return CurrentResourceInPercentage > InstanceData.ResourceThreshold;
	case EHPComparisonType::GreaterOrEqual:
		return CurrentResourceInPercentage >= InstanceData.ResourceThreshold;
	case EHPComparisonType::Less:
		return CurrentResourceInPercentage < InstanceData.ResourceThreshold;
	case EHPComparisonType::LessOrEqual:
		return CurrentResourceInPercentage <= InstanceData.ResourceThreshold;
	default:
		return false;
	}
}
