// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "VendorData.h"
#include "Systems/Mike/Stats/StatTypes.h"
#include "VendorStatGrant.generated.h"

class UStatModifierSet;

/** Applies stat modifiers directly to the buyer's stats, for the in-run vendor's temporary boosts.
 * They come from a modifier set asset, typed inline on the item, or both.
 * Nothing is saved: the modifiers live on the hero's StatisticsComponent and disappear with it when the run ends.
 * */
UCLASS(meta = (DisplayName = "Stat Boost"))
class PROJECTESTIVAL_API UVendorStatGrant : public UVendorGrant
{
	GENERATED_BODY()

public:
#pragma region Public Methods
	/** Refuses, without charging, when there are no modifiers at all or the buyer has no stats. */
	virtual bool CanGrant_Implementation(const FVendorBuyer& Buyer) const override;
	virtual bool Grant_Implementation(const FVendorBuyer& Buyer) const override;
#pragma endregion

protected:
#pragma region Serialized Fields
	/** Optional. The same asset type the floor modifiers use, for a set shared by several items. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vendor")
	TObjectPtr<UStatModifierSet> Modifiers;

	/** Modifiers edited right on the item, one per stat. Applied together with Modifiers when both are set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vendor", meta = (ForceInlineRow, Categories = "Stats"))
	TMap<FGameplayTag, FStatModifier> InlineModifiers;
#pragma endregion
};