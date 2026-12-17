// Fill out your copyright notice in the Description page of Project Settings.


#include "EstivalGameInstance.h"

#include "Systems/Dimitris/LevelLoadingSubsystem.h"
#include "Systems/Maria/EstivalLogWrapper.h"

void UEstivalGameInstance::OpenCredits(const TSoftObjectPtr<UWorld> ReturnMap)
{
	if (CreditsMap.IsNull())
	{
		ELog::Gameplay.Warn("No CreditsMap set, staying here.");
		return;
	}

	CreditsReturnMap = ReturnMap;
	GetSubsystem<ULevelLoadingSubsystem>()->LoadLevelByReference(CreditsMap);
}