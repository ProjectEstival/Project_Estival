#include "Systems/Dimitris/LevelLoadingSubsystem.h"

#include "Systems/Core/GameModes/DungeonGameMode.h"
#include "UObject/UObjectGlobals.h"
#include "GameFramework/GameModeBase.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

void ULevelLoadingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ULevelLoadingSubsystem::HandleWorldInitialization);

    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULevelLoadingSubsystem::HandlePostLoadMap);

    FWorldDelegates::OnSeamlessTravelStart.AddUObject(this, &ULevelLoadingSubsystem::HandleSeamlessTravelStart);

    FWorldDelegates::OnSeamlessTravelTransition.AddUObject(this, &ULevelLoadingSubsystem::HandleSeamlessTravelTransition);

    LoadingTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULevelLoadingSubsystem::UpdateLoadingProgress));
}

void ULevelLoadingSubsystem::Deinitialize()
{
    UnbindDungeonGameMode();

    FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    FWorldDelegates::OnSeamlessTravelStart.RemoveAll(this);
    FWorldDelegates::OnSeamlessTravelTransition.RemoveAll(this);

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

        bIsLoading = false;
        bIsMapTravel = false;
        TargetMapPackage.Reset();
        LastReportedProgress = 0.0f;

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

    if (bIsMapTravel)
    {
        return;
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

    BeginLoading();
}

void ULevelLoadingSubsystem::HandleSeamlessTravelTransition(UWorld* World)
{
    if (!World || World->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    if (!bIsMapTravel)
    {
        return;
    }

    const float Progress = LastReportedProgress < 0.25f ? 0.25f : 0.75f;

    if (Progress > LastReportedProgress)
    {
        LastReportedProgress = Progress;
        OnLoadingProgress.Broadcast(Progress);
    }
}

bool ULevelLoadingSubsystem::UpdateLoadingProgress(float DeltaTime)
{
    if (!bIsMapTravel || TargetMapPackage.IsEmpty())
    {
        return true;
    }

    UWorld* World = GetGameInstance()->GetWorld();

    if (World && !World->IsInSeamlessTravel())
    {
        const FString CurrentMap = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());

        if (CurrentMap == TargetMapPackage)
        {
            bIsMapTravel = false;
            TargetMapPackage.Reset();

            BindDungeonGameMode(World);

            if (!DungeonGameMode.IsValid() || DungeonGameMode->GetPhase() != EDungeonPhase::LoadingFloor)
            {
                FinishLoading();
            }
        }
    }

    return true;
}