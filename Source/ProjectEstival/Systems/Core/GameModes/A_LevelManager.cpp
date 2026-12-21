#include "Systems/Core/GameModes/A_LevelManager.h"

#include "Engine/GameInstance.h"
#include "Engine/TriggerBase.h"
#include "Engine/World.h"
#include "FMODEvent.h"
#include "Kismet/GameplayStatics.h"
#include "Systems/Core/Audio/AudioManager.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "Systems/Core/GameModes/DungeonGameMode.h"
#include "Systems/Core/Spawning/RoomSpawnPoint.h"
#include "Systems/Thanos/PCG_Systems/Pcg Core/Generator.h"

AA_LevelManager* AA_LevelManager::Get(const UObject* WorldContextObject) {
	return Cast<AA_LevelManager>(UGameplayStatics::GetActorOfClass(WorldContextObject, StaticClass()));
}

void AA_LevelManager::BeginPlay() {
	Super::BeginPlay();

	if (ADungeonGameMode* Dungeon = GetDungeon()) {
		Dungeon->OnFloorStarted.AddUniqueDynamic(this, &AA_LevelManager::HandleFloorStarted);
		Dungeon->OnBossEncounterStarted.AddUniqueDynamic(this, &AA_LevelManager::HandleBossEncounterStarted);
		Dungeon->OnFloorCleared.AddUniqueDynamic(this, &AA_LevelManager::HandleFloorCleared);
		Dungeon->OnRunEnded.AddUniqueDynamic(this, &AA_LevelManager::HandleRunEnded);
	}

	if (ArenaTrigger) {
		ArenaTrigger->OnActorBeginOverlap.AddUniqueDynamic(this, &AA_LevelManager::HandleArenaEntered);
	}
	else {
		ELog::PCG.Error("ArenaTrigger is not assigned, the boss fight can't start");
	}
}

void AA_LevelManager::EndPlay(const EEndPlayReason::Type EndPlayReason) {
	StopMusic();
	Super::EndPlay(EndPlayReason);
}

#pragma region Floor

void AA_LevelManager::BuildFloor_Implementation(int32 Floor) {
	SetExitsOpen(false);

	const bool bBuilt = Generator && Generator->TryGenerate(Floor);
	if (!bBuilt) {
		ELog::PCG.Error("Floor %d failed to build, is the Generator assigned?", Floor);
	}

	AEstivalBaseCharacter* Boss = bBuilt ? ARoomSpawnPoint::SpawnAllIn(Generator->GetSpawnedRooms()) : nullptr;
	if (bBuilt && !Boss && ArenaBoss) {
		Boss = ArenaBoss->SpawnBoss();
	}

	FinishFloor(Generator ? Generator->GetPartyStart() : GetActorTransform(), Boss);
}

void AA_LevelManager::FinishFloor(const FTransform& StartTransform, AEstivalBaseCharacter* Boss) {
	if (ADungeonGameMode* Dungeon = GetDungeon()) {
		Dungeon->FloorReady(StartTransform, Boss);
	}
}

void AA_LevelManager::GoToNextFloor() {
	if (ADungeonGameMode* Dungeon = GetDungeon()) {
		Dungeon->ContinueRun();
	}
}
#pragma endregion

#pragma region Run events

void AA_LevelManager::HandleFloorStarted(int32 Floor) {
	PlayFloorMusic();
}

void AA_LevelManager::HandleBossEncounterStarted(int32 Floor) {
	UAudioManager* Audio = GetAudio();
	if (Audio && BossMusic) {
		Audio->PlayMusic(BossMusic);
		Audio->SetMusicParameter("FightStart", 1);
	}
}

void AA_LevelManager::HandleFloorCleared(int32 Floor) {
	SetExitsOpen(true);
	PlayFloorMusic();
}

void AA_LevelManager::HandleRunEnded(ERunResult Result) {
	StopMusic();
}
#pragma endregion

#pragma region Arena

void AA_LevelManager::EnterArena() {
	const ADungeonGameMode* Dungeon = GetDungeon();
	if (!Dungeon || !ArenaEntry) {
		ELog::PCG.Error("Can't enter the arena, is ArenaEntry assigned?");
		return;
	}

	const TArray<APlayerBase*> Party = Dungeon->GetParty();
	const FVector Right = ArenaEntry->GetActorRightVector();
	for (int32 Index = 0; Index < Party.Num(); ++Index) {
		if (!IsValid(Party[Index])) {
			continue;
		}
		const float Offset = (Index - (Party.Num() - 1) / 2.0f) * PartySpacing;
		Party[Index]->TeleportTo(ArenaEntry->GetActorLocation() + Right * Offset, ArenaEntry->GetActorRotation());
	}
}

void AA_LevelManager::HandleArenaEntered(AActor* OverlappedActor, AActor* OtherActor) {
	ADungeonGameMode* Dungeon = GetDungeon();
	if (Dungeon && Cast<APlayerBase>(OtherActor)) {
		Dungeon->StartBossEncounter();
	}
}
#pragma endregion

#pragma region Exits

void AA_LevelManager::RegisterExit(AActor* Exit) {
	if (!IsValid(Exit)) {
		return;
	}
	Exits.AddUnique(Exit);
	SetExitOpen(*Exit, false);
}

void AA_LevelManager::SetExitsOpen(bool bOpen) {
	Exits.RemoveAll([](const TWeakObjectPtr<AActor>& Exit) { return !Exit.IsValid(); });
	for (const TWeakObjectPtr<AActor>& Exit : Exits) {
		SetExitOpen(*Exit, bOpen);
	}
}

void AA_LevelManager::SetExitOpen(AActor& Exit, bool bOpen) {
	Exit.SetActorHiddenInGame(!bOpen);
	Exit.SetActorEnableCollision(bOpen);
}
#pragma endregion

#pragma region Music

void AA_LevelManager::PlayFloorMusic() const {
	UFMODEvent* Music = Generator ? Generator->FloorMusic() : nullptr;
	if (!Music) {
		Music = ExploreMusic;
	}
	if (UAudioManager* Audio = GetAudio()) {
		Audio->PlayMusic(Music);
	}
}

void AA_LevelManager::StopMusic() const {
	if (UAudioManager* Audio = GetAudio()) {
		Audio->StopMusic();
	}
}
#pragma endregion

#pragma region Helpers

ADungeonGameMode* AA_LevelManager::GetDungeon() const {
	const UWorld* World = GetWorld();
	return World ? World->GetAuthGameMode<ADungeonGameMode>() : nullptr;
}

UAudioManager* AA_LevelManager::GetAudio() const {
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UAudioManager>() : nullptr;
}
#pragma endregion