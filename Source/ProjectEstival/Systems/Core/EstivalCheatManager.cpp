// Fill out your copyright notice in the Description page of Project Settings.


#include "EstivalCheatManager.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Systems/Core/TagDefinitions.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "Systems/Core/GameModes/DungeonGameMode.h"
#include "Systems/Dimitris/CurrencySubsystem.h"
#include "Systems/Dimitris/CurrencyTypes.h"
#include "Systems/Maria/EstivalLogWrapper.h"
#include "Systems/Maria/Vendor System/Vendor.h"
#include "Systems/Mike/Combat/ResourceComponent.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Systems/Mike/Combat/Loadouts/LoadoutComponent.h"
#include "Systems/Stratos/Healing Room/HealingFountain.h"

constexpr float BigNumberYeah = 676767.f;

void UEstivalCheatManager::God()
{
	bGodMode = !bGodMode;

	for (APlayerBase* Hero : GetHeroes())
	{
		Hero->SetCanBeDamaged(!bGodMode);
	}

	ELog::Gameplay.Warn("God mode %s", bGodMode ? "on" : "off");
}

void UEstivalCheatManager::KillAllEnemies() const
{
	const TArray<APlayerBase*> Heroes = GetHeroes();
	if (Heroes.IsEmpty()) return;

	TArray<AEstivalBaseCharacter*> Enemies;
	for (AEstivalBaseCharacter* Character : TActorRange<AEstivalBaseCharacter>(GetWorld()))
	{
		if (!Character->IsAlive() || Character->IsHidden()) continue;
		if (Heroes[0]->GetTeamAttitudeTowards(*Character) == ETeamAttitude::Hostile) Enemies.Add(Character);
	}

	for (AEstivalBaseCharacter* Enemy : Enemies)
	{
		Kill(Enemy);
	}

	ELog::Gameplay.Warn("Killed %d enemies", Enemies.Num());
}

void UEstivalCheatManager::Wipe() const
{
	for (APlayerBase* Hero : GetHeroes()) Kill(Hero);
}

void UEstivalCheatManager::WipeCompanions() const
{
	for (APlayerBase* Hero : GetHeroes())
	{
		if (!Hero->IsPlayerControlled()) Kill(Hero);
	}
}

void UEstivalCheatManager::NoCooldowns()
{
	bNoCooldowns = !bNoCooldowns;

	for (const APlayerBase* Hero : GetHeroes())
	{
		ULoadoutComponent* Loadout = Hero->GetLoadout();
		if (!Loadout) continue;

		if (!bNoCooldowns)
		{
			Loadout->OnAbilityCommitted.RemoveDynamic(this, &UEstivalCheatManager::OnCommitCooldownReset);
			continue;
		}

		Loadout->OnAbilityCommitted.AddUniqueDynamic(this, &UEstivalCheatManager::OnCommitCooldownReset);
		
		if (const ULoadout* Setup = Loadout->GetLoadoutOrDefault())
		{
			for (const auto& Slot : Setup->Abilities)
			{
				Loadout->ReduceCooldown(Slot.Key, BigNumberYeah);
			}
		}
	}

	ELog::Gameplay.Warn("No cooldowns %s", bNoCooldowns ? "on" : "off");
}

void UEstivalCheatManager::Heal() const
{
	for (const APlayerBase* Hero : GetHeroes())
	{
		UResourceComponent* Resources = Hero->GetResources();
		if (Hero->IsAlive() && Resources) Resources->Fill(TagDefinitions::Stats_Resources_Health);
	}
}

void UEstivalCheatManager::GoToFloor(const int32 Floor) const
{
	ADungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<ADungeonGameMode>();
	if (!GameMode)
	{
		ELog::Gameplay.Warn("GoToFloor only works in the dungeon");
		return;
	}

	if (!GameMode->GoToFloor(Floor))
	{
		ELog::Gameplay.Warn("Can't go to floor %d: pick 1 to %d, and not while a floor is loading", Floor, GameMode->GetFloorCount());
	}
}

void UEstivalCheatManager::GiveCurrency(const FString& Storage, const int32 Amount) const
{
	const int64 StorageValue = StaticEnum<ECurrencyStorage>()->GetValueByNameString(Storage);
	if (StorageValue == INDEX_NONE)
	{
		ELog::Gameplay.Warn("Unknown currency storage %s: use Run or Permanent", Storage);
		return;
	}

	const ECurrencyStorage StorageType = static_cast<ECurrencyStorage>(StorageValue);
	UCurrencySubsystem* Subsystem = GetWorld()->GetGameInstance()->GetSubsystem<UCurrencySubsystem>();
	if (!Subsystem) return;

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ULocalPlayer* LocalPlayer = It->Get() ? It->Get()->GetLocalPlayer() : nullptr;
		if (!LocalPlayer) continue;

		Subsystem->AddCurrency(LocalPlayer, StorageType, Amount);
		ELog::Gameplay.Warn("Currency Amount = %d", Subsystem->GetCurrency(LocalPlayer, StorageType));
	}
}

void UEstivalCheatManager::WarpTo(const FString& Place) const
{
	static constexpr float WarpDistance = 500.f;
	static constexpr float WarpSpacing = 150.f;
	
	const TArray<APlayerBase*> Heroes = GetHeroes();
	if (Heroes.IsEmpty()) return;

	const AActor* Target = nullptr;

	if (Place.Equals(TEXT("Vendor"), ESearchCase::IgnoreCase)) Target = UGameplayStatics::GetActorOfClass(GetWorld(), AVendor::StaticClass());
	else if (Place.Equals(TEXT("Fountain"), ESearchCase::IgnoreCase)) Target = UGameplayStatics::GetActorOfClass(GetWorld(), AHealingFountain::StaticClass());
	else if (Place.Equals(TEXT("Boss"), ESearchCase::IgnoreCase))
	{
		const ADungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<ADungeonGameMode>();
		const AEstivalBaseCharacter* Boss = GameMode ? GameMode->GetBoss() : nullptr;

		if (Boss && Boss->IsAlive()) Target = Boss;
	}
	else
	{
		ELog::Gameplay.Warn("Unknown place %s: use Vendor, Fountain or Boss", Place);
		return;
	}

	if (!Target)
	{
		ELog::Gameplay.Warn("No %s on this floor", Place);
		return;
	}
	
	const FVector Forward = Target->GetActorForwardVector().GetSafeNormal2D();
	const FVector Front = Target->GetActorLocation() + Forward * WarpDistance;
	const FRotator Facing = (-Forward).Rotation();
	const FVector Right = Facing.RotateVector(FVector::RightVector);

	for (int32 i = 0; i < Heroes.Num(); i++)
	{
		const float Offset = (i - (Heroes.Num() - 1) / 2.f) * WarpSpacing;
		const FVector Location = Front + Right * Offset + FVector::UpVector * Heroes[i]->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		if (!Heroes[i]->TeleportTo(Location, Facing)) Heroes[i]->TeleportTo(Location, Facing, false, true);
	}
}

TArray<APlayerBase*> UEstivalCheatManager::GetHeroes() const
{
	if (const auto Mode = GetWorld()->GetAuthGameMode<ADungeonGameMode>()) return Mode->GetParty();
	
	TArray<APlayerBase*> Heroes;
	for (APlayerBase* Hero : TActorRange<APlayerBase>(GetWorld())) Heroes.Add(Hero);
	return Heroes;
}

void UEstivalCheatManager::Kill(AEstivalBaseCharacter* Character)
{
	UResourceComponent* Resources = Character->GetResources();
	if (Character->IsAlive() && Resources) Resources->SetCurrent(TagDefinitions::Stats_Resources_Health, 0.f);
}

void UEstivalCheatManager::OnCommitCooldownReset(const FGameplayTag Slot, UAbilityDefinition* Ability)
{
	for (const APlayerBase* Hero : GetHeroes())
	{
		if (ULoadoutComponent* Loadout = Hero->GetLoadout()) Loadout->ReduceCooldown(Slot, BigNumberYeah);
	}
}
