#include "Systems/Thanos/Training_Dummy/AC_CombatLog.h"

#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatSession.h"
#include "Systems/Thanos/Training_Dummy/AC_TimedTest.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Maria/EstivalLogger.h"

UAC_CombatLog::UAC_CombatLog() {
	PrimaryComponentTick.bCanEverTick = false;
}

void UAC_CombatLog::Initialize(UAC_CombatTracker* InTracker, UAC_CombatSession* InSession, UAC_TimedTest* InTimedTest) {
	Tracker = InTracker;

	if (Tracker) {
		Tracker->OnDamageRecorded.AddDynamic(this, &UAC_CombatLog::HandleDamage);
		Tracker->OnHealingRecorded.AddDynamic(this, &UAC_CombatLog::HandleHealing);
	}

	if (InSession) {
		InSession->OnFightEnded.AddDynamic(this, &UAC_CombatLog::HandleFightEnded);
	}

	if (InTimedTest) {
		InTimedTest->OnTimedTestStarted.AddDynamic(this, &UAC_CombatLog::HandleTimedTestStarted);
		InTimedTest->OnTimedTestEnded.AddDynamic(this, &UAC_CombatLog::HandleTimedTestEnded);
	}
}

void UAC_CombatLog::HandleDamage(const FOnHitInfo& Hit) {
	ELOG(Gameplay, HitMessageDuration, "%s took %.1f%s from %s | DPS %.1f", *GetOwnerName(), Hit.Amount, Hit.bCrit ? TEXT(" CRIT") : TEXT(""), *DescribeSource(Hit), Tracker->GetDamagePerSecond());
}

void UAC_CombatLog::HandleHealing(const FOnHitInfo& Hit) {
	ELOG(Gameplay, HitMessageDuration, "%s healed %.1f from %s | HPS %.1f", *GetOwnerName(), Hit.Amount, *DescribeSource(Hit), Tracker->GetHealingPerSecond());
}

void UAC_CombatLog::HandleFightEnded(const FFightSummary& Summary) {
	ELOG(Gameplay, SummaryMessageDuration, "%s fight over after %.2fs | damage %.1f (%.1f DPS) | healing %.1f (%.1f HPS)", *GetOwnerName(), Summary.Duration, Summary.TotalDamage, Summary.DamagePerSecond, Summary.TotalHealing, Summary.HealingPerSecond);
}

void UAC_CombatLog::HandleTimedTestStarted(const float Duration) {
	ELOG(Gameplay, SummaryMessageDuration, "%s timed test started (%.0fs)", *GetOwnerName(), Duration);
}

void UAC_CombatLog::HandleTimedTestEnded(const FFightSummary& Summary) {
	ELOG(Gameplay, SummaryMessageDuration, "%s TIMED TEST %.0fs | damage %.1f (%.1f DPS) | healing %.1f (%.1f HPS)", *GetOwnerName(), Summary.Duration, Summary.TotalDamage, Summary.DamagePerSecond, Summary.TotalHealing, Summary.HealingPerSecond);
}

FString UAC_CombatLog::GetOwnerName() const {
	return GetOwner()->GetActorNameOrLabel();
}

FString UAC_CombatLog::DescribeSource(const FOnHitInfo& Hit) {
	const FString Hero = Hit.Instigator ? Hit.Instigator->GetActorNameOrLabel() : TEXT("Unknown");
	return FString::Printf(TEXT("%s / %s"), *Hero, *GetNameSafe(Hit.Ability));
}
