#pragma once

#include "CoreMinimal.h"
#include "StateTreeConditionBase.h"
#include "CheckResourceStatus.generated.h"

class AEnemyBaseCharacter;

UENUM(BlueprintType)
enum class EHPComparisonType : uint8
{
	Equal UMETA(DisplayName = "=="),
	NotEqual UMETA(DisplayName = "!="),
	Greater UMETA(DisplayName = ">"),
	GreaterOrEqual UMETA(DisplayName = ">="),
	Less UMETA(DisplayName = "<"),
	LessOrEqual UMETA(DisplayName = "<=")
};

USTRUCT(BlueprintType)
struct FCheckResourceStatusInstanceData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AEnemyBaseCharacter> Enemy;
	
	UPROPERTY(EditAnywhere, Category = "Parameter")
	EHPComparisonType ComparisonType = EHPComparisonType::Equal;
	
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (Categories = "Status.Resource"))
	FGameplayTag ResourceTag;
	
	UPROPERTY(EditAnywhere, Category = "Parameter",  meta = (ClampMin = "0.0", ClampMax = "100.0", UIMin = "0.0", UIMax = "100.0", Tooltip = "Prcentage of the Resource to check against."))
	float ResourceThreshold = 0.0f;
	
};

USTRUCT(BlueprintType)
struct FCheckResourceStatus : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()
	
	using FInstanceDataType = FCheckResourceStatusInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	
protected:
	
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
	
};