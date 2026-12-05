#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StatUpgradeRow.h"
#include "Systems/Core/Profiles/PlayerProfileData.h"
#include "UpgradeSubsystem.generated.h"

class ULocalPlayer;
class ULoadout;
class UAbilityDefinition;
class UStatisticsComponent;
class UPlayerProfileSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnUpgradeLevelChanged, ULocalPlayer*, LocalPlayer, FName, UpgradeId, int32, NewLevel);

/** The players' permanent upgrades. The only place that reads and writes them in the profiles. */
UCLASS()
class PROJECTESTIVAL_API UUpgradeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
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

	/** Every upgrade this Hero has, plus the shared upgrades. */
	UFUNCTION(BlueprintPure, Category = "Upgrades")
	FUpgradeLevels GetHeroUpgrades(ULocalPlayer* LocalPlayer, const ULoadout* Hero) const;

	/** Replaces Source's modifiers on Stats with these stat upgrade ranks. Each rank applies the row's modifiers once more. */
	static void ApplyStatUpgrades(const TMap<FName, int32>& StatRanks, UStatisticsComponent* Stats, const UObject* Source);

private:
	enum class EUpgradeKind : uint8 { Ability, Stat };

	UPlayerProfileSaveGame* GetProfile(ULocalPlayer* LocalPlayer) const;
	int32 ReadLevel(ULocalPlayer* LocalPlayer, const ULoadout* Hero, bool bShared, EUpgradeKind Kind, FName Id, int32 Fallback) const;
	bool WriteLevel(ULocalPlayer* LocalPlayer, const ULoadout* Hero, bool bShared, EUpgradeKind Kind, FName Id, int32 Level);
	static FUpgradeLevels* FindLevels(FPlayerProfileData& Profile, const ULoadout* Hero, bool bShared, bool bCreate);
	static TMap<FName, int32>& GetMap(FUpgradeLevels& Levels, EUpgradeKind Kind);
	static const FStatUpgradeRow* FindStatRow(FName Upgrade);
};
