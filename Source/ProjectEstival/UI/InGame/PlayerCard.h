#pragma once

#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "CoreMinimal.h"

#include "PlayerCard.generated.h"

class UMaterialInstanceDynamic;
class UCommonActionWidget;
class UHorizontalBox;
class UProgressBar;
class UCanvasPanel;
class APlayerBase;
class UTextBlock;
class USizeBox;
class UBorder;
class UImage;

UCLASS()
class PROJECTESTIVAL_API UPlayerCard : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Game HUD")
	void InitializeCard(APlayerBase* InPlayer, int32 InPartyIndex, const FLinearColor& InPlayerColor);
	void SetMirrored(bool bMirror) const;
	void SetCardAlignment(const FVector2D& Alignment) const;

	UFUNCTION(BlueprintPure, Category = "Game HUD")
	APlayerBase* GetPlayer() const { return Player; }
	
	UFUNCTION(BlueprintPure, Category = "Game HUD")
	int32 GetPartyIndex() const { return PartyIndex; }
	
protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> CardPanel;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CardBorder;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> TagBorder;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> TagColor;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ProfileText;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CharacterTitle;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Avatar;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> HorizontalLayout;
	
	UPROPERTY(BlueprintReadOnly, Category = "Game HUD")
	TObjectPtr<APlayerBase> Player = nullptr;
	
	UPROPERTY(BlueprintReadOnly, Category = "Game HUD")
	int32 PartyIndex = INDEX_NONE;
	
	// Stats
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> CorruptionBar;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Ability0;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActionWidget> Ability0_Prompt;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> Ability0_Slot;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Ability1;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActionWidget> Ability1_Prompt;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> Ability1_Slot;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Ability2;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActionWidget> Ability2_Prompt;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> Ability2_Slot;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Ability3;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActionWidget> Ability3_Prompt;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> Ability3_Slot;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Elixir;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActionWidget> Elixir_Prompt;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> Elixir_Slot;
	
private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> AvatarMaterial;
	TArray<TObjectPtr<UMaterialInstanceDynamic>> AbilityMaterials;
	TArray<FGameplayTag> AbilitySlotTags;
	
	void SetAvatar(UTexture2D* Icon);
	void SetAbilityIcon(int32 AbilityIndex, class UTexture2D* Icon);
	void UpdateAbilityCooldowns();
	
	UFUNCTION()
	void OnResourceChanged(FGameplayTag Stat, float NewValue, float OldValue, float MaxValue) const;
};
