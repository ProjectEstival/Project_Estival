#include "Systems/Core/Input/PlayerJoinInputSubsystem.h"

#include "Systems/Core/Profiles/LocalPlayerSessionDirectory.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "UI/UIInputHandler.h"
#include "UI/HUDs/HUDBase.h"
#include "InputCoreTypes.h"

namespace
{
	bool ResolveUIInputAction(const FKey& Key, EUIInputAction& OutAction)
	{
		if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom) OutAction = EUIInputAction::Submit;
		else if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) OutAction = EUIInputAction::Back;
		else if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left) OutAction = EUIInputAction::PreviousAbility;
		else if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right) OutAction = EUIInputAction::NextAbility;
		else if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) OutAction = EUIInputAction::PreviousCharacter;
		else if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) OutAction = EUIInputAction::NextCharacter;
		else return false;
		return true;
	}
}

class FPlayerJoinInputProcessor final : public IInputProcessor
{
public:
	explicit FPlayerJoinInputProcessor(UPlayerJoinInputSubsystem* InOwner) : Owner(InOwner)
	{
	}
	
	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override
	{
	}
	
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& Event) override
	{
		const UPlayerJoinInputSubsystem* PinnedOwner = Owner.Get();
		if (!IsValid(PinnedOwner)) return false;
		if (Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice() && PinnedOwner->ShouldBlockUnassignedKeyboardInput()) return true;
		if (PinnedOwner->ShouldBlockInputForModal(Event.GetInputDeviceId()))
		{
			if (Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice())
			{
				if (const UGameInstance* GI = PinnedOwner->GetGameInstance())
				{
					if (const UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>())
					{
						if (Event.GetKey() == EKeys::Escape && Profiles->HandleForeignKeyboardNameCancel()) return true;
						// Let Slate handle arrows and other keys for the keyboard-focused editable field in this modal
						if (Profiles->IsForeignKeyboardNameEntryActive()) return false;
					}
				}
			}
			if (!Event.IsRepeat() && Event.GetKey() == EKeys::Gamepad_FaceButton_Bottom) PinnedOwner->HandleJoinKeyForBlockedModal(Event.GetInputDeviceId());
			return true;
		}
		if (Event.IsRepeat()) return false;
		// Any non-repeating key can wake an unjoined device. HandleKeyDown still routes recognized UI actions and lets already-owned players keep normal input.
		return PinnedOwner->HandleKeyDown(Event);
	}
	
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& Event) override
	{
		const UPlayerJoinInputSubsystem* PinnedOwner = Owner.Get();
		if (IsValid(PinnedOwner) && Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice() && PinnedOwner->ShouldBlockUnassignedKeyboardInput()) return true;
		if (IsValid(PinnedOwner) && Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice())
		{
			if (const UGameInstance* GI = PinnedOwner->GetGameInstance())
			{
				if (const UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>(); Profiles && Profiles->IsForeignKeyboardNameEntryActive()) return false;
			}
		}
		return IsValid(PinnedOwner) && PinnedOwner->ShouldBlockInputForModal(Event.GetInputDeviceId());
	}

	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& Event) override
	{
		const UPlayerJoinInputSubsystem* PinnedOwner = Owner.Get();
		return IsValid(PinnedOwner) && PinnedOwner->ShouldBlockInputForModal(Event.GetInputDeviceId());
	}

private:
	TWeakObjectPtr<UPlayerJoinInputSubsystem> Owner;
};

void UPlayerJoinInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	ConnectionChangeHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(this, &UPlayerJoinInputSubsystem::HandleDeviceConnectionChange);
	if (!FSlateApplication::IsInitialized()) return;
	InputProcessor = MakeShared<FPlayerJoinInputProcessor>(this);
	FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor);
}

void UPlayerJoinInputSubsystem::Deinitialize()
{
	if (ConnectionChangeHandle.IsValid()) IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(ConnectionChangeHandle);
	ConnectionChangeHandle = FDelegateHandle();
	if (FSlateApplication::IsInitialized() && InputProcessor.IsValid()) FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
	InputProcessor.Reset();
	DisconnectedDeviceOwners.Reset();
	bInputEnabled = false;
	bLandingPageActive = true;
	
	Super::Deinitialize();
}

void UPlayerJoinInputSubsystem::SetInputEnabled(const bool bEnabled)
{
	bInputEnabled = bEnabled;
	if (bInputEnabled) AssociateConnectedDevices();
}

void UPlayerJoinInputSubsystem::AssociateConnectedDevices() const
{
	const UGameInstance* GI = GetGameInstance();
	ULocalPlayerSessionDirectory* Directory = GI ? GI->GetSubsystem<ULocalPlayerSessionDirectory>() : nullptr;
	if (!GI || !Directory) return;
	
	for (ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (!IsValid(LocalPlayer)) continue;
		Directory->RegisterPlayer(LocalPlayer);
	}
}

void UPlayerJoinInputSubsystem::HandleDeviceConnectionChange(const EInputDeviceConnectionState ConnectionState, const FPlatformUserId PlatformUserId, const FInputDeviceId InputDeviceId) const
{
	if (!InputDeviceId.IsValid()) return;
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	if (ConnectionState == EInputDeviceConnectionState::Disconnected)
	{
		// Main-menu disconnects retain their existing onboarding behaviour. During
		// gameplay, however, the local player and pawn must remain alive while the
		// physical device is absent.
		if (bInputEnabled)
		{
			if (UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>()) Profiles->HandleInputDeviceDisconnected(InputDeviceId);
			RestoreLandingPageIfNeeded();
		}
		else if (ULocalPlayerSessionDirectory* Directory = GI->GetSubsystem<ULocalPlayerSessionDirectory>())
		{
			if (const FLocalPlayerSessionRecord* Record = Directory->FindPlayerForDevice(InputDeviceId); Record && IsValid(Record->LocalPlayer.Get()))
			{
				DisconnectedDeviceOwners.Add(InputDeviceId, Record->LocalPlayer);
				Directory->RemoveInputDevice(InputDeviceId);
			}
		}
		return;
	}
	if (ConnectionState == EInputDeviceConnectionState::Connected)
	{
		// Platform-user assignment is not an ownership signal: its ordering can
		// differ from the order in which devices joined this session. It is only
		// updated here as the routing mechanism required by Unreal's input stack.
		if (const TWeakObjectPtr<ULocalPlayer>* PreviousOwner = DisconnectedDeviceOwners.Find(InputDeviceId); PreviousOwner && PreviousOwner->IsValid())
		{
			ULocalPlayer* Player = PreviousOwner->Get();
			DisconnectedDeviceOwners.Remove(InputDeviceId);
			if (ULocalPlayerSessionDirectory* Directory = GI->GetSubsystem<ULocalPlayerSessionDirectory>())
			{
				if (const FPlatformUserId TargetUserId = Player->GetPlatformUserId(); TargetUserId.IsValid())
				{
					IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
					const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(InputDeviceId);
					if (CurrentUserId != TargetUserId) Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, TargetUserId, CurrentUserId);
				}
				Directory->AssociateInputDevice(Player, InputDeviceId);
			}
		}
	}
}

bool UPlayerJoinInputSubsystem::HasAssignedProfiles() const
{
	const UGameInstance* GI = GetGameInstance();
	const ULocalPlayerSessionDirectory* Directory = GI ? GI->GetSubsystem<ULocalPlayerSessionDirectory>() : nullptr;
	if (!GI || !Directory) return false;
	
	for (const ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (IsValid(LocalPlayer) && Directory->GetProfileId(LocalPlayer).IsValid()) return true;
	}
	return false;
}

bool UPlayerJoinInputSubsystem::ShouldBlockUnassignedKeyboardInput() const
{
	if (bInputEnabled) return false;
	const FInputDeviceId DefaultInputDevice = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	if (!DefaultInputDevice.IsValid()) return false;
	const UGameInstance* GI = GetGameInstance();
	const ULocalPlayerSessionDirectory* Directory = GI ? GI->GetSubsystem<ULocalPlayerSessionDirectory>() : nullptr;
	const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayerForDevice(DefaultInputDevice) : nullptr;
	return !Record || !Directory->GetProfileId(Record->LocalPlayer.Get()).IsValid();
}

void UPlayerJoinInputSubsystem::RestoreLandingPageIfNeeded() const
{
	if (!bLandingPageActive && !HasAssignedProfiles())
	{
		bLandingPageActive = true;
		OnReturnToLandingPage.Broadcast();
	}
}

bool UPlayerJoinInputSubsystem::HandleKeyDown(const FKeyEvent& Event) const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return false;
	const bool bIsKeyboardDevice = Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	const ULocalPlayer* InputPlayer = nullptr;
	if (const ULocalPlayerSessionDirectory* Directory = GI->GetSubsystem<ULocalPlayerSessionDirectory>())
	{
		if (const FLocalPlayerSessionRecord* Record = Directory->FindPlayerForDevice(Event.GetInputDeviceId()))InputPlayer = Record->LocalPlayer.Get();
	}
	if (!IsValid(InputPlayer)) InputPlayer = bIsKeyboardDevice ? GI->GetLocalPlayerByIndex(0) : GI->FindLocalPlayerFromDeviceId(Event.GetInputDeviceId());
	if (APlayerController* PC = InputPlayer ? InputPlayer->GetPlayerController(GetWorld()) : nullptr)
	{
		if (EUIInputAction UIAction; ResolveUIInputAction(Event.GetKey(), UIAction))
		{
			if (UUserWidget* ActiveWidget = AHUDBase::GetTopWidgetForPlayer(GetWorld(), PC); IsValid(ActiveWidget) && ActiveWidget->GetClass()->ImplementsInterface(UUIInputHandler::StaticClass()))
			{
				if (IUIInputHandler::Execute_HandleUIInputAction(ActiveWidget, UIAction, PC)) return true;
			}
		}
	}
	if (!bInputEnabled) return false;
	const UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>();
	if (!IsValid(Profiles)) return false;
	const FKey Key = Event.GetKey();
	if (bIsKeyboardDevice && Key == EKeys::Escape && Profiles->HandleForeignKeyboardNameCancel()) return true;
	
	// Let Slate's editable text process keyboard Enter and emit its normal OnTextCommitted event
	if (bIsKeyboardDevice && Key == EKeys::Enter && Profiles->IsForeignKeyboardNameEntryActive()) return false;
	if (Key == EKeys::Gamepad_FaceButton_Bottom && Profiles->TryCommitProfileNameFromDevice(Event.GetInputDeviceId())) return true;
	if (Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Escape)
	{
		if (APlayerController* InputPlayerController = InputPlayer ? InputPlayer->GetPlayerController(GetWorld()) : nullptr; AHUDBase::HandleBackForPlayer(GetWorld(), InputPlayerController))
		{
			RestoreLandingPageIfNeeded();
			return true;
		}
		
		// If player has no modal to close, release the profile they have selected
		return Profiles->HandleCancelInput(Event.GetInputDeviceId());
	}
	return Profiles->HandlePreprocessorJoinKeyDown(Event);
}

bool UPlayerJoinInputSubsystem::ShouldBlockInputForModal(const FInputDeviceId InputDeviceId) const
{
	const APlayerController* ModalOwner = AHUDBase::GetTopmostModalOwner(GetWorld());
	if (!IsValid(ModalOwner)) return false;
	const UGameInstance* GI = GetGameInstance();
	const ULocalPlayerSessionDirectory* Directory = GI ? GI->GetSubsystem<ULocalPlayerSessionDirectory>() : nullptr;
	const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayerForDevice(InputDeviceId) : nullptr;
	const ULocalPlayer* InputPlayer = Record ? Record->LocalPlayer.Get() : GI->FindLocalPlayerFromDeviceId(InputDeviceId);
	return InputPlayer != ModalOwner->GetLocalPlayer();
}

void UPlayerJoinInputSubsystem::HandleJoinKeyForBlockedModal(const FInputDeviceId InputDeviceId) const
{
	if (bInputEnabled) (void)JoinDevice(InputDeviceId);
}

bool UPlayerJoinInputSubsystem::JoinDevice(const FInputDeviceId InputDeviceId) const
{
	UGameInstance* GI = GetGameInstance();
	if (!bInputEnabled || !GI || !InputDeviceId.IsValid()) return false;
	if (!HasAssignedProfiles() && bLandingPageActive)
	{
		bLandingPageActive = false;
		OnLeaveLandingPage.Broadcast();
	}
	UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>();
	if (!IsValid(Profiles)) return false;
	if (GI->GetNumLocalPlayers() == 1)
	{
		if (ULocalPlayer* FirstPlayer = GI->GetLocalPlayerByIndex(0))
		{
			const ULocalPlayerSessionDirectory* Directory = GI->GetSubsystem<ULocalPlayerSessionDirectory>();
			const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayer(FirstPlayer) : nullptr;
			if ((!Record || Record->InputDevices.IsEmpty()) && (!Directory || !Directory->GetProfileId(FirstPlayer).IsValid()))
			{
				IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
				const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(InputDeviceId);
				const FPlatformUserId TargetUserId = FirstPlayer->GetPlatformUserId();
				if (TargetUserId.IsValid() && CurrentUserId != TargetUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, TargetUserId, CurrentUserId)) return false;
				Profiles->HandlePlayerJoined(FirstPlayer, InputDeviceId, false);
				return true;
			}
		}
	}
	if (const ULocalPlayerSessionDirectory* Directory = GI->GetSubsystem<ULocalPlayerSessionDirectory>())
	{
		if (const FLocalPlayerSessionRecord* Record = Directory->FindPlayerForDevice(InputDeviceId))
		{
			Profiles->HandlePlayerJoined(Record->LocalPlayer.Get(), InputDeviceId, false);
			return true;
		}
	}
	
	if (DeviceJoinPolicy == ELocalDeviceJoinPolicy::AttachToFirstLocalPlayer)
	{
		ULocalPlayer* FirstPlayer = GI->GetLocalPlayerByIndex(0);
		if (!IsValid(FirstPlayer)) return false;
		IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
		const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(InputDeviceId);
		const FPlatformUserId TargetUserId = FirstPlayer->GetPlatformUserId();
		if (!TargetUserId.IsValid()) return false;
		if (CurrentUserId != TargetUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, TargetUserId, CurrentUserId)) return false;
		Profiles->HandlePlayerJoined(FirstPlayer, InputDeviceId, false);
		return true;
	}
	
	if (DeviceJoinPolicy == ELocalDeviceJoinPolicy::RespectPlatformUser)
	{
		if (ULocalPlayer* Player = GI->FindLocalPlayerFromDeviceId(InputDeviceId); IsValid(Player))
		{
			Profiles->HandlePlayerJoined(Player, InputDeviceId, false);
			return true;
		}
	}
	if (GI->GetNumLocalPlayers() >= MaxLocalPlayers)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Players] Maximum local player count reached"));
		return true;
	}
	
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	FPlatformUserId PlatformUserId = Mapper.GetUserForInputDevice(InputDeviceId);
	const FPlatformUserId UnpairedUserId = Mapper.GetUserForUnpairedInputDevices();
	if (DeviceJoinPolicy == ELocalDeviceJoinPolicy::OnePlayerPerDevice)
	{
		const FPlatformUserId OldUserId = PlatformUserId;
		// Compaction removes local players but deliberately reuses their platform
		// slots. Reuse an unoccupied platform user before allocating a new one;
		// otherwise repeated join/leave cycles exhaust UE's fixed user limit.
		PlatformUserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
		if (!PlatformUserId.IsValid()) PlatformUserId = Mapper.AllocateNewUserId();
		if (!PlatformUserId.IsValid() || !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, PlatformUserId, OldUserId)) return false;
	}
	else if (!PlatformUserId.IsValid() || PlatformUserId == UnpairedUserId)
	{
		const FPlatformUserId OldUserId = PlatformUserId;
		PlatformUserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
		if (!PlatformUserId.IsValid()) PlatformUserId = Mapper.AllocateNewUserId();
		if (!PlatformUserId.IsValid() || !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, PlatformUserId, OldUserId)) return false;
	}
	
	if (DeviceJoinPolicy == ELocalDeviceJoinPolicy::RespectPlatformUser)
	{
		if (ULocalPlayer* ExistingUserPlayer = GI->FindLocalPlayerFromPlatformUserId(PlatformUserId))
		{
			Profiles->HandlePlayerJoined(ExistingUserPlayer, InputDeviceId, false);
			return true;
		}
	}
	FString Error;
	ULocalPlayer* NewPlayer = GI->CreateLocalPlayer(PlatformUserId, Error, true);
	if (!IsValid(NewPlayer))
	{
		UE_LOG(LogTemp, Error, TEXT("[Players] CreateLocalPlayer failed: %s"), *Error);
		return true;
	}
	Profiles->HandlePlayerJoined(NewPlayer, InputDeviceId, true);
	return true;
}
