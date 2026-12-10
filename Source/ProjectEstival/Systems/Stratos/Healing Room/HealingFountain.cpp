// Fill out your copyright notice in the Description page of Project Settings.


#include "HealingFountain.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Mike/Combat/ResourceComponent.h"
#include "Systems/Core/TagDefinitions.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"



AHealingFountain::AHealingFountain()
{
	PrimaryActorTick.bCanEverTick = false;

	FountainMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FountainMesh"));
	RootComponent = FountainMesh;
	FountainMesh->SetCollisionProfileName(TEXT("BlockAll"));

	WaterGlowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WaterGlowMesh"));
	WaterGlowMesh->SetupAttachment(RootComponent);
	WaterGlowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionBounds"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(180.0f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(RootComponent);
	GlowLight->SetLightColor(FLinearColor(0.2f, 0.9f, 0.7f));
	GlowLight->SetIntensity(3000.0f);
	GlowLight->SetAttenuationRadius(450.0f);
}

void AHealingFountain::BeginPlay()
{
	Super::BeginPlay();
}

bool AHealingFountain::CanInteract_Implementation(AActor* Interactor) const
{
	if (bIsUsed)
	{
		return false;
	}

	const AEstivalBaseCharacter* InteractorCharacter = Cast<AEstivalBaseCharacter>(Interactor);
	if (!InteractorCharacter || !InteractorCharacter->IsAlive())
	{
		return false;
	}

	if (!bAllowInteract && !DoesAnyPartyMemberNeedHealing(InteractorCharacter))
	{
		return false;
	}

	return true;
}

float AHealingFountain::GetHoldDuration_Implementation() const
{
	return HoldDuration;
}

bool AHealingFountain::TryInteract_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return false;
	}

	const AEstivalBaseCharacter* InteractorCharacter = Cast<AEstivalBaseCharacter>(Interactor);
	bIsUsed = true;

	const FGameplayTag& HealthTag = TagDefinitions::Stats_Resources_Health;

	for (TActorIterator<AEstivalBaseCharacter> It(GetWorld()); It; ++It)
	{
		AEstivalBaseCharacter* Member = *It;
		if (!IsValid(Member) || !Member->IsAlive())
		{
			continue;
		}

		const bool bSameTeam = (InteractorCharacter->GetGenericTeamId() != FGenericTeamId::NoTeam)
			&& (Member->GetGenericTeamId() == InteractorCharacter->GetGenericTeamId());
		const bool bFriendly = (InteractorCharacter->GetTeamAttitudeTowards(*Member) == ETeamAttitude::Friendly);

		if (!bSameTeam && !bFriendly)
		{
			continue;
		}

		UResourceComponent* Resources = Member->GetResources();
		if (Resources && Resources->HasResource(HealthTag))
		{
			const float CurrentHealth = Resources->GetFloat(HealthTag);
			const float MaxHealth = Resources->GetMax(HealthTag);

			if (CurrentHealth < MaxHealth)
			{
				Resources->Fill(HealthTag);
				UE_LOG(LogTemp, Log, TEXT("[%s] Healed [%s] from %.1f to %.1f"),
					*GetActorNameOrLabel(), *Member->GetActorNameOrLabel(), CurrentHealth, MaxHealth);
			}
			else
			{
				UE_LOG(LogTemp, Log, TEXT("[%s] [%s] is already at 100%% health (%.1f/%.1f)"),
					*GetActorNameOrLabel(), *Member->GetActorNameOrLabel(), CurrentHealth, MaxHealth);
			}
		}
	}

	if (WaterGlowMesh)
	{
		WaterGlowMesh->SetVisibility(false);
	}

	if (GlowLight)
	{
		GlowLight->SetVisibility(false);
	}

	if (InteractionSphere)
	{
		InteractionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (HealSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HealSound, GetActorLocation());
	}

	//OnFountainUsed();

	return true;
}

bool AHealingFountain::DoesAnyPartyMemberNeedHealing(const AEstivalBaseCharacter* InteractorCharacter) const
{
	if (!InteractorCharacter || !GetWorld())
	{
		return false;
	}

	const FGameplayTag& HealthTag = TagDefinitions::Stats_Resources_Health;

	for (TActorIterator<AEstivalBaseCharacter> It(GetWorld()); It; ++It)
	{
		const AEstivalBaseCharacter* Member = *It;
		if (!IsValid(Member) || !Member->IsAlive())
		{
			continue;
		}

		const bool bSameTeam = (InteractorCharacter->GetGenericTeamId() != FGenericTeamId::NoTeam)
			&& (Member->GetGenericTeamId() == InteractorCharacter->GetGenericTeamId());
		const bool bFriendly = (InteractorCharacter->GetTeamAttitudeTowards(*Member) == ETeamAttitude::Friendly);

		if (!bSameTeam && !bFriendly)
		{
			continue;
		}

		if (const UResourceComponent* Resources = Member->GetResources())
		{
			if (Resources->HasResource(HealthTag) && Resources->GetFloat(HealthTag) < Resources->GetMax(HealthTag))
			{
				return true;
			}
		}
	}

	return false;
}

void AHealingFountain::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
