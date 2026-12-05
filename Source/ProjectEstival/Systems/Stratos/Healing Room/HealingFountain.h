// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Systems/Maria/Interaction System/Interactable.h"
#include "HealingFountain.generated.h"



class UStaticMeshComponent;
class USphereComponent;
class UPointLightComponent;
class USoundBase;


UCLASS()
class PROJECTESTIVAL_API AHealingFountain : public AActor, public IInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AHealingFountain();
	
	
	//IInteractable Interface
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual float GetHoldDuration_Implementation() const override;
	virtual bool TryInteract_Implementation(AActor* Interactor) override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	//Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components) 
	TObjectPtr<UStaticMeshComponent> FountainMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components) 
	TObjectPtr<UStaticMeshComponent> WaterGlowMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components) 
	TObjectPtr<USphereComponent> InteractionSphere;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components) 
	TObjectPtr<UPointLightComponent> GlowLight;
	
	
	//Settings
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	float HoldDuration = 0.0f;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components) 
	bool bAllowInteract = true;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components)
	TObjectPtr<USoundBase> HealSound;
	

private:
	UPROPERTY(VisibleInstanceOnly, Category = State)
	bool bIsUsed = false;
	
	bool DoesAnyPartyMemberNeedHealing(const AEstivalBaseCharacter* InteractorCharacter) const;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
