#include "Systems/Thanos/Training_Dummy/AC_CombatLog.h"

#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatSession.h"
#include "Systems/Maria/EstivalLogger.h"

UAC_CombatLog::UAC_CombatLog() {
	PrimaryComponentTick.bCanEverTick = false;
}

void UAC_CombatLog::Initialize(UAC_CombatTracker* InTracker, UAC_CombatSession* InSession) {
	Tracker = InTracker;

	if (Tracker) {
		Tracker->OnDamageRecorded.AddDynamic(this, &UAC_CombatLog::HandleDamage);
		Tracker->OnHealingRecorded.AddDynamic(this, &UAC_CombatLog::HandleHealing);
	}

	if (InSession) {
		InSession->OnFightEnded.AddDynamic(this, &UAC_CombatLog::HandleFightEnded);
	}
}

void UAC_CombatLog::HandleDamage(const float Amount) {
	ELOG(Gameplay, HitMessageDuration, "%s took %.1f damage | DPS %.1f", *GetOwnerName(), Amount, Tracker->GetDamagePerSecond() );
}

void UAC_CombatLog::HandleHealing(const float Amount) {
	ELOG(Gameplay, HitMessageDuration, "%s healed %.1f | HPS %.1f", *GetOwnerName(), Amount, Tracker->GetHealingPerSecond() );
}

void UAC_CombatLog::HandleFightEnded(const FFightSummary& Summary) {
	ELOG(Gameplay, SummaryMessageDuration, "%s fight over after %.2f | damage %.1f (%.1f DPS | healing %.1f (%.1f HPS)", *GetOwnerName(), Summary.Duration,Summary.TotalDamage, Summary.DamagePerSecond, Summary.TotalHealing, Summary.HealingPerSecond);
}

FString UAC_CombatLog::GetOwnerName() const {
	return GetOwner()->GetActorNameOrLabel();
}