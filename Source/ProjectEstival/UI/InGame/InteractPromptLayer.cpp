#include "UI/InGame/InteractPromptLayer.h"

#include "Systems/Maria/Interaction System/InteractionComponent.h"
#include "Systems/Maria/Interaction System/Interactable.h"
#include "Systems/Core/Profiles/PartySubsystem.h"
#include "UI/InGame/InteractPromptWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"

void UInteractPromptLayer::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	const UPartySubsystem* Party = GI->GetSubsystem<UPartySubsystem>();
	const TArray<ULocalPlayer*>& LocalPlayers = GI->GetLocalPlayers();

	// How many prompts already sit on each target this frame
	TMap<const AActor*, int32> StackCounts;

	for (int32 Index = 0; Index < LocalPlayers.Num(); ++Index)
	{
		UInteractPromptWidget* Prompt = GetOrCreatePrompt(Index);
		if (!Prompt) continue;

		const ULocalPlayer* LocalPlayer = LocalPlayers[Index];
		const APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		const UInteractionComponent* Interaction = Pawn ? Pawn->FindComponentByClass<UInteractionComponent>() : nullptr;
		UObject* Target = Interaction ? Interaction->GetCurrentTarget() : nullptr;
		const AActor* TargetActor = Target ? Interaction->GetTargetActor(Target) : nullptr;

		FVector2D ScreenPosition;
		if (!TargetActor || !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), TargetActor->GetActorLocation() + FVector(0.f, 0.f, HeightOffset), ScreenPosition, false))
		{
			Prompt->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		int32& StackIndex = StackCounts.FindOrAdd(TargetActor);
		ScreenPosition.Y -= StackIndex * StackSpacing;
		++StackIndex;

		FInputPromptSet PromptSet;
		UTexture2D* Icon = Party && Party->GetInputPromptSetForPlayer(LocalPlayer, PromptSet) ? PromptSet.Interact.Get() : nullptr;
		const FLinearColor Color = Party ? Party->GetPlayerColor(LocalPlayer) : FLinearColor::White;
		const FText TargetText = IInteractable::Execute_GetInteractText(Target);

		Prompt->SetPrompt(Icon, TargetText.IsEmpty() ? DefaultText : TargetText, Interaction->GetHoldProgress(), Color);
		CastChecked<UCanvasPanelSlot>(Prompt->Slot)->SetPosition(ScreenPosition);
		Prompt->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	for (int32 Index = LocalPlayers.Num(); Index < Prompts.Num(); ++Index) Prompts[Index]->SetVisibility(ESlateVisibility::Collapsed);
}

UInteractPromptWidget* UInteractPromptLayer::GetOrCreatePrompt(const int32 Index)
{
	if (Prompts.IsValidIndex(Index)) return Prompts[Index];
	if (!PromptClass || !PromptCanvas) return nullptr;

	UInteractPromptWidget* Prompt = CreateWidget<UInteractPromptWidget>(this, PromptClass);
	if (!Prompt) return nullptr;

	UCanvasPanelSlot* PromptSlot = PromptCanvas->AddChildToCanvas(Prompt);
	PromptSlot->SetAutoSize(true);
	PromptSlot->SetAlignment(FVector2D(0.5f, 1.f)); // Bottom center sits on the point, so stacks grow upward

	Prompts.Add(Prompt);
	return Prompt;
}
