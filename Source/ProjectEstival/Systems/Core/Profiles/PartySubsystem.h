#pragma once

#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "InputCoreTypes.h"
#include "CoreMinimal.h"
#include "UI/InputPromptData.h"

#include "PartySubsystem.generated.h"

enum class EInputPromptDevice : uint8;
class APlayerController;
class ULocalPlayer;
class APlayerBase;
class FSlateUser;
class UWidget;

UENUM(BlueprintType)
enum class EPartySlotState : uint8
{
	Unclaimed,
	Claimed,
	Suspended
};

UENUM(BlueprintType)
enum class EPartyPhase : uint8
{
	MainMenu,
	CharacterSelect,
	Gameplay
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPromptDeviceChanged, ULocalPlayer*, EInputPromptDevice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPartySlotChanged, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPartyLandingPageEvent);

struct FLocalPlayerSessionRecord
{
	TWeakObjectPtr<ULocalPlayer> LocalPlayer;
	TWeakObjectPtr<APlayerController> PlayerController;
	FPlatformUserId PlatformUserId;
	TArray<FInputDeviceId> InputDevices;
	FGuid ProfileId;
	int32 PlayerColorSlot = INDEX_NONE;
	TWeakPtr<FSlateUser> SlateUser;
	TWeakObjectPtr<UWidget> FocusedWidget;
};

USTRUCT(BlueprintType)
struct PROJECTESTIVAL_API FPartySlot
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly) int32 SlotIndex = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly) EPartySlotState State = EPartySlotState::Unclaimed;
	UPROPERTY(BlueprintReadOnly) FGuid ProfileId;
	UPROPERTY(BlueprintReadOnly) TSubclassOf<APlayerBase> SelectedCharacter;
	UPROPERTY(BlueprintReadOnly) FLinearColor Color = FLinearColor::White;
	
	TWeakObjectPtr<ULocalPlayer> LocalPlayer;
	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<APlayerBase> ActivePawn;
	TWeakPtr<FSlateUser> SlateUser;
	FInputDeviceId InputDeviceId;
	FPlatformUserId PlatformUserId;
	TWeakObjectPtr<UWidget> FocusedWidget;
	bool bHasInputDevice = false;
	
	EInputPromptDevice DeviceType = EInputPromptDevice::Xbox;
};

// Single authority for the four logical couch-co-op players
UCLASS(Config = Game)
class PROJECTESTIVAL_API UPartySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UPartySubsystem();
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UPROPERTY(BlueprintAssignable, Category = "Party|Landing Page")
	FPartyLandingPageEvent OnLandingPageShown;
	UPROPERTY(BlueprintAssignable, Category = "Party|Landing Page")
	FPartyLandingPageEvent OnLandingPageHidden;
	UPROPERTY(BlueprintAssignable, Category = "Party")
	FPartySlotChanged OnPartySlotChanged;
	
	UFUNCTION(BlueprintPure, Category = "Party")
	bool IsLandingPageVisible() const { return bLandingPageVisible; }
	UFUNCTION(BlueprintPure, Category = "Party")
	EPartyPhase GetPhase() const { return Phase; }
	UFUNCTION(BlueprintPure, Category = "Party")
	int32 GetSlotCount() const { return Slots.Num(); }
	
	const FPartySlot* FindSlot(int32 SlotIndex) const;
	FPartySlot* FindSlot(int32 SlotIndex);
	const FPartySlot* FindSlot(const ULocalPlayer* LocalPlayer) const;
	FPartySlot* FindSlot(const ULocalPlayer* LocalPlayer);
	const FPartySlot* FindSlotForDevice(FInputDeviceId DeviceId) const;
	const TArray<FPartySlot>& GetSlots() const { return Slots; }
	TArray<FPartySlot*> GetClaimedSlots();
	bool ClaimDevice(FInputDeviceId DeviceId, ULocalPlayer*& OutLocalPlayer);
	
	// Releases a menu player and compacts logical slots while preserving slot 0's local player.
	void ReleaseMenuPlayer(ULocalPlayer* LocalPlayer);
	void SetPhase(EPartyPhase NewPhase);
	void SetSelectedCharacter(int32 SlotIndex, TSubclassOf<APlayerBase> Character);
	void SetActivePawn(int32 SlotIndex, APlayerBase* Pawn);
	
	// Transitional accessors for existing C++ UI/profile code.
	void RegisterPlayer(ULocalPlayer* LocalPlayer);
	void UnregisterPlayer(ULocalPlayer* LocalPlayer);
	void AssociateInputDevice(ULocalPlayer* LocalPlayer, FInputDeviceId InputDeviceId);
	ULocalPlayer* RemoveInputDevice(FInputDeviceId InputDeviceId);
	void SetProfile(ULocalPlayer* LocalPlayer, const FGuid& ProfileId);
	void SetFocusedWidget(ULocalPlayer* LocalPlayer, UWidget* Widget);
	void FocusWidget(ULocalPlayer* LocalPlayer, UWidget* Widget);
	const FLocalPlayerSessionRecord* FindPlayer(const ULocalPlayer* LocalPlayer) const;
	const FLocalPlayerSessionRecord* FindPlayerForDevice(FInputDeviceId InputDeviceId) const;
	FGuid GetProfileId(const ULocalPlayer* LocalPlayer) const;
	UFUNCTION(BlueprintPure, Category = "Local Players")
	int32 GetPlayerColorSlot(const ULocalPlayer* LocalPlayer) const;
	UFUNCTION(BlueprintPure, Category = "Local Players")
	FLinearColor GetPlayerColor(const ULocalPlayer* LocalPlayer) const;
	FLinearColor GetPlayerColorForSlot(int32 Slot) const;
	int32 GetNextAvailableColorSlot(const TSet<int32>& ExcludedSlots) const;
	UFUNCTION(BlueprintCallable, Category = "Local Players")
	void SetPlayerSlotColor(int32 Slot, FLinearColor Color);
	bool IsProfileAssigned(const FGuid& ProfileId, const ULocalPlayer* ExceptPlayer = nullptr) const;
	// Returns the character selected by the logical party slot controlling PC.
	UFUNCTION(BlueprintPure, Category = "Party|Character Select")
	TSubclassOf<APlayerBase> GetSelectedCharacterForPlayer(APlayerController* PC) const;
	TMap<TObjectPtr<ULocalPlayer>, TSubclassOf<APlayerBase>> SelectedCharacters;
	
	// Input Prompts
	EInputPromptDevice GetPromptDevice(const ULocalPlayer* Player) const;
	void SetPromptDevice(ULocalPlayer* Player, EInputPromptDevice Device);
	FOnPromptDeviceChanged OnPromptDeviceChanged;
	UFUNCTION(BlueprintCallable, Category = "Input Prompts")
	bool GetInputPromptSetForPlayer(const ULocalPlayer* LocalPlayer, FInputPromptSet& OutPromptSet) const;
	
private:
	static constexpr int32 MaxPartySlots = 4;
	UPROPERTY(Config)
	TArray<int32> PlayerColorSlotOrder;
	UPROPERTY(Config)
	TMap<int32, FLinearColor> PlayerSlotColors;
	UPROPERTY(Transient)
	TArray<FPartySlot> Slots;
	TMap<TWeakObjectPtr<ULocalPlayer>, FLocalPlayerSessionRecord> Players;
	TMap<FInputDeviceId, TWeakObjectPtr<ULocalPlayer>> DeviceOwners;
	EPartyPhase Phase = EPartyPhase::MainMenu;
	bool bLandingPageVisible = true;
	
	int32 FindAvailableColorSlot() const;
	int32 FindSlotIndex(const ULocalPlayer* LocalPlayer) const;
	void RefreshSlotColor(int32 SlotIndex);
	void ApplyPlayerLightColor(const ULocalPlayer* LocalPlayer) const;
};
