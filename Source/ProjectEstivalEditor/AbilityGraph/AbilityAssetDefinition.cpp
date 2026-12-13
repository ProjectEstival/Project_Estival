#include "AbilityAssetDefinition.h"
#include "AbilityGraphEditor.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"

TSoftClassPtr<UObject> UAbilityAssetDefinition::GetAssetClass() const
{
	return UAbilityDefinition::StaticClass();
}

EAssetCommandResult UAbilityAssetDefinition::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	for (UAbilityDefinition* Ability : OpenArgs.LoadObjects<UAbilityDefinition>())
	{
		MakeShared<FAbilityGraphEditor>()->Init(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Ability);
	}
	return EAssetCommandResult::Handled;
}
