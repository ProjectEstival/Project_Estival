#pragma once

#include "GameFramework/GameModeBase.h"
#include "CoreMinimal.h"

#include "HUBGameMode.generated.h"

class APlayerBase;
class APlayerController;
class UCharacterSelectScreen;
class UUserWidget;
enum class EManagedUIInputMode : uint8;

UCLASS()
class PROJECTESTIVAL_API AHUBGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	AHUBGameMode();
	virtual void StartPlay() override;
	
	UFUNCTION(BlueprintCallable, Category = "Hub|Character Select")
	void ReturnToCharacterSelect();
	
	UFUNCTION(BlueprintPure, Category = "Hub")
	TArray<APlayerBase*> GetParty() const;
	
protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
private:
	UPROPERTY(Transient)
	TObjectPtr<UCharacterSelectScreen> CharacterSelectScreen;
	UPROPERTY(Transient)
	TArray<TObjectPtr<APlayerBase>> Party;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|UI", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UUserWidget> InGameWidgetClass;
	
	/** Space between heroes when the party is lined up at a floor's start. */
	static constexpr float PartySpacing = 150.f;
	UPROPERTY(Transient)
	TSubclassOf<UUserWidget> CharacterSelectWidgetClass;
	FTimerHandle BindCharacterSelectTimer;
	bool bHasSpawnedParty = false;
	
	void BindCharacterSelectScreen();
	UFUNCTION()
	void HandleAllPlayersSelected();
	void SpawnParty();
	void ClearParty();
	void SetHUDBaseWidget(TSubclassOf<UUserWidget> WidgetClass, EManagedUIInputMode InputMode, bool bShowCursor) const;
	FTransform GetPartyStartTransform();
};
