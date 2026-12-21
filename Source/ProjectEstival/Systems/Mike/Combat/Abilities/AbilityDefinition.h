#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AbilityBody.h"
#include "Systems/Mike/Stats/StatTypes.h"
#include "AbilityDefinition.generated.h"

UENUM(BlueprintType)
enum class EAbilityFacing : uint8
{
	None UMETA(DisplayName = "Don't Turn"),
	WholeTime,
	OnCommit
};

UCLASS(BlueprintType, AutoCollapseCategories = ("Upgrades"))
class PROJECTESTIVAL_API UAbilityDefinition : public UDataAsset
{
	GENERATED_BODY()
	
public:
 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText DisplayName;
 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info", meta = (MultiLine = true))
	FText Description;
 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	TObjectPtr<UTexture2D> Icon;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 0.5f;
	
	/** How long the ability stays active. 0 = until its montage starts blending out (instant without a montage). Scaled by attack speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float ActiveDuration = 0.f;

	/** Can start while another ability is active, interrupting it (e.g. dash). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bCanInterrupt = false;
	
	/** Any other ability can start while this one is active, cancelling it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	bool bIsFiller = false;

	/** Stat modifiers applied while the ability is active (e.g. slower movement while attacking). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (Categories = "Stats."))
	TMap<FGameplayTag, FStatModifier> ActiveModifiers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost", meta = (Categories = "Stats.Resources", ClampMin = "0"))
	TMap<FGameplayTag, float> ResourceCosts;
	
	/** Pay the costs and start the cooldown when a Hold is released, instead of when the ability starts. Cancelled or interrupted before that = free. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	bool bCommitOnRelease = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UAnimMontage> Montage;

	/** Start the montage when the ability commits, instead of when it starts (e.g. aim first, then run). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation", meta = (EditCondition = "bCommitOnRelease", EditConditionHides))
	bool bMontageOnCommit = false;

	/** When the character turns to the aim. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	EAbilityFacing Facing = EAbilityFacing::None;

	/** Activates again when it ends if its button is still held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	bool bRepeatWhileHeld = false;

	/** Once this ability commits (pays its costs), its slot casts this ability instead. Follow-ups ignore and never start the slot cooldown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UAbilityDefinition> FollowUp;

	/** How long the follow-up stays available after this ability ends. 0 = until used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (ClampMin = "0", Units = "s", EditCondition = "FollowUp != nullptr", EditConditionHides))
	float FollowUpWindow = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Execution")
	TArray<TObjectPtr<UAbilityPredicate>> Predicates;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Execution")
	TArray<TObjectPtr<UAbilityEffect>> Effects;

	/** Starts at level 0 and has to be unlocked first. Only read on the ability the loadout points to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrades")
	bool bStartsLocked = false;

	/** One level for all heroes instead of one per hero (e.g. elixirs). Only read on the ability the loadout points to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrades")
	bool bSharedAcrossHeroes = false;

	/** Level 2, 3 and so on. This asset is level 1. 
	 * An entry can point back to this asset and branch by Ability Level. 
	 * This is only read on the ability the loadout points to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrades")
	TArray<TObjectPtr<UAbilityDefinition>> UpgradeLevels;

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	int32 GetMaxLevel() const { return 1 + UpgradeLevels.Num(); }

	UFUNCTION(BlueprintPure, Category = "Upgrades")
	int32 GetStartingLevel() const { return bStartsLocked ? 0 : 1; }

	/** Keeps Level between the starting level and the max level. */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	int32 ClampLevel(const int32 Level) const { return FMath::Clamp(Level, GetStartingLevel(), GetMaxLevel()); }

	/** What Level plays, after clamping. Null when locked. An empty level plays the closest filled level below it. */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	UAbilityDefinition* GetAbilityAtLevel(const int32 Level)
	{
		const int32 Clamped = ClampLevel(Level);
		if (Clamped <= 0) return nullptr;

		for (int32 Index = Clamped - 2; Index >= 0; --Index)
		{
			if (UpgradeLevels[Index]) return UpgradeLevels[Index];
		}
		return this;
	}

	/** Saved progress is stored under this. Renaming the asset resets it. */
	FName GetUpgradeId() const { return GetFName(); }
};