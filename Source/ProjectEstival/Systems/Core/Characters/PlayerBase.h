#pragma once

#include "Systems/Maria/Interaction System/InteractionComponent.h"
#include "Systems/Maria/Revive System/ReviveComponent.h"
#include "CharacterBase.h"
#include "CoreMinimal.h"
#include "InputAction.h"

#include "PlayerBase.generated.h"

class UMaterialInstanceDynamic;
class UDecalComponent;

UCLASS()
class PROJECTESTIVAL_API APlayerBase : public AEstivalBaseCharacter
{
	GENERATED_BODY()
	
public:
	APlayerBase();
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	void SetPlayerColor(const FLinearColor& Color);
	
protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resurrection")
	TObjectPtr<UReviveComponent> ResurrectionComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UDecalComponent> ColorRing;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> LeftWeaponMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> RightWeaponMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	TObjectPtr<UAnimMontage> DeathMontage;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ColorRingMaterial = nullptr;
	
	void StartInteract();
	void StopInteract();
	
	UFUNCTION()
	void HandleDeath();
	
	UFUNCTION()
	void HandleRevived();
	
	UFUNCTION()
	void HandleDeathAnimEnd(UAnimMontage* Montage, bool bInterupted);
};
