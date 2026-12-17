// Fill out your copyright notice in the Description page of Project Settings.


#include "Systems/Core/Camera/EstivalSharedCamera.h"
#include "Engine/Engine.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Systems/Core/Camera/EstivalOffscreenBlipsWidget.h"
#include "Systems/Core/Audio/AudioManager.h"

// Sets default values
AEstivalSharedCamera::AEstivalSharedCamera()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	// fix to stop the camera lagging a frame behind 
 	PrimaryActorTick.TickGroup = TG_PostPhysics;
	
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("FocusPoint"));

	SharedAudioListener = CreateDefaultSubobject<USceneComponent>(TEXT("SharedAudioListener"));
	SharedAudioListener->SetupAttachment(RootComponent);
	SharedAudioListener->SetAbsolute(true, true, true);
	
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);	
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->TargetArmLength = MinDistance;
	
	// walls must not push the camera in front of players
	CameraBoom->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	
	// DistanceToFit treats FieldOfView as the horizontal angle so keep it horizontal on every screen shape
	// (the engine's default in DefaultEngine.ini keeps the vertical angle instead, from what I saw)
	Camera->bOverrideAspectRatioAxisConstraint = true;

}

// Called when the game starts or when spawned
void AEstivalSharedCamera::BeginPlay()
{
	Super::BeginPlay();
	AudioManager = UGameInstance::GetSubsystem<UAudioManager>(GetGameInstance());
	
	// disabling split screen
	UGameplayStatics::SetForceDisableSplitscreen(this, true);

	// Register the shared listener before configuring controller audio.
	if (AudioManager)
	{
		AudioManager->RegisterSharedAudioListener(SharedAudioListener);
	}
	
	for (FConstPlayerControllerIterator It = GetWorld()-> GetPlayerControllerIterator(); It; ++It)
	{
		TakeOverview(It->Get());
	}
	
	PostLoginHandle = FGameModeEvents::GameModePostLoginEvent.AddUObject(this, &AEstivalSharedCamera::HandlePostLogin);
	
	// starting camera already framed.
	UpdateCamera(0.f, true);
	
	// one BLIP WIDGET for the shared screen owned by player 1 
	APlayerController* FirstPlayer = UGameplayStatics::GetPlayerController(this, 0);
	if (OffscreenBlipsWidgetClass && FirstPlayer)
	{
		BlipsWidget = CreateWidget<UEstivalOffscreenBlipsWidget>(FirstPlayer, OffscreenBlipsWidgetClass);
		BlipsWidget->AddToViewport();
	}
}

// Called every frame
void AEstivalSharedCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateCamera(DeltaTime, false);
}

void AEstivalSharedCamera::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FGameModeEvents::GameModePostLoginEvent.Remove(PostLoginHandle);
	if (IsValid(AudioManager))
	{
		AudioManager->UnregisterSharedAudioListener(SharedAudioListener);
	}
	AudioManager = nullptr;
	AudioConfiguredControllers.Empty();
	
	// the blips belong to this camera, so remove them with it
	if (BlipsWidget)
	{
		BlipsWidget->RemoveFromParent();
	}
	
	Super::EndPlay(EndPlayReason);
}

void AEstivalSharedCamera::HandlePostLogin(AGameModeBase* GameMode, APlayerController* NewPlayer)
{
	// the event is global, so ignore other worlds (eg a second PIE window)
	if (GameMode && GameMode->GetWorld() == GetWorld())
	{
		TakeOverview(NewPlayer);
	}
}

void AEstivalSharedCamera::TakeOverview(APlayerController* PlayerController)
{
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	// by default every Possess (spawn, revive) moves the view back to the pawn
	PlayerController->bAutoManageActiveCameraTarget = false;
	PlayerController->SetViewTarget(this);
	if (AudioManager && AudioManager->SetAudioListener(PlayerController, SharedAudioListener))
	{
		AudioConfiguredControllers.Add(PlayerController);
	}
}


void AEstivalSharedCamera::SetFocusOnTarget(AActor* NewFocusTarget)
{
	// adding no snap -> the camera glides to the new target with FollowSpeed
	FocusTarget = NewFocusTarget;
}

void AEstivalSharedCamera::GatherFramedActors(TArray<AActor*>& OutActors) const
{
	OutActors.Reset();
	
	// filtering through controllers to make sure only humanoid characters are framed (and not enemies)
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		if (PlayerController && PlayerController->GetPawn())
		{
			OutActors.Add(PlayerController->GetPawn());
		}
	}
}

FVector AEstivalSharedCamera::ComputeFocusLocation(const TArray<AActor*>& Actors) const
{
	if (Actors.IsEmpty())
	{
		return IsValid(FocusTarget) ? FocusTarget->GetActorLocation() : GetActorLocation();
	}

	const FVector PlayersCentre = UGameplayStatics::GetActorArrayAverageLocation(Actors);

	if (IsValid(FocusTarget))
	{
		// follow the target on the ground, but keep the players' height
		// (Baldr's Light keeps its own height at 0)
		const FVector TargetLocation = FocusTarget->GetActorLocation();
		return FVector(TargetLocation.X, TargetLocation.Y, PlayersCentre.Z);
	}

	return PlayersCentre;
}

float AEstivalSharedCamera::DistanceToFit(const FVector& FocusLocation, const FVector& WorldLocation, float Padding) const
{
	// the location in camera space: X->depth, Y->screen right, Z->screen up
	const FVector Local = CameraBoom->GetComponentRotation().UnrotateVector(WorldLocation - FocusLocation);

	// Unreal's FieldOfView is horizontal so the vertical one depends on the screen shape
	const float TanHalfHorizontalFOV = FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * 0.5f));
	const float TanHalfVerticalFOV = TanHalfHorizontalFOV / GetViewportAspectRatio();

	const float DistanceForWidth = (FMath::Abs(Local.Y) + Padding) / TanHalfHorizontalFOV - Local.X;
	const float DistanceForHeight = (FMath::Abs(Local.Z) + Padding) / TanHalfVerticalFOV - Local.X;

	return FMath::Max(DistanceForWidth, DistanceForHeight);
}

float AEstivalSharedCamera::ComputeRequiredDistance(const FVector& FocusLocation, const TArray<AActor*>& Actors,float Padding) const
{
	float Required = MinDistance;
	for (const AActor* Actor : Actors)
	{
		Required = FMath::Max(Required, DistanceToFit(FocusLocation, Actor->GetActorLocation(), Padding));
	}

	// safeguard: if a designer sets Min bigger than Max, Min wins (the camera never gets closer than Min)
	return FMath::Clamp(Required, MinDistance, MaxDistance);
}


float AEstivalSharedCamera::GetViewportAspectRatio() const
{
	FVector2D ViewportSize = FVector2D::ZeroVector;
	if (const UGameViewportClient* GameViewport = GetWorld()->GetGameViewport())
	{
		GameViewport->GetViewportSize(ViewportSize);
	}

	// in case no viewport yet (first frame): assume 16:9
	return ViewportSize.Y > 0.f ? ViewportSize.X / ViewportSize.Y : 16.f / 9.f;
}

bool AEstivalSharedCamera::CanFrameLocation(const FVector& WorldLocation) const
{
	return DistanceToFit(GetActorLocation(), WorldLocation, ScreenEdgePadding) <= MaxDistance;
}

void AEstivalSharedCamera::UpdateCamera(float DeltaSeconds, bool bSnap)
{
	TArray<AActor*> FramedActors;
	GatherFramedActors(FramedActors);

	//move the focus point
	const FVector TargetFocus = ComputeFocusLocation(FramedActors);

	// a big jump in one frame = teleport (new floor, respawn): cut, don't fly
	if (!bSnap && FVector::Dist(TargetFocus, LastTargetFocus) > SnapDistance)
	{
		bSnap = true;
	}
	LastTargetFocus = TargetFocus;
	
	FMath::ExponentialSmoothingApprox(SmoothedPlayersVelocity, ComputePlayersVelocity(FramedActors), DeltaSeconds, VelocitySmoothingTime);
	const FVector PredictedVelocity = SmoothedPlayersVelocity.GetClampedToMaxSize(MaxPredictedSpeed);

	// extra look ahead (optional)
	const FVector LookAhead = (PredictedVelocity * LookAheadTime).GetClampedToMaxSize(MaxLookAhead);
	
	FVector NewFocus = GetActorLocation();
	if (bSnap)
	{
		NewFocus = TargetFocus + LookAhead;
		FocusVelocity = FVector::ZeroVector;
		SmoothedPlayersVelocity = FVector::ZeroVector;
	}
	else
	{
		FMath::CriticallyDampedSmoothing(NewFocus, FocusVelocity, TargetFocus + LookAhead, PredictedVelocity, DeltaSeconds, FollowSmoothingTime);
	}
	SetActorLocation(NewFocus);

	FVector AudioFocus = NewFocus;
	FRotator AudioRotation(0.f, Camera->GetComponentRotation().Yaw, 0.f);
	
	// TEMP HACK for Fenrir's camera. CHRISTINA VGALTO OTAN FEREIS TIN KANONIKI KAMERA ~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	{
		static const FName ArenaClass(TEXT("BP_BossArena_C"));
		static const FName ArenaPackage(TEXT("/Game/Estival/AI/Boss/Fenrir/BP_BossArena"));
		APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
		AActor* ViewTarget = Controller ? Controller->GetViewTarget() : nullptr;
		if (IsValid(ViewTarget) && ViewTarget->GetClass()->GetFName() == ArenaClass
			&& ViewTarget->GetClass()->GetOuter()->GetFName() == ArenaPackage)
		{
			const UCameraComponent* ArenaCamera = ViewTarget->FindComponentByClass<UCameraComponent>();
			if (ArenaCamera && ArenaCamera->IsActive())
			{
				const FVector Direction = ArenaCamera->GetForwardVector();
				if (Direction.Z < -0.01f)
				{
					const FVector CameraLocation = ArenaCamera->GetComponentLocation();
					const double Distance = (AudioFocus.Z - CameraLocation.Z) / Direction.Z;
					if (Distance >= 0.0 && Distance <= 100000.0)
					{
						AudioFocus = CameraLocation + Direction * Distance;
						AudioRotation = FRotator(0.f, ArenaCamera->GetComponentRotation().Yaw, 0.f);
					}
				}
			}
		}
	}
	// END TEMP FENRIR PATENTA ~~~~~~~~~~~~~~~~~~~~~

	const FVector AudioTarget = AudioFocus + FVector(0.f, 0.f, AudioListenerHeightOffset);
	const FVector AudioLocation = bSnap ? AudioTarget : FMath::VInterpTo(SharedAudioListener->GetComponentLocation(), AudioTarget, DeltaSeconds, AudioListenerFollowSpeed);
	SharedAudioListener->SetWorldLocation(AudioLocation);
	SharedAudioListener->SetWorldRotation(AudioRotation);

	// pull back or move in until everyone fits around the new focus
	const float SoftDistance = ComputeRequiredDistance(NewFocus, FramedActors, ScreenEdgePadding); 
	const float HardDistance = ComputeRequiredDistance(NewFocus, FramedActors, 0.f);               
	const float CurrentDistance = CameraBoom->TargetArmLength;
	float NewDistance = CurrentDistance;

	if (bSnap)
	{
		NewDistance = SoftDistance;
		ZoomInWaitTime = 0.f;
	}
	else if (SoftDistance > CurrentDistance)
	{
		// someone moves away zoom out now
		ZoomInWaitTime = 0.f;
		NewDistance = FMath::FInterpTo(CurrentDistance, SoftDistance, DeltaSeconds, ZoomOutSpeed);
	}
	else
	{
		// the group came closer SO wait a moment anmd then zoom in slowly
		ZoomInWaitTime += DeltaSeconds;
		if (ZoomInWaitTime >= ZoomInDelay)
		{
			NewDistance = FMath::FInterpTo(CurrentDistance, SoftDistance, DeltaSeconds, ZoomInSpeed);
		}
	}

	// under Max Distance nobody is ever outside the screen
	CameraBoom->TargetArmLength = FMath::Max(NewDistance, HardDistance);

	// --- DEBUGGING ---
	if (bDrawDebug)
	{
		const FVector PlayersCentre = FramedActors.IsEmpty()
			? NewFocus
			: UGameplayStatics::GetActorArrayAverageLocation(FramedActors);
		DrawDebugLine(GetWorld(), PlayersCentre, NewFocus, FColor::Orange, false, -1.f, 0, 4.f);
		
		if (GEngine)
		{
			const float OffsetCm = FVector::Dist2D(PlayersCentre, NewFocus);
			GEngine->AddOnScreenDebugMessage(4711, 0.f, FColor::Orange,
				FString::Printf(TEXT("Camera offset: %.0f cm | Arm: %.0f cm"), OffsetCm, CameraBoom->TargetArmLength));
		}
		
		// yellow = where the camera looks, green = fits at Max Distance, red = doesn't
		DrawDebugSphere(GetWorld(), NewFocus, 30.f, 12, FColor::Yellow);
		DrawDebugSphere(GetWorld(), SharedAudioListener->GetComponentLocation(), 25.f, 12, FColor::Cyan);
		for (const AActor* Actor : FramedActors)
		{
			const FColor Color = CanFrameLocation(Actor->GetActorLocation()) ? FColor::Green : FColor::Red;
			DrawDebugSphere(GetWorld(), Actor->GetActorLocation(), 60.f, 12, Color);
		}
	}
}

FVector AEstivalSharedCamera::ComputePlayersVelocity(const TArray<AActor*>& Actors) const
{
	// a focus target (eg a boss intro) is not the players, so no prediction
	if (Actors.IsEmpty() || IsValid(FocusTarget))
	{
		return FVector::ZeroVector;
	}

	FVector Sum = FVector::ZeroVector;
	for (const AActor* Actor : Actors)
	{
		Sum += Actor->GetVelocity();
	}

	FVector Average = Sum / static_cast<float>(Actors.Num());
	Average.Z = 0.f; 
	return Average;
}
