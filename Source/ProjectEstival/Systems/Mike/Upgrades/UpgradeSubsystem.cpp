#include "UpgradeSubsystem.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"

const FName UUpgradeSubsystem::SharedProgressionId(TEXT("Shared"));

int32 UUpgradeSubsystem::GetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability) const
{
	if (!Ability) return 0;

	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	const FProfileUpgradeData* Data = Save ? FindUpgrade(Save->Profile, GetClassId(Loadout, Ability), Ability->GetUpgradeId()) : nullptr;
	return Data ? Ability->ClampLevel(Data->UpgradeLevel) : Ability->GetStartingLevel();
}

TMap<FName, int32> UUpgradeSubsystem::GetAllAbilityLevels(ULocalPlayer* LocalPlayer, const ULoadout* Loadout) const
{
	TMap<FName, int32> Levels;

	UPlayerProfileSaveGame* Save = GetProfile(LocalPlayer);
	if (!Save) return Levels;

	if (Loadout) AddClassLevels(Save->Profile, Loadout->GetProgressionId(), Levels);
	AddClassLevels(Save->Profile, SharedProgressionId, Levels);
	return Levels;
}

bool UUpgradeSubsystem::SetAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability, const int32 Level)
{
	if (!Ability) return false;

	const int32 NewLevel = Ability->ClampLevel(Level);
	if (NewLevel == GetAbilityLevel(LocalPlayer, Loadout, Ability)) return false;

	return WriteLevel(LocalPlayer, GetClassId(Loadout, Ability), Ability->GetUpgradeId(), NewLevel);
}

bool UUpgradeSubsystem::IncreaseAbilityLevel(ULocalPlayer* LocalPlayer, const ULoadout* Loadout, const UAbilityDefinition* Ability)
{
	if (!Ability) return false;

	const int32 Current = GetAbilityLevel(LocalPlayer, Loadout, Ability);
	return Current < Ability->GetMaxLevel() && SetAbilityLevel(LocalPlayer, Loadout, Ability, Current + 1);
}

UPlayerProfileSaveGame* UUpgradeSubsystem::GetProfile(ULocalPlayer* LocalPlayer) const
{
	const UPlayerProfileSubsystem* Profiles = UGameInstance::GetSubsystem<UPlayerProfileSubsystem>(GetGameInstance());
	return Profiles && LocalPlayer ? Profiles->GetProfile(LocalPlayer) : nullptr;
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

FName UUpgradeSubsystem::GetClassId(const ULoadout* Loadout, const UAbilityDefinition* Ability)
{
	if (Ability && Ability->bSharedAcrossHeroes) return SharedProgressionId;
	return Loadout ? Loadout->GetProgressionId() : NAME_None;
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
