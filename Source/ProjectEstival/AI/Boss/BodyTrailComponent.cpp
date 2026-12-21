// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Boss/BodyTrailComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"

// Sets default values
UBodyTrailComponent::UBodyTrailComponent()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryComponentTick.bCanEverTick = true;
	
	// same tick group as CharacterMovement and the Mesh so the order from BeginPlay works inside one frame
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

// Called when the game starts or when spawned
void UBodyTrailComponent::BeginPlay() 
{
	Super::BeginPlay();
	
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		AddTickPrerequisiteComponent(Character->GetCharacterMovement());
		Character->GetMesh()->AddTickPrerequisiteComponent(this);
	}

	// a full trail from the start. without it every point starts on the head and the body bunches up
	ResetTrail();
	
	
}

float UBodyTrailComponent::GetScale() const
{
	return GetOwner()->GetActorScale3D().X;
}

int32 UBodyTrailComponent::GetMaxSamples() const
{
	// every gap is at least SampleSpacing, so this many samples always cover BodyLength + 1 gap
	return FMath::CeilToInt(BodyLength / SampleSpacing) + 2;
}

void UBodyTrailComponent::ResetTrail()
{
	const FVector Head = GetOwner()->GetActorLocation();
	const FVector Back = -GetOwner()->GetActorForwardVector();
	const float Spacing = SampleSpacing * GetScale();

	Samples.Reset();
	for (int32 i = GetMaxSamples() - 1; i >= 0; --i) // furthest back first
	{
		Samples.Add(Head + Back * Spacing * i);
	}
	UpdateBodyPoints();
}

void UBodyTrailComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const FVector Head = GetOwner()->GetActorLocation();
	const float Spacing = SampleSpacing * GetScale();

	// by distance, not by time
	if (Samples.Num() == 0 || FVector::DistSquared(Head, Samples.Last()) >= FMath::Square(Spacing))
	{
		Samples.Add(Head);
		while (Samples.Num() > GetMaxSamples())
		{
			// forget the oldest
			Samples.RemoveAt(0); 
		}
	}

	UpdateBodyPoints();

	if (bDrawDebug)
	{
		for (int32 i = 1; i < Samples.Num(); ++i)
		{
			DrawDebugLine(GetWorld(), Samples[i - 1], Samples[i], FColor::Yellow);
		}
		for (const FVector& Point : BodyPoints)
		{
			DrawDebugSphere(GetWorld(), Point, 8.f, 8, FColor::Green);
		}
	}
}

void UBodyTrailComponent::UpdateBodyPoints()
{
	const FVector Head = GetOwner()->GetActorLocation();
	const float Step = BodyLength * GetScale() / (NumPoints - 1); // world cm between two body points

	BodyPoints.Reset(NumPoints);
	BodyPoints.Add(Head); // point 0 = the head

	FVector From = Head;
	float Walked = 0.f;  // how far back along the trail we are
	float NextAt = Step; // where the next body point goes

	// walk back along the trail
	for (int32 i = Samples.Num() - 1; i >= 0 && BodyPoints.Num() < NumPoints; --i)
	{
		const FVector To = Samples[i];
		const float Length = FVector::Dist(From, To);

		// one piece of trail can hold more than one body point
		while (Length > UE_KINDA_SMALL_NUMBER && Walked + Length >= NextAt && BodyPoints.Num() < NumPoints)
		{
			BodyPoints.Add(FMath::Lerp(From, To, (NextAt - Walked) / Length));
			NextAt += Step;
		}

		Walked += Length;
		From = To;
	}

	// trail too short: carry on straight back
	while (BodyPoints.Num() < NumPoints)
	{
		BodyPoints.Add(BodyPoints.Last() - GetOwner()->GetActorForwardVector() * Step);
	}
	
	// lower each point a bit more than the one before it, so the thin tail also reaches the floor
	for (int32 i = 1; i < BodyPoints.Num(); ++i)
	{
		BodyPoints[i].Z -= TailDrop * GetScale() * i / (BodyPoints.Num() - 1);
	}
}

TArray<FVector> UBodyTrailComponent::GetBodyPointsIn(const USceneComponent* Space) const
{
	if (!Space)
	{
		return BodyPoints;
	}

	TArray<FVector> Local;
	Local.Reserve(BodyPoints.Num());
	const FTransform& MeshToWorld = Space->GetComponentTransform();
	for (const FVector& Point : BodyPoints)
	{
		Local.Add(MeshToWorld.InverseTransformPosition(Point));
	}
	return Local;
}

