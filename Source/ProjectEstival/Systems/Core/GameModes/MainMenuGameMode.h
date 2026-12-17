#pragma once

#include "GameFramework/GameModeBase.h"
#include "CoreMinimal.h"

#include "MainMenuGameMode.generated.h"


UCLASS()
class PROJECTESTIVAL_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly)
	bool bAllowOnboarding = false;  
};
