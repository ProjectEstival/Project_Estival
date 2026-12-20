#include "MachineSpecsUtility.h"

#include "HAL/PlatformMisc.h"
#include "HAL/PlatformMemory.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "Async/Async.h"
#include "DynamicRHI.h"
#include "Modules/ModuleManager.h"
#include "DeveloperConsole.h"

FString UMachineSpecsUtility::GetMachineSpecs()
{
    const uint64 RAM = FPlatformMemory::GetConstants().TotalPhysical;
    const FString GraphicsAPI = GDynamicRHI ? FString(GDynamicRHI->GetName()) : TEXT("Unknown");

    return FString::Printf(
        TEXT("OS: %s\nCPU: %s\nGPU: %s\nRAM: %.2f GB\nGraphics API: %s\n"),
        *FPlatformMisc::GetOSVersion(),
        *FPlatformMisc::GetCPUBrand(),
        *FPlatformMisc::GetPrimaryGPUBrand(),
        static_cast<double>(RAM) / (1024.0 * 1024.0 * 1024.0),
        *GraphicsAPI);
}

FString UMachineSpecsUtility::GetConsoleData()
{
    check(IsInGameThread());

    FDeveloperConsoleModule* Console = FModuleManager::GetModulePtr<FDeveloperConsoleModule>(TEXT("DeveloperConsole"));

    if (!Console)
        return TEXT("Developer Console unavailable.\n");

    const TArray<FDevConsoleLogEvent> Events = Console->GetRetainedEvents();
    FString Result;

    for (const FDevConsoleLogEvent& Event : Events)
    {
        Result += FString::Printf(
            TEXT("[%s] [%s] [Verbosity: %d] [Thread: %u] %s\n"),
            *Event.Time.ToString(), *Event.Category.ToString(),
            static_cast<int32>(Event.Verbosity), Event.ThreadId, *Event.Message);

        if (!Event.SourceFile.IsEmpty())
            Result += FString::Printf(TEXT("Source: %s:%d\n"), *Event.SourceFile, Event.SourceLine);

        if (!Event.Stack.IsEmpty())
        {
            Result += TEXT("Stack Trace:\n");

            for (const FDevConsoleStackFrame& Frame : Event.Stack)
            {
                Result += FString::Printf(TEXT("  0x%llX %s\n"),
                    static_cast<unsigned long long>(Frame.ProgramCounter), *Frame.Symbol);
            }
        }

        Result += TEXT("\n");
    }

    return Result;
}

FString UMachineSpecsUtility::GetReportPath()
{
    return FPaths::Combine(FPaths::ProjectLogDir(), TEXT("MachineSpecs.txt"));
}

FString UMachineSpecsUtility::BuildMachineReport()
{
    check(IsInGameThread());

    return TEXT("========== ESTIVAL MACHINE REPORT ==========\n\n")
        + FDateTime::Now().ToString()
        + TEXT("\n\n========== HARDWARE ==========\n")
        + GetMachineSpecs()
        + TEXT("\n========== CONSOLE LOGS ==========\n")
        + GetConsoleData();
}

bool UMachineSpecsUtility::SaveMachineReport(const FString& Report)
{
    const FString Path = GetReportPath();

    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);

    return FFileHelper::SaveStringToFile(
        Report, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UMachineSpecsUtility::ExportMachineSpecs()
{
    const FString Report = BuildMachineReport();

    Async(EAsyncExecution::ThreadPool, [Report]()
    {
        if (SaveMachineReport(Report))
        {
            UE_LOG(LogTemp, Display, TEXT("Machine report saved successfully."));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Machine report failed."));
        }
    });
}