
#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LevelLoadingSubsystem.generated.h"

class ADungeonGameMode;
class UUserWidget;
class SWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLoadingStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLoadingFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnLoadingProgress, float, Progress);

UCLASS()
class PROJECTESTIVAL_API ULevelLoadingSubsystem
	: public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable, Category="Level Loading")
	FOnLoadingStarted OnLoadingStarted;

	UPROPERTY(BlueprintAssignable, Category="Level Loading")
	FOnLoadingFinished OnLoadingFinished;

	UPROPERTY(BlueprintAssignable, Category="Level Loading")
	FOnLoadingProgress OnLoadingProgress;

	UFUNCTION(BlueprintCallable, Category="Level Loading")
	void LoadLevel(FName LevelName);

	UFUNCTION(BlueprintCallable, Category="Level Loading")
	void LoadLevelByReference(TSoftObjectPtr<UWorld> Level);

	UFUNCTION(BlueprintPure, Category="Level Loading")
	bool IsLoading() const { return bIsLoading; }

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

private:

	void HandleWorldInitialization(const UWorld::FActorsInitializedParams& Params);

	void BindDungeonGameMode(UWorld* World);

	void UnbindDungeonGameMode();

	void HandlePostLoadMap(UWorld* LoadedWorld);

	UFUNCTION()
	void HandleFloorLoading(int32 Floor);

	UFUNCTION()
	void HandleFloorStarted(int32 Floor);

	void BeginLoading();
	void FinishLoading();

	void ShowLoadingScreen();
	void HideLoadingScreen();

	UPROPERTY()
	TObjectPtr<UUserWidget> LoadingScreenWidget;

	TSharedPtr<SWidget> LoadingScreenSlate;

	TWeakObjectPtr<ADungeonGameMode> DungeonGameMode;

	bool bIsLoading = false;
	
	void HandleSeamlessTravelStart(
	UWorld* World, const FString& URL);

	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);

	bool UpdateLoadingProgress(float DeltaTime);

	FTSTicker::FDelegateHandle LoadingTickerHandle;

	FString TargetMapPackage;

	bool bIsMapTravel = false;

	float LastReportedProgress = 0.0f;

	static constexpr float MapLoadShare = 0.8f;

	// Most files seen loading during this travel.
	int32 MaxAsyncPackages = 0;
};
