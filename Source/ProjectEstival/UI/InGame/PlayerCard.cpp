#include "UI/InGame/PlayerCard.h"

#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "Systems/Core/Profiles/PlayerProfileSaveGame.h"
#include "Systems/Core/Characters/CharacterBase.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "CommonActionWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"

void UPlayerCard::InitializeCard(APlayerBase* InPlayer, const int32 InPartyIndex, const FLinearColor& InPlayerColor)
{
	Player = InPlayer;
	PartyIndex = InPartyIndex;
	
	if (Player && Player->GetResources()) Player->GetResources()->OnResourceChanged.AddDynamic(this, &UPlayerCard::OnResourceChanged);
	
	const ULoadoutComponent* LoadoutComponent = Player ? Player->GetLoadout() : nullptr;
	const ULoadout* Loadout = LoadoutComponent ? LoadoutComponent->GetLoadout() : nullptr;
	if (CharacterTitle) CharacterTitle->SetText(Loadout ? Loadout->DisplayName : FText::GetEmpty());
	SetAvatar(Loadout ? Loadout->Icon : nullptr);
	
	static const FName AbilitySlotNames[] = { TEXT("Ability.First"), TEXT("Ability.Second"), TEXT("Ability.Third"), TEXT("Ability.Fourth"), TEXT("Ability.Potion") };
	AbilitySlotTags.Reset(UE_ARRAY_COUNT(AbilitySlotNames));
	for (int32 AbilityIndex = 0; AbilityIndex < UE_ARRAY_COUNT(AbilitySlotNames); ++AbilityIndex)
	{
		const FGameplayTag SlotTag = FGameplayTag::RequestGameplayTag(AbilitySlotNames[AbilityIndex], false);
		AbilitySlotTags.Add(SlotTag);
		const UAbilityDefinition* Ability = Loadout && SlotTag.IsValid() ? Loadout->Abilities.FindRef(SlotTag) : nullptr;
		SetAbilityIcon(AbilityIndex, Ability ? Ability->Icon : nullptr);
	}
	UpdateAbilityCooldowns();
	
	FText ProfileName = FText::FromString(TEXT("AI"));
	const FLinearColor ProfileColor = InPlayerColor;
	const UGameInstance* GameInstance = GetGameInstance();
	const APlayerController* PlayerController = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (const UPartySubsystem* Directory = GameInstance ? GameInstance->GetSubsystem<UPartySubsystem>() : nullptr; Directory && LocalPlayer)
	{
		const UPlayerProfileSubsystem* Profiles = GameInstance->GetSubsystem<UPlayerProfileSubsystem>();
		if (const UPlayerProfileSaveGame* Profile = Profiles ? Profiles->GetProfile(LocalPlayer) : nullptr; Profile && !Profile->Profile.ProfileName.IsEmpty()) ProfileName = FText::FromString(Profile->Profile.ProfileName);
		
		if (Ability0_Prompt)
		{
			Ability0_Prompt->GetParent()->SetVisibility(ESlateVisibility::Visible);
			if (Ability0_Slot)
			{
				if (UHorizontalBoxSlot* SizeBoxSlot = Cast<UHorizontalBoxSlot>(Ability0_Slot->Slot)) SizeBoxSlot->SetPadding(FMargin(0.0f, 0.0f, 2.5f, 20.0f));
			}
		}
		if (Ability1_Prompt)
		{
			Ability1_Prompt->GetParent()->SetVisibility(ESlateVisibility::Visible);
			if (Ability1_Slot)
			{
				if (UHorizontalBoxSlot* SizeBoxSlot = Cast<UHorizontalBoxSlot>(Ability1_Slot->Slot)) SizeBoxSlot->SetPadding(FMargin(0.0f, 0.0f, 2.5f, 20.0f));
			}
		}
		if (Ability2_Prompt)
		{
			Ability2_Prompt->GetParent()->SetVisibility(ESlateVisibility::Visible);
			if (Ability2_Slot)
			{
				if (UHorizontalBoxSlot* SizeBoxSlot = Cast<UHorizontalBoxSlot>(Ability2_Slot->Slot)) SizeBoxSlot->SetPadding(FMargin(0.0f, 0.0f, 2.5f, 20.0f));
			}
		}
		if (Ability3_Prompt)
		{
			Ability3_Prompt->GetParent()->SetVisibility(ESlateVisibility::Visible);
			if (Ability3_Slot)
			{
				if (UHorizontalBoxSlot* SizeBoxSlot = Cast<UHorizontalBoxSlot>(Ability3_Slot->Slot)) SizeBoxSlot->SetPadding(FMargin(0.0f, 0.0f, 2.5f, 20.0f));
			}
		}
		if (Elixir_Prompt)
		{
			Elixir_Prompt->GetParent()->SetVisibility(ESlateVisibility::Visible);
			if (Elixir_Slot)
			{
				if (UHorizontalBoxSlot* SizeBoxSlot = Cast<UHorizontalBoxSlot>(Elixir_Slot->Slot)) SizeBoxSlot->SetPadding(FMargin(0.0f, 0.0f, 2.5f, 20.0f));
			}
		}
	}
	
	if (ProfileText) ProfileText->SetText(ProfileName);
	if (CardBorder) CardBorder->SetBrushColor(ProfileColor);
	if (TagBorder) TagBorder->SetBrushColor(ProfileColor);
	if (TagColor) TagColor->SetColorAndOpacity(ProfileColor);
}

void UPlayerCard::SetMirrored(const bool bMirror) const
{
	if (HorizontalLayout) HorizontalLayout.Get()->SetFlowDirectionPreference(bMirror ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::LeftToRight);
}
void UPlayerCard::SetCardAlignment(const FVector2D& Alignment) const
{
	if (!CardPanel) return;
	if (UCanvasPanelSlot* CardPanelSlot = Cast<UCanvasPanelSlot>(CardPanel->Slot))
	{
		CardPanelSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		CardPanelSlot->SetAlignment(Alignment);
	}
}

void UPlayerCard::SetAvatar(UTexture2D* Icon)
{
	if (!Avatar) return;
	
	if (!Icon)
	{
		Avatar->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	
	if (!AvatarMaterial)
	{
		UMaterialInterface* BaseMaterial = Cast<UMaterialInterface>(Avatar->GetBrush().GetResourceObject());
		if (!BaseMaterial)
		{
			Avatar->SetVisibility(ESlateVisibility::Hidden);
			return;
		}
		
		AvatarMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (!AvatarMaterial)
		{
			Avatar->SetVisibility(ESlateVisibility::Hidden);
			return;
		}
		Avatar->SetBrushFromMaterial(AvatarMaterial);
	}
	
	AvatarMaterial->SetTextureParameterValue(TEXT("Texture"), Icon);
	Avatar->SetVisibility(ESlateVisibility::Visible);
}

void UPlayerCard::SetAbilityIcon(const int32 AbilityIndex, UTexture2D* Icon)
{
	const TArray<UImage*> AbilityImages = { Ability0, Ability1, Ability2, Ability3, Elixir };
	if (!AbilityImages.IsValidIndex(AbilityIndex) || !AbilityImages[AbilityIndex]) return;
	
	UImage* Image = AbilityImages[AbilityIndex];
	if (!Icon)
	{
		Image->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	
	if (!AbilityMaterials.IsValidIndex(AbilityIndex)) AbilityMaterials.SetNum(AbilityImages.Num());
	if (!AbilityMaterials[AbilityIndex])
	{
		UMaterialInterface* BaseMaterial = Cast<UMaterialInterface>(Image->GetBrush().GetResourceObject());
		if (!BaseMaterial)
		{
			Image->SetVisibility(ESlateVisibility::Hidden);
			return;
		}
		
		AbilityMaterials[AbilityIndex] = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (!AbilityMaterials[AbilityIndex])
		{
			Image->SetVisibility(ESlateVisibility::Hidden);
			return;
		}
		Image->SetBrushFromMaterial(AbilityMaterials[AbilityIndex]);
	}
	
	AbilityMaterials[AbilityIndex]->SetTextureParameterValue(TEXT("Texture"), Icon);
	Image->SetVisibility(ESlateVisibility::Visible);
}

void UPlayerCard::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	
	UpdateAbilityCooldowns();
}

void UPlayerCard::UpdateAbilityCooldowns()
{
	const ULoadoutComponent* LoadoutComponent = Player ? Player->GetLoadout() : nullptr;
	if (!LoadoutComponent) return;
	
	for (int32 AbilityIndex = 0; AbilityIndex < AbilitySlotTags.Num(); ++AbilityIndex)
	{
		if (!AbilityMaterials.IsValidIndex(AbilityIndex) || !AbilityMaterials[AbilityIndex]) continue;
		
		const FGameplayTag& SlotTag = AbilitySlotTags[AbilityIndex];
		const float Threshold = SlotTag.IsValid() && LoadoutComponent->IsOnCooldown(SlotTag) ? LoadoutComponent->GetCooldownRemaining01(SlotTag) : 0.0f;
		AbilityMaterials[AbilityIndex]->SetScalarParameterValue(TEXT("Threshold"), Threshold);
	}
}

void UPlayerCard::NativeDestruct()
{
	if (Player && Player->GetResources()) Player->GetResources()->OnResourceChanged.RemoveDynamic(this, &UPlayerCard::OnResourceChanged);
	
	Super::NativeDestruct();
}

void UPlayerCard::OnResourceChanged(const FGameplayTag Stat, const float NewValue, const float OldValue, const float MaxValue) const
{
	if (Stat.MatchesTagExact(TagDefinitions::Stats_Resources_Health) && HealthBar) HealthBar.Get()->SetPercent(NewValue / MaxValue);
	else if (Stat.MatchesTagExact(TagDefinitions::Stats_Resources_Corruption) && CorruptionBar) CorruptionBar.Get()->SetPercent(NewValue / MaxValue);
}
