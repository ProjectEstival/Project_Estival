#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UpgradeSubsystem.generated.h"

class ULocalPlayer;
class ULoadout;
class UAbilityDefinition;
class UPlayerProfileSaveGame;
struct FPlayerProfileData;
struct FClassProgressionData;
struct FProfileUpgradeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnUpgradeLevelChanged, ULocalPlayer*, LocalPlayer, FName, UpgradeId, int32, NewLevel);

/** The players' permanent upgrades. The only place that reads and writes them in the profiles. */
UCLASS()
class PROJECTESTIVAL_API UUpgradeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Upgrades shared by all heroes are saved under this id. */
	static const FName SharedProgressionId;

	/** A player's upgrade changed level and was saved. */
	UPROPERTY(BlueprintAssignable, Category = "Upgrades")
	FOnUpgradeLevelChanged OnUpgradeLevelChanged;

	/** The player's level for this Ability in the Loadout.
	 * Without a player, a profile or anything saved for it, this is the ability's starting level. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Abilities")
	int32 GetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability) const;

	/** Every ability level the player has saved for this Loadout, plus the ones shared by all heroes. Keyed by ability id. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Abilities")
	TMap<FName, int32> GetAllAbilityLevels(ULocalPlayer* LocalPlayer, const ULoadout* Loadout) const;

	/** Sets and saves the level, clamped to the levels the ability has.
	 * False without a profile, when nothing changed, or when saving failed. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Abilities")
	bool SetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability, int32 Level);

	/** One level up. False at max level, without a profile, or when saving failed. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Abilities")
	bool IncreaseAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability);

private:
	UPlayerProfileSaveGame* GetProfile(ULocalPlayer* LocalPlayer) const;
	bool WriteLevel(ULocalPlayer* LocalPlayer, FName ClassId, FName UpgradeId, int32 Level);
	static FName GetClassId(const ULoadout* Loadout, const UAbilityDefinition* Ability);
	static void AddClassLevels(FPlayerProfileData& Profile, FName ClassId, TMap<FName, int32>& OutLevels);
	static FClassProgressionData* FindClass(FPlayerProfileData& Profile, FName ClassId);
	static FProfileUpgradeData* FindUpgrade(FPlayerProfileData& Profile, FName ClassId, FName UpgradeId);
	static FProfileUpgradeData& FindOrAddUpgrade(FPlayerProfileData& Profile, FName ClassId, FName UpgradeId);
};
