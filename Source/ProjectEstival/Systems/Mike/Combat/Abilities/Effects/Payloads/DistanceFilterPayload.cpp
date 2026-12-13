#include "DistanceFilterPayload.h"
#include "GameFramework/Actor.h"

bool UDistanceFilterPayload::TryApplySelf_Implementation(const FAbilityContext& Context, AActor* Target) const
{
	if (!IsValid(Target)) return false;

	const bool bInside = FVector::Dist2D(Context.Origin, Target->GetActorLocation()) <= Distance;
	return bInside != bInvert;
}