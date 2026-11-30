#include "Systems/Core/Input/ControllerBase.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Mike/Combat/Loadouts/LoadoutComponent.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"
#include "Systems/Mike/Upgrades/UpgradeSubsystem.h"

void AControllerBase::SetupInputComponent() {
	
	Super::SetupInputComponent();
	
	//just in case mr.Dok... Just    in    case
	if (!IsLocalPlayerController()) return;
	
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) {
		for (UInputMappingContext* Context : DefaultMappingContexts) {
			if (Context) {
				Subsystem->AddMappingContext(Context, 0);
			}
		}
	}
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

	const AEstivalBaseCharacter* Hero = Cast<AEstivalBaseCharacter>(InPawn);
	if (ULoadoutComponent* LoadoutComponent = Hero ? Hero->GetLoadout() : nullptr)
		LoadoutComponent->OnLoadoutChanged.AddUniqueDynamic(this, &AControllerBase::HandleLoadoutChanged);

	PushUpgradeLevels();
}

void AControllerBase::OnUnPossess()
{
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
	
	const ULoadout* Loadout = LoadoutComponent->GetLoadout();
	if (!Loadout) Loadout = LoadoutComponent->DefaultLoadout.Get();

	const FUpgradeLevels Levels = Upgrades->GetHeroUpgrades(GetLocalPlayer(), Loadout);
	LoadoutComponent->SetUpgradeLevels(Levels.Abilities);
	UUpgradeSubsystem::ApplyStatUpgrades(Levels.Stats, Hero->GetStatistics(), this);
}