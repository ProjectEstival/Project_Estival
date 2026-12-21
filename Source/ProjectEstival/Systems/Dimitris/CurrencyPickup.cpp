#include "CurrencyPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"
#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"
#include "Engine/World.h"
#include "Systems/Core/Characters/CharacterBase.h"

ACurrencyPickup::ACurrencyPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	RootComponent = CollisionSphere;

	CollisionSphere->InitSphereRadius(100.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Trigger"));
	CollisionSphere->SetGenerateOverlapEvents(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(CollisionSphere);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACurrencyPickup::BeginPlay()
{
	Super::BeginPlay();
	
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(
	this, &ACurrencyPickup::OnPickupOverlap
);
}

void ACurrencyPickup::TryCollect(AActor* OtherActor)
{
	if (bCollected || Amount <= 0) return;

	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled()) return;
	
	APlayerController* PlayerController =Cast<APlayerController>(Pawn->GetController());

	if (!PlayerController) return;

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();

	if (!LocalPlayer) return;

	UGameInstance* GameInstance = GetGameInstance();

	if (!GameInstance) return;

	UCurrencySubsystem* CurrencySystem =
		GameInstance->GetSubsystem<UCurrencySubsystem>();

	if (!CurrencySystem) return;

	// Christina: the living human controlled players 
	TArray<APlayerController*> Receivers;
	
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		const AEstivalBaseCharacter* Hero = Controller ? Cast<AEstivalBaseCharacter>(Controller->GetPawn()) : nullptr;
		if (Hero && Hero->IsAlive())
		{
			Receivers.Add(Controller);
		}
	}
	if (Receivers.IsEmpty()) return;

	bCollected = true;

	// Christina: even split of the currency. What is left over goes to the one who touched it
	const int32 Share = Amount / Receivers.Num();
	const int32 Remainder = Amount % Receivers.Num();
	for (APlayerController* Receiver : Receivers)
	{
		const int32 PickupAmount = Receiver == PlayerController ? Share + Remainder : Share;
		CurrencySystem->AddCurrency(Receiver->GetLocalPlayer(), CurrencyStorage, PickupAmount);

		UE_LOG(LogTemp, Log, TEXT("%s collected %d currency (Storage: %d)"),
			*GetNameSafe(Receiver->GetPawn()), PickupAmount, static_cast<int32>(CurrencyStorage));
	}
	
	if (const auto Pooling = UWorld::GetSubsystem<UActorPoolSubsystem>(GetWorld())) Pooling->ReleaseActor(this);
}

void ACurrencyPickup::OnPickupOverlap(UPrimitiveComponent* OverlappedComponent,AActor* OtherActor, UPrimitiveComponent* OtherComp,int32 OtherBodyIndex,bool bFromSweep,const FHitResult& SweepResult)
{
	// Christina: the pay rule lives in TryCollect so SetCurrency can use it too
	TryCollect(OtherActor);
}

void ACurrencyPickup::SetCurrency(
	ECurrencyStorage Storage,
	int32 NewAmount)
{
	CurrencyStorage = Storage;
	Amount = FMath::Max(1, NewAmount);
	bRandomizeAmount = false;
	
	// Christina: a hero may already stand on it. Their overlap came before the value and was ignored so pay them now
	TArray<AActor*> Touching;
	GetOverlappingActors(Touching, APawn::StaticClass());
	
	for (AActor* Actor : Touching)
	{
		TryCollect(Actor);
	}
}

void ACurrencyPickup::OnAcquired_Implementation()
{
	bCollected = false;
	// christina: this should not have a value until SetCurrency gives one
	Amount = 0;
}

void ACurrencyPickup::OnReleased_Implementation()
{
	// Christina: an idle pouch has no value so the pool cannot pay an old one when it reuses it
	Amount = 0;
}
