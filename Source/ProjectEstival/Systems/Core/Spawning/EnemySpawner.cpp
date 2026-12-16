// Fill out your copyright notice in the Description page of Project Settings.


#include "Systems/Core/Spawning/EnemySpawner.h"
#include "Systems/Stratos/SpawnerBase.h"
#include "Systems/Core/EstivalGameInstance.h"
#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"
#include "Engine/World.h"


// Sets default values for this component's properties
UEnemySpawner::UEnemySpawner()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UEnemySpawner::BeginPlay()
{
	Super::BeginPlay();


	for (AActor* Leftover : SpawnedEnemies)
	{
		if (IsValid(Leftover))
		{
			Leftover->Destroy();
		}
	}
	SpawnedEnemies.Empty();

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}


	if (bPrewarmOnBeginPlay && !EnemyClasses.IsEmpty())
	{
		UActorPoolSubsystem* PoolSubsystem = World->GetSubsystem<UActorPoolSubsystem>();
		UEstivalGameInstance* GI = World->GetGameInstance<UEstivalGameInstance>();

		if (PoolSubsystem && GI)
		{
			int32 TotalSpawnAmount = 0;
			for (const FEnemySpawnPoint& SpawnPoint : SpawnPoints)
			{
				if (SpawnPoint.Amount > 0 && IsValid(SpawnPoint.SpawnMarker))
				{
					TotalSpawnAmount += SpawnPoint.Amount;
				}
			} 

			if (TotalSpawnAmount > 0)
			{
				const int32 PrewarmPerClass = FMath::Max(
					1,
					FMath::CeilToInt(static_cast<float>(TotalSpawnAmount) / EnemyClasses.Num())
				);

				for (TSubclassOf<AActor> EnemyClass : EnemyClasses)
				{
					if (EnemyClass)
					{
						const FActorPoolSettings Settings = GI->GetActorPoolSettings(EnemyClass);
						PoolSubsystem->Prewarm(EnemyClass, Settings, PrewarmPerClass);
					}
				}
			}
		}
	} 
	
	if (bSpawnOnBeginPlay)
	{
		SpawnEnemies();
	}
} 
	
	
	// Called every frame
void UEnemySpawner::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}


void UEnemySpawner::SpawnEnemies()
{
    if (EnemyClasses.IsEmpty())
        {
            UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: EnemyClasses is empty."));
            return;
        }
    
        ASpawnerBase* Spawner = Cast<ASpawnerBase>(GetOwner());
    
        if (!Spawner)
        {
            UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: Owner is not a SpawnerBase."));
            return;
        }
    
        for (const FEnemySpawnPoint& SpawnPoint : SpawnPoints)
        {
            if (SpawnPoint.Amount <= 0 || !IsValid(SpawnPoint.SpawnMarker))
            {
                continue;
            }
            
            FTransform BaseTransform = SpawnPoint.SpawnMarker->GetActorTransform();
    
            const float AngleStep = (2.0f * PI) / SpawnPoint.Amount;
            const float RandomAngleOffset = FMath::FRandRange(0.0f, 2.0f * PI);
    
            for (int32 i = 0; i < SpawnPoint.Amount; i++)
            {
                const int32 RandomIndex = FMath::RandRange(0, EnemyClasses.Num() - 1);
                TSubclassOf<AActor> SelectedEnemyClass = EnemyClasses[RandomIndex];
    
                if (!SelectedEnemyClass)
                {
                    continue;
                }
                
                FVector SpawnLocation = BaseTransform.GetLocation();
               
                if (SpawnPoint.Amount > 1 && SpawnPoint.SpreadRadius > 0.0f)
                {
                    const float Angle = RandomAngleOffset + (AngleStep * i);
                    SpawnLocation.X += FMath::Cos(Angle) * SpawnPoint.SpreadRadius;
                    SpawnLocation.Y += FMath::Sin(Angle) * SpawnPoint.SpreadRadius;
                }
    
                const FRotator SpawnRotation = BaseTransform.GetRotation().Rotator();
                const FTransform SpawnTransform(
                    SpawnRotation,
                    SpawnLocation,
                    BaseTransform.GetScale3D()
                );
                
                AActor* SpawnedEnemy = Spawner->SpawnActor(SelectedEnemyClass, SpawnTransform);
    
                if (IsValid(SpawnedEnemy))
                {
                    SpawnedEnemies.Add(SpawnedEnemy);
                }
            }
        }
}

void UEnemySpawner::ClearSpawnedEnemies()
	{
	UWorld* World = GetWorld();
	UActorPoolSubsystem* PoolSubsystem = (World && World->IsGameWorld())
		? World->GetSubsystem<UActorPoolSubsystem>()
		: nullptr;

	for (AActor* SpawnedEnemy : SpawnedEnemies)
	{
		if (!IsValid(SpawnedEnemy))
		{
			continue;
		}

		if (PoolSubsystem)
		{
			PoolSubsystem->ReleaseActor(SpawnedEnemy);
		}
		else
		{
			SpawnedEnemy->Destroy();
		}
	}

	SpawnedEnemies.Empty();
	}










