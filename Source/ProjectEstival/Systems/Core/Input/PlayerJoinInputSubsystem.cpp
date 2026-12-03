#include "Systems/Core/Input/PlayerJoinInputSubsystem.h"

#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "Systems/Core/GameModes/MainMenuGameMode.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "UI/UIInputHandler.h"
#include "UI/HUDs/HUDBase.h"
#include "InputCoreTypes.h"
#include "ProjectEstival.h"

namespace
{
	// The input-device mapper survives a PIE stop/restart inside the editor, but
	// UGameInstanceSubsystem instances do not. Keep the selected slots alive for
	// the editor session so a new PIE game does not reallocate them differently.
	TMap<FInputDeviceId, FPlatformUserId> GDevicePlatformUsers;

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
		if (Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice() && PinnedOwner->IsKeyboardDevelopmentToolKey(Event.GetKey()))
		{
			PinnedOwner->SetOtherPlayersFrozen(true);
			return false; // The bug reporter/console/log viewer must receive the key.
		}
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
		if (IsValid(PinnedOwner) && Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice() && PinnedOwner->IsKeyboardDevelopmentToolKey(Event.GetKey()))
		{
			PinnedOwner->SetOtherPlayersFrozen(false);
			return false;
		}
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
	
	GameModeInitializedHandle = FGameModeEvents::OnGameModeInitializedEvent().AddUObject(this, &UPlayerJoinInputSubsystem::HandleGameModeInitialized);
}
void UPlayerJoinInputSubsystem::HandleGameModeInitialized(AGameModeBase* GameMode)
{
	const UGameInstance* GI = GetGameInstance();
	
	if (!IsValid(GI) || !IsValid(GameMode)) return;
	if (GameMode->GetWorld() != GI->GetWorld()) return;
	
	FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeInitializedHandle);
	GameModeInitializedHandle.Reset();
	
	bSessionStartedInMainMenu = GameMode->IsA<AMainMenuGameMode>();
	
	UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] GameModeInitialized GameMode=%s MainMenuSession=%s"), *GetNameSafe(GameMode), bSessionStartedInMainMenu ? TEXT("true") : TEXT("false"));
	
	if (!bSessionStartedInMainMenu) return;
	
	ConnectionChangeHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(this, &UPlayerJoinInputSubsystem::HandleDeviceConnectionChange);
	
	if (!FSlateApplication::IsInitialized()) return;
	
	InputProcessor = MakeShared<FPlayerJoinInputProcessor>(this);
	FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor);
}

void UPlayerJoinInputSubsystem::Deinitialize()
{
	if (GameModeInitializedHandle.IsValid())
	{
		FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeInitializedHandle);
		GameModeInitializedHandle.Reset();
	}
	
	if (ConnectionChangeHandle.IsValid()) IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(ConnectionChangeHandle);
	
	ConnectionChangeHandle = FDelegateHandle();
	
	if (FSlateApplication::IsInitialized() && InputProcessor.IsValid()) FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
	
	InputProcessor.Reset();
	DisconnectedDeviceOwners.Reset();
	DisconnectedPlatformUserOwners.Reset();
	DevicePlatformUsers.Reset();
	
	bInputEnabled = false;
	bLandingPageActive = true;
	bSessionStartedInMainMenu = false;
	
	Super::Deinitialize();
}

void UPlayerJoinInputSubsystem::SetInputEnabled(const bool bEnabled)
{
	if (!bSessionStartedInMainMenu) return;
	
	bInputEnabled = bEnabled;
	if (bInputEnabled) AssociateConnectedDevices();
}

void UPlayerJoinInputSubsystem::AssociateConnectedDevices() const
{
	if (!bSessionStartedInMainMenu) return;
	
	const UGameInstance* GI = GetGameInstance();
	UPartySubsystem* Directory = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!GI || !Directory) return;
	
	for (ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (!IsValid(LocalPlayer)) continue;
		Directory->RegisterPlayer(LocalPlayer);
	}
}

void UPlayerJoinInputSubsystem::HandleDeviceConnectionChange(const EInputDeviceConnectionState ConnectionState, const FPlatformUserId PlatformUserId, const FInputDeviceId InputDeviceId) const
{
	if (!bSessionStartedInMainMenu) return;
	if (!InputDeviceId.IsValid()) return;
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	UE_LOG(LogProjectEstival, Log, TEXT("[Party] ConnectionChange state=%d deviceHash=%u inputEnabled=%d"), static_cast<int32>(ConnectionState), GetTypeHash(InputDeviceId), bInputEnabled);
	if (ConnectionState == EInputDeviceConnectionState::Disconnected)
	{
		if (UPartySubsystem* Directory = GI->GetSubsystem<UPartySubsystem>())
		{
			// Menu disconnects release the profile. During character select/gameplay
			// the slot remains suspended and is intentionally not deleted.
			if (Directory->GetPhase() == EPartyPhase::MainMenu)
			{
				if (UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>()) Profiles->HandleInputDeviceDisconnected(InputDeviceId);
			}
			else Directory->RemoveInputDevice(InputDeviceId);
		}
		return;
	}
	// Connected devices are deliberately not restored. A reconnect submits a
	// fresh join request and is assigned through ClaimDevice.
}

bool UPlayerJoinInputSubsystem::HasAssignedProfiles() const
{
	if (!bSessionStartedInMainMenu) return false;
	
	const UGameInstance* GI = GetGameInstance();
	const UPartySubsystem* Directory = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!GI || !Directory) return false;
	
	for (const ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (IsValid(LocalPlayer) && Directory->GetProfileId(LocalPlayer).IsValid()) return true;
	}
	return false;
}

bool UPlayerJoinInputSubsystem::ShouldBlockUnassignedKeyboardInput() const
{
	if (!bSessionStartedInMainMenu) return false;
	
	if (bInputEnabled) return false;
	const FInputDeviceId DefaultInputDevice = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	if (!DefaultInputDevice.IsValid()) return false;
	const UGameInstance* GI = GetGameInstance();
	const UPartySubsystem* Directory = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayerForDevice(DefaultInputDevice) : nullptr;
	return !Record || !Directory->GetProfileId(Record->LocalPlayer.Get()).IsValid();
}

void UPlayerJoinInputSubsystem::RestoreLandingPageIfNeeded() const
{
	if (!bSessionStartedInMainMenu) return;
	
	if (!bLandingPageActive && !HasAssignedProfiles())
	{
		bLandingPageActive = true;
		OnReturnToLandingPage.Broadcast();
	}
}

bool UPlayerJoinInputSubsystem::HandleKeyDown(const FKeyEvent& Event) const
{
	if (!bSessionStartedInMainMenu) return false;
	
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return false;
	const bool bIsKeyboardDevice = Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	const ULocalPlayer* InputPlayer = nullptr;
	if (const UPartySubsystem* Directory = GI->GetSubsystem<UPartySubsystem>())
	{
		if (const FLocalPlayerSessionRecord* Record = Directory->FindPlayerForDevice(Event.GetInputDeviceId()))InputPlayer = Record->LocalPlayer.Get();
	}
	if (Event.GetKey().IsGamepadKey())
	{
		const FPlatformUserId MapperUser = IPlatformInputDeviceMapper::Get().GetUserForInputDevice(Event.GetInputDeviceId());
		const ULocalPlayer* EnginePlayer = GI->FindLocalPlayerFromDeviceId(Event.GetInputDeviceId());
		const ULocalPlayer* ResolvedPlayer = IsValid(InputPlayer) ? InputPlayer : EnginePlayer;
		APlayerController* ResolvedController = ResolvedPlayer ? ResolvedPlayer->GetPlayerController(GetWorld()) : nullptr;
		APawn* ResolvedPawn = ResolvedController ? ResolvedController->GetPawn() : nullptr;
		UE_LOG(LogProjectEstival, Log,
			TEXT("[InputIdentity] GamepadKey key=%s deviceHash=%u mapperUserHash=%u directoryPlayer=%s enginePlayer=%s resolvedController=%s resolvedPawn=%s pawnController=%s"),
			*Event.GetKey().ToString(),
			GetTypeHash(Event.GetInputDeviceId()),
			GetTypeHash(MapperUser),
			*GetNameSafe(InputPlayer),
			*GetNameSafe(EnginePlayer),
			*GetNameSafe(ResolvedController),
			*GetNameSafe(ResolvedPawn),
			*GetNameSafe(ResolvedPawn ? ResolvedPawn->GetController() : nullptr));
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
	if (!bSessionStartedInMainMenu) return false;
	
	const APlayerController* ModalOwner = AHUDBase::GetTopmostModalOwner(GetWorld());
	if (!IsValid(ModalOwner)) return false;
	const UGameInstance* GI = GetGameInstance();
	const UPartySubsystem* Directory = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayerForDevice(InputDeviceId) : nullptr;
	// An unregistered device must be allowed to submit a join request. Only an
	// already claimed player can be blocked by another player's modal widget.
	if (!Record || !Directory->GetProfileId(Record->LocalPlayer.Get()).IsValid()) return false;
	const ULocalPlayer* InputPlayer = Record ? Record->LocalPlayer.Get() : GI->FindLocalPlayerFromDeviceId(InputDeviceId);
	return InputPlayer != ModalOwner->GetLocalPlayer();
}

void UPlayerJoinInputSubsystem::HandleJoinKeyForBlockedModal(const FInputDeviceId InputDeviceId) const
{
	if (!bSessionStartedInMainMenu) return;
	
	if (bInputEnabled) (void)JoinDevice(InputDeviceId);
}

bool UPlayerJoinInputSubsystem::JoinDevice(const FInputDeviceId InputDeviceId) const
{
	if (!bSessionStartedInMainMenu) return false;
	
	UGameInstance* GI = GetGameInstance();
	if (!bInputEnabled || !GI || !InputDeviceId.IsValid()) return false;
	UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] JoinDevice begin deviceHash=%u localPlayers=%d"), GetTypeHash(InputDeviceId), GI->GetNumLocalPlayers());
	UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>();
	if (!IsValid(Profiles)) return false;
	if (UPartySubsystem* Party = GI->GetSubsystem<UPartySubsystem>())
	{
		ULocalPlayer* PartyPlayer = nullptr;
		if (Party->ClaimDevice(InputDeviceId, PartyPlayer))
		{
			Profiles->HandlePlayerJoined(PartyPlayer, InputDeviceId, false);
			return true;
		}
		// UPartySubsystem is always present in a game instance. Do not fall back
		// to the legacy platform-user allocation path: disconnected devices must
		// be forgotten and treated as new join requests.
		return false;
	}
	const bool bIsKeyboardDevice = InputDeviceId == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	if (bIsKeyboardDevice)
	{
		if (ULocalPlayer* FirstPlayer = GI->GetLocalPlayerByIndex(0))
		{
			const UPartySubsystem* Directory = GI->GetSubsystem<UPartySubsystem>();
			const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayer(FirstPlayer) : nullptr;
			if ((!Record || Record->InputDevices.IsEmpty()) && (!Directory || !Directory->GetProfileId(FirstPlayer).IsValid()))
			{
				IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
				const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(InputDeviceId);
				const FPlatformUserId TargetUserId = FirstPlayer->GetPlatformUserId();
				if (TargetUserId.IsValid() && CurrentUserId != TargetUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, TargetUserId, CurrentUserId)) return false;
				DevicePlatformUsers.Add(InputDeviceId, TargetUserId);
				GDevicePlatformUsers.Add(InputDeviceId, TargetUserId);
				Profiles->HandlePlayerJoined(FirstPlayer, InputDeviceId, false);
				return true;
			}
		}
	}
	if (bIsKeyboardDevice)
	{
		if (ULocalPlayer* FirstPlayer = GI->GetLocalPlayerByIndex(0))
		{
			const UPartySubsystem* Directory = GI->GetSubsystem<UPartySubsystem>();
			const FLocalPlayerSessionRecord* Record = Directory ? Directory->FindPlayer(FirstPlayer) : nullptr;
			if (Record && !Record->InputDevices.IsEmpty())
			{
				if (GI->GetNumLocalPlayers() >= MaxLocalPlayers)
				{
					UE_LOG(LogProjectEstival, Warning, TEXT("[InputIdentity] Keyboard join denied: %d local players already exist"), GI->GetNumLocalPlayers());
					return true;
				}
				const TArray<FInputDeviceId> DevicesToMove = Record->InputDevices;
				IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
				FPlatformUserId MovedPlayerUserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
				if (!MovedPlayerUserId.IsValid() || IsValid(GI->FindLocalPlayerFromPlatformUserId(MovedPlayerUserId))) MovedPlayerUserId = Mapper.AllocateNewUserId();
				if (!MovedPlayerUserId.IsValid()) return false;
				for (const FInputDeviceId DeviceId : DevicesToMove)
				{
					const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(DeviceId);
					if (CurrentUserId != MovedPlayerUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(DeviceId, MovedPlayerUserId, CurrentUserId)) return false;
				}
				FString Error;
				ULocalPlayer* MovedPlayer = GI->CreateLocalPlayer(MovedPlayerUserId, Error, true);
				if (!IsValid(MovedPlayer))
				{
					UE_LOG(LogProjectEstival, Error, TEXT("[InputIdentity] Could not insert keyboard slot: %s"), *Error);
					return false;
				}
				for (const FInputDeviceId DeviceId : DevicesToMove)
				{
					DevicePlatformUsers.Add(DeviceId, MovedPlayerUserId);
					GDevicePlatformUsers.Add(DeviceId, MovedPlayerUserId);
					Profiles->HandlePlayerJoined(MovedPlayer, DeviceId, true);
				}
				const FPlatformUserId FirstPlayerUserId = FirstPlayer->GetPlatformUserId();
				const FPlatformUserId CurrentKeyboardUserId = Mapper.GetUserForInputDevice(InputDeviceId);
				if (FirstPlayerUserId.IsValid() && CurrentKeyboardUserId != FirstPlayerUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, FirstPlayerUserId, CurrentKeyboardUserId)) return false;
				DevicePlatformUsers.Add(InputDeviceId, FirstPlayerUserId);
				GDevicePlatformUsers.Add(InputDeviceId, FirstPlayerUserId);
				Profiles->HandlePlayerJoined(FirstPlayer, InputDeviceId, false);
				UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] Keyboard inserted at player 0; moved %d device(s) to %s"), DevicesToMove.Num(), *GetNameSafe(MovedPlayer));
				return true;
			}
		}
	}
	if (const UPartySubsystem* Directory = GI->GetSubsystem<UPartySubsystem>())
	{
		if (const FLocalPlayerSessionRecord* Record = Directory->FindPlayerForDevice(InputDeviceId))
		{
			UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] JoinDevice existing directory owner=%s deviceHash=%u"), *GetNameSafe(Record->LocalPlayer.Get()), GetTypeHash(InputDeviceId));
			DevicePlatformUsers.Add(InputDeviceId, Record->PlatformUserId);
			GDevicePlatformUsers.Add(InputDeviceId, Record->PlatformUserId);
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
		DevicePlatformUsers.Add(InputDeviceId, TargetUserId);
		GDevicePlatformUsers.Add(InputDeviceId, TargetUserId);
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
	UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] JoinDevice unassigned deviceHash=%u mapperUserHash=%u"), GetTypeHash(InputDeviceId), GetTypeHash(PlatformUserId));
	const FPlatformUserId UnpairedUserId = Mapper.GetUserForUnpairedInputDevices();
	if (DeviceJoinPolicy == ELocalDeviceJoinPolicy::OnePlayerPerDevice)
	{
		const FPlatformUserId OldUserId = PlatformUserId;
		// GetFirstPlatformUserWithNoInputDevice() changes its answer after a
		// disconnect/reconnect cycle. Reuse this device's established slot first;
		// otherwise identical devices rotate between local players on each run.
		const FPlatformUserId* KnownPlatformUser = DevicePlatformUsers.Find(InputDeviceId);
		if (!KnownPlatformUser) KnownPlatformUser = GDevicePlatformUsers.Find(InputDeviceId);
		const bool bKnownPlatformUserIsOccupied = KnownPlatformUser && KnownPlatformUser->IsValid() && IsValid(GI->FindLocalPlayerFromPlatformUserId(*KnownPlatformUser));
		if (KnownPlatformUser && KnownPlatformUser->IsValid() && !bKnownPlatformUserIsOccupied)
		{
			PlatformUserId = *KnownPlatformUser;
			UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] JoinDevice reusing known deviceHash=%u platformUserHash=%u"), GetTypeHash(InputDeviceId), GetTypeHash(PlatformUserId));
		}
		else
		{
			if (bKnownPlatformUserIsOccupied) UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] JoinDevice discarded occupied known deviceHash=%u platformUserHash=%u"), GetTypeHash(InputDeviceId), GetTypeHash(*KnownPlatformUser));
			PlatformUserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
			if (!PlatformUserId.IsValid()) PlatformUserId = Mapper.AllocateNewUserId();
		}
		if (!PlatformUserId.IsValid()) return false;
		if (OldUserId != PlatformUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, PlatformUserId, OldUserId)) return false;
	}
	else if (!PlatformUserId.IsValid() || PlatformUserId == UnpairedUserId)
	{
		const FPlatformUserId OldUserId = PlatformUserId;
		PlatformUserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
		if (!PlatformUserId.IsValid()) PlatformUserId = Mapper.AllocateNewUserId();
		if (!PlatformUserId.IsValid()) return false;
		if (OldUserId != PlatformUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(InputDeviceId, PlatformUserId, OldUserId)) return false;
	}
	DevicePlatformUsers.Add(InputDeviceId, PlatformUserId);
	GDevicePlatformUsers.Add(InputDeviceId, PlatformUserId);
	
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
	UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] JoinDevice created owner=%s deviceHash=%u platformUserHash=%u"), *GetNameSafe(NewPlayer), GetTypeHash(InputDeviceId), GetTypeHash(PlatformUserId));
	Profiles->HandlePlayerJoined(NewPlayer, InputDeviceId, true);
	return true;
}

bool UPlayerJoinInputSubsystem::IsKeyboardDevelopmentToolKey(const FKey& Key) const
{
	return Key == EKeys::F6 || Key == EKeys::F10 || Key == EKeys::Tilde;
}

void UPlayerJoinInputSubsystem::SetOtherPlayersFrozen(const bool bFrozen) const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	const ULocalPlayer* KeyboardPlayer = GI->GetLocalPlayerByIndex(0);
	for (ULocalPlayer* Player : GI->GetLocalPlayers())
	{
		if (!IsValid(Player) || Player == KeyboardPlayer) continue;
		if (APlayerController* PC = Player->GetPlayerController(GetWorld()))
		{
			PC->SetIgnoreMoveInput(bFrozen);
			PC->SetIgnoreLookInput(bFrozen);
		}
	}
}
