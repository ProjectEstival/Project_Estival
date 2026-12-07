#pragma once

#include "CoreMinimal.h"
#include "AssetDefinitionDefault.h"
#include "AbilityAssetDefinition.generated.h"

UCLASS()
class UAbilityAssetDefinition : public UAssetDefinitionDefault
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override { return INVTEXT("Ability Definition"); }
	virtual FLinearColor GetAssetColor() const override { return FColor::Red; }
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
	virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};
