#include "UI/InGame/InGameUI.h"

#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/GameModes/DungeonGameMode.h"
#include "Systems/Core/GameModes/HUBGameMode.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "GameFramework/PlayerController.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "UI/InGame/PlayerCard.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UInGameUI::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	if (ADungeonGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ADungeonGameMode>() : nullptr) GameMode->OnFloorStarted.AddUniqueDynamic(this, &UInGameUI::OnFloorStarted);
	
	// Party spawning may finish after the shared base widget is initialized
	if (const UWorld* World = GetWorld())World->GetTimerManager().SetTimerForNextTick(this, &UInGameUI::InitializePlayerCards);
}

void UInGameUI::NativeDestruct()
{
	if (ADungeonGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ADungeonGameMode>() : nullptr)GameMode->OnFloorStarted.RemoveDynamic(this, &UInGameUI::OnFloorStarted);
	
	Super::NativeDestruct();
}

void UInGameUI::OnFloorStarted(const int32)
{
	InitializePlayerCards();
}

void UInGameUI::InitializePlayerCards()
{
	if (!PlayerCardsPanel || !PlayerCardClass) return;
	
	TArray<APlayerBase*> Party;
	if (const UWorld* World = GetWorld())
	{
		if (const ADungeonGameMode* DungeonGameMode = World->GetAuthGameMode<ADungeonGameMode>()) Party = DungeonGameMode->GetParty();
		else if (const AHUBGameMode* HubGameMode = World->GetAuthGameMode<AHUBGameMode>()) Party = HubGameMode->GetParty();
	}
	if (Party.IsEmpty()) return;
	const UPartySubsystem* Directory = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr;
	TSet<int32> UsedColorSlots;
	if (Directory && GetGameInstance())
	{
		for (const ULocalPlayer* LocalPlayer : GetGameInstance()->GetLocalPlayers())
		{
			const int32 ColorSlot = Directory->GetPlayerColorSlot(LocalPlayer);
			if (ColorSlot != INDEX_NONE) UsedColorSlots.Add(ColorSlot);
		}
	}
	
	PlayerCardsPanel->ClearChildren();
	PlayerCards.Reset();
	
	constexpr int32 RequiredCardCount = 4;
	for (int32 PartyIndex = 0; PartyIndex < RequiredCardCount; ++PartyIndex)
	{
		APlayerBase* PartyMember = Party.IsValidIndex(PartyIndex) ? Party[PartyIndex] : nullptr;
		int32 ColorSlot = INDEX_NONE;
		FLinearColor PlayerColor = FLinearColor::White;
		APlayerController* PlayerController = nullptr;
		if (Directory && PartyMember)
		{
			PlayerController = Cast<APlayerController>(PartyMember->GetController());
			if (const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr) ColorSlot = Directory->GetPlayerColorSlot(LocalPlayer);
			if (ColorSlot == INDEX_NONE) ColorSlot = Directory->GetNextAvailableColorSlot(UsedColorSlots);
			UsedColorSlots.Add(ColorSlot);
			PlayerColor = Directory->GetPlayerColorForSlot(ColorSlot);
			PartyMember->SetPlayerColor(PlayerColor);
		}
		
		UPlayerCard* Card = CreateWidget<UPlayerCard>(PlayerController ? PlayerController : GetOwningPlayer(), PlayerCardClass);
		if (!Card) continue;
		UE_LOG(LogTemp, Warning, TEXT("OwningPlayer: %p"), Card->GetOwningPlayer());
		
		Card->InitializeCard(PartyMember, PartyIndex, PlayerColor);
		if (PartyIndex % 2 != 0) Card->SetMirrored(true);
		else Card->SetMirrored(false);
		if (UCanvasPanelSlot* CanvasSlot = PlayerCardsPanel->AddChildToCanvas(Card))
		{
			const FMargin CardPadding(PlayerCardPadding);
			
			FAnchors Anchors;
			FVector2D Alignment;
			FVector2D Position;
			
			switch (PartyIndex)
			{
				case 0: // Top Left
					Anchors = FAnchors(0.0f, 0.0f);
					Alignment = FVector2D(0.0f, 0.0f);
					Position = FVector2D(CardPadding.Left, CardPadding.Top);
					break;
				case 1: // Top Right
					Anchors = FAnchors(1.0f, 0.0f);
					Alignment = FVector2D(1.0f, 0.0f);
					Position = FVector2D(-CardPadding.Right, CardPadding.Top);
					break;
				case 2: // Bottom Left
					Anchors = FAnchors(0.0f, 1.0f);
					Alignment = FVector2D(0.0f, 1.0f);
					Position = FVector2D(CardPadding.Left, -CardPadding.Bottom);
					break;
				case 3: // Bottom Right
					Anchors = FAnchors(1.0f, 1.0f);
					Alignment = FVector2D(1.0f, 1.0f);
					Position = FVector2D(-CardPadding.Right, -CardPadding.Bottom);
					break;
				default:
					return;
			}
			
			CanvasSlot->SetAnchors(Anchors);
			//CanvasSlot->SetAlignment(Alignment);
			CanvasSlot->SetPosition(Position);
			Card->SetCardAlignment(Alignment);
		}
		// Previously used for cards in bottom center
		// if (UPanelSlot* CardSlot = PlayerCardsPanel->AddChild(Card))
		// {
		// 	const FMargin CardSlotPadding(PlayerCardPadding);
		// 	if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(CardSlot)) HorizontalSlot->SetPadding(CardSlotPadding);
		// 	else if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(CardSlot)) VerticalSlot->SetPadding(CardSlotPadding);
		// 	else if (UGridSlot* GridSlot = Cast<UGridSlot>(CardSlot)) GridSlot->SetPadding(CardSlotPadding);
		// 	else if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(CardSlot)) OverlaySlot->SetPadding(CardSlotPadding);
		// }
		PlayerCards.Add(Card);
	}
}
