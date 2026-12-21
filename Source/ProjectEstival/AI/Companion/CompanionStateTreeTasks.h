// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "GameplayTagContainer.h"
#include "CompanionStateTreeTasks.generated.h"

class AActor;
class APawn;
class AAIController;
class AEstivalBaseCharacter;
class UEnvQuery;

USTRUCT()
struct FCompanionFindFollowTargetInstanceData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;
	
	UPROPERTY(VisibleAnywhere, Category="Output")
	TObjectPtr<APawn> FollowTarget;
	
	UPROPERTY(VisibleAnywhere, Category="Output")
	float DistanceToTarget = 0.f;
	
	// only switch to another player who is this much closer than the one we follow
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float SwitchMargin = 300.f;
	
	// debug
	UPROPERTY(EditAnywhere, Category="Parameter")
	bool bDrawDebug = false;
	
};

/**
 *  This is a global task: it finds the nearest player-controlled pawn at every tick.
 *  Runs for the whole tree so every state can read its outputs.
 */
USTRUCT(meta=(DisplayName="Find Follow Target", Category="Companion"))
struct FCompanionFindFollowTargetTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionFindFollowTargetInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:

	static void UpdateTarget(FInstanceDataType& InstanceData);
};

// instance data for the LookAt task
USTRUCT()
struct FCompanionLookAtInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;

	// who to face (enemy or companion)
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<AActor> Target;

	/** Faced instead of Target while it is valid. Bind to SeenEnemy, or leave it unbound */
	UPROPERTY(EditAnywhere, Category="Input", meta=(Optional))
	TObjectPtr<AActor> PriorityTarget;
};

// turns the pawn to face a target while the state is active.
// uses the character's LookAt component because SetFocus does not rotate Estival characters
USTRUCT()
struct FCompanionLookAtTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionLookAtInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	static void UpdateLook(const FInstanceDataType& InstanceData);
};

USTRUCT()
struct FCompanionFindThreatInstanceData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;
	
	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<AAIController> AIController;
	
	// bind to Find Follow Target's FollowTarget
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<APawn> FollowTarget;
	
	// an enemy this close to the player or to me is "in the fight" (= close to the player or close to me)
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float EngageRadius = 600.f;
	
	// debug AttackTarget 
	UPROPERTY(EditAnywhere, Category="Parameter")
	bool bDrawDebug = false;
	
	// nearest enemy I can see. Used for looking
	UPROPERTY(VisibleAnywhere, Category="Output")
	TObjectPtr<AActor> SeenEnemy;
	
	// Nearest enemy that is fighting the player or me. Used for attacking
	UPROPERTY(VisibleAnywhere, Category="Output")
	TObjectPtr<AActor> AttackTarget;
	
	// every enemy in the fight. The target query picks from these
	UPROPERTY(VisibleAnywhere, Category="Output")
	TArray<TObjectPtr<AActor>> Threats;
	
	// distance on the floor to AttackTarget. Tall enemies like Fenrir have their centre high above the floor
	UPROPERTY(VisibleAnywhere, Category="Output")
	float DistanceToTarget = 0.f;

	// the target query that is still running, or INDEX_NONE. code only
	int32 QueryId = INDEX_NONE;
};

// global task: reads what the companion sees and picks enemies to look at and to attack.
USTRUCT()
struct FCompanionFindThreatTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionFindThreatInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
private:
	static void StartTargetQuery(FStateTreeExecutionContext& Context, FInstanceDataType& InstanceData, UEnvQuery* TargetQuery);
	
};

// instance data for Use Ability
USTRUCT()
struct FCompanionUseAbilityInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;

	// Which loadout slot to use. Ability.Base is the basic attack 
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(Categories="Ability."))
	FGameplayTag Slot;
	
	// Target faced before the ability fires. Leave this unbound for abilities without a target
	UPROPERTY(EditAnywhere, Category="Input", meta=(Optional))
	TObjectPtr<AActor> Target;
	
	// the target must be inside this cone before we fire the ability 
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, ClampMax=180, Units="Degrees"))
	float AimAngle = 20.f;
	
	// give up after waiting this long, so the tree can pick again
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="s"))
	float MaxWaitTime = 2.f;
	
	// code only
	float WaitTimer = 0.f;
};


 //  Uses an ability through the character, the same function player input calls.
 // Waits while the ability is busy or on cooldown, then succeeds once it fires.
// Fails on an empty slot or after waiting MaxWaitTime
USTRUCT()
struct FCompanionUseAbilityTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionUseAbilityInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	
private:
	static bool IsFacing(const AActor* Me, const AActor* Target, float AimAngle);
	static bool TryTacticsAbilities(AEstivalBaseCharacter* Me, const AActor* Target);
};


// instance data for CatchUp Teleport
USTRUCT()
struct FCompanionCatchUpTeleportInstanceData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;
	
	// bind this to Find Follow Target's Follow target in StateTree 
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<AActor> FollowTarget;
	
	// never teleport inside this distance
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float LeashRadius = 900.f;
	
	// farther than this means we need to teleport
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float TeleportDistance = 2500.f;
	
	// if not getting closer for this long then we need to teleport, we're stuck
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="s"))
	float StuckTime = 3.f;
	
	
	// not shown in Editor
	float StuckTimer =  0.f;
	float ClosestDistance = 0.f;
	
};


 // Global safety net: teleports the companion just off screen when it is
 // off screen AND (far behind OR stuck). It then walks back into view. 
USTRUCT()
struct FCompanionCatchUpTeleportTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionCatchUpTeleportInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:
	static bool IsOnScreen(const UWorld* World, const FVector& Location);
	static bool TryTeleport(const FInstanceDataType& InstanceData);
};

// instance data for Read Tactics
USTRUCT()
struct FCompanionReadTacticsInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<AAIController> AIController;

	// the bot style's formation. Bind Run Env Query's Query Template to it
	UPROPERTY(VisibleAnywhere, Category="Output")
	TObjectPtr<UEnvQuery> AttackSpotQuery;
};

// global task: copies values out of the bot style every tick, so states can bind to them
USTRUCT(meta=(DisplayName="Read Tactics", Category="Companion"))
struct FCompanionReadTacticsTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionReadTacticsInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:
	static void Read(FInstanceDataType& InstanceData);
};

// instance data for Find Revive Target
USTRUCT()
struct FCompanionFindReviveTargetInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;

	// on: bots wait while any human is still up. off: any downed human
	UPROPERTY(EditAnywhere, Category="Parameter")
	bool bOnlyWhenAllHumansDown = true;

	// the nearest downed human who still has lives, or none.
	UPROPERTY(VisibleAnywhere, Category="Output")
	TObjectPtr<AActor> ReviveTarget;

	// every human body seen alive. A downed body has no controller, so this is how we still know it's a human.
	TArray<TWeakObjectPtr<AEstivalBaseCharacter>> Humans;
};

// global task: picks a downed human for the Revive state
USTRUCT(meta=(DisplayName="Find Revive Target", Category="Companion"))
struct FCompanionFindReviveTargetTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionFindReviveTargetInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:
	static void UpdateTarget(FInstanceDataType& InstanceData);
};

// instance data for Revive
USTRUCT()
struct FCompanionReviveInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;

	// bind to Find Revive Target's ReviveTarget
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<AActor> Target;
};

// Holds revive through the bot's interaction component
// Succeeds when Target stands up. Fails when the hold is cancelled, for example when a hit pushes the bot away
USTRUCT(meta=(DisplayName="Revive", Category="Companion"))
struct FCompanionReviveTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionReviveInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// Catch-Up Speed
USTRUCT()
struct FCompanionCatchUpSpeedInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;

	// bind to Find Follow Target's DistanceToTarget
	UPROPERTY(EditAnywhere, Category="Input")
	float Distance = 0.f;
	
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float StartDistance = 300.f;

	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float FullDistance = 900.f;

	// on top of Stats.MoveSpeed. 50 means 1.5 times as fast
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="%"))
	float MaxBonus = 50.f;

	// the bonus moves in steps this big so the stat changes a few times, not every frame
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=1, Units="%"))
	float Step = 10.f;
	
	float CurrentBonus = 0.f;
};

// instance data for Follow Slot
USTRUCT()
struct FCompanionFollowSlotInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;
	
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<APawn> FollowTarget;

	// how far from the player each slot sits
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float SlotDistance = 250.f;

	// one angle per bot, from the player's direction of travel. 180 menas is right behind te palyer
	UPROPERTY(EditAnywhere, Category="Parameter")
	TArray<float> SlotAngles = { 180.f, 140.f, 220.f };

	// slots start from where the player will be this much later
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="s"))
	float LeadTime = 0.3f;

	// faster than this, counts as moving
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm/s"))
	float MovingSpeed = 100.f;

	UPROPERTY(EditAnywhere, Category="Parameter")
	bool bDrawDebug = false;

	// where this bot should run
	UPROPERTY(VisibleAnywhere, Category="Output")
	FVector SlotLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category="Output")
	float DistanceToSlot = 0.f;

	// true while the player moves
	UPROPERTY(VisibleAnywhere, Category="Output")
	bool bTargetMoving = false;

	// the player's last direction of travel, kept while they stand still
	UPROPERTY()
	FVector LastDirection = FVector::ForwardVector;
};

// global task: a slot for this bot that moves and turns with the player
USTRUCT(meta=(DisplayName="Follow Slot", Category="Companion"))
struct FCompanionFollowSlotTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionFollowSlotInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:
	static void UpdateSlot(FInstanceDataType& InstanceData);

	// 0 for the first bot 1 for the second and so on
	static int32 GetBotIndex(const APawn* Pawn);
};

// instance data for Find Make Way
USTRUCT()
struct FCompanionFindMakeWayInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<APawn> Pawn;

	// a player slower than this is walking around not running at me
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm/s"))
	float MinPlayerSpeed = 150.f;

	// I'm in the way if Im up to this far ahead of a running player
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float LookAhead = 300.f;

	// ...and up to this far from the line they run on
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float ClearWidth = 100.f;

	// how far I step to the side
	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float StepAside = 150.f;

	// true while a moving player runs at me and I have floor to step to
	UPROPERTY(VisibleAnywhere, Category="Output")
	bool bMakeWay = false;

	// where to step
	UPROPERTY(VisibleAnywhere, Category="Output")
	FVector MakeWaySpot = FVector::ZeroVector;
};

// global task: is a player running at me? Then where do I step?
USTRUCT(meta=(DisplayName="Find Make Way", Category="Companion"))
struct FCompanionFindMakeWayTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionFindMakeWayInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

// Adds a Stats.MoveSpeed bonus that grows with the distance to the player. Removes it when the state ends
USTRUCT(meta=(DisplayName="Catch-Up Speed", Category="Companion"))
struct FCompanionCatchUpSpeedTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCompanionCatchUpSpeedInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	static void UpdateBonus(FInstanceDataType& InstanceData);
	static void SetBonus(FInstanceDataType& InstanceData, float Bonus);
};