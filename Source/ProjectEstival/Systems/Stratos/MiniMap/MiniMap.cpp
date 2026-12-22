// Fill out your copyright notice in the Description page of Project Settings.


#include "Systems/Stratos/MiniMap/MiniMap.h"
#include "Blueprint/UserWidget.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"



// Sets default values
AMiniMap::AMiniMap()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	
	MinimapCamera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("MinimapCamera"));
	MinimapCamera->SetupAttachment(RootComponent);
	MinimapCamera->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	MinimapCamera->ProjectionType = ECameraProjectionMode::Orthographic;
	MinimapCamera->OrthoWidth = CameraWidth;
	MinimapCamera->CaptureSource = ESceneCaptureSource::SCS_BaseColor;
	MinimapCamera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	MinimapCamera->bCaptureEveryFrame = false;
	MinimapCamera->bCaptureOnMovement = false;

}

// Called when the game starts or when spawned
void AMiniMap::BeginPlay()
{
	Super::BeginPlay();
	
	
	if (MinimapCamera)
	{
		if (RenderTarget)
		{
			MinimapCamera->TextureTarget = RenderTarget;
		}
		MinimapCamera->OrthoWidth = CameraWidth;
		MinimapCamera->SetWorldRotation(FRotator(-90.f, CameraYaw, 0.f));
	}

	if (bHideFromMainCamera)
	{
		RefreshMinimap();
	}
}

// Called every frame
void AMiniMap::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	
	if (bEnableStandaloneTestMode)
	{
		if (UWorld* World = GetWorld())
		{
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				if (PC->IsLocalController() && PC->WasInputKeyJustPressed(EKeys::Tab))
				{
					ToggleMinimap();
				}
			}
		}
	}

	if (!bIsMapOpen || !MinimapCamera)
	{
		return;
	}

	UpdateCameraTransform();
	MinimapCamera->CaptureScene();
}

void AMiniMap::SetMinimapOpen(bool bOpen)
{
	bIsMapOpen = bOpen;
    
    	if (bEnableStandaloneTestMode && MinimapWidgetClass)
    	{
    		if (!TestMinimapWidget)
    		{
    			if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    			{
    				if (PC->IsLocalController())
    				{
    					TestMinimapWidget = CreateWidget<UUserWidget>(PC, MinimapWidgetClass);
    					if (TestMinimapWidget)
    					{
    						TestMinimapWidget->AddToViewport(10);
    						TestMinimapWidget->SetVisibility(ESlateVisibility::Collapsed);
    					}
    				}
    			}
    		}
    
    		if (TestMinimapWidget)
    		{
    			TestMinimapWidget->SetVisibility(
    				bIsMapOpen
    					? ESlateVisibility::HitTestInvisible
    					: ESlateVisibility::Collapsed);
    		}
    	}
    
    	if (bIsMapOpen && MinimapCamera)
    	{
    		if (RenderTarget && MinimapCamera->TextureTarget != RenderTarget)
    		{
    			MinimapCamera->TextureTarget = RenderTarget;
    		}
    
    		RefreshMinimap();
    		UpdateCameraTransform();
    		MinimapCamera->CaptureScene();
    	}
}

void AMiniMap::ToggleMinimap()
{
	SetMinimapOpen(!bIsMapOpen);
}

void AMiniMap::RefreshMinimap()
{
	UWorld* World = GetWorld();
	if (!World || !MinimapCamera)
	{
		return;
	}

	MinimapCamera->ClearShowOnlyComponents();

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* CurrentActor = *It;
		if (!CurrentActor || CurrentActor == this)
		{
			continue;
		}

		const TArray<UActorComponent*> TaggedComponents =
			CurrentActor->GetComponentsByTag(UPrimitiveComponent::StaticClass(), MinimapTag);

		for (UActorComponent* Comp : TaggedComponents)
		{
			if (UPrimitiveComponent* PrimComp = Cast<UPrimitiveComponent>(Comp))
			{
				if (bHideFromMainCamera && !PrimComp->bVisibleInSceneCaptureOnly)
				{
					PrimComp->bVisibleInSceneCaptureOnly = true;
					PrimComp->MarkRenderStateDirty();
				}

				MinimapCamera->ShowOnlyComponent(PrimComp);
			}
		}
	}
}

void AMiniMap::UpdateCameraTransform()
{
	FVector TargetLocation = FVector::ZeroVector;
	bool bFoundTarget = false;

	if (TargetFollow)
	{
		TargetLocation = TargetFollow->GetActorLocation();
		bFoundTarget = true;
	}
	else if (UWorld* World = GetWorld())
	{
		FVector LocationSum = FVector::ZeroVector;
		int32 PawnCount = 0;

		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APlayerController* PC = It->Get())
			{
				if (const APawn* PlayerPawn = PC->GetPawn())
				{
					LocationSum += PlayerPawn->GetActorLocation();
					++PawnCount;
				}
			}
		}

		if (PawnCount > 0)
		{
			TargetLocation = LocationSum / static_cast<float>(PawnCount);
			bFoundTarget = true;
		}
	}

	if (bFoundTarget)
	{
		SetActorLocation(FVector(TargetLocation.X, TargetLocation.Y, TargetLocation.Z + HeightOffset));
	}

	if (MinimapCamera)
	{
		MinimapCamera->OrthoWidth = CameraWidth;
		MinimapCamera->SetWorldRotation(FRotator(-90.f, CameraYaw, 0.f));
	}
}


