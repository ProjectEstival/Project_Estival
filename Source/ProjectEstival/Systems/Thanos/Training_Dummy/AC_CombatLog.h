#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FightSummary.h"
#include "AC_CombatLog.generated.h"

class UAC_CombatTracker;
class UAC_CombatSession;

UCLASS( ClassGroup=(Estival), meta=(BlueprintSpawnableComponent) )
class PROJECTESTIVAL_API UAC_CombatLog : public UActorComponent {
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAC_CombatLog();
	void Initialize(UAC_CombatTracker* InTracker, UAC_CombatSession* InSession);

private:
	UFUNCTION()
	void HandleDamage(float Amount);
	
	UFUNCTION()
	void HandleHealing(float Amount);
	
	UFUNCTION()
	void HandleFightEnded(const FFightSummary& Summary);
	
	FString GetOwnerName() const;
	
	UPROPERTY(Transient)
	TObjectPtr<UAC_CombatTracker> Tracker;
	
	static constexpr float HitMessageDuration = 1.5f;
	static constexpr float SummaryMessageDuration = 10.f;
};