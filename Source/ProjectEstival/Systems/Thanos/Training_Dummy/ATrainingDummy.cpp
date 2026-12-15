#include "Systems/Thanos/Training_Dummy/ATrainingDummy.h"
#include "Systems/Thanos/Training_Dummy/DummySettings.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatTracker.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatLog.h"
#include "Systems/Thanos/Training_Dummy/AC_CombatSession.h"
#include "Systems/Thanos/Training_Dummy/AC_TimedTest.h"
#include "Systems/Mike/Stats/StatisticsComponent.h"
#include "Systems/Core/TagDefinitions.h"

const FName ATrainingDummy::DummyTag = TEXT("TrainingDummy");

// Sets default values
ATrainingDummy::ATrainingDummy() {
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	Tags.Add( DummyTag );
	
	CombatTracker = CreateDefaultSubobject<UAC_CombatTracker>(TEXT("CombatTracker"));
	CombatSession = CreateDefaultSubobject<UAC_CombatSession>(TEXT("CombatSession"));
	CombatLog = CreateDefaultSubobject<UAC_CombatLog>(TEXT("CombatLog"));
	TimedTest = CreateDefaultSubobject<UAC_TimedTest>(TEXT("TimedTest"));
	
	Resources->ResourceStats.Add(TagDefinitions::Stats_Resources_Health, FResourceConfig());
}

// Called when the game starts or when spawned
void ATrainingDummy::BeginPlay() {
	
	if (!Settings) UE_LOG(LogTemp, Error, TEXT("%s has no Dummy Settings asset and will not track anything"), *GetActorNameOrLabel());
	ApplyHealthSettings();
	Super::BeginPlay();
	if (!Settings) return;
	
	SetGenericTeamId(Settings->Team);
	ConnectCombatComponents();
}

void ATrainingDummy::ApplyHealthSettings() {
	if (!Settings) return;
	
	FStatDefinition HealthDefinition;
	HealthDefinition.BaseValue = Settings->MaxHealth;
	HealthDefinition.Min = 0.0f;
	HealthDefinition.Max = Settings->MaxHealth;
	
	Statistics->RegisterStat(TagDefinitions::Stats_Resources_Health, HealthDefinition);
	ResetHealth();
}

void ATrainingDummy::ConnectCombatComponents() {
	CombatSession->Initialize(CombatTracker, Settings->ResetDelay);
	TimedTest->Initialize(CombatTracker, CombatSession, Settings->TimedTestDuration);
	CombatLog->Initialize(CombatTracker, CombatSession, TimedTest);
	CombatSession->OnFightEnded.AddDynamic(this, &ATrainingDummy::HandleFightEnded);
}

void ATrainingDummy::HandleFightEnded(const FFightSummary& Summaray) {
	if (IsAlive()) ResetHealth();
}

void ATrainingDummy::ResetHealth() {
	Resources->SetCurrent(TagDefinitions::Stats_Resources_Health, Settings->MaxHealth* Settings->StartHealthPercent);
}

