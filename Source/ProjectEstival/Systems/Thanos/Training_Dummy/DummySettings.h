#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GenericTeamAgentInterface.h"
#include "DummySettings.generated.h"

UCLASS(BlueprintType)
class PROJECTESTIVAL_API UDummySettings : public UPrimaryDataAsset {
	GENERATED_BODY()

public:
	/**Use team 1 for enemy dummy and 0 for teamate dummy*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dummy")
	FGenericTeamId Team = FGenericTeamId(1);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dummy|Health", meta = (ClampMin = 1))
	float MaxHealth = 1000.f;

	/**Total hp for the dummy to reset at 1 is max 0.5 is half*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dummy|Health", meta = (ClampMin = 0.01, ClampMax = 1))
	float StartHealthPercent = 1.f;

	/**Seconds outside of combat for the dummy to reset*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dummy|Fight", meta = (ClampMin = 0.5, Units = "s"))
	float ResetDelay = 3.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dummy|Timed Test", meta = (ClampMin = 0, Units = "s"))
	float TimedTestDuration = 60.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dummy|Export")
	bool bExportCsv = true;
};
