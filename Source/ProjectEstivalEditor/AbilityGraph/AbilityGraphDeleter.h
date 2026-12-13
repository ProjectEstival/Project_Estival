#pragma once

#include "CoreMinimal.h"

class FProperty;
class UAbilityGraphNode;
class UEdGraph;
class UStruct;

/** Deletes nodes from the ability. */
class FAbilityGraphDeleter
{
public:
	/** Returns the part to show next, or null. */
	static UObject* Delete(const UEdGraph* Graph, const TSet<UObject*>& Selected);

private:
	static void DeleteNode(const UAbilityGraphNode* Node);
	static bool RemoveFromSettings(const UStruct* Type, void* Data, const UObject* Part);
	static bool RemoveFromValue(const FProperty* Property, void* Value, const UObject* Part);
};
