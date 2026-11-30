// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Systems/Dimitris/CurrencyTypes.h"
#include "VendorData.generated.h"

class UStaticMesh;
class UTexture2D;
class ULocalPlayer;
class ULoadout;
class AEstivalBaseCharacter;

/** One currency amount, paid through UCurrencySubsystem. Storage picks the balance: Run (runes) or Permanent (fragments). */
USTRUCT(BlueprintType)
struct FVendorPrice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vendor")
	ECurrencyStorage Storage = ECurrencyStorage::Run;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vendor", meta = (ClampMin = "0"))
	int32 Amount = 0;

	/** Added to Amount for every level the buyer already has, so each upgrade level costs more. 
	 * On reroll prices, for every reroll already used. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vendor", meta = (ClampMin = "0"))
	int32 IncreasePerLevel = 0;

	int32 GetAmount(const int32 Level) const { return Amount + IncreasePerLevel * FMath::Max(Level, 0); }
};

/** Who is buying. The vendor resolves it once and hands it to every grant, so they all agree on the player and the hero. */
USTRUCT(BlueprintType)
struct FVendorBuyer
{
	GENERATED_BODY()

	/** The hero that came to the vendor. Null when the buyer isn't a hero. */
	UPROPERTY(BlueprintReadOnly, Category = "Vendor")
	TObjectPtr<AEstivalBaseCharacter> Character;

	/** Whose profile pays and keeps permanent upgrades. Null for bots. */
	UPROPERTY(BlueprintReadOnly, Category = "Vendor")
	TObjectPtr<ULocalPlayer> LocalPlayer;

	/** The hero that per-hero upgrades go to: the vendor's class, or the hero the buyer is playing when the vendor has none. */
	UPROPERTY(BlueprintReadOnly, Category = "Vendor")
	TObjectPtr<ULoadout> Hero;
};

/** What a purchase gives the buyer: a temporary stat boost, an ability upgrade, a stat upgrade...
 * Stateless, because one instance lives in the item asset and is shared by every vendor selling it.
 * */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class PROJECTESTIVAL_API UVendorGrant : public UObject
{
	GENERATED_BODY()

public:
	/** Checked before the buyer is charged, so a grant that can't apply (maxed, already unlocked) refuses the purchase for free. */
	UFUNCTION(BlueprintNativeEvent, Category = "Vendor")
	bool CanGrant(const FVendorBuyer& Buyer) const;
	virtual bool CanGrant_Implementation(const FVendorBuyer& Buyer) const { return true; }

	/** Runs after the buyer paid. Returning false gives the payment back, for a grant that failed (a profile that didn't save). */
	UFUNCTION(BlueprintNativeEvent, Category = "Vendor")
	bool Grant(const FVendorBuyer& Buyer) const;
	virtual bool Grant_Implementation(const FVendorBuyer& Buyer) const { return true; }

	/** Levels the buyer already has of what this gives (an ability's bought levels, a stat upgrade's rank).
	 * The price goes up per level from it. */
	UFUNCTION(BlueprintNativeEvent, Category = "Vendor")
	int32 GetLevel(const FVendorBuyer& Buyer) const;
	virtual int32 GetLevel_Implementation(const FVendorBuyer& Buyer) const { return 0; }

	/** How many levels there are to buy. 0 for grants without levels, like stat boosts. */
	UFUNCTION(BlueprintNativeEvent, Category = "Vendor")
	int32 GetMaxLevel() const;
	virtual int32 GetMaxLevel_Implementation() const { return 0; }

	/** Kept in the profile, instead of lasting for this run only. */
	UFUNCTION(BlueprintNativeEvent, Category = "Vendor")
	bool IsPermanent() const;
	virtual bool IsPermanent_Implementation() const { return false; }
};

/** A rarity bracket (Common, Rare, Epic, Legendary...). Its items share its spawn chance. */
UCLASS(BlueprintType)
class PROJECTESTIVAL_API UVendorTier : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText DisplayName;

	/** For the item's icon, ground VFX and panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FLinearColor Color = FLinearColor::White;

	/** 0 to 1, relative to the other tiers on offer (they don't need to add up to 1).
	 * Inside the tier items are picked by their own catalog weight,
	 * so adding items to a tier never changes how often the tier turns up.
	 * */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float SpawnWeight = 1.f;
};

/** Something a vendor can sell. Run vendors and permanent vendors use the same asset,
 * they only differ in the currencies and grants inside. */
UCLASS(BlueprintType)
class PROJECTESTIVAL_API UVendorItemDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	TObjectPtr<UTexture2D> Icon;

	/** Shown on the vendor's socket. Leave empty to drive the visuals from the item Blueprint instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UStaticMesh> DisplayMesh;

	/** Rarity. Sets the spawn chance only, the price is the item's own.
	 * Leave empty for items with no rarity, like the permanent vendor's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	TObjectPtr<UVendorTier> Tier;

	/** What the buyer pays, one entry per currency. Empty = free. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	TArray<FVendorPrice> Price;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Execution")
	TArray<TObjectPtr<UVendorGrant>> Grants;
};

USTRUCT(BlueprintType)
struct FVendorCatalogEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vendor")
	TObjectPtr<UVendorItemDefinition> Item;

	/** 0 to 1. 0 = never. Within a tier, relative to that tier's other items. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vendor", meta = (ClampMin = "0", ClampMax = "1"))
	float Weight = 1.f;
};

/** Pool a vendor draws its stock from. Different catalogs give run, permanent, or per-room vendors. */
UCLASS(BlueprintType)
class PROJECTESTIVAL_API UVendorCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vendor")
	TArray<FVendorCatalogEntry> Entries;
};