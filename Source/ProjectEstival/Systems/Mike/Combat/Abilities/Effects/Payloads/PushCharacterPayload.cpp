#include "PushCharacterPayload.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Thanos/Components/AC_StatusEffectComponent.h"

bool UPushCharacterPayload::TryApplySelf_Implementation(const FAbilityContext& Context, AActor* Target) const
{
	const AEstivalBaseCharacter* TargetCharacter = Cast<AEstivalBaseCharacter>(Target);
	if (!TargetCharacter || TargetCharacter->GetStatusEffects()->HasEffect(TagDefinitions::Status_Grounded)) return false;

	const FVector TargetLocation = TargetCharacter->GetActorLocation();
	FVector Dir;
	
	switch (PushDirection)
	{
		case EPushDirection::AlongDirection: Dir = Context.Direction; break;
		case EPushDirection::TowardOrigin: Dir = Context.Origin - TargetLocation; break;
		default: Dir = TargetLocation - Context.Origin; break;
	}
	
	const FVector Flat = Dir.GetSafeNormal2D();
	if (Flat.IsZero() || KnockbackDistance <= 0.f) return false;

	float Distance = KnockbackDistance;
	if (PushDirection == EPushDirection::TowardOrigin) Distance = FMath::Min(Distance, FVector::Dist2D(Context.Origin, TargetLocation));

	const float Time = FMath::Max(Duration, 0.05f);
	UCharacterMovementComponent* Movement = TargetCharacter->GetCharacterMovement();

	const TSharedPtr<FRootMotionSource_ConstantForce> Push = MakeShared<FRootMotionSource_ConstantForce>();
	Push->InstanceName = TEXT("Push");
	Push->AccumulateMode = ERootMotionAccumulateMode::Override;
	Push->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Push->Force = Flat * (Distance / Time);
	Push->Duration = Time;
	Push->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Push->FinishVelocityParams.SetVelocity = FVector::ZeroVector;

	Movement->RemoveRootMotionSource(Push->InstanceName);
	Movement->ApplyRootMotionSource(Push);
	return true;
}
