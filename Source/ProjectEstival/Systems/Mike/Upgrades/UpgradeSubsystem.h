#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StatUpgradeRow.h"
#include "UpgradeSubsystem.generated.h"

class ULocalPlayer;
class ULoadout;
class UAbilityDefinition;
class UStatisticsComponent;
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

	/** A player's upgrade changed level and was saved. Abilities and stat upgrades both send it. */
	UPROPERTY(BlueprintAssignable, Category = "Upgrades")
	FOnUpgradeLevelChanged OnUpgradeLevelChanged;

	/** The player's level for this Ability in the Loadout.
	 * Without a player, a profile or anything saved for it, this is the ability's starting level. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Abilities")
	int32 GetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability) const;

	/** Sets and saves the level, clamped to the levels the ability has.
	 * False without a profile, when nothing changed, or when saving failed. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Abilities")
	bool SetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability, int32 Level);

	/** One level up. False at max level, without a profile, or when saving failed. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Abilities")
	bool IncreaseAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability);

	/** Every stat upgrade id: the row names of the stat upgrade table in Project Settings > Upgrades. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Stats")
	static TArray<FName> GetStatUpgradeIds();

	/** How many ranks this stat upgrade has. 0 when it isn't in the table. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Stats")
	static int32 GetStatMaxRank(UPARAM(meta = (GetOptions = "GetStatUpgradeIds")) FName Upgrade);

	/** The stat upgrade's row, for showing what each rank adds. False when it isn't in the table. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Stats")
	static bool GetStatUpgrade(UPARAM(meta = (GetOptions = "GetStatUpgradeIds")) FName Upgrade, FStatUpgradeRow& OutRow);

	/** The player's rank in this stat upgrade. 0 when it isn't bought, or without a player or profile.
	 * Hero picks whose rank it is for upgrades that aren't shared across heroes. */
	UFUNCTION(BlueprintPure, Category = "Upgrades|Stats")
	int32 GetStatRank(ULocalPlayer* LocalPlayer, UPARAM(meta = (GetOptions = "GetStatUpgradeIds")) FName Upgrade, const ULoadout* Hero = nullptr) const;

	/** Sets and saves the rank, clamped to the ranks the upgrade has. Upgrades that aren't shared need a Hero.
	 * False without a profile, for an id not in the table, when nothing changed, or when saving failed. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Stats")
	bool SetStatRank(ULocalPlayer* LocalPlayer, UPARAM(meta = (GetOptions = "GetStatUpgradeIds")) FName Upgrade, int32 Rank, const ULoadout* Hero = nullptr);

	/** One rank up. False at max rank, or for the same reasons as Set Stat Rank. */
	UFUNCTION(BlueprintCallable, Category = "Upgrades|Stats")
	bool IncreaseStatRank(ULocalPlayer* LocalPlayer, UPARAM(meta = (GetOptions = "GetStatUpgradeIds")) FName Upgrade, const ULoadout* Hero = nullptr);

	/** Every upgrade level the player has saved for this Loadout's hero, plus the ones shared by all heroes.
	 * Abilities and stat upgrades together, keyed by id. */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	TMap<FName, int32> GetAllLevels(ULocalPlayer* LocalPlayer, const ULoadout* Loadout) const;

	/** Replaces Source's modifiers on Stats with the stat upgrades in Levels. Each rank applies the row's modifiers once more.
	 * Ids that aren't stat upgrades (ability levels) are skipped. */
	static void ApplyStatUpgrades(const TMap<FName, int32>& Levels, UStatisticsComponent* Stats, const UObject* Source);

private:
	UPlayerProfileSaveGame* GetProfile(ULocalPlayer* LocalPlayer) const;
	int32 ReadLevel(ULocalPlayer* LocalPlayer, FName ClassId, FName UpgradeId, int32 Fallback) const;
	bool WriteLevel(ULocalPlayer* LocalPlayer, FName ClassId, FName UpgradeId, int32 Level);
	static FName GetClassId(const ULoadout* Loadout, bool bSharedAcrossHeroes);
	static const FStatUpgradeRow* FindStatRow(FName Upgrade);
	static void AddClassLevels(FPlayerProfileData& Profile, FName ClassId, TMap<FName, int32>& OutLevels);
	static FClassProgressionData* FindClass(FPlayerProfileData& Profile, FName ClassId);
	static FProfileUpgradeData* FindUpgrade(FPlayerProfileData& Profile, FName ClassId, FName UpgradeId);
	static FProfileUpgradeData& FindOrAddUpgrade(FPlayerProfileData& Profile, FName ClassId, FName UpgradeId);
};
