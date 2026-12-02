#include "AbilityLevelPredicate.h"

bool UAbilityLevelPredicate::IsSatisfied_Implementation(const FAbilityContext& Context) const
{
	return (Context.Level >= MinLevel) != bInvert;
}
