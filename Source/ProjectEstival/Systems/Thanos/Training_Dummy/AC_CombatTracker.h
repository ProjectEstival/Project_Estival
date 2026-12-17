// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "FightSummary.h"
#include "AC_CombatTracker.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatHitRecorded, const FOnHitInfo&, Hit);

UCLASS( ClassGroup=(Estival), meta=(BlueprintSpawnableComponent))
class PROJECTESTIVAL_API UAC_CombatTracker : public UActorComponent {
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAC_CombatTracker();
	
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatHitRecorded OnDamageRecorded;
	
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatHitRecorded OnHealingRecorded;
	
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ResetFight();
	
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool HasFightStarted() const { return bFightStarted; };
	
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetFightDuration() const;
	
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetDamagePerSecond() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetHealingPerSecond() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetLastDamage() const { return LastDamage; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetLastHealing() const { return LastHealing; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	FFightSummary MakeSummary() const;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleHit(const FOnHitInfo& Hit);
	void RecordDamage(const FOnHitInfo& Hit);
	void RecordHealing(const FOnHitInfo& Hit);

	void MarkActivity();
	float PerSecond(float Total) const;

	/**Shortest fight length used for per-second math, so the first hit doesn't divide by ~0.*/
	static constexpr float MinFightDuration = 1.f;

	float TotalDamage = 0.f;
	float TotalHealing = 0.f;
	float LastDamage = 0.f;
	float LastHealing = 0.f;
	float FirstActivityTime = 0.f;
	float LastActivityTime = 0.f;
	bool bFightStarted = false;
};
