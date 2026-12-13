#pragma once

#include "CoreMinimal.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Thanos/Training_Dummy/FightSummary.h"
#include "ATrainingDummy.generated.h"

class UDummySettings;
class UAC_CombatTracker;
class UAC_CombatSession;
class UAC_CombatLog;

UCLASS()
class PROJECTESTIVAL_API ATrainingDummy : public AEstivalBaseCharacter {
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATrainingDummy();
	static const FName DummyTag;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dummy")
	TObjectPtr<UDummySettings> Settings;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAC_CombatTracker> CombatTracker;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAC_CombatSession> CombatSession;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAC_CombatLog> CombatLog;

private:	
	void ApplyHealthSettings();
	void ConnectCombatComponents();
	void ResetHealth();
	void SetHealthWithoutRecording(float NewHealth);
	
	UFUNCTION()
	void HandleFightEnded(const FFightSummary& Summary);

};
