#pragma once

#include "CoreMinimal.h"
#include "EstivalLogger.h"

struct FEstivalLogMessage
{
	FString Text;
	const ANSICHAR* File;
	int32 Line;

#pragma region Public Methods
	FEstivalLogMessage(const ANSICHAR* InText,
		const ANSICHAR* InFile = __builtin_FILE(), const int32 InLine = __builtin_LINE())
		: Text(UTF8_TO_TCHAR(InText)), File(InFile), Line(InLine)
	{
	}

	FEstivalLogMessage(const TCHAR* InText,
		const ANSICHAR* InFile = __builtin_FILE(), const int32 InLine = __builtin_LINE())
		: Text(InText), File(InFile), Line(InLine)
	{
	}

	FEstivalLogMessage(const FString& InText,
		const ANSICHAR* InFile = __builtin_FILE(), const int32 InLine = __builtin_LINE())
		: Text(InText), File(InFile), Line(InLine)
	{
	}
#pragma endregion
};

struct FEstivalLogChannel
{
	ECat Category;
	float Duration = 5.f;

#pragma region Public Methods
	/** Returns a copy of this channel that keeps messages on screen for the given number of seconds. */
	FEstivalLogChannel For(const float Seconds) const { return {Category, Seconds}; }

	template <typename... TArgs>
	void Log(const FEstivalLogMessage& Message, const TArgs&... Args) const { Print(EType::Log, Message, Args...); }
	
	template <typename... TArgs>
	void Warn(const FEstivalLogMessage& Message, const TArgs&... Args) const { Print(EType::Warning, Message, Args...); }

	template <typename... TArgs>
	void Error(const FEstivalLogMessage& Message, const TArgs&... Args) const { Print(EType::Error, Message, Args...); }
#pragma endregion

private:
#pragma region Private Methods
	template <typename... TArgs>
	void Print(const EType Type, const FEstivalLogMessage& Message, const TArgs&... Args) const
	{
#if !UE_BUILD_SHIPPING
		FString FinalText = Message.Text;

		if constexpr (sizeof...(TArgs) > 0) FinalText = Format(*Message.Text, ToPrintfArg(Hold(Args))...);

		EstivalLogger::PrintInternal(Type, Category, Duration, FinalText,
			EstivalLogger::TypeToColor(Type), ANSI_TO_TCHAR(Message.File), Message.Line);
#endif
	}

	/** Narrow strings become FString so that %s can read them. */
	template <typename T>
	static decltype(auto) Hold(const T& Value)
	{
		if constexpr (std::is_convertible_v<T, const ANSICHAR*>) return FString(UTF8_TO_TCHAR(Value));
		else return (Value);
	}

	static const TCHAR* ToPrintfArg(const FString& Value) { return *Value; }

	template <typename T>
	static T ToPrintfArg(const T Value)
	{
		static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T> || std::is_pointer_v<T>,
			"Log values must be numbers, enums, pointers or strings. Convert other types to FString first.");
		return Value;
	}

	// FString::Printf only accepts literal formats, and this one is converted at runtime.
	static FString Format(const TCHAR* FormatText, ...)
	{
		TCHAR Buffer[1024] = {};
		va_list Arguments;
		va_start(Arguments, FormatText);
		FCString::GetVarArgs(Buffer, UE_ARRAY_COUNT(Buffer) - 1, FormatText, Arguments);
		va_end(Arguments);
		return FString(Buffer);
	}
#pragma endregion
};

namespace ELog
{
	inline constexpr FEstivalLogChannel AI{ECat::AI};
	inline constexpr FEstivalLogChannel Gameplay{ECat::Gameplay};
	inline constexpr FEstivalLogChannel PCG{ECat::PCG};
	inline constexpr FEstivalLogChannel Audio{ECat::Audio};
}