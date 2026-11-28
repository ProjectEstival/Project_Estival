// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "Systems/Dimitris/CurrencySubsystem.h"
#include "Systems/Dimitris/CurrencyTypes.h"
#include "Systems/Maria/EstivalLogWrapper.h"
#include "EstivalCheatManager.generated.h"

UCLASS()
class PROJECTESTIVAL_API UEstivalCheatManager : public UCheatManager
{
	GENERATED_BODY()
	
	UFUNCTION(Exec)
	void GiveRunCurrency(const int Amount) const
	{
		const APlayerController* PC = GetOuterAPlayerController();
		if (!PC) return;

		ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
		if (!LocalPlayer) return;

		UCurrencySubsystem* Subsystem = PC->GetGameInstance()->GetSubsystem<UCurrencySubsystem>();
		Subsystem->AddCurrency(LocalPlayer, ECurrencyStorage::Run, Amount);

		EstivalLogWrapper::Warning(ECat::Gameplay, FString::Printf(TEXT("Currency Amount = %d"),Subsystem->GetCurrency(LocalPlayer, ECurrencyStorage::Run)), 10.f);
	}
};
