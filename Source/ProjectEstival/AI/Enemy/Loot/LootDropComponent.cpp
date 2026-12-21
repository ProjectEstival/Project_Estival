// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Enemy/Loot/LootDropComponent.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "AI/Enemy/Loot/LootTable.h"
#include "NavigationSystem.h"
#include "Systems/Dimitris/CurrencyPickup.h"
#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"


// Sets default values
ULootDropComponent::ULootDropComponent()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryComponentTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void ULootDropComponent::BeginPlay()
{
	Super::BeginPlay();
	
	// Listen for the owner's death (OnDeath)
	if (AEstivalBaseCharacter* Character = Cast<AEstivalBaseCharacter>(GetOwner()))
	{
		Character->OnDeath.AddUniqueDynamic(this, &ULootDropComponent::HandleOwnerDeath);
	}
	
}

void ULootDropComponent::HandleOwnerDeath()
{
	DropLoot();
}

void ULootDropComponent::DropLoot()
{
	// Drops where the enemy died 
	if (const AActor* Owner = GetOwner())
	{
		DropLootAt(Owner->GetActorLocation());
	}
}

void ULootDropComponent::DropLootAt(FVector Location)
{
	if (!LootTable || !LootTable->PouchClass)
	{
		return;
	}

	// Roll the runes both ends included
	const int32 Runes = FMath::RandRange(LootTable->MinRunes, FMath::Max(LootTable->MinRunes, LootTable->MaxRunes));
	if (Runes <= 0)
	{
		return;
	}

	// The owner's location is the capsule center and above the floor: move it onto the navmesh, where heroes walk
	if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation OnFloor;
		if (NavSystem->ProjectPointToNavigation(Location, OnFloor))
		{
			Location = OnFloor.Location;
		}
	}

	// take a pouch from the pool then set the amount 
	if (UActorPoolSubsystem* Pool = GetWorld()->GetSubsystem<UActorPoolSubsystem>())
	{
		if (ACurrencyPickup* Pouch = Cast<ACurrencyPickup>(Pool->AcquireActorAtLocation(LootTable->PouchClass, Location)))
		{
			Pouch->SetCurrency(ECurrencyStorage::Run, Runes);
		}
	}
}
