#include "SetMontageEffect.h"
#include "Systems/Maria/EstivalLogWrapper.h"
#include "Systems/Mike/Combat/Loadouts/RuntimeAbilities.h"

void USetMontageEffect::Execute_Implementation(const FAbilityContext& Context) const
{
	if (MontageSection.IsNone())
	{
		ELog::Gameplay.For(5).Warn("No Montage Section is set for the ability effect!");
		return;
	}
	
	Context.Activation->JumpToSection(MontageSection);
}