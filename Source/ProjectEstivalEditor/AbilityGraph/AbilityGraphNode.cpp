#include "AbilityGraphNode.h"
#include "Systems/Mike/Combat/Abilities/Effects/Tasks/AbilityTask.h"

FText UAbilityGraphNode::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (List) return FText::Format(INVTEXT("{0} {1}"), List->GetDisplayNameText(), Index + 1);
	if (Item->IsAsset()) return FText::FromString(Item->GetName());
	return Item->GetClass()->GetDisplayNameText();
}

FLinearColor UAbilityGraphNode::GetNodeTitleColor() const
{
	if (List || Item->IsAsset()) return FLinearColor::Gray;
	if (Cast<UAbilityTask>(Item)) return FLinearColor::Green;
	if (Cast<UAbilityEffect>(Item)) return FLinearColor::Blue;
	if (Cast<UAbilityEffectPayload>(Item)) return FLinearColor::Red;
	return FLinearColor::Yellow;
}

FText UAbilityGraphNode::GetTooltipText() const
{
	return List ? CastField<FStructProperty>(List->Inner)->Struct->GetToolTipText() : Item->GetClass()->GetToolTipText();
}
