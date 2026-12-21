// Fill out your copyright notice in the Description page of Project Settings.

#include "VendorStatGrant.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"

#pragma region Public Methods
bool UVendorStatGrant::CanGrant_Implementation(const FVendorBuyer& Buyer) const
{
	return (Modifiers || !InlineModifiers.IsEmpty()) && Buyer.Character && Buyer.Character->GetStatistics();
}

bool UVendorStatGrant::Grant_Implementation(const FVendorBuyer& Buyer) const
{
	UStatisticsComponent* Stats = Buyer.Character ? Buyer.Character->GetStatistics() : nullptr;
	if (!Stats) return false;

	// this grant is the source, so RemoveAllFromSource(grant) takes back everything this item gave,
	// and the game mode's floor modifiers are untouched
	if (Modifiers) Stats->ApplyModifierAsset(Modifiers, this);
	if (!InlineModifiers.IsEmpty()) Stats->AddModifierSet(InlineModifiers, this);
	return true;
}
#pragma endregion