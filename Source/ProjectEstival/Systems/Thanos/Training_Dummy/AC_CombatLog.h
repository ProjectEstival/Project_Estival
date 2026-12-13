#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FightSummary.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "AC_CombatLog.generated.h"

class UAC_CombatTracker;
class UAC_CombatSession;
class UAC_TimedTest;

UCLASS( ClassGroup=(Estival), meta=(BlueprintSpawnableComponent) )
class PROJECTESTIVAL_API UAC_CombatLog : public UActorComponent {
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAC_CombatLog();
	void Initialize(UAC_CombatTracker* InTracker, UAC_CombatSession* InSession, UAC_TimedTest* InTimedTest = nullptr);

private:
	UFUNCTION()
	void HandleDamage(const FOnHitInfo& Hit);

	UFUNCTION()
	void HandleHealing(const FOnHitInfo& Hit);

	UFUNCTION()
	void HandleFightEnded(const FFightSummary& Summary);

	UFUNCTION()
	void HandleTimedTestStarted(float Duration);

	UFUNCTION()
	void HandleTimedTestEnded(const FFightSummary& Summary);

	FString GetOwnerName() const;
	static FString DescribeSource(const FOnHitInfo& Hit);
	
	UPROPERTY(Transient)
	TObjectPtr<UAC_CombatTracker> Tracker;
	
	static constexpr float HitMessageDuration = 1.5f;
	static constexpr float SummaryMessageDuration = 10.f;
};