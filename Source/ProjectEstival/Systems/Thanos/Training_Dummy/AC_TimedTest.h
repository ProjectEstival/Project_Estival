#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FightSummary.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "AC_TimedTest.generated.h"

class UAC_CombatTracker;
class UAC_CombatSession;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimedTestStarted, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimedTestEnded, const FFightSummary&, Summary);

/**Counts down from the first hit of a fight, reports what happened*/
UCLASS( ClassGroup=(Estival), meta=(BlueprintSpawnableComponent) )
class PROJECTESTIVAL_API UAC_TimedTest : public UActorComponent {
	GENERATED_BODY()

public:
	UAC_TimedTest();

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnTimedTestStarted OnTimedTestStarted;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnTimedTestEnded OnTimedTestEnded;

	/**A duration of 0 or less turns the test off*/
	void Initialize(UAC_CombatTracker* InTracker, UAC_CombatSession* InSession, float InDuration);

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsRunning() const;

	/**Seconds left in the running test, 0 when no test*/
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetTimeRemaining() const;

private:
	UFUNCTION()
	void HandleActivity(const FOnHitInfo& Hit);

	UFUNCTION()
	void HandleFightEnded(const FFightSummary& Summary);

	void StartTest();
	void FinishTest();
	void CancelTest();

	UPROPERTY(Transient)
	TObjectPtr<UAC_CombatTracker> Tracker;

	UPROPERTY(Transient)
	TObjectPtr<UAC_CombatSession> Session;

	float Duration = 0.f;
	bool bDoneThisFight = false;
	FTimerHandle TestTimer;
};