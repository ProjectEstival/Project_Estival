#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "PlayerSettingsSaveGame.generated.h"

UCLASS()
class PROJECTESTIVAL_API UPlayerSettingsSaveGame : public USaveGame
{
    GENERATED_BODY()

public:

    // hopefully this will get bigger next week

    UPROPERTY()
    float MasterVolume = 1.0f;

    UPROPERTY()
    float MusicVolume = 1.0f;

    UPROPERTY()
    float SFXVolume = 1.0f;

    UPROPERTY()
    float AmbienceVolume = 1.0f;

    UPROPERTY()
    float UIVolume = 1.0f;

    UPROPERTY()
    float DialogueVolume = 1.0f;
};
