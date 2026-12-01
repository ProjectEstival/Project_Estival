// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"
#include "VendorData.h"
#include "VendorUpgradeGrants.generated.h"

class UAbilityDefinition;

/** Buys an ability's next level, or unlocks it when it starts locked, in the buyer's profile.
 * Per-hero abilities go to the buyer's Hero, shared ones (elixirs) to every hero.
 * The upgrade system saves it, and the hero plays the new level right away.
 * */
UCLASS(meta = (DisplayName = "Ability Upgrade"))
class PROJECTESTIVAL_API UVendorAbilityUpgradeGrant : public UVendorGrant
{
	GENERATED_BODY()

public:
#pragma region Public Methods
	
	/** Refuses, without charging, for bots, at max level, and for a per-hero ability the buyer's Hero doesn't have. */
	virtual bool CanGrant_Implementation(const FVendorBuyer& Buyer) const override;
	
	virtual bool Grant_Implementation(const FVendorBuyer& Buyer) const override;
	
	virtual int32 GetLevel_Implementation(const FVendorBuyer& Buyer) const override;
	
	virtual int32 GetMaxLevel_Implementation() const override;
	
	virtual bool IsPermanent_Implementation() const override { return true; }
#pragma endregion

protected:
#pragma region Serialized Fields
	/** The ability as the hero's loadout has it, at level 1. Only abilities with levels to buy are listed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vendor", meta = (GetAssetFilter = "IsNotBuyable"))
	TObjectPtr<UAbilityDefinition> Ability;
#pragma endregion

private:
	// Editor only: the Details panel finds this by name through the GetAssetFilter meta on Ability
	// and calls it for every asset the picker could list.
	// Packaged builds have no Details panel and drop that meta, so nothing could call it there,
	// and it loads assets to check them, which the game should never do.
#if WITH_EDITOR
	
	/** Hides abilities with nothing to buy: upgrade level assets, follow-ups and abilities without levels. */
	UFUNCTION()
	bool IsNotBuyable(const FAssetData& Asset) const;
#endif
};

/** Buys a stat upgrade's next rank in the buyer's profile. Shared upgrades go to every hero, the rest to the buyer's Hero.
 * The upgrade system saves it, and the hero gets the stats right away.
 * */
UCLASS(meta = (DisplayName = "Stat Upgrade"))
class PROJECTESTIVAL_API UVendorStatUpgradeGrant : public UVendorGrant
{
	GENERATED_BODY()

public:
#pragma region Public Methods
	/** Refuses, without charging, for bots, at max rank, for a row that isn't in the table,
	 * and for a per-hero upgrade without a Hero. */
	virtual bool CanGrant_Implementation(const FVendorBuyer& Buyer) const override;
	
	virtual bool Grant_Implementation(const FVendorBuyer& Buyer) const override;
	
	virtual int32 GetLevel_Implementation(const FVendorBuyer& Buyer) const override;
	
	virtual int32 GetMaxLevel_Implementation() const override;
	
	virtual bool IsPermanent_Implementation() const override { return true; }
#pragma endregion

protected:
#pragma region Serialized Fields
	/** A row of the stat upgrade table in Project Settings > Upgrades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vendor", meta = 
		(GetOptions = "ProjectEstival.UpgradeSubsystem.GetStatUpgradeIds"))
	FName Upgrade;
#pragma endregion
};
