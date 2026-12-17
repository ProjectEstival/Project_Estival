// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EstivalSharedCamera.generated.h"

class AGameModeBase;
class APlayerController;
class UAudioManager;
class UCameraComponent;
class USpringArmComponent;
class UEstivalOffscreenBlipsWidget;

UCLASS()
class PROJECTESTIVAL_API AEstivalSharedCamera : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AEstivalSharedCamera();
	
	virtual void Tick(float DeltaTime) override;
	
	// Pick an actor so the camera centers on it (eg Baldr's Light)
	// To center back to the party pass nullptr
	UFUNCTION(BlueprintCallable, Category = "Shared Camera")
	void SetFocusOnTarget(AActor* NewFocusTarget);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	// Listen near the ground focus of the visible scene, independently of camera zoom.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SharedAudioListener;

	UPROPERTY(EditAnywhere, Category = "Shared Camera|Audio", meta = (Units = "cm"))
	float AudioListenerHeightOffset = 40.f;

	UPROPERTY(EditAnywhere, Category = "Shared Camera|Audio", meta = (ClampMin = "0"))
	float AudioListenerFollowSpeed = 5.f;
	
	// actor to center on. When empty: center of all framed characters.
	// leave it empty in maps: the camera follows the human players.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Camera")
	TObjectPtr<AActor> FocusTarget;
	
	// Prefered distnce from the focus point. Camera never gets closer than this
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Distance")
	float MinDistance = 800.0f;
	
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Distance")
	float MaxDistance = 2500.0f;
	
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Distance", meta = (ClampMin = "0", Units = "cm"))
	float ScreenEdgePadding = 150.0f;
	
	// how soft the follow is. Smaller is snappier and 0 is glued to the players.
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0", Units = "s"))
	float FollowSmoothingTime = 0.15f;

	// smooths the players' speed before the camera predicts with it (for dashes and quick turns)
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0", Units = "s"))
	float VelocitySmoothingTime = 0.1f;

	// The camera never predicts faster than this, so a dash or a knockback can't throw it forward
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0", Units = "cm/s"))
	float MaxPredictedSpeed = 600.f;

	// Extra look in the direction the group moves. 0 means the players stay centred.
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Look Ahead", meta = (ClampMin = "0", Units = "s"))
	float LookAheadTime = 0.f;

	UPROPERTY(EditAnywhere, Category = "Shared Camera|Look Ahead", meta = (ClampMin = "0", Units = "cm"))
	float MaxLookAhead = 150.f;

	// EstivalSharedCamera.h, private
	FVector ComputePlayersVelocity(const TArray<AActor*>& Actors) const;

	// the spring's own speed, kept from frame to frame
	FVector FocusVelocity = FVector::ZeroVector;

	// the players' speed after smoothing
	FVector SmoothedPlayersVelocity = FVector::ZeroVector;;
	
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0"))
	float ZoomOutSpeed = 6.f;
	
	// when "0" = instant
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0"))
	float ZoomInSpeed = 1.5f;
	
	// Wait this long with the group close together before zooming in
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0", Units = "s"))
	float ZoomInDelay = 0.6f;
	
	UPROPERTY()
	float ZoomInWaitTime = 0.f;
	
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Smoothing", meta = (ClampMin = "0", Units = "cm"))
	float SnapDistance = 2000.f;
	
	// where the players were last frame, to spot a teleport
	FVector LastTargetFocus = FVector::ZeroVector;
	
	/** Draws the focus point and each framed character (green = fits at max distance, red = doesn't). */
	UPROPERTY(EditAnywhere, Category = "Shared Camera|Debug")
	bool bDrawDebug = false;
	
	//Widget that shows blips for off-screen players. Empty = no blips.
	// todo: when the main HUD is ready the blips can move there and this can be deleted (I think)
	UPROPERTY(EditAnywhere, Category = "Shared Camera|UI")
	TSubclassOf<UEstivalOffscreenBlipsWidget> OffscreenBlipsWidgetClass;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioManager> AudioManager;

	void UpdateCamera(float DeltaSeconds, bool bSnap);
	void GatherFramedActors(TArray<AActor*>& OutActors) const;
	FVector ComputeFocusLocation(const TArray<AActor*>& Actors) const;
	float ComputeRequiredDistance(const FVector& FocusLocation, const TArray<AActor*>& Actors, float Padding) const;
	float DistanceToFit(const FVector& FocusLocation, const FVector& WorldLocation, float Padding) const;
	float GetViewportAspectRatio() const;

	void TakeOverview(APlayerController* PlayerController);
	void HandlePostLogin(AGameModeBase* GameMode, APlayerController* NewPlayer);

	FDelegateHandle PostLoginHandle;
	TSet<TWeakObjectPtr<APlayerController>> AudioConfiguredControllers;
	
	// the blips widget this camera created, so EndPlay can remove it
	UPROPERTY()
	TObjectPtr<UEstivalOffscreenBlipsWidget> BlipsWidget;
	
	// True if the location would still be on screen with the camera at Max Distance. 
	// Movement can use this to keep players inside the frame.
	bool CanFrameLocation(const FVector& WorldLocation) const;
	
};
