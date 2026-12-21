#include "UI/CharacterSelect/CharacterSelectScreen.h"

#include "Systems/Core/Profiles/PartySubsystem.h"
#include "UI/CharacterSelect/CharacterSelectCard.h"
#include "GameFramework/PlayerController.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/PanelSlot.h"
#include "Components/GridSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Systems/Mike/Combat/Loadouts/Loadout.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"
#include "Systems/Core/Profiles/PlayerProfileSubsystem.h"
#include "Systems/Core/Profiles/PlayerProfileSaveGame.h"
#include "GameplayTagContainer.h"
#include "Systems/Core/EstivalGameInstance.h"
#include "Systems/Core/Characters/PlayerBase.h"

void UCharacterSelectScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (UPartySubsystem* Party = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr) Party->SetPhase(EPartyPhase::CharacterSelect);
	if (!CharacterCardsPanel || !CharacterSelectCardClass) return;
	
	Characters = Cast<UEstivalGameInstance>(GetGameInstance())->GetHeroClasses().Array();
	CharacterCardsPanel->ClearChildren();
	AvailableCharacters.Reset();
	constexpr int32 CardCount = 4;
	for (int32 Index = 0; Index < CardCount; ++Index)
	{
		if (Characters.IsValidIndex(Index) && Characters[Index].GetDefaultObject()->GetLoadout()->DefaultLoadout && Characters[Index]) AvailableCharacters.Add(Index);
		if (UCharacterSelectCard* Card = CreateWidget<UCharacterSelectCard>(GetOwningPlayer(), CharacterSelectCardClass))
		{
			Card->InitializeCard(Index, FText::GetEmpty());
			Card->SetPlayerAssigned(false);
			if (UPanelSlot* AddedCardSlot = CharacterCardsPanel->AddChild(Card))
			{
				const FMargin CardSlotPadding(CharacterCardPadding);
				if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(AddedCardSlot)) HorizontalSlot->SetPadding(CardSlotPadding);
				else if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(AddedCardSlot)) VerticalSlot->SetPadding(CardSlotPadding);
				else if (UGridSlot* GridSlot = Cast<UGridSlot>(AddedCardSlot)) GridSlot->SetPadding(CardSlotPadding);
				else if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(AddedCardSlot)) OverlaySlot->SetPadding(CardSlotPadding);
			}
			CharacterSelectCards.Add(Card);
		}
	}
	const UGameInstance* GI = GetGameInstance();
	UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	const UPlayerProfileSubsystem* Profiles = GI ? GI->GetSubsystem<UPlayerProfileSubsystem>() : nullptr;
	if (GI && Party)
	{
		// Slot order is the logical player order. GetLocalPlayers() is engine
		// creation order and can place the keyboard/local-player anchor first.
		for (const FPartySlot& PartySlot : Party->GetSlots())
		{
			if (ULocalPlayer* Player = PartySlot.LocalPlayer.Get(); PartySlot.ProfileId.IsValid() && IsValid(Player) && PartySlot.SlotIndex < CharacterSelectCards.Num())
			{
				UCharacterSelectCard* Card = CharacterSelectCards[PartySlot.SlotIndex];
				const UPlayerProfileSaveGame* ProfileSave = Profiles ? Profiles->GetProfile(Player) : nullptr;
				Card->SetProfile(ProfileSave ? FText::FromString(ProfileSave->Profile.ProfileName) : FText::GetEmpty(), PartySlot.Color);
				if (FInputPromptSet PromptSet; Party->GetInputPromptSetForPlayer(Player, PromptSet)) Card->SetInputPrompts(PromptSet);
				FocusedCharacterByPlayer.Add(Player, AvailableCharacters.IsEmpty() ? INDEX_NONE : AvailableCharacters[0]);
				PlayerCardSlotByPlayer.Add(Player, PartySlot.SlotIndex);
				FocusedAbilityByPlayer.Add(Player, 0);
				Card->SetPlayerAssigned(true);
			}
		}
	}
	RefreshCardStates();
	if (GI && Party)
	{
		for (const TPair<TObjectPtr<ULocalPlayer>, int32>& Entry : PlayerCardSlotByPlayer)
		{
			if (!CharacterSelectCards.IsValidIndex(Entry.Value)) continue;
			UCharacterSelectCard* Card = CharacterSelectCards[Entry.Value];
			Party->FocusWidget(Entry.Key, Card);
			Card->FocusAbility(0, Entry.Key->GetPlayerController(GetWorld()));
		}
	}
}

ULocalPlayer* UCharacterSelectScreen::ResolvePlayer(const APlayerController* PlayerController) const
{
	return IsValid(PlayerController) ? PlayerController->GetLocalPlayer() : GetOwningLocalPlayer();
}

bool UCharacterSelectScreen::HandleUIInputAction_Implementation(const EUIInputAction Action, APlayerController* Instigator)
{
	ULocalPlayer* Player = IsValid(Instigator) ? Instigator->GetLocalPlayer() : nullptr;
	if (!IsValid(Player) || !FocusedCharacterByPlayer.Contains(Player)) return false;
	switch (Action)
	{
		case EUIInputAction::Submit:
			return HandlePlayerSubmit(Player);
		
		case EUIInputAction::Back:
			return HandlePlayerBack(Instigator);
		
		case EUIInputAction::PreviousAbility:
			NavigateAbility(Instigator, -1);
			return true;
		
		case EUIInputAction::NextAbility:
			NavigateAbility(Instigator, 1);
			return true;
		
		case EUIInputAction::PreviousCharacter:
			NavigateCharacter(Instigator, -1);
			return true;
		
		case EUIInputAction::NextCharacter:
			NavigateCharacter(Instigator, 1);
			return true;
		
		default:
			return false;
	}
}

void UCharacterSelectScreen::NavigateCharacter(APlayerController* PlayerController, const int32 Direction)
{
	ULocalPlayer* Player = ResolvePlayer(PlayerController);
	if (!IsValid(Player) || ConfirmedCharacterByPlayer.Contains(Player) || AvailableCharacters.IsEmpty()) return;
	const int32 CurrentIndex = FocusedCharacterByPlayer.FindRef(Player);
	int32 Position = AvailableCharacters.IndexOfByKey(CurrentIndex);
	if (Position == INDEX_NONE) Position = 0;
	Position = (Position + (Direction < 0 ? -1 : 1) + AvailableCharacters.Num()) % AvailableCharacters.Num();
	FocusedCharacterByPlayer.Add(Player, AvailableCharacters[Position]);
	RefreshCardStates();
	if (const int32* CardIndex = PlayerCardSlotByPlayer.Find(Player); CardIndex && CharacterSelectCards.IsValidIndex(*CardIndex)) CharacterSelectCards[*CardIndex]->FocusAbility(FocusedAbilityByPlayer.FindRef(Player), Player->GetPlayerController(GetWorld()));
}
void UCharacterSelectScreen::NavigateAbility(APlayerController* PlayerController, const int32 Direction)
{
	ULocalPlayer* Player = ResolvePlayer(PlayerController);
	if (!IsValid(Player)) return;
	const int32 CurrentIndex = FocusedAbilityByPlayer.FindRef(Player);
	const int32 NextIndex = (CurrentIndex + (Direction < 0 ? -1 : 1) + 4) % 4;
	FocusedAbilityByPlayer.Add(Player, NextIndex);
	if (const int32* CardIndex = PlayerCardSlotByPlayer.Find(Player); CardIndex && CharacterSelectCards.IsValidIndex(*CardIndex)) CharacterSelectCards[*CardIndex]->FocusAbility(NextIndex, PlayerController);
}

bool UCharacterSelectScreen::HandlePlayerSubmit(ULocalPlayer* Player)
{
	if (!IsValid(Player) || !PlayerCardSlotByPlayer.Contains(Player)) return false;
	if (const int32* CharacterIndex = FocusedCharacterByPlayer.Find(Player)) ConfirmCharacter(*CharacterIndex, Player->GetPlayerController(GetWorld()));
	return true;
}
void UCharacterSelectScreen::ConfirmCharacter(const int32 CharacterIndex, APlayerController* PlayerController)
{
	ULocalPlayer* Player = ResolvePlayer(PlayerController);
	if (!IsValid(Player) || ConfirmedCharacterByPlayer.Contains(Player) || !AvailableCharacters.Contains(CharacterIndex)) return;
	ConfirmedCharacterByPlayer.Add(Player, CharacterIndex);
	AvailableCharacters.Remove(CharacterIndex);
	for (TPair<TObjectPtr<ULocalPlayer>, int32>& Entry : FocusedCharacterByPlayer)
	{
		if (Entry.Key.Get() != Player && Entry.Value == CharacterIndex) Entry.Value = AvailableCharacters.IsEmpty() ? INDEX_NONE : AvailableCharacters[0];
	}
	FocusedCharacterByPlayer.Add(Player, CharacterIndex);
	RefreshCardStates();
	CompleteIfReady();
}

bool UCharacterSelectScreen::HandlePlayerBack(APlayerController* PlayerController)
{
	ULocalPlayer* Player = ResolvePlayer(PlayerController);
	if (!IsValid(Player)) return false;
	const int32* SelectedIndex = ConfirmedCharacterByPlayer.Find(Player);
	if (!SelectedIndex) return false;
	AvailableCharacters.Add(*SelectedIndex);
	AvailableCharacters.Sort();
	ConfirmedCharacterByPlayer.Remove(Player);
	FocusedCharacterByPlayer.Add(Player, *SelectedIndex);
	RefreshPlayerCard(Player);
	return true;
}

void UCharacterSelectScreen::ResetSelection()
{
	AvailableCharacters.Reset();
	for (int32 Index = 0; Index < Characters.Num(); ++Index)
	{
		if (Characters[Index] && Characters[Index].GetDefaultObject()->GetLoadout()->DefaultLoadout) AvailableCharacters.Add(Index);
	}
	ConfirmedCharacterByPlayer.Reset();
	bHasCompletedSelection = false;
	for (TPair<TObjectPtr<ULocalPlayer>, int32>& Entry : FocusedCharacterByPlayer) Entry.Value = AvailableCharacters.IsEmpty() ? INDEX_NONE : AvailableCharacters[0];
	RefreshCardStates();
	if (UPartySubsystem* Party = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr)
	{
		Party->SelectedCharacters.Empty();
		for (const FPartySlot& PartySlot : Party->GetSlots())
		{
			if (PartySlot.SelectedCharacter) Party->SetSelectedCharacter(PartySlot.SlotIndex, nullptr);
		}
		Party->SetPhase(EPartyPhase::CharacterSelect);
	}
}
bool UCharacterSelectScreen::HandleBack_Implementation(APlayerController* Instigator)
{
	return HandlePlayerBack(Instigator);
}
void UCharacterSelectScreen::OnBackPopped_Implementation(APlayerController* Instigator)
{
	HandlePlayerBack(Instigator);
}

void UCharacterSelectScreen::RefreshCardStates()
{
	for (const TPair<TObjectPtr<ULocalPlayer>, int32>& Entry : PlayerCardSlotByPlayer)
	{
		RefreshPlayerCard(Entry.Key);
	}
}
void UCharacterSelectScreen::RefreshPlayerCard(ULocalPlayer* Player)
{
	const int32* SlotIndex = PlayerCardSlotByPlayer.Find(Player);
	if (!SlotIndex || !CharacterSelectCards.IsValidIndex(*SlotIndex)) return;
	UCharacterSelectCard* Card = CharacterSelectCards[*SlotIndex];
	if (!IsValid(Card)) return;
	const int32* ConfirmedIndex = ConfirmedCharacterByPlayer.Find(Player);
	const int32* FocusedIndex = FocusedCharacterByPlayer.Find(Player);
	const int32 DisplayIndex = ConfirmedIndex ? *ConfirmedIndex : FocusedIndex ? *FocusedIndex : INDEX_NONE;
	ULoadout* Loadout = Characters.IsValidIndex(DisplayIndex) ? Characters[DisplayIndex].GetDefaultObject()->GetLoadout()->DefaultLoadout : nullptr;
	Card->SetLoadout(Loadout);
	TArray<FCharacterSelectAbilityInfo> AbilityInfos;
	static const FName AbilitySlotNames[] = { TEXT("Ability.First"), TEXT("Ability.Second"), TEXT("Ability.Third"), TEXT("Ability.Fourth") };
	for (const FName SlotName : AbilitySlotNames)
	{
		auto& [Name, Description, Icon] = AbilityInfos.AddDefaulted_GetRef();
		if (const FGameplayTag SlotTag = FGameplayTag::RequestGameplayTag(SlotName, false); Loadout && SlotTag.IsValid())
		{
			if (const TObjectPtr<UAbilityDefinition>* Ability = Loadout->Abilities.Find(SlotTag); Ability && IsValid(Ability->Get()))
			{
				Name = Ability->Get()->DisplayName;
				Description = Ability->Get()->Description;
				Icon = Ability->Get()->Icon;
			}
		}
	}
	Card->SetAbilities(AbilityInfos);
	Card->SetSelected(ConfirmedCharacterByPlayer.Contains(Player));
	Card->SetTargeted(DisplayIndex != INDEX_NONE && Characters.IsValidIndex(DisplayIndex));
	Card->SetIsEnabled(true);
}

void UCharacterSelectScreen::CompleteIfReady()
{
	if (bHasCompletedSelection) return;
	const UGameInstance* GI = GetGameInstance();
	UPartySubsystem* Party = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!GI || !Party) return;
	int32 AssignedProfileCount = 0;
	for (const ULocalPlayer* Player : GI->GetLocalPlayers()) if (Party->GetProfileId(Player).IsValid()) ++AssignedProfileCount;
	if (ConfirmedCharacterByPlayer.Num() < AssignedProfileCount) return;
	
	// Save choices to the authoritative party slots. Gameplay reads these values directly from PartySubsystem.
	Party->SelectedCharacters.Empty();
	for (const TPair<TObjectPtr<ULocalPlayer>, int32>& Entry : ConfirmedCharacterByPlayer)
	{
		Party->SelectedCharacters.Add(Entry.Key, Characters[Entry.Value]);
		if (const FPartySlot* PartySlot = Party->FindSlot(Entry.Key)) Party->SetSelectedCharacter(PartySlot->SlotIndex, Characters[Entry.Value]);
	}
	Party->SetPhase(EPartyPhase::Gameplay);
	
	bHasCompletedSelection = true;
	OnAllPlayersSelected.Broadcast();
}
