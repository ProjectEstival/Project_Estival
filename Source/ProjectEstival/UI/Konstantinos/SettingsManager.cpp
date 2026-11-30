
#include "SettingsManager.h"

#include "Systems/Core/Audio/AudioManager.h"
#include "PlayerSettingsSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"

// save config
namespace
{
    const FString SettingsSlot = TEXT("PlayerSettings");
    constexpr int32 SettingsUserIndex = 0;
}

// init
void USettingsManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // give priority to AudioManager
    Collection.InitializeDependency<UAudioManager>();

    AudioManager = GetGameInstance()->GetSubsystem<UAudioManager>();

    LoadSettings();
}

void USettingsManager::Deinitialize()
{
    SaveSettings();

    AudioManager = nullptr;

    Super::Deinitialize();
}


#pragma region Audio Settings
bool USettingsManager::SetVolume(
    EAudioVolumeCategory Category,
    float Value)
{
    Value = FMath::Clamp(Value, 0.0f, 1.0f);

    if (!IsValid(AudioManager))
    {
        AudioManager = GetGameInstance()->GetSubsystem<UAudioManager>();
    }

    bool bApplied = false;

    switch (Category)
    {
    case EAudioVolumeCategory::Master:
        MasterVolume = Value;
        if (IsValid(AudioManager))
            bApplied = AudioManager->SetMasterVolume(Value);
        break;

    case EAudioVolumeCategory::Music:
        MusicVolume = Value;
        if (IsValid(AudioManager))
            bApplied = AudioManager->SetMusicVolume(Value);
        break;

    case EAudioVolumeCategory::SFX:
        SFXVolume = Value;
        if (IsValid(AudioManager))
            bApplied = AudioManager->SetSFXVolume(Value);
        break;

    case EAudioVolumeCategory::Ambience:
        AmbienceVolume = Value;
        if (IsValid(AudioManager))
            bApplied = AudioManager->SetAmbienceVolume(Value);
        break;

    case EAudioVolumeCategory::UI:
        UIVolume = Value;
        if (IsValid(AudioManager))
            bApplied = AudioManager->SetUIVolume(Value);
        break;

    case EAudioVolumeCategory::Dialogue:
        DialogueVolume = Value;
        if (IsValid(AudioManager))
            bApplied = AudioManager->SetDialogueVolume(Value);
        break;

    default:
        return false;
    }

    return bApplied;
}

float USettingsManager::GetVolume(
    EAudioVolumeCategory Category) const
{
    switch (Category)
    {
    case EAudioVolumeCategory::Master:
        return MasterVolume;

    case EAudioVolumeCategory::Music:
        return MusicVolume;

    case EAudioVolumeCategory::SFX:
        return SFXVolume;

    case EAudioVolumeCategory::Ambience:
        return AmbienceVolume;

    case EAudioVolumeCategory::UI:
        return UIVolume;

    case EAudioVolumeCategory::Dialogue:
        return DialogueVolume;

    default:
        return 1.0f;
    }
}
#pragma endregion


#pragma region General Settings
void USettingsManager::SetLanguage(const FString& NewLanguage)
{
    Language = NewLanguage;
}

void USettingsManager::SetDifficulty(EGameDifficulty NewDifficulty)
{
    Difficulty = NewDifficulty;
}

void USettingsManager::SetTutorialHintsEnabled(bool bEnabled)
{
    bTutorialHintsEnabled = bEnabled;
}
#pragma endregion


#pragma region Accessibility Settings
void USettingsManager::SetColorblindMode(EColorblindMode NewMode)
{
    ColorblindMode = NewMode;
}
#pragma endregion


#pragma region Graphics Settings
    void USettingsManager::SetQualitySetting(
        FName CategoryName,
        EQualityLevelSetting Level)
    {
        // TODO: Implement graphics quality settings.
    }
#pragma endregion



#pragma region Controls Settings
    void USettingsManager::SetMouseSettings(
        float Sensitivity,
        float ZoomMultiplier)
    {
        // TODO: Implement mouse settings.
    }
#pragma endregion



// save - load
void USettingsManager::SaveSettings()
{
    UPlayerSettingsSaveGame* SaveObject =
        Cast<UPlayerSettingsSaveGame>(
            UGameplayStatics::CreateSaveGameObject(
                UPlayerSettingsSaveGame::StaticClass()
            )
        );

    if (!IsValid(SaveObject)) return;

    SaveObject->MasterVolume = MasterVolume;
    SaveObject->MusicVolume = MusicVolume;
    SaveObject->SFXVolume = SFXVolume;
    SaveObject->AmbienceVolume = AmbienceVolume;
    SaveObject->UIVolume = UIVolume;
    SaveObject->DialogueVolume = DialogueVolume;

    UGameplayStatics::SaveGameToSlot(
        SaveObject,
        SettingsSlot,
        SettingsUserIndex
    );
}

void USettingsManager::LoadSettings()
{
    if (!UGameplayStatics::DoesSaveGameExist(
        SettingsSlot,
        SettingsUserIndex))
    {
        // No previous settings: apply defaults.
        SetVolume(EAudioVolumeCategory::Master, MasterVolume);
        SetVolume(EAudioVolumeCategory::Music, MusicVolume);
        SetVolume(EAudioVolumeCategory::SFX, SFXVolume);
        SetVolume(EAudioVolumeCategory::Ambience, AmbienceVolume);
        SetVolume(EAudioVolumeCategory::UI, UIVolume);
        SetVolume(EAudioVolumeCategory::Dialogue, DialogueVolume);

        return;
    }

    UPlayerSettingsSaveGame* SaveObject =
        Cast<UPlayerSettingsSaveGame>(
            UGameplayStatics::LoadGameFromSlot(
                SettingsSlot,
                SettingsUserIndex
            )
        );

    if (!IsValid(SaveObject)) return;

    // restore saved values and apply them to AudioManager.
    SetVolume(EAudioVolumeCategory::Master, SaveObject->MasterVolume);
    SetVolume(EAudioVolumeCategory::Music, SaveObject->MusicVolume);
    SetVolume(EAudioVolumeCategory::SFX, SaveObject->SFXVolume);
    SetVolume(EAudioVolumeCategory::Ambience, SaveObject->AmbienceVolume);
    SetVolume(EAudioVolumeCategory::UI, SaveObject->UIVolume);
    SetVolume(EAudioVolumeCategory::Dialogue, SaveObject->DialogueVolume);
}
