#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UpgradeSettings.generated.h"

class UDataTable;

/** Project Settings > Game > Upgrades. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Upgrades"))
class PROJECTESTIVAL_API UUpgradeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Every permanent stat upgrade, one per row. Saved ranks are matched to the row names. */
	UPROPERTY(Config, EditAnywhere, Category = "Stats", meta = (RequiredAssetDataTags = "RowStructure=/Script/ProjectEstival.StatUpgradeRow"))
	TSoftObjectPtr<UDataTable> StatUpgradeTable;
};
