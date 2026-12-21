#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"

#include "InteractPromptWidget.generated.h"

class UTextBlock;
class UTexture2D;
class UImage;

UCLASS()
class PROJECTESTIVAL_API UInteractPromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetPrompt(UTexture2D* Icon, const FText& Text, float Progress, const FLinearColor& Color);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ButtonIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ProgressRing;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Label;

	// Tints the button icon in the player's color, like the ring
	UPROPERTY(EditDefaultsOnly, Category = "Interact Prompt")
	bool bTintButtonIcon = true;
};
