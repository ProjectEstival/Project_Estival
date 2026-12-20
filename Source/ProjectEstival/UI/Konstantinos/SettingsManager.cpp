
#include "SettingsManager.h"

#include "Systems/Core/Audio/AudioManager.h"
#include "PlayerSettingsSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"

#include "Systems/Core/Audio/AudioSystemSettings.h"
#include "FMODStudioModule.h"
#include "fmod_studio.hpp"
#include "Framework/Application/SlateApplication.h"

#include "Engine/Engine.h"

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
    if (ActivationHandle.IsValid() && FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(ActivationHandle);
        ActivationHandle.Reset();
    }

    SaveSettings();

    AudioManager = nullptr;

    // safety so the editor isn't left too bright or dark
    if (GEngine) GEngine->Exec(nullptr, TEXT("gamma 2.2"));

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

void USettingsManager::SetAudioOutputDeviceName(const FString& NewDeviceName)
{
    AudioOutputDeviceName = NewDeviceName;
}

void USettingsManager::SetMuteWhenUnfocused(bool bEnabled)
{
    bMuteWhenUnfocused = bEnabled;

    if (bEnabled && !ActivationHandle.IsValid() && FSlateApplication::IsInitialized())
    {
        ActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged()
            .AddUObject(this, &USettingsManager::OnApplicationActivationChanged);
    }

    if (!bEnabled)
    {
        // If the game was muted for losing focus, bring the sound back.
        SetFocusMute(false);
    }
}

void USettingsManager::OnApplicationActivationChanged(bool bIsActive)
{
    if (bMuteWhenUnfocused)
    {
        SetFocusMute(!bIsActive);
    }
}

void USettingsManager::SetFocusMute(bool bMute)
{
    if (bMute == bMutedForFocus || !IFMODStudioModule::IsAvailable()) return;

    FMOD::Studio::System* System = IFMODStudioModule::Get().GetStudioSystem(EFMODSystemContext::Runtime);
    if (!System) return;

    FMOD::Studio::Bus* Bus = nullptr;
    const FString& BusPath = GetDefault<UAudioSystemSettings>()->MasterBusPath;
    if (System->getBus(TCHAR_TO_UTF8(*BusPath), &Bus) != FMOD_OK || !Bus) return;

    if (Bus->setMute(bMute) == FMOD_OK)
    {
        bMutedForFocus = bMute;
    }
}

void USettingsManager::SetMonoAudio(bool bEnabled)
{
    bMonoAudio = bEnabled;

    if (!IFMODStudioModule::IsAvailable()) return;

    FMOD::Studio::System* StudioSystem = IFMODStudioModule::Get().GetStudioSystem(EFMODSystemContext::Runtime);
    if (!StudioSystem) return;

    FMOD::System* CoreSystem = nullptr;
    FMOD::ChannelGroup* MasterGroup = nullptr;
    if (StudioSystem->getCoreSystem(&CoreSystem) != FMOD_OK || !CoreSystem) return;
    if (CoreSystem->getMasterChannelGroup(&MasterGroup) != FMOD_OK || !MasterGroup) return;

    float Matrix[4] = { 1.0f, 0.0f, 0.0f, 1.0f }; // normal stereo
    if (bEnabled)
    {
        // Both speakers get half of left + half of right.
        Matrix[0] = Matrix[1] = Matrix[2] = Matrix[3] = 0.5f;
    }

    MasterGroup->setMixMatrix(Matrix, 2, 2, 2);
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

    // audio
    SaveObject->MasterVolume = MasterVolume;
    SaveObject->MusicVolume = MusicVolume;
    SaveObject->SFXVolume = SFXVolume;
    SaveObject->AmbienceVolume = AmbienceVolume;
    SaveObject->UIVolume = UIVolume;
    SaveObject->DialogueVolume = DialogueVolume;

    SaveObject->AudioOutputDeviceName = AudioOutputDeviceName;

    SaveObject->bMuteWhenUnfocused = bMuteWhenUnfocused;
    SaveObject->bMonoAudio = bMonoAudio;


    // graphics
    SaveObject->Brightness = Brightness;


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

    // restore saved values and apply them to AudioManager
    SetVolume(EAudioVolumeCategory::Master, SaveObject->MasterVolume);
    SetVolume(EAudioVolumeCategory::Music, SaveObject->MusicVolume);
    SetVolume(EAudioVolumeCategory::SFX, SaveObject->SFXVolume);
    SetVolume(EAudioVolumeCategory::Ambience, SaveObject->AmbienceVolume);
    SetVolume(EAudioVolumeCategory::UI, SaveObject->UIVolume);
    SetVolume(EAudioVolumeCategory::Dialogue, SaveObject->DialogueVolume);

    AudioOutputDeviceName = SaveObject->AudioOutputDeviceName;

    // only options the player turned on need applying
    if (SaveObject->bMuteWhenUnfocused) SetMuteWhenUnfocused(true);
    if (SaveObject->bMonoAudio) SetMonoAudio(true);

    // load graphics
    SetBrightness(SaveObject->Brightness);
}

#pragma region Graphics Settings - Display
namespace
{
    // The ORDER of these lists must match the dropdown options in the settings menu.
    const EWindowMode::Type ScreenModeOptions[] =
    {
        EWindowMode::Fullscreen,
        EWindowMode::WindowedFullscreen,
        EWindowMode::Windowed
    };

    const FIntPoint ResolutionOptions[] =
    {
        FIntPoint(1024, 768),
        FIntPoint(1280, 720),
        FIntPoint(1920, 1080),
        FIntPoint(2560, 1440),
        FIntPoint(3840, 2160)
    };

    // 0 = unrestricted
    const float FrameRateOptions[] = { 30.0f, 60.0f, 120.0f, 144.0f, 0.0f };

    constexpr int32 ScreenModeCount = static_cast<int32>(UE_ARRAY_COUNT(ScreenModeOptions));
    constexpr int32 ResolutionCount = static_cast<int32>(UE_ARRAY_COUNT(ResolutionOptions));
    constexpr int32 FrameRateCount = static_cast<int32>(UE_ARRAY_COUNT(FrameRateOptions));

    // Brightness uses the engine's display gamma (2.2 is normal).
    constexpr float MinGamma = 1.6f;
    constexpr float MaxGamma = 2.8f;
}

void USettingsManager::SetScreenMode(int32 OptionIndex)
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings || OptionIndex < 0 || OptionIndex >= ScreenModeCount) return;

    Settings->SetFullscreenMode(ScreenModeOptions[OptionIndex]);
    Settings->ApplySettings(false);
}

int32 USettingsManager::GetScreenModeIndex() const
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings) return 0;

    const EWindowMode::Type Mode = Settings->GetFullscreenMode();
    for (int32 i = 0; i < ScreenModeCount; ++i)
    {
        if (ScreenModeOptions[i] == Mode) return i;
    }
    return 0;
}

void USettingsManager::SetResolution(int32 OptionIndex)
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings || OptionIndex < 0 || OptionIndex >= ResolutionCount) return;

    Settings->SetScreenResolution(ResolutionOptions[OptionIndex]);
    Settings->ApplySettings(false);
}

int32 USettingsManager::GetResolutionIndex() const
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings) return 0;

    // Pick the option closest to the current resolution (the player's own may not be in the list).
    const FIntPoint Current = Settings->GetScreenResolution();
    const int64 CurrentPixels = static_cast<int64>(Current.X) * Current.Y;

    int32 BestIndex = 0;
    int64 BestDifference = TNumericLimits<int64>::Max();
    for (int32 i = 0; i < ResolutionCount; ++i)
    {
        const int64 Pixels = static_cast<int64>(ResolutionOptions[i].X) * ResolutionOptions[i].Y;
        const int64 Difference = FMath::Abs(Pixels - CurrentPixels);
        if (Difference < BestDifference)
        {
            BestDifference = Difference;
            BestIndex = i;
        }
    }
    return BestIndex;
}

void USettingsManager::SetFrameRate(int32 OptionIndex)
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings || OptionIndex < 0 || OptionIndex >= FrameRateCount) return;

    Settings->SetFrameRateLimit(FrameRateOptions[OptionIndex]);
    Settings->ApplyNonResolutionSettings();
    Settings->SaveSettings();
}

int32 USettingsManager::GetFrameRateIndex() const
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings) return FrameRateCount - 1;

    const float Limit = Settings->GetFrameRateLimit();
    for (int32 i = 0; i < FrameRateCount; ++i)
    {
        if (FMath::IsNearlyEqual(FrameRateOptions[i], Limit)) return i;
    }
    return FrameRateCount - 1; // Unrestricted
}

void USettingsManager::SetBrightness(float Value)
{
    Brightness = FMath::Clamp(Value, 0.0f, 1.0f);
    ApplyBrightness();
}

void USettingsManager::ApplyBrightness()
{
    if (!GEngine) return;

    const float Gamma = FMath::Lerp(MinGamma, MaxGamma, Brightness);
    GEngine->Exec(nullptr, *FString::Printf(TEXT("gamma %.2f"), Gamma));
}
#pragma endregion
