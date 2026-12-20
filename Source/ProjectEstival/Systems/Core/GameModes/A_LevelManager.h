#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Systems/Core/GameModes/LevelManager.h"
#include "Systems/Maria/EstivalLogWrapper.h"
#include "A_LevelManager.generated.h"

enum class ERunResult : uint8;
class ADungeonGameMode;
class AEstivalBaseCharacter;
class AGenerator;
class ARoomSpawnPoint;
class ATriggerBase;
class UAudioManager;

/** GameMode owns the rules LevelMNGR owns what happens in the level. */
UCLASS()
class PROJECTESTIVAL_API AA_LevelManager : public AActor, public ILevelManager
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Level", meta = (WorldContext = "WorldContextObject", DisplayName = "Get Level Manager"))
	static AA_LevelManager* Get(const UObject* WorldContextObject);

	//Called by GM
	virtual void BuildFloor_Implementation(int32 Floor) override;

	//Hides this exit until floor cleared
	UFUNCTION(BlueprintCallable, Category = "Level")
	void RegisterExit(AActor* Exit);

	UFUNCTION(BlueprintCallable, Category = "Level")
	void GoToNextFloor();

	//Moves party to arena
	UFUNCTION(BlueprintCallable, Category = "Level")
	void EnterArena();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditInstanceOnly, Category = "Level")
	TObjectPtr<AGenerator> Generator;

	UPROPERTY(EditInstanceOnly, Category = "Level|Arena")
	TObjectPtr<AActor> ArenaEntry;

	//Walking in here starts the boss fight
	UPROPERTY(EditInstanceOnly, Category = "Level|Arena")
	TObjectPtr<ATriggerBase> ArenaTrigger;

	//Used on floors where no room has a boss
	UPROPERTY(EditInstanceOnly, Category = "Level|Arena")
	TObjectPtr<ARoomSpawnPoint> ArenaBoss;

	UPROPERTY(EditAnywhere, Category = "Level|Arena", meta = (Units = "cm"))
	float PartySpacing = 150.0f;

	//Plays when the floor profile has no music
	UPROPERTY(EditAnywhere, Category = "Level|Music")
	TObjectPtr<UFMODEvent> ExploreMusic;

	UPROPERTY(EditAnywhere, Category = "Level|Music")
	TObjectPtr<UFMODEvent> BossMusic;

private:
	UFUNCTION()
	void HandleArenaEntered(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION()
	void HandleFloorStarted(int32 Floor);

	UFUNCTION()
	void HandleBossEncounterStarted(int32 Floor);

	UFUNCTION()
	void HandleFloorCleared(int32 Floor);

	UFUNCTION()
	void HandleRunEnded(ERunResult Result);

	ADungeonGameMode* GetDungeon() const;
	UAudioManager* GetAudio() const;

	void FinishFloor(const FTransform& StartTransform, AEstivalBaseCharacter* Boss);
	void PlayFloorMusic() const;
	void StopMusic() const;
	void SetExitsOpen(bool bOpen);
	static void SetExitOpen(AActor& Exit, bool bOpen);

	//Weak because exits are gone with their rooms
	TArray<TWeakObjectPtr<AActor>> Exits;
};