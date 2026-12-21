#pragma once

#include "Engine/DataAsset.h"
#include "CoreMinimal.h"

#include "InputPromptData.generated.h"

UENUM(BlueprintType)
enum class EInputPromptDevice : uint8
{
	KeyboardMouse,
	Xbox,
	PlayStation
};

USTRUCT(BlueprintType)
struct FInputPromptSet
{
	GENERATED_BODY()
	
	// Character Select
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> PreviousCharacter;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> NextCharacter;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> PreviousAbility;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> NextAbility;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Submit;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Back;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Interact;
};

UCLASS()
class PROJECTESTIVAL_API UInputPromptData : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TMap<EInputPromptDevice, FInputPromptSet> PromptSets;
};
