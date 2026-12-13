// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EndlessSpawnManager.generated.h"

UCLASS()
class PROJECTESTIVAL_API AEndlessSpawnManager : public AActor
{
	GENERATED_BODY()
	
private:
	UPROPERTY(EditAnywhere, Category = "Endless PvE")
	TSubclassOf<AActor> EnemyClass;
	
	UPROPERTY(EditAnywhere, Category = "Endless PvE")
	TArray<AActor*> SpawnPoints;
	
	UPROPERTY(EditAnywhere, Category = "Endless PvE", meta = (ClampMin = "0.1"))
	float SpawnInterval = 5.0f;
	
	UPROPERTY(EditAnywhere, Category = "Endless PvE", meta = (ClampMin = "1"))
	int32 MaxAliveEnemies = 10;
	
	UPROPERTY(VisibleAnywhere, Category = "Endless PvE")
	int32 AliveEnemies = 0;
	
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> SpawnedEnemies;
	
	FTimerHandle SpawnTimerHandle;
	
	float BaseSpawnInterval = 5.0f;
	int32 BaseMaxAliveEnemies = 10;
	
	void SpawnEnemy();
	
	UFUNCTION()
	void OnEnemyDestroyed(AActor* DestroyedActor);

	
public:	
	// Sets default values for this actor's properties
	AEndlessSpawnManager();
	
	UFUNCTION(BlueprintCallable, Category = "Endless PvE | Spawning")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Endless PvE | Spawning")
	void StopSpawning();

	UFUNCTION(BlueprintCallable, Category = "Endless PvE | Difficulty")
	void ApplyDifficultyLevel(int32 NewDifficultyLevel);
	
	UFUNCTION(BlueprintCallable, Category = "Endless PvE | Spawning")
	void ClearSpawnedEnemies();
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	

};
