#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LootTable.generated.h"

class ACurrencyPickup;

/**
 * what one enemy type drops when it dies.
 */
UCLASS(BlueprintType)
class PROJECTESTIVAL_API ULootTable : public UDataAsset
{
	GENERATED_BODY()
	
public:
	// which pouch drops
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Runes")
	TSubclassOf<ACurrencyPickup> PouchClass;

	// the fewest runes in one pouch
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Runes", meta=(ClampMin=0))
	int32 MinRunes = 1;

	// the most runes in one pouch
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Runes", meta=(ClampMin=0))
	int32 MaxRunes = 3;
	
};
