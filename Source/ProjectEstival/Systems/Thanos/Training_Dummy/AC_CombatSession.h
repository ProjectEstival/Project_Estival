#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FightSummary.h"
#include "AC_CombatSession.generated.h"

class UAC_CombatTracker;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFightEnded, const FFightSummary&, Summary);

/**End the fight delay after last recorded hit or heal */
UCLASS( ClassGroup=(Estival), meta=(BlueprintSpawnableComponent) )
class PROJECTESTIVAL_API UAC_CombatSession : public UActorComponent {
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAC_CombatSession();
	
	UPROPERTY(BlueprintAssignable, Category="Combat")
	FOnFightEnded OnFightEnded;
	
	void Initialize(UAC_CombatTracker* InTracker, float InResetDelay);
	
	/*If there is a current fight it ends it*/
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void EndFight();
	
private:	
	UFUNCTION()
	void HandleActivity(float Amount);
	
	UPROPERTY(Transient)
	TObjectPtr<UAC_CombatTracker> Tracker;
	
	float ResetDelay = 0.0f;
	FTimerHandle ResetTimer;
};
