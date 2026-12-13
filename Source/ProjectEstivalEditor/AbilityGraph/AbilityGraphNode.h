#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "AbilityGraphNode.generated.h"

class FArrayProperty;

UCLASS()
class UAbilityGraphNode : public UEdGraphNode
{
	GENERATED_BODY()

public:
	/** What the details panel shows. */
	UPROPERTY()
	TObjectPtr<UObject> Item;

	/** The part holding it. Null for the ability node. */
	UPROPERTY()
	TObjectPtr<UObject> Holder;

	const FArrayProperty* List = nullptr;
	int32 Index = INDEX_NONE;

	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
};
