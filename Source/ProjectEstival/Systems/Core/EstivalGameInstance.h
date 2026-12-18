#pragma once

#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"
#include "Engine/GameInstance.h"
#include "CoreMinimal.h"

#include "EstivalGameInstance.generated.h"

class UInputPromptData;
class APlayerBase;
class UUserWidget;

UCLASS()
class PROJECTESTIVAL_API UEstivalGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	FActorPoolSettings GetActorPoolSettings(const TSubclassOf<AActor> ActorClass) const { return ActorPoolSettings.FindRef(ActorClass); }
	
	TSet<TSubclassOf<APlayerBase>> GetHeroClasses() const { return PlayerHeroes; }

	TSubclassOf<UUserWidget> GetLoadingScreenClass() const { return LoadingScreenClass; }

	/** Loads the credits. When they finish, they load ReturnMap. */
	UFUNCTION(BlueprintCallable, Category = "Credits")
	void OpenCredits(TSoftObjectPtr<UWorld> ReturnMap);

	TSoftObjectPtr<UWorld> GetCreditsReturnMap() const { return CreditsReturnMap; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input Prompts")
	TObjectPtr<UInputPromptData> InputPromptData;
	
protected:
	UPROPERTY(EditDefaultsOnly)
	TSet<TSubclassOf<APlayerBase>> PlayerHeroes;
	
	UPROPERTY(EditDefaultsOnly, meta = (MustImplement = "/Script/ProjectEstival.Poolable"))
	TMap<TSubclassOf<AActor>, FActorPoolSettings> ActorPoolSettings;

	// Shown on every level change and floor build.
	UPROPERTY(EditDefaultsOnly, Category = "Loading")
	TSubclassOf<UUserWidget> LoadingScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "Credits")
	TSoftObjectPtr<UWorld> CreditsMap;

private:
	TSoftObjectPtr<UWorld> CreditsReturnMap;
};
