#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MachineSpecsUtility.generated.h"

UCLASS()
class PROJECTESTIVAL_API UMachineSpecsUtility
	: public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category = "Machine Specs")
	static FString GetMachineSpecs();

	UFUNCTION(BlueprintCallable, Category = "Machine Specs")
	static void ExportMachineSpecs();

	static FString BuildMachineReport();
	static bool SaveMachineReport(const FString& Report);
	static FString GetConsoleData();
	static FString GetReportPath();
};