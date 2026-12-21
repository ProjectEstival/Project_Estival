#include "HUBGameMode.h"

#include "UI/CharacterSelect/CharacterSelectScreen.h"
#include "UI/HUDs/HUDBase.h"
#include "Systems/Core/Profiles/PartySubsystem.h"
#include "Systems/Core/Characters/PlayerBase.h"
#include "Systems/Dimitris/LevelLoadingSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "TimerManager.h"

AHUBGameMode::AHUBGameMode()
{
	DefaultPawnClass = APlayerBase::StaticClass();
}

void AHUBGameMode::StartPlay()
{
	Super::StartPlay();
	
	if (GetWorld()) GetWorldTimerManager().SetTimerForNextTick(this, &AHUBGameMode::BindCharacterSelectScreen);
}

void AHUBGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld()) GetWorldTimerManager().ClearTimer(BindCharacterSelectTimer);
	if (IsValid(CharacterSelectScreen)) CharacterSelectScreen->OnAllPlayersSelected.RemoveDynamic(this, &AHUBGameMode::HandleAllPlayersSelected);
	ClearParty();
	
	Super::EndPlay(EndPlayReason);
}

void AHUBGameMode::BindCharacterSelectScreen()
{
	if (IsValid(CharacterSelectScreen)) return;
	const UGameInstance* GI = GetGameInstance();
	const ULocalPlayer* FirstPlayer = GI ? GI->GetLocalPlayerByIndex(0) : nullptr;
	const APlayerController* FirstController = FirstPlayer ? FirstPlayer->GetPlayerController(GetWorld()) : nullptr;
	const AHUDBase* HUD = FirstController ? Cast<AHUDBase>(FirstController->GetHUD()) : nullptr;
	CharacterSelectScreen = HUD ? Cast<UCharacterSelectScreen>(AHUDBase::GetTopWidgetForPlayer(GetWorld(), FirstController)) : nullptr;
	if (IsValid(CharacterSelectScreen))
	{
		CharacterSelectWidgetClass = CharacterSelectScreen->GetClass();
		CharacterSelectScreen->OnAllPlayersSelected.AddUniqueDynamic(this, &AHUBGameMode::HandleAllPlayersSelected);
		if (HasCompletePartySelection()) HandleAllPlayersSelected();
		return;
	}
	GetWorldTimerManager().SetTimer(BindCharacterSelectTimer, this, &AHUBGameMode::BindCharacterSelectScreen, 0.1f, false);
}

void AHUBGameMode::HandleAllPlayersSelected()
{
	if (bHasSpawnedParty) return;
	SpawnParty();
	bHasSpawnedParty = !Party.IsEmpty();
	if (bHasSpawnedParty && InGameWidgetClass) SetHUDBaseWidget(InGameWidgetClass, EManagedUIInputMode::GameOnly, true);
}

bool AHUBGameMode::HasCompletePartySelection() const
{
	const UGameInstance* GI = GetGameInstance();
	const UPartySubsystem* PartySubsystem = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!PartySubsystem) return false;
	
	int32 ActivePartySize = 0;
	for (const FPartySlot& Slot : PartySubsystem->GetSlots())
	{
		if (!Slot.ProfileId.IsValid() || !IsValid(Slot.LocalPlayer.Get())) continue;
		++ActivePartySize;
		if (!Slot.SelectedCharacter) return false;
	}
	return ActivePartySize > 0;
}

void AHUBGameMode::SpawnParty()
{
	const UGameInstance* GI = GetGameInstance();
	UPartySubsystem* PartySubsystem = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!GI || !PartySubsystem) return;
	
	const FTransform Start = GetPartyStartTransform();
	const FVector Right = Start.GetRotation().GetRightVector();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (const FPartySlot& Slot : PartySubsystem->GetSlots())
	{
		const ULocalPlayer* LocalPlayer = Slot.LocalPlayer.Get();
		APlayerController* PlayerController = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
		if (!IsValid(PlayerController) || !Slot.SelectedCharacter) continue;
		APlayerBase* Hero = Cast<APlayerBase>(PlayerController->GetPawn());
		if (Hero && Hero->GetClass() != Slot.SelectedCharacter)
		{
			PlayerController->UnPossess();
			Hero->Destroy();
			Hero = nullptr;
		}
		const float Offset = (Party.Num() - (PartySubsystem->GetSlots().Num() - 1) / 2.0f) * PartySpacing;
		if (!Hero) Hero = GetWorld()->SpawnActor<APlayerBase>(Slot.SelectedCharacter, Start.GetLocation() + Right * Offset, Start.Rotator(), SpawnParameters);
		if (!Hero) continue;
		PlayerController->Possess(Hero);
		PartySubsystem->SetActivePawn(Slot.SlotIndex, Hero);
		Party.Add(Hero);
	}
}

void AHUBGameMode::ClearParty()
{
	UPartySubsystem* PartySubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr;
	for (APlayerBase* Hero : Party)
	{
		if (!IsValid(Hero)) continue;
		if (AController* Controller = Hero->GetController()) Controller->UnPossess();
		Hero->Destroy();
	}
	if (PartySubsystem) for (const FPartySlot& Slot : PartySubsystem->GetSlots()) PartySubsystem->SetActivePawn(Slot.SlotIndex, nullptr);
	Party.Reset();
	bHasSpawnedParty = false;
}

void AHUBGameMode::ReturnToCharacterSelect()
{
	if (!bHasSpawnedParty) return;
	ClearParty();
	ClearCharacterSelections();
	if (UPartySubsystem* PartySubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr) PartySubsystem->SetPhase(EPartyPhase::CharacterSelect);
	if (CharacterSelectWidgetClass)
	{
		CharacterSelectScreen = nullptr;
		SetHUDBaseWidget(CharacterSelectWidgetClass, EManagedUIInputMode::GameAndUI, false);
		GetWorldTimerManager().SetTimerForNextTick(this, &AHUBGameMode::BindCharacterSelectScreen);
	}
}

void AHUBGameMode::ReturnToMainMenu()
{
	ClearParty();
	ClearCharacterSelections();
	if (UPartySubsystem* PartySubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPartySubsystem>() : nullptr) PartySubsystem->SetPhase(EPartyPhase::MainMenu);
	
	if (MainMenuMap.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[HUBGameMode] No MainMenuMap configured, staying in the hub."));
		return;
	}
	if (ULevelLoadingSubsystem* LevelLoadingSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<ULevelLoadingSubsystem>() : nullptr) LevelLoadingSubsystem->LoadLevelByReference(MainMenuMap);
}

void AHUBGameMode::ClearCharacterSelections() const
{
	const UGameInstance* GI = GetGameInstance();
	UPartySubsystem* PartySubsystem = GI ? GI->GetSubsystem<UPartySubsystem>() : nullptr;
	if (!PartySubsystem) return;
	
	PartySubsystem->SelectedCharacters.Empty();
	for (const FPartySlot& Slot : PartySubsystem->GetSlots())
	{
		if (Slot.SelectedCharacter) PartySubsystem->SetSelectedCharacter(Slot.SlotIndex, nullptr);
	}
}

void AHUBGameMode::SetHUDBaseWidget(const TSubclassOf<UUserWidget> WidgetClass, const EManagedUIInputMode InputMode, const bool bShowCursor) const
{
	if (!WidgetClass) return;
	const UGameInstance* GI = GetGameInstance();
	const ULocalPlayer* FirstPlayer = GI ? GI->GetLocalPlayerByIndex(0) : nullptr;
	const APlayerController* FirstController = FirstPlayer ? FirstPlayer->GetPlayerController(GetWorld()) : nullptr;
	if (AHUDBase* HUD = FirstController ? Cast<AHUDBase>(FirstController->GetHUD()) : nullptr) HUD->SetBaseWidget(WidgetClass, InputMode, bShowCursor);
}

TArray<APlayerBase*> AHUBGameMode::GetParty() const
{
	return TArray<APlayerBase*>(Party);
}

FTransform AHUBGameMode::GetPartyStartTransform()
{
	if (const AActor* PlayerStart = FindPlayerStart(GetWorld()->GetFirstPlayerController())) return PlayerStart->GetActorTransform();
	return FTransform::Identity;
}
