#include "Systems/Core/Profiles/PartySubsystem.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "Systems/Core/EstivalGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Components/Widget.h"

UPartySubsystem::UPartySubsystem()
{
	PlayerColorSlotOrder = { 0, 1, 2, 3 };
	PlayerSlotColors.Add(0, FLinearColor(0.05f, 0.25f, 1.0f));
	PlayerSlotColors.Add(1, FLinearColor(1.0f, 0.05f, 0.05f));
	PlayerSlotColors.Add(2, FLinearColor(0.05f, 0.8f, 0.12f));
	PlayerSlotColors.Add(3, FLinearColor(1.0f, 0.78f, 0.02f));
}
void UPartySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	Slots.SetNum(MaxPartySlots);
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		Slots[Index].SlotIndex = Index;
		RefreshSlotColor(Index);
	}
}
void UPartySubsystem::Deinitialize()
{
	Players.Reset();
	DeviceOwners.Reset();
	SelectedCharacters.Reset();
	Slots.Reset();
	
	Super::Deinitialize();
}

int32 UPartySubsystem::FindSlotIndex(const ULocalPlayer* LocalPlayer) const
{
	if (!IsValid(LocalPlayer)) return INDEX_NONE;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Slots[Index].LocalPlayer.Get() == LocalPlayer) return Index;
	}
	return INDEX_NONE;
}
const FPartySlot* UPartySubsystem::FindSlot(const int32 SlotIndex) const
{
	return Slots.IsValidIndex(SlotIndex) ? &Slots[SlotIndex] : nullptr;
}
FPartySlot* UPartySubsystem::FindSlot(const int32 SlotIndex)
{
	return Slots.IsValidIndex(SlotIndex) ? &Slots[SlotIndex] : nullptr;
}
const FPartySlot* UPartySubsystem::FindSlot(const ULocalPlayer* LocalPlayer) const
{
	return FindSlot(FindSlotIndex(LocalPlayer));
}
FPartySlot* UPartySubsystem::FindSlot(const ULocalPlayer* LocalPlayer)
{
	return FindSlot(FindSlotIndex(LocalPlayer));
}
const FPartySlot* UPartySubsystem::FindSlotForDevice(const FInputDeviceId DeviceId) const
{
	if (!DeviceId.IsValid()) return nullptr;
	for (const FPartySlot& Slot : Slots)
	{
		if (Slot.bHasInputDevice && Slot.InputDeviceId == DeviceId) return &Slot;
	}
	return nullptr;
}
TArray<FPartySlot*> UPartySubsystem::GetClaimedSlots()
{
	TArray<FPartySlot*> Result;
	for (FPartySlot& Slot : Slots)
	{
		if (Slot.State == EPartySlotState::Claimed || Slot.State == EPartySlotState::Suspended) Result.Add(&Slot);
	}
	return Result;
}

void UPartySubsystem::RefreshSlotColor(const int32 SlotIndex)
{
	FPartySlot* Slot = FindSlot(SlotIndex);
	if (!Slot) return;
	Slot->Color = GetPlayerColorForSlot(SlotIndex);
	ApplyPlayerLightColor(Slot->LocalPlayer.Get());
}

bool UPartySubsystem::ClaimDevice(const FInputDeviceId DeviceId, ULocalPlayer*& OutLocalPlayer)
{
	OutLocalPlayer = nullptr;
	if (!DeviceId.IsValid() || Phase != EPartyPhase::MainMenu) return false;
	if (const FPartySlot* Existing = FindSlotForDevice(DeviceId))
	{
		OutLocalPlayer = Existing->LocalPlayer.Get();
		return IsValid(OutLocalPlayer);
	}
	
	int32 SlotIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (!Slots[Index].LocalPlayer.IsValid())
		{
			SlotIndex = Index;
			break;
		}
	}
	if (SlotIndex == INDEX_NONE) return false;
	
	UGameInstance* GI = GetGameInstance();
	if (!GI) return false;
	ULocalPlayer* LocalPlayer = nullptr;
	// Slate sends keyboard & mouse as Slate user 0, which is player 0.
	if (DeviceId == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice()) LocalPlayer = GI->GetLocalPlayerByIndex(0);
	if (const FPartySlot* TargetSlot = FindSlot(SlotIndex); TargetSlot && TargetSlot->LocalPlayer.IsValid() && !TargetSlot->bHasInputDevice) LocalPlayer = TargetSlot->LocalPlayer.Get();
	if (!IsValid(LocalPlayer))
	{
		FString Error;
		IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
		FPlatformUserId UserId = Mapper.GetUserForInputDevice(DeviceId);
		if (const FPlatformUserId UnpairedUserId = Mapper.GetUserForUnpairedInputDevices(); !UserId.IsValid() || UserId == UnpairedUserId || IsValid(GI->FindLocalPlayerFromPlatformUserId(UserId)))
		{
			UserId = Mapper.GetFirstPlatformUserWithNoInputDevice();
			if (!UserId.IsValid() || IsValid(GI->FindLocalPlayerFromPlatformUserId(UserId))) UserId = Mapper.AllocateNewUserId();
		}
		LocalPlayer = GI->CreateLocalPlayer(UserId, Error, true);
		if (!IsValid(LocalPlayer)) return false;
	}
	if (!IsValid(LocalPlayer)) return false;
	
	// Unreal routes gamepad events by platform user, so make the engine mapping agree with the slot owner.
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const FPlatformUserId TargetUserId = LocalPlayer->GetPlatformUserId();
	if (const FPlatformUserId CurrentUserId = Mapper.GetUserForInputDevice(DeviceId); TargetUserId.IsValid() && CurrentUserId != TargetUserId && !Mapper.Internal_ChangeInputDeviceUserMapping(DeviceId, TargetUserId, CurrentUserId)) return false;
	
	// Local-player mapping contexts may have been built before this device was remapped to its final platform user. Rebuild them now so Enhanced Input's dispatch path agrees with the platform mapper and PartySubsystem.
	for (const ULocalPlayer* ExistingPlayer : GI->GetLocalPlayers())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(ExistingPlayer)) InputSubsystem->RequestRebuildControlMappings();
	}
	
	FPartySlot& Slot = Slots[SlotIndex];
	Slot.LocalPlayer = LocalPlayer;
	Slot.PlayerController = LocalPlayer->GetPlayerController(GetWorld());
	Slot.SlateUser = LocalPlayer->GetSlateUser();
	Slot.PlatformUserId = LocalPlayer->GetPlatformUserId();
	Slot.State = EPartySlotState::Unclaimed;
	RegisterPlayer(LocalPlayer);
	AssociateInputDevice(LocalPlayer, DeviceId);
	OutLocalPlayer = LocalPlayer;
	OnPartySlotChanged.Broadcast(SlotIndex);
	return true;
}
void UPartySubsystem::ReleaseMenuPlayer(ULocalPlayer* LocalPlayer)
{
	const int32 RemovedIndex = FindSlotIndex(LocalPlayer);
	LocalPlayer->GetPlayerController(GetWorld())->ResetControllerLightColor();
	UnregisterPlayer(LocalPlayer);
	if (RemovedIndex == INDEX_NONE) return;
	
	for (int32 Index = RemovedIndex; Index < Slots.Num() - 1; ++Index)
	{
		Slots[Index] = Slots[Index + 1];
		Slots[Index].SlotIndex = Index;
		RefreshSlotColor(Index);
		if (Slots[Index].LocalPlayer.IsValid())
		{
			if (FLocalPlayerSessionRecord* Record = Players.Find(Slots[Index].LocalPlayer)) Record->PlayerColorSlot = Index;
		}
	}
	
	FPartySlot& Last = Slots.Last();
	Last = FPartySlot();
	Last.SlotIndex = Slots.Num() - 1;
	Last.State = EPartySlotState::Unclaimed;
	RefreshSlotColor(Last.SlotIndex);
	
	if (LocalPlayer) SelectedCharacters.Remove(LocalPlayer);
	OnPartySlotChanged.Broadcast(RemovedIndex);
}

void UPartySubsystem::SetPhase(const EPartyPhase NewPhase)
{
	// Suspended slots are intentionally retained in CharacterSelect and Gameplay.
	Phase = NewPhase;
}

void UPartySubsystem::SetSelectedCharacter(const int32 SlotIndex, const TSubclassOf<APlayerBase> Character)
{
	if (FPartySlot* Slot = FindSlot(SlotIndex))
	{
		Slot->SelectedCharacter = Character;
		if (Slot->LocalPlayer.IsValid()) SelectedCharacters.Add(Slot->LocalPlayer.Get(), Character);
		OnPartySlotChanged.Broadcast(SlotIndex);
	}
}

void UPartySubsystem::SetActivePawn(const int32 SlotIndex, APlayerBase* Pawn)
{
	if (FPartySlot* Slot = FindSlot(SlotIndex)) Slot->ActivePawn = Pawn;
}

void UPartySubsystem::RegisterPlayer(ULocalPlayer* LocalPlayer)
{
	if (!IsValid(LocalPlayer)) return;
	FLocalPlayerSessionRecord& Record = Players.FindOrAdd(LocalPlayer);
	Record.LocalPlayer = LocalPlayer;
	Record.PlatformUserId = LocalPlayer->GetPlatformUserId();
	Record.SlateUser = LocalPlayer->GetSlateUser();
	Record.PlayerController = LocalPlayer->GetPlayerController(GetWorld());

	const int32 SlotIndex = FindSlotIndex(LocalPlayer);
	if (FPartySlot* Slot = FindSlot(SlotIndex))
	{
		Slot->LocalPlayer = LocalPlayer;
		Slot->PlayerController = Record.PlayerController;
		Slot->SlateUser = Record.SlateUser;
		Slot->PlatformUserId = Record.PlatformUserId;
		Record.PlayerColorSlot = SlotIndex;
		RefreshSlotColor(SlotIndex);
	}
}

void UPartySubsystem::UnregisterPlayer(ULocalPlayer* LocalPlayer)
{
	if (!IsValid(LocalPlayer)) return;
	const int32 SlotIndex = FindSlotIndex(LocalPlayer);
	for (auto It = DeviceOwners.CreateIterator(); It; ++It)
	{
		if (It.Value().Get() == LocalPlayer) It.RemoveCurrent();
	}
	Players.Remove(LocalPlayer);
	if (FPartySlot* Slot = FindSlot(SlotIndex))
	{
		*Slot = FPartySlot();
		Slot->SlotIndex = SlotIndex;
		RefreshSlotColor(SlotIndex);
	}
}

void UPartySubsystem::AssociateInputDevice(ULocalPlayer* LocalPlayer, const FInputDeviceId InputDeviceId)
{
	if (!IsValid(LocalPlayer) || !InputDeviceId.IsValid()) return;
	RegisterPlayer(LocalPlayer);
	if (const TWeakObjectPtr<ULocalPlayer>* PreviousOwner = DeviceOwners.Find(InputDeviceId); PreviousOwner && PreviousOwner->IsValid() && PreviousOwner->Get() != LocalPlayer) RemoveInputDevice(InputDeviceId);
	FLocalPlayerSessionRecord& Record = Players.FindChecked(LocalPlayer);
	// A slot owns exactly one device. The old device is deliberately forgotten.
	for (const FInputDeviceId OldDevice : Record.InputDevices)
	{
		DeviceOwners.Remove(OldDevice);
	}
	Record.InputDevices.Reset();
	Record.InputDevices.Add(InputDeviceId);
	DeviceOwners.Add(InputDeviceId, LocalPlayer);
	if (FPartySlot* Slot = FindSlot(LocalPlayer))
	{
		Slot->InputDeviceId = InputDeviceId;
		Slot->bHasInputDevice = true;
		Slot->State = Slot->ProfileId.IsValid() ? EPartySlotState::Claimed : EPartySlotState::Unclaimed;
	}
}

ULocalPlayer* UPartySubsystem::RemoveInputDevice(const FInputDeviceId InputDeviceId)
{
	TWeakObjectPtr<ULocalPlayer> Owner;
	if (!DeviceOwners.RemoveAndCopyValue(InputDeviceId, Owner) || !Owner.IsValid()) return nullptr;
	if (FLocalPlayerSessionRecord* Record = Players.Find(Owner)) Record->InputDevices.Remove(InputDeviceId);
	if (FPartySlot* Slot = FindSlot(Owner.Get()))
	{
		Slot->bHasInputDevice = false;
		Slot->InputDeviceId = FInputDeviceId();
	}
	return Owner.Get();
}

void UPartySubsystem::SetProfile(ULocalPlayer* LocalPlayer, const FGuid& ProfileId)
{
	if (!IsValid(LocalPlayer)) return;
	RegisterPlayer(LocalPlayer);
	Players.FindChecked(LocalPlayer).ProfileId = ProfileId;
	if (FPartySlot* Slot = FindSlot(LocalPlayer))
	{
		Slot->ProfileId = ProfileId;
		Slot->State = ProfileId.IsValid() ? EPartySlotState::Claimed : EPartySlotState::Unclaimed;
		if (ProfileId.IsValid() && bLandingPageVisible)
		{
			bLandingPageVisible = false;
			OnLandingPageHidden.Broadcast();
		}
		bool bAnyProfile = false;
		for (const FPartySlot& Other : Slots)
		{
			bAnyProfile |= Other.ProfileId.IsValid();
		}
		if (!bAnyProfile && !bLandingPageVisible)
		{
			bLandingPageVisible = true;
			OnLandingPageShown.Broadcast();
		}
		OnPartySlotChanged.Broadcast(Slot->SlotIndex);
	}
}

void UPartySubsystem::SetFocusedWidget(ULocalPlayer* LocalPlayer, UWidget* Widget)
{
	if (!IsValid(LocalPlayer)) return;
	RegisterPlayer(LocalPlayer);
	Players.FindChecked(LocalPlayer).FocusedWidget = Widget;
	if (FPartySlot* Slot = FindSlot(LocalPlayer)) Slot->FocusedWidget = Widget;
}

void UPartySubsystem::FocusWidget(ULocalPlayer* LocalPlayer, UWidget* Widget)
{
	if (!IsValid(LocalPlayer) || !IsValid(Widget)) return;
	RegisterPlayer(LocalPlayer);
	if (APlayerController* PC = LocalPlayer->GetPlayerController(GetWorld()))
	{
		Widget->SetUserFocus(PC);
		SetFocusedWidget(LocalPlayer, Widget);
	}
}

const FLocalPlayerSessionRecord* UPartySubsystem::FindPlayer(const ULocalPlayer* LocalPlayer) const
{
	return IsValid(LocalPlayer) ? Players.Find(const_cast<ULocalPlayer*>(LocalPlayer)) : nullptr;
}
const FLocalPlayerSessionRecord* UPartySubsystem::FindPlayerForDevice(const FInputDeviceId InputDeviceId) const
{
	const TWeakObjectPtr<ULocalPlayer>* Owner = DeviceOwners.Find(InputDeviceId);
	return Owner && Owner->IsValid() ? FindPlayer(Owner->Get()) : nullptr;
}
FGuid UPartySubsystem::GetProfileId(const ULocalPlayer* LocalPlayer) const
{
	const FLocalPlayerSessionRecord* Record = FindPlayer(LocalPlayer);
	return Record ? Record->ProfileId : FGuid();
}
int32 UPartySubsystem::GetPlayerColorSlot(const ULocalPlayer* LocalPlayer) const
{
	const int32 SlotIndex = FindSlotIndex(LocalPlayer);
	const FPartySlot* Slot = FindSlot(SlotIndex);
	return Slot && Slot->State != EPartySlotState::Unclaimed ? SlotIndex : INDEX_NONE;
}
FLinearColor UPartySubsystem::GetPlayerColor(const ULocalPlayer* LocalPlayer) const
{
	return GetPlayerColorForSlot(GetPlayerColorSlot(LocalPlayer));
}
FLinearColor UPartySubsystem::GetPlayerColorForSlot(const int32 Slot) const
{
	const FLinearColor* Color = PlayerSlotColors.Find(Slot);
	return Color ? *Color : FLinearColor::White;
}
int32 UPartySubsystem::FindAvailableColorSlot() const
{
	for (int32 Index = 0; Index < MaxPartySlots; ++Index)
	{
		if (FindSlot(Index)->State == EPartySlotState::Unclaimed) return Index;
	}
	return INDEX_NONE;
}
int32 UPartySubsystem::GetNextAvailableColorSlot(const TSet<int32>& ExcludedSlots) const
{
	for (int32 Index = 0; Index < MaxPartySlots; ++Index)
	{
		if (!ExcludedSlots.Contains(Index) && FindSlot(Index)->State == EPartySlotState::Unclaimed) return Index;
	}
	return INDEX_NONE;
}
void UPartySubsystem::SetPlayerSlotColor(const int32 Slot, const FLinearColor Color)
{
	if (Slot != INDEX_NONE)
	{
		PlayerSlotColors.Add(Slot, Color);
		RefreshSlotColor(Slot);
		SaveConfig();
	}
}
bool UPartySubsystem::IsProfileAssigned(const FGuid& ProfileId, const ULocalPlayer* ExceptPlayer) const
{
	if (!ProfileId.IsValid()) return false;
	for (const FPartySlot& Slot : Slots)
	{
		if (Slot.ProfileId == ProfileId && Slot.LocalPlayer.Get() != ExceptPlayer) return true;
	}
	return false;
}
TSubclassOf<APlayerBase> UPartySubsystem::GetSelectedCharacterForPlayer(APlayerController* PC) const
{
	const FPartySlot* Slot = PC ? FindSlot(PC->GetLocalPlayer()) : nullptr;
	return Slot ? Slot->SelectedCharacter : nullptr;
}

EInputPromptDevice UPartySubsystem::GetPromptDevice(const ULocalPlayer* Player) const
{
	const FPartySlot* Slot = FindSlot(Player);
	return Slot ? Slot->DeviceType : EInputPromptDevice::Xbox;
}
void UPartySubsystem::SetPromptDevice(ULocalPlayer* Player, const EInputPromptDevice Device)
{
	if (!IsValid(Player)) return;
	FPartySlot* Slot = FindSlot(Player);
	if (!Slot) return;
	
	Slot->DeviceType = Device;
	OnPromptDeviceChanged.Broadcast(Player, Device);
}

bool UPartySubsystem::GetInputPromptSetForPlayer(const ULocalPlayer* LocalPlayer, FInputPromptSet& OutPromptSet) const
{
	const UEstivalGameInstance* GI = Cast<UEstivalGameInstance>(UGameplayStatics::GetGameInstance(this));
	if (!IsValid(LocalPlayer) || !GI) return false;
	const FPartySlot* Slot = FindSlot(LocalPlayer);
	if (!Slot) return false;
	const FInputPromptSet* PromptSet = GI->InputPromptData->PromptSets.Find(Slot->DeviceType);
	if (!PromptSet) return false;
	OutPromptSet = *PromptSet;
	return true;
}

void UPartySubsystem::ApplyPlayerLightColor(const ULocalPlayer* LocalPlayer) const
{
	if (const FLocalPlayerSessionRecord* Record = FindPlayer(LocalPlayer))
	{
		if (APlayerController* PC = Record->PlayerController.Get()) PC->SetControllerLightColor(GetPlayerColor(LocalPlayer).ToFColor(true));
	}
}
