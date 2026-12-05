#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Systems/Mike/Combat/ResourceComponent.h"
#include "Systems/Core/TagDefinitions.h"
#include "Engine/World.h"

// Sets default values for this component's properties
UAC_CombatTracker::UAC_CombatTracker() {
	//Event driven, no need to tick
	PrimaryComponentTick.bCanEverTick = false;
}


// Called when the game starts
void UAC_CombatTracker::BeginPlay() {
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	Owner->OnTakeAnyDamage.AddDynamic(this, &UAC_CombatTracker::HandleTakeAnyDamage);
	
	if (UResourceComponent* Resources = Owner->FindComponentByClass<UResourceComponent>()) {
		Resources->OnResourceChanged.AddDynamic(this, &UAC_CombatTracker::HandleResourceChanged);
	}
}

//Handle Damage
void UAC_CombatTracker::HandleTakeAnyDamage(AActor* DamageActor, const float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser) {
	if (bRecordingPaused || Damage <= 0.f) return;
	
	MarkActivity();
	TotalDamage += Damage;
	LastDamage = Damage;
	
	OnDamageRecorded.Broadcast(Damage);
}

//Handle Healing
void UAC_CombatTracker::HandleResourceChanged(const FGameplayTag Stat, const float NewValue, const float OldValue, float MaxValue) {
	if (bRecordingPaused || !Stat.MatchesTagExact(TagDefinitions::Stats_Resources_Health)) return;

	//damage is recorded from OnTakeAnyDamage, so only HP going up counts here
	const float Healed = NewValue - OldValue;
	if (Healed <= 0.f) return;

	MarkActivity();
	TotalHealing += Healed;
	LastHealing = Healed;

	OnHealingRecorded.Broadcast(Healed);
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

void UAC_CombatTracker::SetRecordingPaused(const bool bPaused) {
	bRecordingPaused = bPaused;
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

