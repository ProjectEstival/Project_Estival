#include "LevelLoadingSubsystem.h"

#include "Systems/Core/GameModes/DungeonGameMode.h"
#include "UObject/UObjectGlobals.h"
#include "GameFramework/GameModeBase.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "UObject/Package.h"
#include "Engine/GameViewportClient.h"
#include "Blueprint/UserWidget.h"
#include "Systems/Core/EstivalGameInstance.h"

void ULevelLoadingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ULevelLoadingSubsystem::HandleWorldInitialization);

    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULevelLoadingSubsystem::HandlePostLoadMap);

    FWorldDelegates::OnSeamlessTravelStart.AddUObject(this, &ULevelLoadingSubsystem::HandleSeamlessTravelStart);

    if (GEngine) GEngine->OnTravelFailure().AddUObject(this, &ULevelLoadingSubsystem::HandleTravelFailure);

    LoadingTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULevelLoadingSubsystem::UpdateLoadingProgress));
}

void ULevelLoadingSubsystem::Deinitialize()
{
    UnbindDungeonGameMode();
    HideLoadingScreen();

    FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    FWorldDelegates::OnSeamlessTravelStart.RemoveAll(this);

    if (GEngine) GEngine->OnTravelFailure().RemoveAll(this);

    FTSTicker::GetCoreTicker().RemoveTicker(LoadingTickerHandle);

    Super::Deinitialize();
}

void ULevelLoadingSubsystem::HandleWorldInitialization(const UWorld::FActorsInitializedParams& Params)
{
    UWorld* World = Params.World;

    if (!World || !World->IsGameWorld())
    {
        return;
    }

    if (World->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    BindDungeonGameMode(World);
}

void ULevelLoadingSubsystem::BindDungeonGameMode(UWorld* World)
{
    if (!World)
    {
        return;
    }

    ADungeonGameMode* Dungeon = World->GetAuthGameMode<ADungeonGameMode>();

    if (DungeonGameMode.Get() == Dungeon)
    {
        return;
    }

    UnbindDungeonGameMode();

    if (!Dungeon)
    {
        return;
    }

    DungeonGameMode = Dungeon;

    Dungeon->OnFloorLoading.AddUniqueDynamic(this, &ULevelLoadingSubsystem::HandleFloorLoading);

    Dungeon->OnFloorStarted.AddUniqueDynamic(this, &ULevelLoadingSubsystem::HandleFloorStarted);
}

void ULevelLoadingSubsystem::UnbindDungeonGameMode()
{
    if (ADungeonGameMode* Dungeon = DungeonGameMode.Get())
    {
        Dungeon->OnFloorLoading.RemoveDynamic(this, &ULevelLoadingSubsystem::HandleFloorLoading);

        Dungeon->OnFloorStarted.RemoveDynamic(this, &ULevelLoadingSubsystem::HandleFloorStarted);
    }

    DungeonGameMode.Reset();
}

void ULevelLoadingSubsystem::HandleFloorLoading(int32 Floor)
{
    BeginLoading();
}

void ULevelLoadingSubsystem::HandleFloorStarted(int32 Floor)
{
    if (!bIsMapTravel)
    {
        FinishLoading();
    }
}

void ULevelLoadingSubsystem::BeginLoading()
{
    if (bIsLoading)
    {
        return;
    }

    bIsLoading = true;
    LastReportedProgress = 0.0f;

    ShowLoadingScreen();

    OnLoadingStarted.Broadcast();
    OnLoadingProgress.Broadcast(0.0f);
}

void ULevelLoadingSubsystem::FinishLoading()
{
    if (!bIsLoading)
    {
        return;
    }

    bIsLoading = false;
    LastReportedProgress = 1.0f;

    OnLoadingProgress.Broadcast(1.0f);
    OnLoadingFinished.Broadcast();

    HideLoadingScreen();
}

void ULevelLoadingSubsystem::ShowLoadingScreen()
{
    const UEstivalGameInstance* GameInstance = Cast<UEstivalGameInstance>(GetGameInstance());
    UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();

    if (!GameInstance || !Viewport || !GameInstance->GetLoadingScreenClass())
    {
        return;
    }

    if (!LoadingScreenWidget)
    {
        // Owned by the game instance so it outlives every level.
        LoadingScreenWidget = CreateWidget<UUserWidget>(GetGameInstance(), GameInstance->GetLoadingScreenClass());
    }

    if (!LoadingScreenWidget || LoadingScreenSlate.IsValid())
    {
        return;
    }

    LoadingScreenSlate = LoadingScreenWidget->TakeWidget();
    Viewport->AddViewportWidgetContent(LoadingScreenSlate.ToSharedRef(), 1000);
}

void ULevelLoadingSubsystem::HideLoadingScreen()
{
    UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();

    if (Viewport && LoadingScreenSlate.IsValid())
    {
        Viewport->RemoveViewportWidgetContent(LoadingScreenSlate.ToSharedRef());
    }

    LoadingScreenSlate.Reset();
}

void ULevelLoadingSubsystem::LoadLevelByReference(TSoftObjectPtr<UWorld> Level)
{
    if (Level.IsNull())
    {
        UE_LOG(LogTemp, Error, TEXT("LevelLoadingSubsystem: No level given."));
        return;
    }

    LoadLevel(FName(*Level.GetLongPackageName()));
}

void ULevelLoadingSubsystem::LoadLevel(FName LevelName)
{
    if (bIsLoading || LevelName.IsNone())
    {
        return;
    }

    UWorld* World = GetGameInstance()->GetWorld();

    if (!World || World->IsInSeamlessTravel())
    {
        return;
    }

    AGameModeBase* GameMode = World->GetAuthGameMode();

    if (!GameMode)
    {
        return;
    }

    FString MapPath = LevelName.ToString();

    if (!FPackageName::IsValidLongPackageName(MapPath) || !FPackageName::DoesPackageExist(MapPath))
    {
        if (!FPackageName::SearchForPackageOnDisk(MapPath, &MapPath))
        {
            UE_LOG(LogTemp, Error, TEXT("LevelLoadingSubsystem: Map not found: %s"), *LevelName.ToString());

            return;
        }
    }

    const bool bPreviousSeamlessTravel = GameMode->bUseSeamlessTravel;

    GameMode->bUseSeamlessTravel = true;

    BeginLoading();

    if (!World->ServerTravel(MapPath, true))
    {
        GameMode->bUseSeamlessTravel = bPreviousSeamlessTravel;

        bIsMapTravel = false;
        TargetMapPackage.Reset();

        FinishLoading();

        UE_LOG(LogTemp, Error, TEXT("LevelLoadingSubsystem: Seamless Travel failed."));
    }
}

void ULevelLoadingSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
    if (!LoadedWorld || LoadedWorld->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    BindDungeonGameMode(LoadedWorld);

    bIsMapTravel = false;
    TargetMapPackage.Reset();

    if (bIsLoading && LastReportedProgress < MapLoadShare)
    {
        LastReportedProgress = MapLoadShare;
        OnLoadingProgress.Broadcast(MapLoadShare);
    }

    if (DungeonGameMode.IsValid() && DungeonGameMode->GetPhase() == EDungeonPhase::LoadingFloor)
    {
        return;
    }

    FinishLoading();
}

void ULevelLoadingSubsystem::HandleSeamlessTravelStart(UWorld* World, const FString& URL)
{
    if (!World || World->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    TargetMapPackage = URL;

    int32 OptionsIndex;

    if (TargetMapPackage.FindChar('?', OptionsIndex))
    {
        TargetMapPackage = TargetMapPackage.Left(OptionsIndex);
    }

    TargetMapPackage = UWorld::RemovePIEPrefix(TargetMapPackage);

    bIsMapTravel = true;
    LastReportedProgress = 0.0f;
    MaxAsyncPackages = 0;

    BeginLoading();
}

void ULevelLoadingSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString)
{
    if (World && World->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    bIsMapTravel = false;
    TargetMapPackage.Reset();

    FinishLoading();
}

// Fills the bar while the map loads.
bool ULevelLoadingSubsystem::UpdateLoadingProgress(float DeltaTime)
{
    if (!bIsMapTravel || TargetMapPackage.IsEmpty())
    {
        return true;
    }

    const int32 Loading = GetNumAsyncPackages();
    MaxAsyncPackages = FMath::Max(MaxAsyncPackages, Loading);

    if (MaxAsyncPackages <= 0)
    {
        return true;
    }

    const float Progress = MapLoadShare * (1.0f - static_cast<float>(Loading) / MaxAsyncPackages);

    if (Progress > LastReportedProgress)
    {
        LastReportedProgress = Progress;
        OnLoadingProgress.Broadcast(Progress);
    }

    return true;
}