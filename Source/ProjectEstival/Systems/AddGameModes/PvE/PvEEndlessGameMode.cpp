// Fill out your copyright notice in the Description page of Project Settings.


#include "Systems/AddGameModes/PvE/PvEEndlessGameMode.h"
#include "Systems/AddGameModes/PvE/EndlessSpawnManager.h"
#include "Kismet/GameplayStatics.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "GameFramework/PlayerController.h"

APvEEndlessGameMode::APvEEndlessGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
}


void APvEEndlessGameMode::StartSurvival()
{
    if (CurrentSurvivalState == ESurvivalState::Running)
    {
        return;
    }

    SurvivalTime = 0.0f;
    DifficultyLevel = 1;
    DebugLogTimer = 0.0f;
    
    CurrentSurvivalState = ESurvivalState::Running;

    UE_LOG(LogTemp, Log, TEXT("PvE Endless: Survival Started"));
    
    if (AEndlessSpawnManager* Manager = FindSpawnManager())
    {
        Manager->ApplyDifficultyLevel(DifficultyLevel);
        Manager->StartSpawning();
    }
}

void APvEEndlessGameMode::EndSurvival()
{
    if (CurrentSurvivalState != ESurvivalState::Running)
    {
        return;
    }

    CurrentSurvivalState = ESurvivalState::GameOver;

    UE_LOG(LogTemp, Log, TEXT("PvE Endless: Survival Ended. Time: %.2f seconds"), SurvivalTime);
    
    if (AEndlessSpawnManager* Manager = FindSpawnManager())
    {
        Manager->StopSpawning();
    }
}


void APvEEndlessGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (CurrentSurvivalState == ESurvivalState::Running)
    {
        SurvivalTime += DeltaTime;
        DebugLogTimer += DeltaTime;
        
        if (DifficultyIncreaseInterval > 0.0f)
        {
            const int32 NewDifficultyLevel =
                1 + FMath::FloorToInt(SurvivalTime / DifficultyIncreaseInterval);

            if (NewDifficultyLevel != DifficultyLevel)
            {
                DifficultyLevel = NewDifficultyLevel;

                UE_LOG(LogTemp, Log,
                    TEXT("PvE Endless: Difficulty Level = %d"),
                    DifficultyLevel);
                
                if (AEndlessSpawnManager* Manager = FindSpawnManager())
                {
                    Manager->ApplyDifficultyLevel(DifficultyLevel);
                }
            }
        }


        if (DebugLogTimer >= 5.0f)
        {
            UE_LOG(LogTemp, Log,
                TEXT("PvE Endless: Survival Time = %.2f seconds"),
                SurvivalTime);

            DebugLogTimer = 0.0f;
        }
    }
}

AEndlessSpawnManager* APvEEndlessGameMode::FindSpawnManager()
{
    if (IsValid(SpawnManager))
    {
        return SpawnManager;
    }

    SpawnManager = Cast<AEndlessSpawnManager>(
        UGameplayStatics::GetActorOfClass(
            GetWorld(),
            AEndlessSpawnManager::StaticClass()
        )
    );

    if (!IsValid(SpawnManager))
    {
        UE_LOG(LogTemp, Warning, 
            TEXT("PvE Endless: No EndlessSpawnManager found in level!"));
    }

    return SpawnManager;
}


void APvEEndlessGameMode::RestartPlayer(AController* NewPlayer)
{
    Super::RestartPlayer(NewPlayer);

    if (!Cast<APlayerController>(NewPlayer))
    {
        return;
    }

    AEstivalBaseCharacter* PlayerCharacter =
        Cast<AEstivalBaseCharacter>(NewPlayer->GetPawn());

    RegisterSurvivalPlayer(PlayerCharacter);
}

void APvEEndlessGameMode::RegisterSurvivalPlayer(
    AEstivalBaseCharacter* PlayerCharacter)
{
    if (!IsValid(PlayerCharacter))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("PvE Endless: Unable to register player character."));
        return;
    }

    if (SurvivalPlayers.Contains(PlayerCharacter))
    {
        return;
    }

    SurvivalPlayers.Add(PlayerCharacter);

    PlayerCharacter->OnDeath.AddUniqueDynamic(
        this,
        &APvEEndlessGameMode::OnSurvivalPlayerDied
    );

    UE_LOG(LogTemp, Log,
        TEXT("PvE Endless: Player registered. Total: %d"),
        SurvivalPlayers.Num());
}

void APvEEndlessGameMode::OnSurvivalPlayerDied()
{
    if (CurrentSurvivalState != ESurvivalState::Running)
    {
        return;
    }

    UE_LOG(LogTemp, Log,
        TEXT("PvE Endless: A player has died."));

    CheckTeamDefeat();
}

void APvEEndlessGameMode::CheckTeamDefeat()
{
    if (CurrentSurvivalState != ESurvivalState::Running ||
        SurvivalPlayers.IsEmpty())
    {
        return;
    }

    int32 AlivePlayers = 0;

    for (const TWeakObjectPtr<AEstivalBaseCharacter>& Player :
         SurvivalPlayers)
    {
        if (Player.IsValid() && Player->IsAlive())
        {
            ++AlivePlayers;
        }
    }

    UE_LOG(LogTemp, Log,
        TEXT("PvE Endless: Alive players: %d/%d"),
        AlivePlayers,
        SurvivalPlayers.Num());

    if (AlivePlayers == 0)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("PvE Endless: All players defeated!"));

        EndSurvival();
    }
}
