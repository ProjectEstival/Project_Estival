#include "UI/InGame/InteractPromptWidget.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

void UInteractPromptWidget::SetPrompt(UTexture2D* Icon, const FText& Text, const float Progress, const FLinearColor& Color)
{
	if (ButtonIcon)
	{
		if (Icon && ButtonIcon->GetBrush().GetResourceObject() != Icon) ButtonIcon->SetBrushFromTexture(Icon);
		ButtonIcon->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bTintButtonIcon && ButtonIcon->GetColorAndOpacity() != Color) ButtonIcon->SetColorAndOpacity(Color);
	}
	if (Label && !Label->GetText().EqualTo(Text)) Label->SetText(Text);

	if (UMaterialInstanceDynamic* Ring = ProgressRing ? ProgressRing->GetDynamicMaterial() : nullptr)
	{
		Ring->SetScalarParameterValue(TEXT("Progress"), Progress);
		Ring->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
