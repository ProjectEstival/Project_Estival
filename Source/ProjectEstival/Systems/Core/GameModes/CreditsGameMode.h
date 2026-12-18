#pragma once

#include "GameFramework/GameModeBase.h"
#include "CoreMinimal.h"

#include "CreditsGameMode.generated.h"

UCLASS()
class PROJECTESTIVAL_API ACreditsGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;

	/** Leaves the credits. Called when they end or when a player holds skip. */
	UFUNCTION(BlueprintCallable, Category = "Credits")
	void FinishCredits();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Credits")
	TSoftObjectPtr<UWorld> FallbackMap;

	/** Stand-in until the real credits call FinishCredits. 0 doesn't start a timer. */
	UPROPERTY(EditDefaultsOnly, Category = "Credits", meta = (ClampMin = "0", Units = "s"))
	float CreditsLength = 10.f;

private:
	bool bFinished = false;
};
