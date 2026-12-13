// Fill out your copyright notice in the Description page of Project Settings.


#include "Systems/AddGameModes/PvE/EndlessSpawnManager.h"

// Sets default values
AEndlessSpawnManager::AEndlessSpawnManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void AEndlessSpawnManager::BeginPlay()
{
	Super::BeginPlay();
	
	if (SpawnInterval <= 0.0f)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Endless PvE: Invalid SpawnInterval! Using 1.0 second instead."));

		SpawnInterval = 1.0f;
	}
	
	if (MaxAliveEnemies <= 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Endless PvE: Invalid MaxAliveEnemies! Using 10 instead."));

		MaxAliveEnemies = 10;
	}
	
	BaseSpawnInterval = SpawnInterval;
	BaseMaxAliveEnemies = MaxAliveEnemies;

	UE_LOG(LogTemp, Log,
	   TEXT("Endless Spawn Manager initialized. Waiting for Survival."));
}

void AEndlessSpawnManager::EndPlay(
	const EEndPlayReason::Type EndPlayReason)
{
	StopSpawning();

	Super::EndPlay(EndPlayReason);
}


void AEndlessSpawnManager::SpawnEnemy()
{
	AliveEnemies = SpawnedEnemies.Num();
	
	if (AliveEnemies >= MaxAliveEnemies)
	{
		return;
	}

	if (!EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("Endless PvE: No EnemyClass assigned!"));
		return;
	}
	
	if (SpawnPoints.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Endless PvE: No SpawnPoints assigned!"));
		return;
	}
	
	TArray<int32> AvailableIndices;

	for (int32 i = 0; i < SpawnPoints.Num(); i++)
	{
		AvailableIndices.Add(i);
	}
	
	while (!AvailableIndices.IsEmpty())
	{
		const int32 RandomArrayIndex = FMath::RandRange(0, AvailableIndices.Num() - 1);

		const int32 SpawnPointIndex = AvailableIndices[RandomArrayIndex];

		AActor* SelectedSpawnPoint = SpawnPoints[SpawnPointIndex];
	
		AvailableIndices.RemoveAt(RandomArrayIndex);
		
		if (!IsValid(SelectedSpawnPoint))
		{
			UE_LOG(LogTemp, Warning, TEXT("Endless PvE: Invalid SpawnPoint selected!"));
			continue;
		}
		
		const FVector SpawnLocation = SelectedSpawnPoint->GetActorLocation();
		const FRotator SpawnRotation = SelectedSpawnPoint->GetActorRotation();
		
		FActorSpawnParameters SpawnParams;

		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;

		AActor* SpawnedEnemy = GetWorld()->SpawnActor<AActor>(
			EnemyClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);
		
		if (SpawnedEnemy)
		{
		
			SpawnedEnemies.Add(SpawnedEnemy);
			AliveEnemies = SpawnedEnemies.Num();
		
			SpawnedEnemy->OnDestroyed.AddDynamic(
				this,
				&AEndlessSpawnManager::OnEnemyDestroyed
			);
		
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Endless PvE: Enemy spawned at X=%.1f Y=%.1f Z=%.1f | Alive: %d/%d"),
				SpawnLocation.X,
				SpawnLocation.Y,
				SpawnLocation.Z,
				AliveEnemies,
				MaxAliveEnemies
			);
			
			return;
		}
		else
		{
			UE_LOG(
				LogTemp,
				Verbose,
				TEXT("Endless PvE: Spawn blocked at point %s. Trying another point..."),
				*SelectedSpawnPoint->GetName()
				);
		}
	}
	
	UE_LOG(LogTemp, Verbose,
		TEXT("Endless PvE: All spawn points blocked. No enemy spawned."));
	
}


void AEndlessSpawnManager::OnEnemyDestroyed(AActor* DestroyedActor)
{
	const int32 RemovedCount = SpawnedEnemies.RemoveAll(
		[DestroyedActor](const TObjectPtr<AActor>& Enemy)
		{
			return Enemy.Get() == DestroyedActor;
		}
	);

	if (RemovedCount == 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Endless PvE: Destroyed actor was not tracked!"));
		return;
	}

	AliveEnemies = SpawnedEnemies.Num();

	UE_LOG(LogTemp, Log,
		TEXT("Endless PvE: Enemy destroyed! Alive enemies: %d/%d"),
		AliveEnemies,
		MaxAliveEnemies);
}


void AEndlessSpawnManager::StartSpawning()
{
	if (GetWorldTimerManager().IsTimerActive(SpawnTimerHandle))
	{
		return;
	}

	GetWorldTimerManager().SetTimer(
		SpawnTimerHandle,
		this,
		&AEndlessSpawnManager::SpawnEnemy,
		SpawnInterval,
		true
	);

	UE_LOG(LogTemp, Log,
		TEXT("Endless PvE: Spawning STARTED. Interval: %.1f"),
		SpawnInterval);
}

void AEndlessSpawnManager::StopSpawning()
{
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);

	UE_LOG(LogTemp, Log,
		TEXT("Endless PvE: Spawning STOPPED."));
}



void AEndlessSpawnManager::ApplyDifficultyLevel(int32 NewDifficultyLevel)
{
	// Limit scaling to 5 steps.
	const int32 ScalingSteps = FMath::Clamp(NewDifficultyLevel - 1, 0, 5);

	// Increase the maximum active enemies.
	MaxAliveEnemies = FMath::Min(
		BaseMaxAliveEnemies + (ScalingSteps * 2),
		FMath::Max(BaseMaxAliveEnemies, 20)
	);

	// Reduce spawn interval without going below the minimum.
	SpawnInterval = FMath::Max(
		FMath::Min(BaseSpawnInterval, 1.5f),
		BaseSpawnInterval - (ScalingSteps * 0.4f)
	);

	UE_LOG(LogTemp, Log,
		TEXT("Endless PvE: Difficulty %d | Max Enemies: %d | Spawn Interval: %.2f"),
		NewDifficultyLevel,
		MaxAliveEnemies,
		SpawnInterval
	);

	// Update the timer only if spawning is active.
	if (GetWorldTimerManager().IsTimerActive(SpawnTimerHandle))
	{
		GetWorldTimerManager().ClearTimer(SpawnTimerHandle);

		GetWorldTimerManager().SetTimer(
			SpawnTimerHandle,
			this,
			&AEndlessSpawnManager::SpawnEnemy,
			SpawnInterval,
			true
		);
	}
}

void AEndlessSpawnManager::ClearSpawnedEnemies()
{
	// Copy the array because Destroy() can trigger OnEnemyDestroyed(),
	// which modifies the original SpawnedEnemies array.
	const TArray<TObjectPtr<AActor>> EnemiesToDestroy = SpawnedEnemies;

	for (AActor* Enemy : EnemiesToDestroy)
	{
		if (IsValid(Enemy))
		{
			Enemy->Destroy();
		}
	}

	// Remove invalid actors that might remain in the array.
	SpawnedEnemies.RemoveAll(
		[](const TObjectPtr<AActor>& Enemy)
		{
			return !IsValid(Enemy.Get());
		}
	);

	AliveEnemies = SpawnedEnemies.Num();

	UE_LOG(LogTemp, Log,
		TEXT("Endless PvE: Cleanup completed. Remaining tracked enemies: %d"),
		AliveEnemies);
}




