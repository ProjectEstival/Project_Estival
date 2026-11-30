// Fill out your copyright notice in the Description page of Project Settings.

#include "Vendor.h"
#include "Systems/Maria/Pooling System/ActorPoolSubsystem.h"
#include "Systems/Dimitris/CurrencySubsystem.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "VendorSocketComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** The local player behind a hero pawn or its player controller. Null for bots and anything else. */
	ULocalPlayer* FindLocalPlayer(AActor* Buyer)
	{
		if (!Buyer) return nullptr;

		const APawn* Pawn = Cast<APawn>(Buyer);
		const APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : Cast<APlayerController>(Buyer);
		return Controller ? Controller->GetLocalPlayer() : nullptr;
	}

	/** Prices on the same balance are summed, so two entries can't each pass the check and overdraw together. */
	TMap<ECurrencyStorage, int32> SumPrice(const TArray<FVendorPrice>& Prices, const int32 Level)
	{
		TMap<ECurrencyStorage, int32> Totals;
		for (const FVendorPrice& Price : Prices)
		{
			const int32 Amount = Price.GetAmount(Level);
			if (Amount > 0) Totals.FindOrAdd(Price.Storage) += Amount;
		}
		return Totals;
	}

	/** Picks one entry. A tiered item's chance is its tier's SpawnWeight shared among that tier's candidates by their own weights,
	 * so a tier turns up as often as its weight says however many items it holds. An item without a tier uses its weight as is.
	 * */
	UVendorItemDefinition* DrawWeighted(const TArray<const FVendorCatalogEntry*>& Pool)
	{
		TMap<const UVendorTier*, float> TierTotals;
		for (const FVendorCatalogEntry* Entry : Pool)
		{
			if (const UVendorTier* Tier = Entry->Item->Tier) TierTotals.FindOrAdd(Tier) += Entry->Weight;
		}

		TArray<float> Chances;
		float TotalChance = 0.f;
		for (const FVendorCatalogEntry* Entry : Pool)
		{
			const UVendorTier* Tier = Entry->Item->Tier;
			const float Chance = Tier ? Entry->Weight / TierTotals.FindChecked(Tier) * Tier->SpawnWeight : Entry->Weight;
			Chances.Add(Chance);
			TotalChance += Chance;
		}
		if (TotalChance <= 0.f) return nullptr;

		float Roll = FMath::FRandRange(0.f, TotalChance);
		int32 Picked = INDEX_NONE;
		for (int32 i = 0; i < Pool.Num(); ++i)
		{
			if (Chances[i] <= 0.f) continue;

			// the last entry that can be drawn is the fallback for float rounding
			Picked = i;
			Roll -= Chances[i];
			if (Roll < 0.f) break;
		}
		return Pool[Picked]->Item.Get();
	}
}

#pragma region Public Methods
AVendor::AVendor()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(150.f);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(Trigger);
}

bool AVendor::CanInteract_Implementation(AActor* Interactor) const
{
	return CanServe(Interactor);
}

bool AVendor::TryInteract_Implementation(AActor* Interactor)
{
	OnInteracted.Broadcast(Interactor);
	return true;
}

void AVendor::BeginPlay()
{
	Super::BeginPlay();

	TArray<UVendorSocketComponent*> Sockets;
	GetComponents(Sockets);
	for (UVendorSocketComponent* Socket : Sockets) SpawnAtSocket(Socket);

	Restock(false);
}

void AVendor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// a world teardown takes the pool with it, so only a vendor leaving a living world returns its items
	const bool bWorldContinues = EndPlayReason == EEndPlayReason::Destroyed || EndPlayReason == EEndPlayReason::RemovedFromWorld;
	if (bWorldContinues && GetWorld())
	{
		if (UActorPoolSubsystem* Pool = GetWorld()->GetSubsystem<UActorPoolSubsystem>())
		{
			for (AVendorInteractable* Spawned : SpawnedInteractables) Pool->ReleaseActor(Spawned);
		}
		SpawnedInteractables.Reset();
		Slots.Reset();
	}

	Super::EndPlay(EndPlayReason);
}

EVendorTransactionResult AVendor::TryPurchase(AVendorItem* Item, AActor* Buyer)
{
	const EVendorTransactionResult Result = ProcessPurchase(Item, Buyer);
	OnTransaction.Broadcast(Item, Buyer, Result);
	return Result;
}

FVendorOffer AVendor::GetOffer(AVendorItem* Item, AActor* Buyer) const
{
	const UVendorItemDefinition* Definition = FindSlot(Item) ? Item->GetDefinition() : nullptr;
	return Definition && Buyer ? MakeOffer(Definition, MakeBuyer(Buyer)) : FVendorOffer();
}

EVendorTransactionResult AVendor::TryReroll(AVendorRerollItem* Button, AActor* Buyer)
{
	const EVendorTransactionResult Result = ProcessReroll(Buyer);
	OnTransaction.Broadcast(Button, Buyer, Result);
	return Result;
}

TMap<ECurrencyStorage, int32> AVendor::GetRerollPrice() const { return SumPrice(RerollPrices, RerollsUsed); }
#pragma endregion

#pragma region Private Methods
void AVendor::SpawnAtSocket(UVendorSocketComponent* Socket)
{
	const bool bProduct = Socket->Type == EVendorSocketType::Product;
	if (!bProduct && !bAllowReroll) return;

	UClass* ItemClass = bProduct ? ProductItemClass.Get() : RerollItemClass.Get();
	if (!ItemClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no item class set for socket '%s'."), *GetNameSafe(this), *GetNameSafe(Socket));
		return;
	}

	UActorPoolSubsystem* Pool = GetWorld()->GetSubsystem<UActorPoolSubsystem>();
	AVendorInteractable* Spawned = Pool ? Cast<AVendorInteractable>(Pool->AcquireActor(ItemClass, Socket->GetComponentTransform())) : nullptr;
	if (!Spawned) return;

	// after the acquire, because OnReleased clears the owner and attachment
	Spawned->SetOwner(this);
	Spawned->AttachToComponent(Socket, FAttachmentTransformRules::KeepWorldTransform);
	SpawnedInteractables.Add(Spawned);
	AVendorItem* Item = Cast<AVendorItem>(Spawned);
	if (!Item) return;

	FVendorSlot& Slot = Slots.AddDefaulted_GetRef();
	Slot.Item = Item;
	Slot.Catalog = Socket->CatalogOverride ? Socket->CatalogOverride.Get() : Catalog.Get();
	Slot.bRerollable = Socket->bRerollable;
}

void AVendor::Restock(const bool bRerollOnly)
{
	TSet<const UVendorItemDefinition*> Avoid = GetDisplayedDefinitions();

	for (const FVendorSlot& Slot : Slots)
	{
		if (bRerollOnly && !Slot.bRerollable) continue;

		UVendorItemDefinition* Picked = RollItem(Slot.Catalog, Avoid);
		Slot.Item->SetDefinition(Picked);
		if (Picked) Avoid.Add(Picked);
	}

	OnRestocked.Broadcast();
}

void AVendor::RefillSlot(const FVendorSlot& Slot)
{
	// the item just sold is still on display here, so the new roll avoids it
	Slot.Item->SetDefinition(RollItem(Slot.Catalog, GetDisplayedDefinitions()));
}

const FVendorSlot* AVendor::FindSlot(const AVendorItem* Item) const
{
	for (const FVendorSlot& Slot : Slots)
	{
		if (Item && Slot.Item == Item) return &Slot;
	}
	return nullptr;
}

TSet<const UVendorItemDefinition*> AVendor::GetDisplayedDefinitions() const
{
	TSet<const UVendorItemDefinition*> Displayed;
	for (const FVendorSlot& Slot : Slots)
	{
		if (Slot.Item && Slot.Item->GetDefinition()) Displayed.Add(Slot.Item->GetDefinition());
	}
	return Displayed;
}

UVendorItemDefinition* AVendor::RollItem(const UVendorCatalog* SourceCatalog, const TSet<const UVendorItemDefinition*>& Avoid) const
{
	if (!SourceCatalog) return nullptr;

	TArray<const FVendorCatalogEntry*> Fresh;
	TArray<const FVendorCatalogEntry*> All;
	for (const FVendorCatalogEntry& Entry : SourceCatalog->Entries)
	{
		if (!Entry.Item || Entry.Weight <= 0.f) continue;
		if (Entry.Item->Tier && Entry.Item->Tier->SpawnWeight <= 0.f) continue;

		All.Add(&Entry);
		if (!Avoid.Contains(Entry.Item.Get())) Fresh.Add(&Entry);
	}
	return DrawWeighted(Fresh.IsEmpty() ? All : Fresh);
}

EVendorTransactionResult AVendor::ProcessPurchase(AVendorItem* Item, AActor* Buyer)
{
	const FVendorSlot* Slot = FindSlot(Item);
	const UVendorItemDefinition* Definition = Slot ? Item->GetDefinition() : nullptr;
	if (!Definition || !Buyer || !CanServe(Buyer)) return EVendorTransactionResult::Unavailable;

	const FVendorBuyer Customer = MakeBuyer(Buyer);
	const FVendorOffer Offer = MakeOffer(Definition, Customer);
	if (Offer.Result != EVendorTransactionResult::Success) return Offer.Result;
	if (!Charge(Customer.LocalPlayer, Offer.Price)) return EVendorTransactionResult::NotEnoughCurrency;

	for (const UVendorGrant* Reward : Definition->Grants)
	{
		if (!Reward || Reward->Grant(Customer)) continue;

		// it failed after payment (the profile didn't save), so the price goes back.
		// Grants before it are kept, the rest don't run
		ReturnPayment(Customer.LocalPlayer, Offer.Price);
		return EVendorTransactionResult::NotGrantable;
	}

	if (bRefillOnPurchase) RefillSlot(*Slot);
	return EVendorTransactionResult::Success;
}

EVendorTransactionResult AVendor::ProcessReroll(AActor* Buyer)
{
	if (!Buyer || !CanServe(Buyer) || !CanReroll()) return EVendorTransactionResult::Unavailable;

	ULocalPlayer* LocalPlayer = FindLocalPlayer(Buyer);
	const TMap<ECurrencyStorage, int32> Price = GetRerollPrice();
	const EVendorTransactionResult Funds = CheckFunds(LocalPlayer, Price);
	if (Funds != EVendorTransactionResult::Success) return Funds;
	if (!Charge(LocalPlayer, Price)) return EVendorTransactionResult::NotEnoughCurrency;

	RerollsUsed++;
	Restock(true);
	return EVendorTransactionResult::Success;
}

FVendorBuyer AVendor::MakeBuyer(AActor* Buyer) const
{
	const AController* Controller = Cast<AController>(Buyer);

	FVendorBuyer Resolved;
	Resolved.Character = Cast<AEstivalBaseCharacter>(Controller ? Controller->GetPawn() : Buyer);
	Resolved.LocalPlayer = FindLocalPlayer(Buyer);
	Resolved.Hero = Hero;

	const ULoadoutComponent* Loadout = Resolved.Character ? Resolved.Character->GetLoadout() : nullptr;
	if (!Resolved.Hero && Loadout) Resolved.Hero = Loadout->GetLoadoutOrDefault();
	return Resolved;
}

FVendorOffer AVendor::MakeOffer(const UVendorItemDefinition* Definition, const FVendorBuyer& Buyer) const
{
	FVendorOffer Offer;
	if (!Definition) return Offer;

	bool bGrantable = true;
	for (const UVendorGrant* Reward : Definition->Grants)
	{
		if (!Reward) continue;

		if (!Reward->CanGrant(Buyer)) bGrantable = false;
		Offer.Level = FMath::Max(Offer.Level, Reward->GetLevel(Buyer));
		Offer.MaxLevel = FMath::Max(Offer.MaxLevel, Reward->GetMaxLevel());
		Offer.bPermanent |= Reward->IsPermanent();
	}

	Offer.Price = SumPrice(Definition->Price, Offer.Level);
	Offer.Result = bGrantable ? CheckFunds(Buyer.LocalPlayer, Offer.Price) : EVendorTransactionResult::NotGrantable;
	return Offer;
}

EVendorTransactionResult AVendor::CheckFunds(ULocalPlayer* LocalPlayer, const TMap<ECurrencyStorage, int32>& Price) const
{
	if (Price.IsEmpty()) return EVendorTransactionResult::Success;

	const UCurrencySubsystem* Currency = UGameInstance::GetSubsystem<UCurrencySubsystem>(GetGameInstance());
	if (!LocalPlayer || !Currency) return EVendorTransactionResult::NoPlayer;

	for (const TPair<ECurrencyStorage, int32>& Total : Price)
	{
		if (Currency->GetCurrency(LocalPlayer, Total.Key) < Total.Value) return EVendorTransactionResult::NotEnoughCurrency;
	}
	return EVendorTransactionResult::Success;
}

bool AVendor::Charge(ULocalPlayer* LocalPlayer, const TMap<ECurrencyStorage, int32>& Price) const
{
	if (Price.IsEmpty()) return true;

	UCurrencySubsystem* Currency = UGameInstance::GetSubsystem<UCurrencySubsystem>(GetGameInstance());
	if (!LocalPlayer || !Currency) return false;

	TMap<ECurrencyStorage, int32> Charged;
	for (const TPair<ECurrencyStorage, int32>& Total : Price)
	{
		if (!Currency->TryConsumeCurrency(LocalPlayer, Total.Key, Total.Value))
		{
			// the permanent balance can fail to save, so what was already taken is given back and
			// a multi-currency price never charges half
			ReturnPayment(LocalPlayer, Charged);
			return false;
		}
		Charged.Add(Total.Key, Total.Value);
	}
	return true;
}

void AVendor::ReturnPayment(ULocalPlayer* LocalPlayer, const TMap<ECurrencyStorage, int32>& Price) const
{
	UCurrencySubsystem* Currency = UGameInstance::GetSubsystem<UCurrencySubsystem>(GetGameInstance());
	if (!LocalPlayer || !Currency) return;

	for (const TPair<ECurrencyStorage, int32>& Total : Price) Currency->AddCurrency(LocalPlayer, Total.Key, Total.Value);
}
#pragma endregion