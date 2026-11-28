#pragma once

#include "CoreMinimal.h"
#include "EstivalLogger.h"


class EstivalLogWrapper
{
public:
	static void Log(const ECat Category, const FString& Message, const float Duration = DefaultDuration,
		const ANSICHAR* File = __builtin_FILE(), const int32 Line = __builtin_LINE())
	{
		Print(EType::Log, Category, Message, Duration, File, Line);
	}
	
	static void Warning(const ECat Category, const FString& Message, const float Duration = DefaultDuration,
		const ANSICHAR* File = __builtin_FILE(), const int32 Line = __builtin_LINE())
	{
		Print(EType::Log, Category, Message, Duration, File, Line);
	}
	
	static void Error(const ECat Category, const FString& Message, const float Duration = DefaultDuration,
		const ANSICHAR* File = __builtin_FILE(), const int32 Line = __builtin_LINE())
	{
		Print(EType::Log, Category, Message, Duration, File, Line);
	}
private:
	static constexpr float DefaultDuration = 5.f;
	
	static void Print(const EType Type, const ECat Category, const FString& Message, const float Duration,
		const ANSICHAR* File, const int32 Line)
	{
#if !UE_BUILD_SHIPPING
		EstivalLogger::PrintInternal(Type, Category, Duration, Message,
			EstivalLogger::TypeToColor(Type), ANSI_TO_TCHAR(File), Line);
#endif
	}
};
