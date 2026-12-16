#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Engine/World.h"

// Sets default values for this component's properties
UAC_CombatTracker::UAC_CombatTracker() {
	//Event driven, no need to tick
	PrimaryComponentTick.bCanEverTick = false;
}


// Called when the game starts
void UAC_CombatTracker::BeginPlay() {
	Super::BeginPlay();
	if (AEstivalBaseCharacter* Character = Cast<AEstivalBaseCharacter>(GetOwner())) {
		Character->OnHit.AddDynamic(this, &UAC_CombatTracker::HandleHit);
	}
}

void UAC_CombatTracker::HandleHit(const FOnHitInfo& Hit) {
	if (Hit.bIsHeal) RecordHealing(Hit);
	else RecordDamage(Hit);
}

void UAC_CombatTracker::RecordDamage(const FOnHitInfo& Hit) {
	MarkActivity();
	TotalDamage += Hit.Amount;
	LastDamage = Hit.Amount;
	
	OnDamageRecorded.Broadcast(Hit);
}

void UAC_CombatTracker::RecordHealing(const FOnHitInfo& Hit) {
	MarkActivity();
	TotalHealing += Hit.Amount;
	LastHealing = Hit.Amount;
	
	OnHealingRecorded.Broadcast(Hit);
}

void UAC_CombatTracker::MarkActivity() {
	const float Now = GetWorld()->GetTimeSeconds();

	if (!bFightStarted)
	{
		bFightStarted = true;
		FirstActivityTime = Now;
	}

	LastActivityTime = Now;
}

void UAC_CombatTracker::ResetFight() {
	TotalDamage = 0.f;
	TotalHealing = 0.f;
	LastDamage = 0.f;
	LastHealing = 0.f;
	bFightStarted = false;
}

float UAC_CombatTracker::GetFightDuration() const {
	return bFightStarted ? LastActivityTime - FirstActivityTime : 0.f;
}

float UAC_CombatTracker::GetDamagePerSecond() const {
	return PerSecond(TotalDamage);
}

float UAC_CombatTracker::GetHealingPerSecond() const {
	return PerSecond(TotalHealing);
}

float UAC_CombatTracker::PerSecond(const float Total) const {
	if (!bFightStarted) return 0.f;
	return Total / FMath::Max(GetFightDuration(), MinFightDuration);
}

FFightSummary UAC_CombatTracker::MakeSummary() const {
	FFightSummary Summary;
	Summary.Duration = GetFightDuration();
	Summary.TotalDamage = TotalDamage;
	Summary.TotalHealing = TotalHealing;
	Summary.DamagePerSecond = GetDamagePerSecond();
	Summary.HealingPerSecond = GetHealingPerSecond();
	return Summary;
}