#include "UpgradeSubsystem.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "StatUpgradeRow.h"
#include "UpgradeSettings.h"
#include "Engine/DataTable.h"

int32 UUpgradeSubsystem::GetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability) const
{
	if (!Ability) return 0;

	const int32 Saved = ReadLevel(LocalPlayer, Loadout, Ability->bSharedAcrossHeroes, EUpgradeKind::Ability, Ability->GetUpgradeId(), Ability->GetStartingLevel());
	return Ability->ClampLevel(Saved);
}

bool UUpgradeSubsystem::SetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability, const int32 Level)
{
	if (!Ability) return false;

	const int32 NewLevel = Ability->ClampLevel(Level);
	if (NewLevel == GetAbilityLevel(LocalPlayer, Loadout, Ability)) return false;

	return WriteLevel(LocalPlayer, Loadout, Ability->bSharedAcrossHeroes, EUpgradeKind::Ability, Ability->GetUpgradeId(), NewLevel);
}

bool UUpgradeSubsystem::IncreaseAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability)
{
	if (!Ability) return false;

	const int32 Current = GetAbilityLevel(LocalPlayer, Loadout, Ability);
	return Current < Ability->GetMaxLevel() && SetAbilityLevel(LocalPlayer, Loadout, Ability, Current + 1);
}

TArray<FName> UUpgradeSubsystem::GetStatUpgradeIds()
{
	const UDataTable* Table = GetDefault<UUpgradeSettings>()->StatUpgradeTable.LoadSynchronous();
	return Table ? Table->GetRowNames() : TArray<FName>();
}

int32 UUpgradeSubsystem::GetStatMaxRank(const FName Upgrade)
{
	const FStatUpgradeRow* Row = FindStatRow(Upgrade);
	return Row ? Row->GetMaxRank() : 0;
}

bool UUpgradeSubsystem::GetStatUpgrade(const FName Upgrade, FStatUpgradeRow& OutRow)
{
	const FStatUpgradeRow* Row = FindStatRow(Upgrade);
	if (!Row) return false;

	OutRow = *Row;
	return true;
}

int32 UUpgradeSubsystem::GetStatRank(ULocalPlayer* LocalPlayer, const FName Upgrade, const ULoadout* Hero) const
{
	const FStatUpgradeRow* Row = FindStatRow(Upgrade);
	if (!Row) return 0;

	const int32 Saved = ReadLevel(LocalPlayer, Hero, Row->bSharedAcrossHeroes, EUpgradeKind::Stat, Upgrade, 0);
	return FMath::Clamp(Saved, 0, Row->GetMaxRank());
}

bool UUpgradeSubsystem::SetStatRank(ULocalPlayer* LocalPlayer, const FName Upgrade, const int32 Rank, const ULoadout* Hero)
{
	const FStatUpgradeRow* Row = FindStatRow(Upgrade);
	if (!Row) return false;

	const int32 NewRank = FMath::Clamp(Rank, 0, Row->GetMaxRank());
	if (NewRank == GetStatRank(LocalPlayer, Upgrade, Hero)) return false;

	return WriteLevel(LocalPlayer, Hero, Row->bSharedAcrossHeroes, EUpgradeKind::Stat, Upgrade, NewRank);
}

bool UUpgradeSubsystem::IncreaseStatRank(ULocalPlayer* LocalPlayer, const FName Upgrade, const ULoadout* Hero)
{
	const int32 Current = GetStatRank(LocalPlayer, Upgrade, Hero);
	return Current < GetStatMaxRank(Upgrade) && SetStatRank(LocalPlayer, Upgrade, Current + 1, Hero);
}

FUpgradeLevels UUpgradeSubsystem::GetHeroUpgrades(ULocalPlayer* LocalPlayer, const ULoadout* Hero) const
{
	FUpgradeLevels Levels;

	const UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	if (!Save) return Levels;

	if (const FUpgradeLevels* HeroLevels = Hero ? Save->Profile.HeroUpgrades.Find(Hero->GetProgressionId()) : nullptr) Levels.Abilities = HeroLevels->Abilities;
	Levels.Abilities.Append(Save->Profile.SharedUpgrades.Abilities);

	for (const FName Upgrade : GetStatUpgradeIds())
	{
		if (const int32 Rank = GetStatRank(LocalPlayer, Upgrade, Hero)) Levels.Stats.Add(Upgrade, Rank);
	}
	return Levels;
}

void UUpgradeSubsystem::ApplyStatUpgrades(const TMap<FName, int32>& StatRanks, UStatisticsComponent* Stats, const UObject* Source)
{
	if (!Stats) return;
	Stats->RemoveAllFromSource(Source);

	for (const auto& Pair : StatRanks)
	{
		const FStatUpgradeRow* Row = FindStatRow(Pair.Key);
		const int32 Rank = Row ? FMath::Clamp(Pair.Value, 0, Row->GetMaxRank()) : 0;
		if (Rank <= 0) continue;

		for (const auto& Modifier : Row->ModifiersPerRank)
		{
			FStatModifier Total = Modifier.Value;
			Total.Value *= Rank;
			Stats->AddModifier(Modifier.Key, Total, Source);
		}
	}
}

UPlayerProfileSaveGame* UUpgradeSubsystem::GetProfile(ULocalPlayer* LocalPlayer) const
{
	const UPlayerProfileSubsystem* Profiles = UGameInstance::GetSubsystem<UPlayerProfileSubsystem>(GetGameInstance());
	return Profiles && LocalPlayer ? Profiles->GetProfile(LocalPlayer) : nullptr;
}

int32 UUpgradeSubsystem::ReadLevel(ULocalPlayer* LocalPlayer, const ULoadout* Hero, const bool bShared, const EUpgradeKind Kind, const FName Id, const int32 Fallback) const
{
	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	FUpgradeLevels* Levels = Save ? FindLevels(Save->Profile, Hero, bShared, false) : nullptr;
	const int32* Level = Levels ? GetMap(*Levels, Kind).Find(Id) : nullptr;
	return Level ? *Level : Fallback;
}

bool UUpgradeSubsystem::WriteLevel(ULocalPlayer* LocalPlayer, const ULoadout* Hero, const bool bShared, const EUpgradeKind Kind, const FName Id, const int32 Level)
{
	const UPlayerProfileSubsystem* Profiles = UGameInstance::GetSubsystem<UPlayerProfileSubsystem>(GetGameInstance());
	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	if (!Profiles || !Save || (!bShared && !Hero)) return false;

	FPlayerProfileData& Profile = Save->Profile;
	const FUpgradeLevels SharedBefore = Profile.SharedUpgrades;
	const TMap<FName, FUpgradeLevels> HeroBefore = Profile.HeroUpgrades;

	GetMap(*FindLevels(Profile, Hero, bShared, true), Kind).Add(Id, Level);

	if (!Profiles->SaveProfile(LocalPlayer))
	{
		Profile.SharedUpgrades = SharedBefore;
		Profile.HeroUpgrades = HeroBefore;
		return false;
	}

	OnUpgradeLevelChanged.Broadcast(LocalPlayer, Id, Level);
	return true;
}

FUpgradeLevels* UUpgradeSubsystem::FindLevels(FPlayerProfileData& Profile, const ULoadout* Hero, const bool bShared, const bool bCreate)
{
	if (bShared) return &Profile.SharedUpgrades;
	if (!Hero) return nullptr;

	const FName HeroId = Hero->GetProgressionId();
	return bCreate ? &Profile.HeroUpgrades.FindOrAdd(HeroId) : Profile.HeroUpgrades.Find(HeroId);
}

TMap<FName, int32>& UUpgradeSubsystem::GetMap(FUpgradeLevels& Levels, const EUpgradeKind Kind)
{
	return Kind == EUpgradeKind::Ability ? Levels.Abilities : Levels.Stats;
}

const FStatUpgradeRow* UUpgradeSubsystem::FindStatRow(const FName Upgrade)
{
	const UDataTable* Table = GetDefault<UUpgradeSettings>()->StatUpgradeTable.LoadSynchronous();
	return Table && !Upgrade.IsNone() ? Table->FindRow<FStatUpgradeRow>(Upgrade, TEXT("UpgradeSubsystem"), false) : nullptr;
}
