#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"

#include "InteractPromptLayer.generated.h"

class UInteractPromptWidget;
class UCanvasPanel;

// Places each local player's interact prompt over the thing they can use
UCLASS()
class PROJECTESTIVAL_API UInteractPromptLayer : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> PromptCanvas;

	UPROPERTY(EditDefaultsOnly, Category = "Interact Prompt")
	TSubclassOf<UInteractPromptWidget> PromptClass;

	// Used when the target gives no text of its own
	UPROPERTY(EditDefaultsOnly, Category = "Interact Prompt")
	FText DefaultText = FText::FromString(TEXT("Interact"));

	// World units above the target's origin
	UPROPERTY(EditDefaultsOnly, Category = "Interact Prompt")
	float HeightOffset = 100.f;

	// Screen distance between stacked prompts, keep it above the prompt's height
	UPROPERTY(EditDefaultsOnly, Category = "Interact Prompt")
	float StackSpacing = 72.f;

private:
	UInteractPromptWidget* GetOrCreatePrompt(int32 Index);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInteractPromptWidget>> Prompts;
};
