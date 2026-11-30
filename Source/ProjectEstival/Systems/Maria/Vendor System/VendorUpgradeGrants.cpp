// Fill out your copyright notice in the Description page of Project Settings.

#include "VendorUpgradeGrants.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Systems/Mike/Upgrades/UpgradeSubsystem.h"

namespace
{
	/** Null for bots, which have no profile to upgrade, and for buyers that aren't a hero. */
	UUpgradeSubsystem* FindUpgrades(const FVendorBuyer& Buyer)
	{
		return Buyer.LocalPlayer && Buyer.Character ? UGameInstance::GetSubsystem<UUpgradeSubsystem>(Buyer.Character->GetGameInstance()) : nullptr;
	}

	bool HasAbility(const ULoadout* Hero, const UAbilityDefinition* Ability)
	{
		if (!Hero) return false;

		for (const auto& Slot : Hero->Abilities)
		{
			if (Slot.Value.Get() == Ability) return true;
		}
		return false;
	}
}

#pragma region UVendorAbilityUpgradeGrant
bool UVendorAbilityUpgradeGrant::CanGrant_Implementation(const FVendorBuyer& Buyer) const
{
	const UUpgradeSubsystem* Upgrades = FindUpgrades(Buyer);
	if (!Ability || !Upgrades) return false;
	if (!Ability->bSharedAcrossHeroes && !HasAbility(Buyer.Hero, Ability)) return false;

	return Upgrades->GetAbilityLevel(Buyer.LocalPlayer, Buyer.Hero, Ability) < Ability->GetMaxLevel();
}

bool UVendorAbilityUpgradeGrant::Grant_Implementation(const FVendorBuyer& Buyer) const
{
	UUpgradeSubsystem* Upgrades = FindUpgrades(Buyer);
	return Upgrades && Upgrades->IncreaseAbilityLevel(Buyer.LocalPlayer, Buyer.Hero, Ability);
}

int32 UVendorAbilityUpgradeGrant::GetLevel_Implementation(const FVendorBuyer& Buyer) const
{
	const UUpgradeSubsystem* Upgrades = FindUpgrades(Buyer);
	if (!Ability || !Upgrades) return 0;

	// levels bought, so an ability that starts unlocked is at 0 until its first purchase
	return Upgrades->GetAbilityLevel(Buyer.LocalPlayer, Buyer.Hero, Ability) - Ability->GetStartingLevel();
}

int32 UVendorAbilityUpgradeGrant::GetMaxLevel_Implementation() const
{
	return Ability ? Ability->GetMaxLevel() - Ability->GetStartingLevel() : 0;
}

#if WITH_EDITOR
bool UVendorAbilityUpgradeGrant::IsNotBuyable(const FAssetData& Asset) const
{
	const UAbilityDefinition* Candidate = Cast<UAbilityDefinition>(Asset.GetAsset());
	return !Candidate || Candidate->GetMaxLevel() <= Candidate->GetStartingLevel();
}
#endif
#pragma endregion

#pragma region UVendorStatUpgradeGrant
bool UVendorStatUpgradeGrant::CanGrant_Implementation(const FVendorBuyer& Buyer) const
{
	const UUpgradeSubsystem* Upgrades = FindUpgrades(Buyer);
	FStatUpgradeRow Row;
	if (!Upgrades || !UUpgradeSubsystem::GetStatUpgrade(Upgrade, Row)) return false;
	if (!Row.bSharedAcrossHeroes && !Buyer.Hero) return false;

	return Upgrades->GetStatRank(Buyer.LocalPlayer, Upgrade, Buyer.Hero) < Row.GetMaxRank();
}

bool UVendorStatUpgradeGrant::Grant_Implementation(const FVendorBuyer& Buyer) const
{
	UUpgradeSubsystem* Upgrades = FindUpgrades(Buyer);
	return Upgrades && Upgrades->IncreaseStatRank(Buyer.LocalPlayer, Upgrade, Buyer.Hero);
}

int32 UVendorStatUpgradeGrant::GetLevel_Implementation(const FVendorBuyer& Buyer) const
{
	const UUpgradeSubsystem* Upgrades = FindUpgrades(Buyer);
	return Upgrades ? Upgrades->GetStatRank(Buyer.LocalPlayer, Upgrade, Buyer.Hero) : 0;
}

int32 UVendorStatUpgradeGrant::GetMaxLevel_Implementation() const { return UUpgradeSubsystem::GetStatMaxRank(Upgrade); }
#pragma endregion
