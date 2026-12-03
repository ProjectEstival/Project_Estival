#include "Systems/Core/Input/ControllerBase.h"
#include "EnhancedInputSubsystems.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Mike/Combat/Loadouts/LoadoutComponent.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"
#include "Systems/Mike/Upgrades/UpgradeSubsystem.h"
#include "ProjectEstival.h"

void AControllerBase::SetupInputComponent() {
	
	Super::SetupInputComponent();
	
	//just in case mr.Dok... Just    in    case
	if (!IsLocalPlayerController()) return;
	
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) {
		for (UInputMappingContext* Context : DefaultMappingContexts) {
			if (Context) {
				UE_LOG(LogProjectEstival, Log,
					TEXT("[InputIdentity] AddMappingContext controller=%s localPlayer=%s localPlayerIndex=%d platformUserHash=%u context=%s priority=0"),
					*GetNameSafe(this),
					*GetNameSafe(GetLocalPlayer()),
					GetLocalPlayer() ? GetLocalPlayer()->GetLocalPlayerIndex() : INDEX_NONE,
					GetLocalPlayer() ? GetTypeHash(GetLocalPlayer()->GetPlatformUserId()) : 0u,
					*GetNameSafe(Context));
				Subsystem->AddMappingContext(Context, 0);
			}
		}
	}
}

bool AControllerBase::InputKey(const FInputKeyEventArgs& Params)
{
	// This is deliberately a diagnostic-only trace. It records the controller that
	// receives the event before Enhanced Input turns it into an action callback.
	// Comparing this with CharacterBase::DoMove tells us whether the event is being
	// routed to the wrong controller, or whether it is being dispatched to the wrong
	// pawn after it has already reached the correct controller.
	if (Params.Key.IsGamepadKey())
	{
		const FName KeyName = Params.Key.GetFName();

		// Ignore analog axes in diagnostic logging.
		if (KeyName == FName(TEXT("Gamepad_LeftTriggerAxis")) || KeyName == FName(TEXT("Gamepad_RightTriggerAxis")) || KeyName == FName(TEXT("Gamepad_LeftX")) || KeyName == FName(TEXT("Gamepad_LeftY")) || KeyName == FName(TEXT("Gamepad_RightX")) || KeyName == FName(TEXT("Gamepad_RightY")))
		{
			// Still pass the input to Unreal; only suppress our log.
			return Super::InputKey(Params);
		}
		
		const FString ControllerName = GetNameSafe(this);
		const FString LocalPlayerName = GetNameSafe(GetLocalPlayer());
		const int32 LocalPlayerIndex = GetLocalPlayer() ? GetLocalPlayer()->GetLocalPlayerIndex() : INDEX_NONE;
		const uint32 DeviceHash = GetTypeHash(Params.InputDevice);
		const FString KeyString = KeyName.ToString();
		const int32 EventType = static_cast<int32>(Params.Event);
		const FString PawnName = GetNameSafe(GetPawn());
		const FString PawnControllerName = GetNameSafe(GetPawn() ? GetPawn()->GetController() : nullptr);
		
		const FString CurrentLog = FString::Printf(
			TEXT("controller=%s localPlayer=%s localPlayerIndex=%d deviceHash=%u key=%s event=%d pawn=%s pawnController=%s"),
			*ControllerName,
			*LocalPlayerName,
			LocalPlayerIndex,
			DeviceHash,
			*KeyString,
			EventType,
			*PawnName,
			*PawnControllerName);
		
		static TMap<TWeakObjectPtr<AControllerBase>, FString> LastLogs;
		
		const TWeakObjectPtr<AControllerBase> ThisController(this);
		
		if (const FString* PreviousLog = LastLogs.Find(ThisController); !PreviousLog || *PreviousLog != CurrentLog)
		{
			UE_LOG(LogProjectEstival, Log, TEXT("[InputIdentity] ControllerInputKey %s"), *CurrentLog);
			LastLogs.Add(ThisController, CurrentLog);
		}
	}
	
	return Super::InputKey(Params);
}

void AControllerBase::BeginPlay() 
{
	Super::BeginPlay();
	
	if (UUpgradeSubsystem* Upgrades = UGameInstance::GetSubsystem<UUpgradeSubsystem>(GetGameInstance())) 
		Upgrades->OnUpgradeLevelChanged.AddDynamic(this, &AControllerBase::HandleUpgradeLevelChanged);
}

void AControllerBase::EndPlay(const EEndPlayReason::Type EndPlayReason) 
{
	if (UUpgradeSubsystem* Upgrades = UGameInstance::GetSubsystem<UUpgradeSubsystem>(GetGameInstance())) 
		Upgrades->OnUpgradeLevelChanged.RemoveDynamic(this, &AControllerBase::HandleUpgradeLevelChanged);
	
	Super::EndPlay(EndPlayReason);
}

void AControllerBase::OnPossess(APawn* InPawn) 
{
	Super::OnPossess(InPawn);
	UE_LOG(LogProjectEstival, Log,
		TEXT("[InputIdentity] ControllerPossess controller=%s localPlayer=%s pawn=%s"),
		*GetNameSafe(this),
		*GetNameSafe(GetLocalPlayer()),
		*GetNameSafe(InPawn));

	const AEstivalBaseCharacter* Hero = Cast<AEstivalBaseCharacter>(InPawn);
	if (ULoadoutComponent* LoadoutComponent = Hero ? Hero->GetLoadout() : nullptr)
		LoadoutComponent->OnLoadoutChanged.AddUniqueDynamic(this, &AControllerBase::HandleLoadoutChanged);

	PushUpgradeLevels();
}

void AControllerBase::OnUnPossess()
{
	UE_LOG(LogProjectEstival, Log,
		TEXT("[InputIdentity] ControllerUnPossess controller=%s localPlayer=%s pawn=%s"),
		*GetNameSafe(this),
		*GetNameSafe(GetLocalPlayer()),
		*GetNameSafe(GetPawn()));
	const AEstivalBaseCharacter* Hero = Cast<AEstivalBaseCharacter>(GetPawn());
	if (ULoadoutComponent* LoadoutComponent = Hero? Hero->GetLoadout() : nullptr)
	{
		LoadoutComponent->OnLoadoutChanged.RemoveDynamic(this, &AControllerBase::HandleLoadoutChanged);
		LoadoutComponent->SetUpgradeLevels(TMap<FName, int32>()); // hapoosh
	}

	if (UStatisticsComponent* Stats = Hero ? Hero->GetStatistics() : nullptr)
		Stats->RemoveAllFromSource(this);

	Super::OnUnPossess();
}

void AControllerBase::HandleUpgradeLevelChanged(ULocalPlayer* ChangedPlayer, FName UpgradeId, int32 NewLevel) 
{
	if (ChangedPlayer && ChangedPlayer == GetLocalPlayer()) PushUpgradeLevels();
}

void AControllerBase::PushUpgradeLevels() const 
{
	const AEstivalBaseCharacter* Hero = Cast<AEstivalBaseCharacter>(GetPawn());
	ULoadoutComponent* LoadoutComponent = Hero ? Hero->GetLoadout() : nullptr;
	const UUpgradeSubsystem* Upgrades = UGameInstance::GetSubsystem<UUpgradeSubsystem>(GetGameInstance());
	if (!LoadoutComponent || !Upgrades) return;
	
	const FUpgradeLevels Levels = Upgrades->GetHeroUpgrades(GetLocalPlayer(), LoadoutComponent->GetLoadoutOrDefault());
	LoadoutComponent->SetUpgradeLevels(Levels.Abilities);
	UUpgradeSubsystem::ApplyStatUpgrades(Levels.Stats, Hero->GetStatistics(), this);
}
