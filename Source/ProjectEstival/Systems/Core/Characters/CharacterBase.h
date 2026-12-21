// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Systems/Mike/Combat/Loadouts/LoadoutComponent.h"
#include "Systems/Mike/Combat/ResourceComponent.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "CoreMinimal.h"

#include "CharacterBase.generated.h"

class UInputAction;
class UAC_LookAtComponent;
class UAimComponent;
class UAC_StatusEffectComponent;
class UAbilityDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeath);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRevived);

USTRUCT(BlueprintType)
struct PROJECTESTIVAL_API FOnHitInfo {
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	TObjectPtr<AActor> Instigator=nullptr;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UAbilityDefinition> Ability = nullptr;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float Amount = 0.0f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsHeal = false;
	
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bCrit = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHit, const FOnHitInfo&, Event);

/**Base class for every Estival character*/
UCLASS(Abstract)
class PROJECTESTIVAL_API AEstivalBaseCharacter : public ACharacter, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAC_LookAtComponent> LookAt;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAC_StatusEffectComponent> StatusEffects;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStatisticsComponent> Statistics;
	
	UPROPERTY(EditDefaultsOnly, Category= "Status", meta = (Categories = "Status."))
	FGameplayTagContainer MovementBlockingTags;

	UPROPERTY(EditDefaultsOnly, Category= "Status", meta = (Categories = "Status."))
	FGameplayTagContainer AbilityBlockingTags;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category= "Resources")
	TObjectPtr<UResourceComponent> Resources;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category= "Resources")
	TObjectPtr<ULoadoutComponent> Loadout;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAimComponent> Aim;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction;
	
	UPROPERTY(EditDefaultsOnly, Category= "Input")
	TMap<TObjectPtr<UInputAction>, FGameplayTag> AbilityInputMap;

	/** Right stick (Axis2D), set up like MoveAction. Aims abilities while held. */
	UPROPERTY(EditDefaultsOnly, Category= "Input")
	TObjectPtr<UInputAction> StickAimAction;

	/** Mouse movement. Once the mouse moves, abilities aim at the cursor until the stick is used. */
	UPROPERTY(EditDefaultsOnly, Category= "Input")
	TObjectPtr<UInputAction> MouseAimAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	FGenericTeamId DefaultTeam = FGenericTeamId(0);

public:
	UPROPERTY(BlueprintAssignable, Category= "Events")
	FOnDeath OnDeath;
	
	UPROPERTY(BlueprintAssignable, Category= "Events")
	FOnRevived OnRevived;
	
	UPROPERTY(BlueprintAssignable, Category= "Events")
	FOnHit OnHit;

	AEstivalBaseCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	
	UFUNCTION(BlueprintCallable, Category="Movement")
	void DoMove(float AxisX, float AxisY);
	
	UFUNCTION(BlueprintCallable, Category= "Combat", meta = (Categories = "Ability."))
	bool TryActivateAbility(FGameplayTag Slot);

	UFUNCTION(BlueprintPure, Category= "Character")
	bool CanMove() const;

	UFUNCTION(BlueprintPure, Category= "Character")
	bool CanUseAbilities() const;
	
	UFUNCTION(BlueprintCallable, Category= "Character")
	UStatisticsComponent* GetStatistics() const
	{
		return Statistics.Get();
	}
	
	UFUNCTION(BlueprintCallable, Category= "Character")
	UAC_StatusEffectComponent* GetStatusEffects() const
	{
		return StatusEffects.Get();
	}
	
	UFUNCTION(BlueprintCallable, Category= "Character")
	UResourceComponent* GetResources() const
	{
		return Resources.Get();
	}
	
	UFUNCTION(BlueprintCallable, Category= "Character")
	ULoadoutComponent* GetLoadout() const
	{
		return Loadout.Get();
	}


	UFUNCTION(BlueprintCallable, Category= "Character")
	UAimComponent* GetAim() const
	{
		return Aim.Get();
	}
	
	virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override
	{
		this->TeamId = TeamID;
	}

	virtual FGenericTeamId GetGenericTeamId() const override
	{
		return this->TeamId;
	}

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator,
	                         AActor* DamageCauser) override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Health")
	bool TryRevive(const float HealthPercent);
	
	UFUNCTION(BlueprintCallable, Category = "Health")
	bool IsAlive() const;
	
	void ReportHit(AActor* HitInstigator, UAbilityDefinition* Ability, float Amount, bool bIsHeal, bool bCrit) const;
	
private:
	UFUNCTION()
	void OnResourceChanged(FGameplayTag Stat, float NewValue, float OldValue, float MaxValue);
	
	UFUNCTION()
	void OnStatusEffectChanged(FGameplayTag Tag);
	
	UFUNCTION()
	void OnStatChanged(FGameplayTag Stat, float NewValue, float OldValue);
	
	UFUNCTION()
	void BindAbilityInput(UEnhancedInputComponent* Input, const UInputAction* Action, FGameplayTag AbilityTag);
	
	UFUNCTION()
	void OnAbilityActivated(FGameplayTag Slot, UAbilityDefinition* Ability);
	
	UFUNCTION()
	void OnAbilityCommitted(FGameplayTag Slot, UAbilityDefinition* Ability);
	
	UFUNCTION()
	void OnAbilityEnded(FGameplayTag Slot, UAbilityDefinition* Ability);

	/** Turns stick input into a world direction, relative to where the camera looks. */
	FVector InputToWorld(FVector2D Axis) const;
	void FaceAim();
	void Die();
	bool bIsDead = false;
	FGenericTeamId TeamId = FGenericTeamId::NoTeam;
	
	UPROPERTY(Transient)
	TObjectPtr<AController> LastController;
};
