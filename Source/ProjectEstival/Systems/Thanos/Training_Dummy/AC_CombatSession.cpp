#include "Systems/Thanos/Training_Dummy/AC_CombatSession.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Engine/World.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UAC_CombatSession::UAC_CombatSession() {
	PrimaryComponentTick.bCanEverTick = false;
}

void UAC_CombatSession::Initialize(UAC_CombatTracker* InTracker, const float InResetDelay) {
	Tracker = InTracker;
	ResetDelay = InResetDelay;
	
	if (!Tracker) return;
	
	Tracker->OnDamageRecorded.AddDynamic(this, &UAC_CombatSession::HandleActivity);
	Tracker->OnHealingRecorded.AddDynamic(this, &UAC_CombatSession::HandleActivity);
}

void UAC_CombatSession::HandleActivity(const FOnHitInfo& Hit) {
	RestartResetTimer();
}

void UAC_CombatSession::SetFightHeld(const bool bHeld) {
	bFightHeld = bHeld;
	
	if (!bFightHeld && Tracker && Tracker->HasFightStarted()) RestartResetTimer();
}

void UAC_CombatSession::RestartResetTimer() {
	GetWorld()->GetTimerManager().SetTimer(ResetTimer, this, &UAC_CombatSession::HandleResetTimerExpired, ResetDelay, false);
}

void UAC_CombatSession::HandleResetTimerExpired() {
	if (bFightHeld) return;
	EndFight();
}

void UAC_CombatSession::EndFight() {
	GetWorld()->GetTimerManager().ClearTimer(ResetTimer);
	if (!Tracker || !Tracker->HasFightStarted()) return;
	
	const FFightSummary Summary = Tracker->MakeSummary();
	Tracker->ResetFight();
	
	OnFightEnded.Broadcast(Summary);
 }

