#pragma once

#include "CoreMinimal.h"

#include "PlayerProfileData.generated.h"

// Summary for profile selection cards
USTRUCT(BlueprintType)
struct FProfileSummary
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	FGuid ProfileId;
	
	UPROPERTY(BlueprintReadOnly)
	FString ProfileName;
};

// Upgrade levels, keyed by id
USTRUCT(BlueprintType)
struct FUpgradeLevels
{
	GENERATED_BODY()

	// Ability's upgrade id -> level
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	TMap<FName, int32> Abilities;

	// Paragon stat upgrade row name -> rank
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	TMap<FName, int32> Stats;
};

// Profile level
USTRUCT(BlueprintType)
struct FPlayerProfileData
{
	GENERATED_BODY()
	
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly)
	FGuid ProfileId;
	
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	FString ProfileName;
	
	// Upgrades every hero of this profile shares
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	FUpgradeLevels SharedUpgrades;

	// Upgrades per hero, keyed by the hero's loadout progression id
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	TMap<FName, FUpgradeLevels> HeroUpgrades;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	int32 UnspentFragments = 0;
};
