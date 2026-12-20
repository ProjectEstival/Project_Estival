#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "PlayerSettingsSaveGame.generated.h"

UCLASS()
class PROJECTESTIVAL_API UPlayerSettingsSaveGame : public USaveGame
{
    GENERATED_BODY()

public:

    // Volume Values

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



    UPROPERTY()
    FString AudioOutputDeviceName;



    UPROPERTY()
    bool bMuteWhenUnfocused = false;

    UPROPERTY()
    bool bMonoAudio = false;


    // Graphics Values

    UPROPERTY()
    float Brightness = 0.5f;
};
