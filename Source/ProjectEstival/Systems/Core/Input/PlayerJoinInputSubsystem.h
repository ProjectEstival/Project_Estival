#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputCoreTypes.h"
#include "CoreMinimal.h"

#include "PlayerJoinInputSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLandingPageEvent);

UENUM(BlueprintType)
enum class ELocalDeviceJoinPolicy : uint8
{
	RespectPlatformUser,
	OnePlayerPerDevice,
	AttachToFirstLocalPlayer
};

UCLASS()
class PROJECTESTIVAL_API UPlayerJoinInputSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	UPROPERTY(BlueprintAssignable, Category = "Players|Input")
	FLandingPageEvent OnLeaveLandingPage;
	UPROPERTY(BlueprintAssignable, Category = "Players|Input")
	FLandingPageEvent OnReturnToLandingPage;
	void SetInputEnabled(bool bEnabled);
	bool IsInputEnabled() const { return bInputEnabled; }
	UFUNCTION(BlueprintPure, Category = "Players|Input")
	bool HasAssignedProfiles() const;
	UFUNCTION(BlueprintCallable, Category = "Players|Input")
	void SetDeviceJoinPolicy(const ELocalDeviceJoinPolicy Policy) { DeviceJoinPolicy = Policy; }
	
	bool JoinDevice(FInputDeviceId InputDeviceId) const;
	bool ShouldBlockInputForModal(FInputDeviceId InputDeviceId) const;
	void HandleJoinKeyForBlockedModal(FInputDeviceId InputDeviceId) const;
	
private:
	friend class FPlayerJoinInputProcessor;
	TSharedPtr<class FPlayerJoinInputProcessor> InputProcessor;
	bool bInputEnabled = false;
	mutable bool bLandingPageActive = true;
	
	bool bSessionStartedInMainMenu = false;
	FDelegateHandle GameModeInitializedHandle;
	void HandleGameModeInitialized(AGameModeBase* GameMode);
	void ResetControllerLightColors() const;

#if WITH_EDITOR
	FDelegateHandle EndPIEHandle;
	void HandleEndPIE(bool bIsSimulating) const;
#endif
	
	bool HandleKeyDown(const FKeyEvent& Event) const;
	void AssociateConnectedDevices() const;
	bool ShouldBlockUnassignedKeyboardInput() const;
	bool IsHubGameplay() const;
	bool IsSplashScreen() const;
	void RestoreLandingPageIfNeeded() const;
	int32 MaxLocalPlayers = 4;
	ELocalDeviceJoinPolicy DeviceJoinPolicy = ELocalDeviceJoinPolicy::OnePlayerPerDevice;
	FDelegateHandle ConnectionChangeHandle;
	// Device IDs are the session's ownership key. Keep the owner across a disconnect so reconnecting hardware can be routed back to the same player without relying on the platform-user join order.
	mutable TMap<FInputDeviceId, TWeakObjectPtr<ULocalPlayer>> DisconnectedDeviceOwners;
	// Some platform backends issue a new input-device ID when hardware reconnects. Keep the platform-user association as a fallback for that case.
	mutable TMap<FPlatformUserId, TWeakObjectPtr<ULocalPlayer>> DisconnectedPlatformUserOwners;
	// The mapper's first-free-user result changes after devices are removed. Preserve each device's selected platform-user slot for this game-instance session.
	mutable TMap<FInputDeviceId, FPlatformUserId> DevicePlatformUsers;
	void HandleDeviceConnectionChange(EInputDeviceConnectionState ConnectionState, FPlatformUserId PlatformUserId, FInputDeviceId InputDeviceId) const;
	
	// Console Checking
	FDelegateHandle ConsoleStateHandle;
	bool bOtherPlayersFrozen = false;
	static bool IsKeyboardDevelopmentToolKey(const FKey& Key);
	void SetOtherPlayersFrozen(bool bFrozen);
};
