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
	bool HandleKeyDown(const FKeyEvent& Event) const;
	void AssociateConnectedDevices() const;
	bool HasAssignedProfiles() const;
	bool ShouldBlockUnassignedKeyboardInput() const;
	void RestoreLandingPageIfNeeded() const;
	int32 MaxLocalPlayers = 4;
	ELocalDeviceJoinPolicy DeviceJoinPolicy = ELocalDeviceJoinPolicy::OnePlayerPerDevice;
	FDelegateHandle ConnectionChangeHandle;
	void HandleDeviceConnectionChange(EInputDeviceConnectionState ConnectionState, FPlatformUserId PlatformUserId, FInputDeviceId InputDeviceId) const;
};
