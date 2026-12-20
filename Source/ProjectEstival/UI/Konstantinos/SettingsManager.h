#pragma once


#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/GameUserSettings.h"
#include "SettingsManager.generated.h"

// Component References
class UAudioManager;

#pragma region Settings
// Audio categories
UENUM(BlueprintType)
enum class EAudioVolumeCategory : uint8
{
    Master,
    Music,
    SFX,
    Ambience,
    UI,
    Dialogue
};

// Placeholder enums for future settings
UENUM(BlueprintType)
enum class EGameDifficulty : uint8
{
    Easy,
    Normal,
    Hard
};

UENUM(BlueprintType)
enum class EDynamicRange : uint8
{
    Low,
    Medium,
    High
};

UENUM(BlueprintType)
enum class EColorblindMode : uint8
{
    Default,
    Protanopia,
    Deuteranopia,
    Tritanopia,
    Monochromacy
};

UENUM(BlueprintType)
enum class EQualityLevelSetting : uint8
{
    VeryLow,
    Low,
    Medium,
    High,
    VeryHigh
};
#pragma endregion

UCLASS()
class PROJECTESTIVAL_API USettingsManager : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;


    // audio settings
    UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
    bool SetVolume(EAudioVolumeCategory Category, float Value);

    UFUNCTION(BlueprintPure, Category = "Settings|Audio")
    float GetVolume(EAudioVolumeCategory Category) const;

    UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
    void SetAudioOutputDeviceName(const FString& NewDeviceName);

    UFUNCTION(BlueprintPure, Category = "Settings|Audio")
    FString GetAudioOutputDeviceName() const { return AudioOutputDeviceName; }

    UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
    void SetMuteWhenUnfocused(bool bEnabled);

    UFUNCTION(BlueprintPure, Category = "Settings|Audio")
    bool GetMuteWhenUnfocused() const { return bMuteWhenUnfocused; }

    UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
    void SetMonoAudio(bool bEnabled);

    UFUNCTION(BlueprintPure, Category = "Settings|Audio")
    bool GetMonoAudio() const { return bMonoAudio; }


    // general settings (wip boi)
    UFUNCTION(BlueprintCallable, Category = "Settings|General")
    void SetLanguage(const FString& NewLanguage);

    UFUNCTION(BlueprintPure, Category = "Settings|General")
    FString GetLanguage() const { return Language; }

    UFUNCTION(BlueprintCallable, Category = "Settings|General")
    void SetDifficulty(EGameDifficulty NewDifficulty);

    UFUNCTION(BlueprintPure, Category = "Settings|General")
    EGameDifficulty GetDifficulty() const { return Difficulty; }

    UFUNCTION(BlueprintCallable, Category = "Settings|General")
    void SetTutorialHintsEnabled(bool bEnabled);

    UFUNCTION(BlueprintPure, Category = "Settings|General")
    bool IsTutorialHintsEnabled() const { return bTutorialHintsEnabled; }



    // accessibility (wip)
    UFUNCTION(BlueprintCallable, Category = "Settings|Accessibility")
    void SetColorblindMode(EColorblindMode NewMode);

    UFUNCTION(BlueprintPure, Category = "Settings|Accessibility")
    EColorblindMode GetColorblindMode() const { return ColorblindMode; }


    // graphics (wip)
    UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
    void SetQualitySetting(
        FName CategoryName,
        EQualityLevelSetting Level
    );

    // graphics - display
    // The ORDER of the dropdown options must match the lists in SettingsManager.cpp.
    UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
    void SetScreenMode(int32 OptionIndex);

    UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
    int32 GetScreenModeIndex() const;

    UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
    void SetResolution(int32 OptionIndex);

    UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
    int32 GetResolutionIndex() const;

    UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
    void SetFrameRate(int32 OptionIndex);

    UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
    int32 GetFrameRateIndex() const;

    // Value is 0..1 (0.5 = normal brightness)
    UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
    void SetBrightness(float Value);

    UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
    float GetBrightness() const { return Brightness; }



    // controls (wip)
    UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
    void SetMouseSettings(float Sensitivity, float ZoomMultiplier);


    // save - load
    UFUNCTION(BlueprintCallable, Category = "Settings|Persistence")
    void SaveSettings();

    UFUNCTION(BlueprintCallable, Category = "Settings|Persistence")
    void LoadSettings();

private:


    // audio values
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

    // Empty = System Default
    UPROPERTY()
    FString AudioOutputDeviceName;

    UPROPERTY()
    bool bMuteWhenUnfocused = false;

    UPROPERTY()
    bool bMonoAudio = false;

    // Runtime only, not saved
    bool bMutedForFocus = false;
    FDelegateHandle ActivationHandle;
    void OnApplicationActivationChanged(bool bIsActive);
    void SetFocusMute(bool bMute);


    // general settings ("still wip :(")
    UPROPERTY()
    FString Language = TEXT("English");

    UPROPERTY()
    EGameDifficulty Difficulty = EGameDifficulty::Normal;

    UPROPERTY()
    bool bTutorialHintsEnabled = true;


    // accessibility (same...)
    UPROPERTY()
    EColorblindMode ColorblindMode = EColorblindMode::Default;


    // graphics
    UPROPERTY()
    float Brightness = 0.5f;

    void ApplyBrightness();


    // CTRL (placeholders.... aka wip)
    UPROPERTY()
    float MouseSensitivity = 1.0f;

    UPROPERTY()
    float MouseZoomMultiplier = 1.0f;

    // Cached reference to the existing AudioManager
    UPROPERTY(Transient)
    TObjectPtr<UAudioManager> AudioManager;

};