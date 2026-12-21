#include "Systems/Core/Input/PlayerJoinInputSubsystem.h"

#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/GameModes/MainMenuGameMode.h"
#include "Systems/Core/GameModes/HUBGameMode.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Console.h"
#include "Engine/Engine.h"
#include "UI/UIInputHandler.h"
#include "UI/HUDs/HUDBase.h"
#include "InputCoreTypes.h"
#include "Systems/Core/GameModes/GameModeHelpers.h"

#if WITH_EDITOR
#include "Editor.h"
#endif

namespace
{
	// The input-device mapper survives a PIE stop/restart inside the editor, but UGameInstanceSubsystem instances do not.
	// Keep the selected slots alive for the editor session so a new PIE game does not reallocate them differently.
	TMap<FInputDeviceId, FPlatformUserId> GDevicePlatformUsers;
	
	bool IsUnrealConsoleActive()
	{
		return GEngine && GEngine->GameViewport && IsValid(GEngine->GameViewport->ViewportConsole) && GEngine->GameViewport->ViewportConsole->ConsoleActive();
	}
	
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
		if (IsUnrealConsoleActive()) return false;
		
		const bool bIsKeyboard = Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		// The bug reporter/console/log viewer must receive the key.
		if (bIsKeyboard && PinnedOwner->IsKeyboardDevelopmentToolKey(Event.GetKey())) return false; 
		if (PinnedOwner->IsHubGameplay() || PinnedOwner->IsSplashScreen()) return false;
		if (bIsKeyboard && PinnedOwner->ShouldBlockUnassignedKeyboardInput()) return true;
		if (PinnedOwner->ShouldBlockInputForModal(Event.GetInputDeviceId()))
		{
			if (bIsKeyboard)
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
		if (IsUnrealConsoleActive()) return false;
		const bool bIsKeyboard = IsValid(PinnedOwner) && Event.GetInputDeviceId() == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		if (IsValid(PinnedOwner) && (PinnedOwner->IsHubGameplay() || PinnedOwner->IsSplashScreen())) return false;
		if (bIsKeyboard && PinnedOwner->IsKeyboardDevelopmentToolKey(Event.GetKey())) return false;
		if (bIsKeyboard && PinnedOwner->ShouldBlockUnassignedKeyboardInput()) return true;
		if (bIsKeyboard)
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
		if (IsValid(PinnedOwner) && (PinnedOwner->IsHubGameplay() || PinnedOwner->IsSplashScreen())) return false;
		return IsValid(PinnedOwner) && PinnedOwner->ShouldBlockInputForModal(Event.GetInputDeviceId());
	}

private:
	TWeakObjectPtr<UPlayerJoinInputSubsystem> Owner;
};

void UPlayerJoinInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	GameModeInitializedHandle = FGameModeEvents::OnGameModeInitializedEvent().AddUObject(this, &UPlayerJoinInputSubsystem::HandleGameModeInitialized);

#if WITH_EDITOR
	if (GIsEditor) EndPIEHandle = FEditorDelegates::EndPIE.AddUObject(this, &UPlayerJoinInputSubsystem::HandleEndPIE);
#endif
}
void UPlayerJoinInputSubsystem::HandleGameModeInitialized(AGameModeBase* GameMode)
{
	const UGameInstance* GI = GetGameInstance();
	
	if (!IsValid(GI) || !IsValid(GameMode)) return;
	if (GameMode->GetWorld() != GI->GetWorld()) return;
	
	FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeInitializedHandle);
	GameModeInitializedHandle.Reset();
	
	bSessionStartedInMainMenu = GameMode->IsA<AMainMenuGameMode>();
	if (!bSessionStartedInMainMenu) return;
	
	ConnectionChangeHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(this, &UPlayerJoinInputSubsystem::HandleDeviceConnectionChange);
	ConsoleStateHandle = UConsole::OnConsoleActivationStateChanged.AddUObject(this, &UPlayerJoinInputSubsystem::SetOtherPlayersFrozen);
	
	if (!FSlateApplication::IsInitialized()) return;
	
	InputProcessor = MakeShared<FPlayerJoinInputProcessor>(this);
	FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor);
}

void UPlayerJoinInputSubsystem::Deinitialize()
{
	ResetControllerLightColors();

#if WITH_EDITOR
	if (EndPIEHandle.IsValid())
	{
		FEditorDelegates::EndPIE.Remove(EndPIEHandle);
		EndPIEHandle.Reset();
	}
#endif
	
	if (GameModeInitializedHandle.IsValid())
	{
		FGameModeEvents::OnGameModeInitializedEvent().Remove(GameModeInitializedHandle);
		GameModeInitializedHandle.Reset();
	}
	
	if (ConnectionChangeHandle.IsValid()) IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(ConnectionChangeHandle);
	ConnectionChangeHandle = FDelegateHandle();
	
	if (ConsoleStateHandle.IsValid()) UConsole::OnConsoleActivationStateChanged.Remove(ConsoleStateHandle);
	ConsoleStateHandle = FDelegateHandle();
	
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

void UPlayerJoinInputSubsystem::ResetControllerLightColors() const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	
	for (const ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (IsValid(LocalPlayer)) if (APlayerController* PC = LocalPlayer->GetPlayerController(GetWorld())) PC->ResetControllerLightColor();
	}
}

#if WITH_EDITOR
void UPlayerJoinInputSubsystem::HandleEndPIE(const bool bIsSimulating) const
{
	ResetControllerLightColors();
}
#endif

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
	UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!GI || !Party) return;
	
	for (ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (!IsValid(LocalPlayer)) continue;
		Party->RegisterPlayer(LocalPlayer);
	}
}

void UPlayerJoinInputSubsystem::HandleDeviceConnectionChange(const EInputDeviceConnectionState ConnectionState, const FPlatformUserId PlatformUserId, const FInputDeviceId InputDeviceId) const
{
	if (!bSessionStartedInMainMenu) return;
	if (!InputDeviceId.IsValid()) return;
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	if (ConnectionState == EInputDeviceConnectionState::Disconnected)
	{
		if (UPartySubsystem* Party = GI->GetSubsystem<UPartySubsystem>())
		{
			// Menu disconnects release the profile. During character select/gameplay the slot remains suspended and is intentionally not deleted.
			if (Party->GetPhase() == EPartyPhase::MainMenu)
			{
				if (UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>()) Profiles->HandleInputDeviceDisconnected(InputDeviceId);
			}
			else Party->RemoveInputDevice(InputDeviceId);
		}
	}
	// Connected devices are deliberately not restored. A reconnect submits a fresh join request and is assigned through ClaimDevice.
}

bool UPlayerJoinInputSubsystem::HasAssignedProfiles() const
{
	if (!bSessionStartedInMainMenu) return false;
	
	const UGameInstance* GI = GetGameInstance();
	const UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!GI || !Party) return false;
	
	for (const ULocalPlayer* LocalPlayer : GI->GetLocalPlayers())
	{
		if (IsValid(LocalPlayer) && Party->GetProfileId(LocalPlayer).IsValid()) return true;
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
	const UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	const FLocalPlayerSessionRecord* Record = Party ? Party->FindPlayerForDevice(DefaultInputDevice) : nullptr;
	return !Record || !Party->GetProfileId(Record->LocalPlayer.Get()).IsValid();
}

bool UPlayerJoinInputSubsystem::IsHubGameplay() const
{
	const UGameInstance* GI = GetGameInstance();
	const UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	const AGameModeBase* GameMode = GI && GI->GetWorld() ? GI->GetWorld()->GetAuthGameMode() : nullptr;
	return Party && Party->GetPhase() == EPartyPhase::Gameplay && IsValid(GameMode) && GameMode->IsA<AHUBGameMode>();
}

bool UPlayerJoinInputSubsystem::IsSplashScreen() const
{
	if (!bSessionStartedInMainMenu) return false;
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return false;
	const AGameModeBase* GameMode = GI->GetWorld() ? GI->GetWorld()->GetAuthGameMode() : nullptr;
	if (!GameMode) return false;
	if (const AMainMenuGameMode* MainMenuGameMode = Cast<AMainMenuGameMode>(GameMode)) return !MainMenuGameMode->bAllowOnboarding;
	return false;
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
	if (const UPartySubsystem* Party = GI->GetSubsystem<UPartySubsystem>())
	{
		if (const FLocalPlayerSessionRecord* Record = Party->FindPlayerForDevice(Event.GetInputDeviceId()))InputPlayer = Record->LocalPlayer.Get();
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
	const UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	const FLocalPlayerSessionRecord* Record = Party ? Party->FindPlayerForDevice(InputDeviceId) : nullptr;
	// An unregistered device must be allowed to submit a join request. Only an already claimed player can be blocked by another player's modal widget.
	if (!Record || !Party->GetProfileId(Record->LocalPlayer.Get()).IsValid()) return false;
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
	UPlayerProfileSubsystem* Profiles = GI->GetSubsystem<UPlayerProfileSubsystem>();
	if (!IsValid(Profiles)) return false;
	UPartySubsystem* Party = GI->GetSubsystem<UPartySubsystem>();
	if (Party)
	{
		if (ULocalPlayer* PartyPlayer = nullptr; Party->ClaimDevice(InputDeviceId, PartyPlayer))
		{
			Profiles->HandlePlayerJoined(PartyPlayer, InputDeviceId, false);
			return true;
		}
		return false;
	}
	if (InputDeviceId == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice())
	{
		if (ULocalPlayer* FirstPlayer = GI->GetLocalPlayerByIndex(0))
		{
			if (const FLocalPlayerSessionRecord* Record = Party ? Party->FindPlayer(FirstPlayer) : nullptr; (!Record || Record->InputDevices.IsEmpty()) && (!Party || !Party->GetProfileId(FirstPlayer).IsValid()))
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
			
			if (const FLocalPlayerSessionRecord* Record = Party ? Party->FindPlayer(FirstPlayer) : nullptr; Record && !Record->InputDevices.IsEmpty())
			{
				if (GI->GetNumLocalPlayers() >= MaxLocalPlayers) return true;
				const TArray<FInputDeviceId> DevicesToMove = Record->InputDevices;
				IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
				FPlatformUserId MovedPlayerUserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
				if (!MovedPlayerUserId.IsValid() || IsValid(GI->FindLocalPlayerFromPlatformUserId(MovedPlayerUserId))) MovedPlayerUserId = Mapper.AllocateNewUserId();
				if (!MovedPlayerUserId.IsValid()) return false;
				for (const FInputDeviceId DeviceId : DevicesToMove)
				{
					if (const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(DeviceId); CurrentUserId != MovedPlayerUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(DeviceId, MovedPlayerUserId, CurrentUserId)) return false;
				}
				FString Error;
				ULocalPlayer* MovedPlayer = GI->CreateLocalPlayer(MovedPlayerUserId, Error, true);
				if (!IsValid(MovedPlayer)) return false;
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
				return true;
			}
		}
	}
	if (Party)
	{
		if (const FLocalPlayerSessionRecord* Record = Party->FindPlayerForDevice(InputDeviceId))
		{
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
	const FPlatformUserId UnpairedUserId = Mapper.GetUserForUnpairedInputDevices();
	if (DeviceJoinPolicy == ELocalDeviceJoinPolicy::OnePlayerPerDevice)
	{
		const FPlatformUserId OldUserId = PlatformUserId;
		// GetFirstPlatformUserWithNoInputDevice() changes its answer after a disconnect/reconnect cycle.
		// Reuse this device's established slot first; otherwise identical devices rotate between local players on each run.
		const FPlatformUserId* KnownPlatformUser = DevicePlatformUsers.Find(InputDeviceId);
		if (!KnownPlatformUser) KnownPlatformUser = GDevicePlatformUsers.Find(InputDeviceId);
		if (const bool bKnownPlatformUserIsOccupied = KnownPlatformUser && KnownPlatformUser->IsValid() && IsValid(GI->FindLocalPlayerFromPlatformUserId(*KnownPlatformUser)); KnownPlatformUser && KnownPlatformUser->IsValid() && !bKnownPlatformUserIsOccupied) PlatformUserId = *KnownPlatformUser;
		else
		{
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
	Profiles->HandlePlayerJoined(NewPlayer, InputDeviceId, true);
	return true;
}

bool UPlayerJoinInputSubsystem::IsKeyboardDevelopmentToolKey(const FKey& Key)
{
	return Key == EKeys::F6 || Key == EKeys::F10 || Key == EKeys::Tilde;
}

void UPlayerJoinInputSubsystem::SetOtherPlayersFrozen(const bool bFrozen)
{
	if (bOtherPlayersFrozen == bFrozen) return;
	bOtherPlayersFrozen = bFrozen;
	
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	const ULocalPlayer* KeyboardPlayer = GI->GetLocalPlayerByIndex(0);
	for (const ULocalPlayer* Player : GI->GetLocalPlayers())
	{
		if (!IsValid(Player) || Player == KeyboardPlayer) continue;
		if (APlayerController* PC = Player->GetPlayerController(GetWorld()))
		{
			PC->SetIgnoreMoveInput(bFrozen);
			PC->SetIgnoreLookInput(bFrozen);
		}
	}
}
