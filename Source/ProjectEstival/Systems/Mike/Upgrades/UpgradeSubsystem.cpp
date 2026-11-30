#include "UpgradeSubsystem.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "StatUpgradeRow.h"
#include "UpgradeSettings.h"
#include "Engine/DataTable.h"

const FName UUpgradeSubsystem::SharedProgressionId(TEXT("Shared"));

int32 UUpgradeSubsystem::GetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability) const
{
	if (!Ability) return 0;

	const int32 Saved = ReadLevel(LocalPlayer, GetClassId(Loadout, Ability->bSharedAcrossHeroes), Ability->GetUpgradeId(), Ability->GetStartingLevel());
	return Ability->ClampLevel(Saved);
}

bool UUpgradeSubsystem::SetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability, const int32 Level)
{
	if (!Ability) return false;

	const int32 NewLevel = Ability->ClampLevel(Level);
	if (NewLevel == GetAbilityLevel(LocalPlayer, Loadout, Ability)) return false;

	return WriteLevel(LocalPlayer, GetClassId(Loadout, Ability->bSharedAcrossHeroes), Ability->GetUpgradeId(), NewLevel);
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

	const int32 Saved = ReadLevel(LocalPlayer, GetClassId(Hero, Row->bSharedAcrossHeroes), Upgrade, 0);
	return FMath::Clamp(Saved, 0, Row->GetMaxRank());
}

bool UUpgradeSubsystem::SetStatRank(ULocalPlayer* LocalPlayer, const FName Upgrade, const int32 Rank, const ULoadout* Hero)
{
	const FStatUpgradeRow* Row = FindStatRow(Upgrade);
	if (!Row) return false;

	const int32 NewRank = FMath::Clamp(Rank, 0, Row->GetMaxRank());
	if (NewRank == GetStatRank(LocalPlayer, Upgrade, Hero)) return false;

	return WriteLevel(LocalPlayer, GetClassId(Hero, Row->bSharedAcrossHeroes), Upgrade, NewRank);
}

bool UUpgradeSubsystem::IncreaseStatRank(ULocalPlayer* LocalPlayer, const FName Upgrade, const ULoadout* Hero)
{
	const int32 Current = GetStatRank(LocalPlayer, Upgrade, Hero);
	return Current < GetStatMaxRank(Upgrade) && SetStatRank(LocalPlayer, Upgrade, Current + 1, Hero);
}

TMap<FName, int32> UUpgradeSubsystem::GetAllLevels(ULocalPlayer* LocalPlayer, const ULoadout* Loadout) const
{
	TMap<FName, int32> Levels;

	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	if (!Save) return Levels;

	if (Loadout) AddClassLevels(Save->Profile, Loadout->GetProgressionId(), Levels);
	AddClassLevels(Save->Profile, SharedProgressionId, Levels);
	return Levels;
}

UPlayerProfileSaveGame* UUpgradeSubsystem::GetProfile(ULocalPlayer* LocalPlayer) const
{
	const UPlayerProfileSubsystem* Profiles = UGameInstance::GetSubsystem<UPlayerProfileSubsystem>(GetGameInstance());
	return Profiles && LocalPlayer ? Profiles->GetProfile(LocalPlayer) : nullptr;
}

int32 UUpgradeSubsystem::ReadLevel(ULocalPlayer* LocalPlayer, const FName ClassId, const FName UpgradeId, const int32 Fallback) const
{
	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	const FProfileUpgradeData* Data = Save ? FindUpgrade(Save->Profile, ClassId, UpgradeId) : nullptr;
	return Data ? Data->UpgradeLevel : Fallback;
}

bool UUpgradeSubsystem::WriteLevel(ULocalPlayer* LocalPlayer, const FName ClassId, const FName UpgradeId, const int32 Level)
{
	const UPlayerProfileSubsystem* Profiles = UGameInstance::GetSubsystem<UPlayerProfileSubsystem>(GetGameInstance());
	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	if (!Profiles || !Save || ClassId.IsNone()) return false;

	const TArray<FClassProgressionData> Before = Save->Profile.ClassProgressions;

	FProfileUpgradeData& Data = FindOrAddUpgrade(Save->Profile, ClassId, UpgradeId);
	Data.UpgradeLevel = Level;
	Data.bUnlocked = Level > 0;

	if (!Profiles->SaveProfile(LocalPlayer))
	{
		Save->Profile.ClassProgressions = Before;
		return false;
	}

	OnUpgradeLevelChanged.Broadcast(LocalPlayer, UpgradeId, Level);
	return true;
}

FName UUpgradeSubsystem::GetClassId(const ULoadout* Loadout, const bool bSharedAcrossHeroes)
{
	if (bSharedAcrossHeroes) return SharedProgressionId;
	return Loadout ? Loadout->GetProgressionId() : NAME_None;
}

void UUpgradeSubsystem::ApplyStatUpgrades(const TMap<FName, int32>& Levels, UStatisticsComponent* Stats, const UObject* Source)
{
	if (!Stats) return;
	Stats->RemoveAllFromSource(Source);

	for (const auto& Pair : Levels)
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

const FStatUpgradeRow* UUpgradeSubsystem::FindStatRow(const FName Upgrade)
{
	const UDataTable* Table = GetDefault<UUpgradeSettings>()->StatUpgradeTable.LoadSynchronous();
	return Table && !Upgrade.IsNone() ? Table->FindRow<FStatUpgradeRow>(Upgrade, TEXT("UpgradeSubsystem"), false) : nullptr;
}

void UUpgradeSubsystem::AddClassLevels(FPlayerProfileData& Profile, const FName ClassId, TMap<FName, int32>& OutLevels)
{
	const FClassProgressionData* Class = FindClass(Profile, ClassId);
	if (!Class) return;

	for (const FProfileUpgradeData& Upgrade : Class->Upgrades)
	{
		OutLevels.Add(Upgrade.UpgradeId, Upgrade.UpgradeLevel);
	}
}

FClassProgressionData* UUpgradeSubsystem::FindClass(FPlayerProfileData& Profile, const FName ClassId)
{
	for (FClassProgressionData& Class : Profile.ClassProgressions)
	{
		if (Class.ClassId == ClassId) return &Class;
	}

	return nullptr;
}

FProfileUpgradeData* UUpgradeSubsystem::FindUpgrade(FPlayerProfileData& Profile, const FName ClassId, const FName UpgradeId)
{
	if (ClassId.IsNone()) return nullptr;

	FClassProgressionData* Class = FindClass(Profile, ClassId);
	if (!Class) return nullptr;

	for (FProfileUpgradeData& Upgrade : Class->Upgrades)
	{
		if (Upgrade.UpgradeId == UpgradeId) return &Upgrade;
	}

	return nullptr;
}

FProfileUpgradeData& UUpgradeSubsystem::FindOrAddUpgrade(FPlayerProfileData& Profile, const FName ClassId, const FName UpgradeId)
{
	if (FProfileUpgradeData* Existing = FindUpgrade(Profile, ClassId, UpgradeId)) return *Existing;

	FClassProgressionData* Class = FindClass(Profile, ClassId);
	if (!Class)
	{
		FClassProgressionData NewClass;
		NewClass.ClassId = ClassId;
		Profile.ClassProgressions.Add(NewClass);
		Class = &Profile.ClassProgressions.Last();
	}

	FProfileUpgradeData NewUpgrade;
	NewUpgrade.UpgradeId = UpgradeId;
	Class->Upgrades.Add(NewUpgrade);
	return Class->Upgrades.Last();
}
