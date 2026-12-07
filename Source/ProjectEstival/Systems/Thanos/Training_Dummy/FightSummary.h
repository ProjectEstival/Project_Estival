#pragma once
#include "CoreMinimal.h"
#include "Fightsummary.generated.h"

USTRUCT(BlueprintType)
struct PROJECTESTIVAL_API FFightSummary {
	
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float Duration = 0.f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float TotalDamage = 0.f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float TotalHealing = 0.f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float DamagePerSecond = 0.f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float HealingPerSecond = 0.f;
};
