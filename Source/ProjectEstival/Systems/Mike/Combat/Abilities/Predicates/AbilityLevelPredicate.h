#pragma once

#include "CoreMinimal.h"
#include "Systems/Mike/Combat/Abilities/AbilityBody.h"
#include "AbilityLevelPredicate.generated.h"

/** Passes when the ability's upgrade level is at least Min Level (or below it, inverted). */
UCLASS(meta = (DisplayName = "Ability Level"))
class PROJECTESTIVAL_API UAbilityLevelPredicate : public UAbilityPredicate
{
	GENERATED_BODY()

public:
	virtual bool IsSatisfied_Implementation(const FAbilityContext& Context) const override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "1"))
	int32 MinLevel = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	bool bInvert = false;
};
