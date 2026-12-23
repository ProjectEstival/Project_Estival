// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LootDropComponent.generated.h"

class ULootTable;

UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class PROJECTESTIVAL_API ULootDropComponent : public UActorComponent
{
	GENERATED_BODY()
	
public:	
	ULootDropComponent();
	
	// What this actor drops
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<ULootTable> LootTable;

	// Drops at the owner's position
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void DropLoot();

	// Drops at a given position, in case we'll need this
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void DropLootAt(FVector Location);


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:	
	UFUNCTION()
	void HandleOwnerDeath();

};
