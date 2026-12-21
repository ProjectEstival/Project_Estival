#pragma once

#include "CoreMinimal.h"

class FProperty;
class UAbilityDefinition;
class UAbilityGraphNode;
class UEdGraph;
class UStruct;

/** Draws an ability as nodes. */
class FAbilityGraphBuilder
{
public:
	static void Build(UEdGraph* Graph, UAbilityDefinition* Ability);

private:
	static constexpr int32 ColumnWidth = 350;
	static constexpr int32 RowHeight = 110;

	static UAbilityGraphNode* AddNode(UEdGraph* Graph, UObject* Item, const UStruct* Type, void* Data, int32 X, int32& Row);
	static void AddSettings(UAbilityGraphNode* Node, const UStruct* Type, void* Data, int32& Row);
	static void AddValue(UAbilityGraphNode* Node, const FProperty* Property, void* Value, const FString& Name, int32& Row);
	static UAbilityGraphNode* AddChild(UAbilityGraphNode* Parent, const FString& Name, UObject* Item, const UStruct* Type, void* Data, int32& Row);
};
