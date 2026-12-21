#include "Systems/Thanos/Training_Dummy/AC_TimedTest.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatSession.h"
#include "Engine/World.h"
#include "TimerManager.h"

UAC_TimedTest::UAC_TimedTest() {
	PrimaryComponentTick.bCanEverTick = false;
}

void UAC_TimedTest::Initialize(UAC_CombatTracker* InTracker, UAC_CombatSession* InSession, const float InDuration) {
	Tracker = InTracker;
	Session = InSession;
	Duration = InDuration;

	if (!Tracker || !Session || Duration <= 0.f) return;

	Tracker->OnDamageRecorded.AddDynamic(this, &UAC_TimedTest::HandleActivity);
	Tracker->OnHealingRecorded.AddDynamic(this, &UAC_TimedTest::HandleActivity);
	Session->OnFightEnded.AddDynamic(this, &UAC_TimedTest::HandleFightEnded);
}

bool UAC_TimedTest::IsRunning() const {
	return GetWorld()->GetTimerManager().IsTimerActive(TestTimer);
}

float UAC_TimedTest::GetTimeRemaining() const {
	return IsRunning() ? GetWorld()->GetTimerManager().GetTimerRemaining(TestTimer) : 0.f;
}

void UAC_TimedTest::HandleActivity(const FOnHitInfo& Hit) {
	if (bDoneThisFight || IsRunning()) return;
	StartTest();
}

void UAC_TimedTest::StartTest() {
	GetWorld()->GetTimerManager().SetTimer(TestTimer, this, &UAC_TimedTest::FinishTest, Duration, false);
	Session->SetFightHeld(true);

	OnTimedTestStarted.Broadcast(Duration);
}

void UAC_TimedTest::FinishTest() {
	bDoneThisFight = true;
	
	FFightSummary Summary = Tracker->MakeSummary();
	Summary.Duration = Duration;
	Summary.DamagePerSecond = Summary.TotalDamage / Duration;
	Summary.HealingPerSecond = Summary.TotalHealing / Duration;

	OnTimedTestEnded.Broadcast(Summary);
	Session->SetFightHeld(false);
}

void UAC_TimedTest::HandleFightEnded(const FFightSummary& Summary) {
	if (IsRunning()) CancelTest();
	bDoneThisFight = false;
}

void UAC_TimedTest::CancelTest() {
	GetWorld()->GetTimerManager().ClearTimer(TestTimer);
	Session->SetFightHeld(false);
}