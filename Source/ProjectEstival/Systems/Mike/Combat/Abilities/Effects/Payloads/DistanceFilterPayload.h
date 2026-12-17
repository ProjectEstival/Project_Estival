#pragma once

#include "CoreMinimal.h"
#include "Systems/Mike/Combat/Abilities/AbilityBody.h"
#include "DistanceFilterPayload.generated.h"

/** Continues to its Success Chain only if the receiver is within Distance of the effect's center (or farther if inverted) */
UCLASS(meta = (DisplayName = "Distance Filter"))
class PROJECTESTIVAL_API UDistanceFilterPayload : public UAbilityEffectPayload
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance", meta = (ClampMin = 0, Units = "cm"))
	float Distance = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance")
	bool bInvert = false;

	virtual bool TryApplySelf_Implementation(const FAbilityContext& Context, AActor* Target) const override;
};