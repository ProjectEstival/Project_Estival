#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Systems/Mike/Stats/StatTypes.h"
#include "StatUpgradeRow.generated.h"

/** One permanent stat upgrade. The row's name is its id.
 * Rank 0 = not bought and nothing applied. Each rank applies the Modifiers once more (ex. rank 3 = the modifiers x3). */
USTRUCT(BlueprintType)
struct FStatUpgradeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** What one rank gives. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade", meta = (Categories = "Stats."))
	TMap<FGameplayTag, FStatModifier> ModifiersPerRank;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade", meta = (ClampMin = "1"))
	int32 MaxRank = 1;

	/** Provided to every hero of the profile. Off = each hero of the profile ranks it up separately. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	bool bSharedAcrossHeroes = true;

	int32 GetMaxRank() const { return FMath::Max(MaxRank, 0); }
};
