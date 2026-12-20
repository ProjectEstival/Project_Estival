#include "DungeonGameMode.h"

#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"
#include "Systems/Mike/Combat/TeamAttitudeSolver.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"
#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "Systems/Core/EstivalGameInstance.h"
#include "Systems/Core/Audio/AudioManager.h"
#include "Systems/Dimitris/CurrencySubsystem.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"
#include "TimerManager.h"
#include "LevelManager.h"
#include "EngineUtils.h"
#include "Systems/Dimitris/LevelLoadingSubsystem.h"

class UAudioManager;

ADungeonGameMode::ADungeonGameMode()
{
	Floors.SetNum(10);
	Floors[4].bRevivesParty = true;
	Floors[9].BossFragments = 3;
	DefaultPawnClass = APlayerBase::StaticClass();
}

void ADungeonGameMode::BeginPlay()
{
	Super::BeginPlay();
	
	FGenericTeamId::SetAttitudeSolver(&RunAttitudes::GetTeamBasedAttitude);
}

void ADungeonGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(SpawnHandle);
		if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>()) Pool->OnActorAcquired.RemoveAll(this);
	}
	
	Super::EndPlay(EndPlayReason);
}

void ADungeonGameMode::StartPlay()
{
	Super::StartPlay();
	
	if (Floors.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("DungeonGameMode: the Floors list is empty, the run can't start."));
		return;
	}
	
	TArray<AActor*> Managers;
	UGameplayStatics::GetAllActorsWithInterface(this, ULevelManager::StaticClass(), Managers);
	
	if (Managers.IsEmpty())
	{
		UE_LOG(LogTemp, Log, TEXT("DungeonGameMode: no level manager in this map, every floor starts at the PlayerStart."));
	}
	else LevelManager = Managers[0];
	
	SpawnParty();
	
	SpawnHandle = GetWorld()->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &ADungeonGameMode::OnActorAppeared));
	if (UActorPoolSubsystem* Pool = GetWorld()->GetSubsystem<UActorPoolSubsystem>()) Pool->OnActorAcquired.AddUObject(this, &ADungeonGameMode::OnActorAppeared);
	RequestFloor();
}

UClass* ADungeonGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (APlayerController* Player = Cast<APlayerController>(InController))
	{
		if (const TSubclassOf<APlayerBase> Hero = ChoosePlayerHero(Player)) return Hero;
	}
	
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

TSubclassOf<APlayerBase> ADungeonGameMode::ChoosePlayerHero_Implementation(APlayerController* Player)
{
	const TArray<TSubclassOf<APlayerBase>> Heroes = GetHeroes();
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	if (Heroes.IsEmpty() || !LocalPlayer) return nullptr;
	
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UPartySubsystem* PartySubsystem = GI->GetSubsystem<UPartySubsystem>())
		{
			if (const TSubclassOf<APlayerBase> SelectedHero = PartySubsystem->GetSelectedCharacterForPlayer(Player)) return SelectedHero;
		}
	}
	
	return Heroes[LocalPlayer->GetLocalPlayerIndex() % Heroes.Num()];
}

void ADungeonGameMode::SpawnParty()
{
	Party.Reset();
	const UGameInstance* GI = GetGameInstance();
	TArray<ULocalPlayer*> OrderedPlayers;
	UPartySubsystem* PartySubsystem = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	bool bHasOnboardedPlayers = false;
	if (PartySubsystem)
	{
		for (const FPartySlot& Slot : PartySubsystem->GetSlots())
		{
			if (Slot.ProfileId.IsValid() && IsValid(Slot.LocalPlayer.Get()))
			{
				bHasOnboardedPlayers = true;
				OrderedPlayers.Add(Slot.LocalPlayer.Get());
			}
		}
	}
	// Test maps intentionally remain usable without the menu. In that case the engine's local-player/controller order is the complete source of truth.
	if (!bHasOnboardedPlayers) OrderedPlayers = GI ? GI->GetLocalPlayers() : TArray<ULocalPlayer*>();
	const FTransform Start = GetPlayerStartTransform();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Right = Start.GetRotation().GetRightVector();
	for (int32 PlayerIndex = 0; PlayerIndex < OrderedPlayers.Num(); ++PlayerIndex)
	{
		ULocalPlayer* LocalPlayer = OrderedPlayers[PlayerIndex];
		APlayerController* PlayerController = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
		const FLocalPlayerSessionRecord* Record = PartySubsystem ? PartySubsystem->FindPlayer(LocalPlayer) : nullptr;
		
		APlayerBase* Hero = PlayerController ? Cast<APlayerBase>(PlayerController->GetPawn()) : nullptr;
		if (!Hero && IsValid(PlayerController))
		{
			const TSubclassOf<APlayerBase> HeroClass = ChoosePlayerHero(PlayerController);
			const float Offset = (PlayerIndex - (OrderedPlayers.Num() - 1) / 2.f) * PartySpacing;
			Hero = HeroClass ? GetWorld()->SpawnActor<APlayerBase>(HeroClass, Start.GetLocation() + Right * Offset, Start.Rotator(), Params) : nullptr;
			if (Hero) PlayerController->Possess(Hero);
		}
		if (Hero)
		{
			if (PartySubsystem && bHasOnboardedPlayers)
			{
				if (const FPartySlot* Slot = PartySubsystem->FindSlot(LocalPlayer)) PartySubsystem->SetActivePawn(Slot->SlotIndex, Hero);
			}
			Party.Add(Hero);
		}
	}
	
	while (Party.Num() < PartySize)
	{
		const TSubclassOf<APlayerBase> HeroClass = ChooseBotHero();
		APlayerBase* Bot = HeroClass ? GetWorld()->SpawnActor<APlayerBase>(HeroClass, Start, Params) : nullptr;
		if (!Bot) break;
		
		Bot->SpawnDefaultController();
		Party.Add(Bot);
	}
	
	for (APlayerBase* Member : Party)
	{
		Member->OnDeath.AddDynamic(this, &ADungeonGameMode::OnPartyMemberDied);
	}
}

bool ADungeonGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	// Gamepad-only party: player 0 is the idle menu host, so no hero.
	const UPartySubsystem* PartySubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr;
	if (const bool bFromMenu = PartySubsystem && PartySubsystem->GetSlots().ContainsByPredicate([](const FPartySlot& Slot){ return Slot.ProfileId.IsValid(); }); bFromMenu && Player && !PartySubsystem->FindSlot(Player->GetLocalPlayer())) return false;
	
	return Super::PlayerCanRestart_Implementation(Player);
}

void ADungeonGameMode::RequestFloor()
{
	Phase = EDungeonPhase::LoadingFloor;
	PendingCharacters.Reset();
	bossStarted = false;
	RollFloorModifiers();
	
	OnFloorLoading.Broadcast(GetFloor());
	
	if (LevelManager)
	{
		ILevelManager::Execute_BuildFloor(LevelManager, GetFloor());
		return;
	}
	
	FloorReady(GetPlayerStartTransform(), nullptr);
}

void ADungeonGameMode::FloorReady(const FTransform& PartyStart, AEstivalBaseCharacter* Boss)
{
	if (Phase != EDungeonPhase::LoadingFloor) return;
	
	const FVector Right = PartyStart.GetRotation().GetRightVector();
	for (int32 i = 0; i < Party.Num(); i++)
	{
		if (!Party[i]) continue;
		
		const float Offset = (i - (Party.Num() - 1) / 2.f) * PartySpacing;
		if (!Party[i]->TeleportTo(PartyStart.GetLocation() + Right * Offset, PartyStart.Rotator())) Party[i]->TeleportTo(PartyStart.GetLocation(), PartyStart.Rotator(), false, true);
	}
	
	if (Boss)
	{
		CurrentBoss = Boss;
		CurrentBoss->OnDeath.AddUniqueDynamic(this, &ADungeonGameMode::OnBossDied);
	}
	else if (LevelManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("DungeonGameMode: floor %d has no boss, only the BossDefeated command can clear it."), GetFloor());
	}
	
	for (AEstivalBaseCharacter* Character : TActorRange<AEstivalBaseCharacter>(GetWorld()))
	{
		ApplyFloorModifiers(Character);
	}
	
	Phase = EDungeonPhase::Playing;
	OnFloorStarted.Broadcast(GetFloor());
	
	if (UAudioManager* AudioManager = GetGameInstance()->GetSubsystem<UAudioManager>())
	{
		UFMODEvent* FloorMusic = LevelManager? ILevelManager::Execute_GetFloorMusic(LevelManager) : nullptr;
		if (!FloorMusic) FloorMusic = ExploreMusicEvent;
		if (!FloorMusic) AudioManager->PlayMusic(FloorMusic);
	}
}

void ADungeonGameMode::RollFloorModifiers()
{
	const FDungeonFloor& Floor = Floors[FloorIndex];
	TArray<FFloorModifier> Pool = Floor.Modifiers;
	Pool.RemoveAll([](const FFloorModifier& Modifier) { return !Modifier.Set; });
	
	ActiveModifiers.Reset();
	while (ActiveModifiers.Num() < Floor.ModifierCount && !Pool.IsEmpty())
	{
		const FFloorModifier Picked = Pool[FMath::RandHelper(Pool.Num())];
		ActiveModifiers.Add(Picked);
		
		Pool.RemoveAll([&Picked](const FFloorModifier& Modifier) { return Modifier.Set == Picked.Set && Modifier.Target == Picked.Target; });
	}
}

void ADungeonGameMode::ApplyFloorModifiers(AEstivalBaseCharacter* Character)
{
	UStatisticsComponent* Stats = Character ? Character->GetStatistics() : nullptr;
	if (!Stats) return;
	
	Stats->RemoveAllFromSource(this);
	
	const APlayerBase* Hero = Cast<APlayerBase>(Character);
	const bool bInParty = Hero && Party.Contains(Hero);
	const APlayerBase* Leader = Party.IsEmpty() ? nullptr : Party[0].Get();
	const bool bIsEnemy = !bInParty && IsValid(Leader) && Leader->GetTeamAttitudeTowards(*Character) == ETeamAttitude::Hostile;
	
	for (const auto& [Set, Target] : ActiveModifiers)
	{
		if (Target == EFloorModifierTarget::Everyone || (Target == EFloorModifierTarget::Party ? bInParty : bIsEnemy)) Stats->ApplyModifierAsset(Set, this);
	}
}

void ADungeonGameMode::OnActorAppeared(AActor* Actor)
{
	if (ActiveModifiers.IsEmpty() || Phase == EDungeonPhase::LoadingFloor) return;
	
	AEstivalBaseCharacter* Character = Cast<AEstivalBaseCharacter>(Actor);
	if (!Character) return;
	
	if (PendingCharacters.IsEmpty()) GetWorldTimerManager().SetTimerForNextTick(this, &ADungeonGameMode::ApplyPendingFloorModifiers);
	PendingCharacters.Add(Character);
}

void ADungeonGameMode::ApplyPendingFloorModifiers()
{
	const TSet<TWeakObjectPtr<AEstivalBaseCharacter>> Characters = PendingCharacters;
	PendingCharacters.Reset();
	
	for (const TWeakObjectPtr<AEstivalBaseCharacter>& Character : Characters)
	{
		ApplyFloorModifiers(Character.Get());
	}
}

void ADungeonGameMode::BossDefeated()
{
	OnBossDied();
}

void ADungeonGameMode::OnBossDied()
{
	if (Phase != EDungeonPhase::Playing) return;
	
	if (CurrentBoss)
	{
		CurrentBoss->OnDeath.RemoveDynamic(this, &ADungeonGameMode::OnBossDied);
		CurrentBoss = nullptr;
	}
	
	AwardFragments(Floors[FloorIndex].BossFragments);
	
	if (Floors[FloorIndex].bRevivesParty)
	{
		for (APlayerBase* Member : Party)
		{
			if (Member && !Member->IsAlive()) Member->TryRevive(PartyReviveHealthPercentage);
		}
	}
	
	if (FloorIndex == Floors.Num() - 1)
	{
		EndRun(ERunResult::Won);
		return;
	}
	
	Phase = EDungeonPhase::FloorCleared;
	OnFloorCleared.Broadcast(GetFloor());
}

void ADungeonGameMode::AwardFragments(const int32 Amount) const
{
	if (Amount <= 0) return;
	
	UCurrencySubsystem* Currency = UGameInstance::GetSubsystem<UCurrencySubsystem>(GetGameInstance());
	if (!Currency) return;
	
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ULocalPlayer* LocalPlayer = It->Get() ? It->Get()->GetLocalPlayer() : nullptr;
		Currency->AddCurrency(LocalPlayer, ECurrencyStorage::Permanent, Amount);
	}
}

void ADungeonGameMode::ContinueRun()
{
	if (Phase != EDungeonPhase::FloorCleared) return;
	
	FloorIndex++;
	RequestFloor();
}

bool ADungeonGameMode::GoToFloor(const int32 Floor)
{
	if (Phase == EDungeonPhase::LoadingFloor || Phase == EDungeonPhase::RunOver || !Floors.IsValidIndex(Floor - 1)) return false;

	if (CurrentBoss)
	{
		CurrentBoss->OnDeath.RemoveDynamic(this, &ADungeonGameMode::OnBossDied);
		CurrentBoss = nullptr;
	}

	FloorIndex = Floor - 1;
	RequestFloor();
	return true;
}

void ADungeonGameMode::StartBossEncounter()
{
	if (Phase != EDungeonPhase::Playing || bossStarted) return;
	
	bossStarted = true;
	OnBossEncounterStarted.Broadcast(GetFloor());
	
	if (UAudioManager* AudioManager = GetGameInstance()->GetSubsystem<UAudioManager>())
	{
		if (BossMusicEvent)
		{
			AudioManager->PlayMusic(BossMusicEvent);
			AudioManager->SetMusicParameter("FightStart", 1);
		}
	}
}

void ADungeonGameMode::LeaveRun()
{
	EndRun(ERunResult::Left);
}

void ADungeonGameMode::OnPartyMemberDied()
{
	if (const bool bAnyoneAlive = Party.ContainsByPredicate([](const APlayerBase* Member) { return Member && Member->IsAlive(); }); !bAnyoneAlive) EndRun(ERunResult::Wiped);
}

void ADungeonGameMode::EndRun(const ERunResult Result)
{
	if (Phase == EDungeonPhase::RunOver) return;
	
	Phase = EDungeonPhase::RunOver;
	OnRunEnded.Broadcast(Result);
	
	if (const auto CurrencySystem = UGameInstance::GetSubsystem<UCurrencySubsystem>(GetGameInstance()))
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			ULocalPlayer* LocalPlayer = It->Get() ? It->Get()->GetLocalPlayer() : nullptr;
			if (!LocalPlayer) continue;
			CurrencySystem->ClearRunCurrency(LocalPlayer);
		}
	}
	
	FTimerHandle ReturnTimer;
	if (Result == ERunResult::Won) GetWorldTimerManager().SetTimer(ReturnTimer, this, &ADungeonGameMode::PlayCredits, ReturnToHubDelay);
	else GetWorldTimerManager().SetTimer(ReturnTimer, this, &ADungeonGameMode::ReturnToHub, ReturnToHubDelay);
}

void ADungeonGameMode::ReturnToHub() const
{
	if (HubMap.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("DungeonGameMode: no HubMap set, staying here."));
		return;
	}

	ULevelLoadingSubsystem* LevelLoad = GetGameInstance()->GetSubsystem<ULevelLoadingSubsystem>();
	LevelLoad->LoadLevelByReference(HubMap);
}

void ADungeonGameMode::PlayCredits() const
{
	if (UEstivalGameInstance* GameInstance = GetGameInstance<UEstivalGameInstance>()) GameInstance->OpenCredits(HubMap);
}

TArray<APlayerBase*> ADungeonGameMode::GetParty() const
{
	return TArray<APlayerBase*>(Party);
}

TArray<TSubclassOf<APlayerBase>> ADungeonGameMode::GetHeroes() const
{
	const UEstivalGameInstance* GameInstance = GetGameInstance<UEstivalGameInstance>();
	if (!GameInstance) return {};
	
	TArray<TSubclassOf<APlayerBase>> Heroes = GameInstance->GetHeroClasses().Array();
	Heroes.Remove(nullptr);
	return Heroes;
}

TSubclassOf<APlayerBase> ADungeonGameMode::ChooseBotHero() const
{
	const TArray<TSubclassOf<APlayerBase>> Heroes = GetHeroes();
	if (Heroes.IsEmpty()) return nullptr;
	
	TArray<TSubclassOf<APlayerBase>> Unused;
	for (const TSubclassOf<APlayerBase>& Hero : Heroes)
	{
		if (!Party.ContainsByPredicate([&Hero](const APlayerBase* Member) { return Member->GetClass() == Hero; })) Unused.Add(Hero);
	}
	
	const TArray<TSubclassOf<APlayerBase>>& Choices = Unused.IsEmpty() ? Heroes : Unused;
	return Choices[FMath::RandHelper(Choices.Num())];
}

FTransform ADungeonGameMode::GetPlayerStartTransform()
{
	if (const AActor* PlayerStart = FindPlayerStart(GetWorld()->GetFirstPlayerController())) return PlayerStart->GetActorTransform();
	return FTransform::Identity;
}
