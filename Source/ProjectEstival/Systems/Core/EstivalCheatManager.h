// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/CheatManager.h"
#include "EstivalCheatManager.generated.h"

class AEstivalBaseCharacter;
class APlayerBase;
class UAbilityDefinition;

UCLASS()
class PROJECTESTIVAL_API UEstivalCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	/** Turns damage off or on for every hero. */
	virtual void God() override;

	/** Kills every enemy in play. */
	UFUNCTION(Exec)
	void KillAllEnemies() const;

	/** Kills every hero. */
	UFUNCTION(Exec)
	void Wipe() const;

	/** Kills the heroes that no player controls. */
	UFUNCTION(Exec)
	void WipeCompanions() const;

	/** Turns cooldowns off or on for every hero. */
	UFUNCTION(Exec)
	void NoCooldowns();

	/** Fills up the health of every living hero. */
	UFUNCTION(Exec)
	void Heal() const;

	/** Starts this floor of the run, counting from 1. */
	UFUNCTION(Exec)
	void GoToFloor(int32 Floor) const;

	/** Gives every player currency. Storage is Run or Permanent. */
	UFUNCTION(Exec)
	void GiveCurrency(const FString& Storage, int32 Amount) const;

	/** Moves the party in front of a Vendor, a Fountain or to the Floor's Boss. Place strings are: Floor, Fountain, Boss.
	 * || Ex. WarpTo Vendor ||
	 */
	UFUNCTION(Exec)
	void WarpTo(const FString& Place) const;

private:
	bool bGodMode = false;
	bool bNoCooldowns = false;

	TArray<APlayerBase*> GetHeroes() const;
	static void Kill(AEstivalBaseCharacter* Character);

	UFUNCTION()
	void OnCommitCooldownReset(FGameplayTag Slot, UAbilityDefinition* Ability);
};
