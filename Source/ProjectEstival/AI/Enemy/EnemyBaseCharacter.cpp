// Fill out your copyright notice in the Description page of Project Settings.

#include "AI/Enemy/EnemyBaseCharacter.h"
#include "EnemyAIController.h"
#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"
#include "AI/Enemy/Loot/LootDropComponent.h"

AEnemyBaseCharacter::AEnemyBaseCharacter(const FObjectInitializer& ObjectInitializer)
{
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	// christina
	LootDrop = CreateDefaultSubobject<ULootDropComponent>(TEXT("LootDrop"));
}

void AEnemyBaseCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	this->OnDeath.AddUniqueDynamic(this, &AEnemyBaseCharacter::DeathAnim);
	
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->OnPlayMontageNotifyBegin.AddUniqueDynamic(this, &AEnemyBaseCharacter::HandleMontageNotifyBegin);
		}
	}
}

void AEnemyBaseCharacter::HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	if (NotifyName == FName("DeathNotify"))
	{
		Dead();
	}
}

void AEnemyBaseCharacter::DeathAnim()
{
	if (!DeathMontage) return;
	
	this->PlayAnimMontage(DeathMontage);
}

void AEnemyBaseCharacter::Dead()
{
	if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("DEAD"));
	
	if (UActorPoolSubsystem* Pool = GetWorld()->GetSubsystem<UActorPoolSubsystem>())
	{
		Pool->ReleaseActor(this);
	}
}

void AEnemyBaseCharacter::OnAcquired_Implementation()
{
	this->OnDeath.AddUniqueDynamic(this, &AEnemyBaseCharacter::DeathAnim);
	
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->OnPlayMontageNotifyBegin.AddUniqueDynamic(this, &AEnemyBaseCharacter::HandleMontageNotifyBegin);
		}
		
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.f);

			AnimInstance->OnPlayMontageNotifyBegin.AddUniqueDynamic(this, &AEnemyBaseCharacter::HandleMontageNotifyBegin);
		}
	}
	
	SetActorTickEnabled(false);

	if (!this->TryRevive(1)) this->GetResources()->Fill(HealthTag);
	
	if (AEnemyAIController* EnemyCont = Cast<AEnemyAIController>(GetController()))
	{
		EnemyCont->PoolAcquired();
	}
	
	SpawnDefaultController();
}

void AEnemyBaseCharacter::OnReleased_Implementation()
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &AEnemyBaseCharacter::HandleMontageNotifyBegin);
		}
	}
	
	if (AEnemyAIController* AIController = Cast<AEnemyAIController>(GetController()))
	{
		AIController->PoolReleased();
	}
}