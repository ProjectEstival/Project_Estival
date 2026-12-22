// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MiniMap.generated.h"



class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UUserWidget;


UCLASS()
class PROJECTESTIVAL_API AMiniMap : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMiniMap();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void SetMinimapOpen(bool bOpen);
	
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void ToggleMinimap();
	
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void RefreshMinimap();
	
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	bool IsMapOpen() const { return bIsMapOpen; }


protected:
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
	TObjectPtr<USceneCaptureComponent2D> MinimapCamera;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	TObjectPtr<AActor> TargetFollow;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	FName MinimapTag = TEXT("MiniMap");
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap", meta = (ClampMin = "100.0"))
	float CameraWidth = 8000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	float HeightOffset = 1500.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	float CameraYaw = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Test")
	bool bHideFromMainCamera = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Prototype") 
	bool bEnableStandaloneTestMode = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Test")
	TSubclassOf<UUserWidget> MinimapWidgetClass;
	
private:
	
	bool bIsMapOpen = false;
	
	UPROPERTY()
	TObjectPtr<UUserWidget> TestMinimapWidget;
	
	void UpdateCameraTransform();
	

};
