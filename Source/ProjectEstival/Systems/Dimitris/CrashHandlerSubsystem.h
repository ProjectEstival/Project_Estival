#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CrashHandlerSubsystem.generated.h"

UCLASS()
class PROJECTESTIVAL_API UCrashHandlerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Crash Handler")
	void TestCrashReport();

private:
	void HandleCrash();
	void SendCrashReport();
	void SendCrashEmail();
	FString GetReportPath() const;

	FString DiscordWebhookURL;
	FString RecipientEmail;
	FString SenderEmail;
	FString EmailAppPassword;

	FDelegateHandle CrashDelegateHandle;
};