// Fill out your copyright notice in the Description page of Project Settings.

#include "PartyInteractable.h"
#include "Components/SphereComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Engine/World.h"

APartyInteractable::APartyInteractable()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	RootComponent = InteractionSphere;
	
	InteractionSphere->SetSphereRadius(100.f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	RangeSphere = CreateDefaultSubobject<USphereComponent>(TEXT("RangeSphere"));
	RangeSphere->SetupAttachment(RootComponent);
	RangeSphere->SetSphereRadius(Range);
	RangeSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RangeSphere->SetGenerateOverlapEvents(false);
}

void APartyInteractable::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RangeSphere->SetSphereRadius(Range);
}

bool APartyInteractable::CanInteract_Implementation(AActor* Interactor) const
{
	return AreAllPlayersInRange();
}

bool APartyInteractable::TryInteract_Implementation(AActor* Interactor)
{
	if (!AreAllPlayersInRange()) return false;

	OnInteract(Interactor);
	return true;
}

bool APartyInteractable::AreAllPlayersInRange() const
{
	const UWorld* World = GetWorld();
	if (!World) return false;

	const FVector Center = GetActorLocation();
	int32 PlayerCount = 0;

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		if (!Pawn) continue;
		
		const AEstivalBaseCharacter* Character = Cast<AEstivalBaseCharacter>(Pawn);
		if (Character && !Character->IsAlive()) continue;

		if (FVector::DistSquared(Center, Pawn->GetActorLocation()) > FMath::Square(Range)) return false;
		++PlayerCount;
	}
	
	return PlayerCount > 0;
}
