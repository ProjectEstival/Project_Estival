// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Systems/Maria/Interaction System/Interactable.h"
#include "PartyInteractable.generated.h"

class USphereComponent;

/** Interactable that only works when every player's pawn is within the range of it. 
 * IMPORTANT: When creating a subclass either don't override the IInteractable TryInteract & CanInteract or add a call to base function.
 * The method that should be overriden is OnInteract.
 */
UCLASS(Blueprintable)
class PROJECTESTIVAL_API APartyInteractable : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	APartyInteractable();

	virtual void OnConstruction(const FTransform& Transform) override;

	// IInteractable Methods
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual bool TryInteract_Implementation(AActor* Interactor) override;

	/** True when every player pawn is within range. */
	UFUNCTION(BlueprintPure, Category = "Party Interactable")
	bool AreAllPlayersInRange() const;

protected:
	/** Runs when a player interacts while everyone is in range. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Party Interactable")
	void OnInteract(AActor* Interactor);

	/** How close every player must be, in units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Party Interactable", meta = (ClampMin = "0"))
	float Range = 300.f;

	/** The collider players' interaction search finds. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components)
	TObjectPtr<USphereComponent> InteractionSphere;

	/** Shows the scan zone in the editor. No collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Components)
	TObjectPtr<USphereComponent> RangeSphere;
};
