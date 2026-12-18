#include "CreditsGameMode.h"

#include "Systems/Core/EstivalGameInstance.h"
#include "Systems/Dimitris/LevelLoadingSubsystem.h"
#include "TimerManager.h"
#include "Systems/Maria/EstivalLogWrapper.h"

void ACreditsGameMode::StartPlay()
{
	Super::StartPlay();

	if (CreditsLength > 0.f)
	{
		FTimerHandle CreditsTimer;
		GetWorldTimerManager().SetTimer(CreditsTimer, this, &ACreditsGameMode::FinishCredits, CreditsLength);
	}
}

void ACreditsGameMode::FinishCredits()
{
	if (bFinished) return;
	bFinished = true;

	const UEstivalGameInstance* GameInstance = GetGameInstance<UEstivalGameInstance>();
	TSoftObjectPtr<UWorld> ReturnMap = GameInstance ? GameInstance->GetCreditsReturnMap() : TSoftObjectPtr<UWorld>();
	if (ReturnMap.IsNull()) ReturnMap = FallbackMap;

	if (ReturnMap.IsNull())
	{
		ELog::Gameplay.Warn("No map to return to, staying here.");
		return;
	}

	GetGameInstance()->GetSubsystem<ULevelLoadingSubsystem>()->LoadLevelByReference(ReturnMap);
}

bool ACreditsGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	return false;
}
