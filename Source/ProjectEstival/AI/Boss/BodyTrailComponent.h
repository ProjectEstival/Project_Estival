// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BodyTrailComponent.generated.h"

UCLASS(ClassGroup=(AI), meta=(BlueprintSpawnableComponent))
class PROJECTESTIVAL_API UBodyTrailComponent : public UActorComponent
{
	GENERATED_BODY()
	
public:	
	UBodyTrailComponent();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Body", meta=(ClampMin=10, Units="cm"))
	float BodyLength = 320.f;
	
	// points for the Control Rig, head first. Spline From Points node needs 4 or more
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Body", meta=(ClampMin=4))
	int32 NumPoints = 12;
	
	// a new trail sample every time the head moves this far in cm
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Body", meta=(ClampMin=1, Units="cm"))
	float SampleSpacing = 10.f;
	
	// how much lower the tail sits than the head, because the tail is thinner
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Body", meta=(ClampMin=0, Units="cm"))
	float TailDrop = 0.f;
	
	
	UPROPERTY(EditAnywhere, Category="Debug")
	bool bDrawDebug = false;
	
	UFUNCTION(BlueprintPure, Category="Body")
	TArray<FVector> GetBodyPointsIn(const USceneComponent* Space) const;
	
	UFUNCTION(BlueprintCallable, Category="Body")
	void ResetTrail();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float GetScale() const;
	int32 GetMaxSamples() const;
	void UpdateBodyPoints();

	// where the head has been, oldest first 
	TArray<FVector> Samples;

	// NumPoints points on the trail, head first, all the same distance apart
	TArray<FVector> BodyPoints;
};
