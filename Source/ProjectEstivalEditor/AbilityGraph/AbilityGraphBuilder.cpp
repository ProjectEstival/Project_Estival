#include "AbilityGraphBuilder.h"
#include "AbilityGraphNode.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Logging/TokenizedMessage.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"

void FAbilityGraphBuilder::Build(UEdGraph* Graph, UAbilityDefinition* Ability)
{
	Graph->Nodes.Reset();
	int32 Row = 0;
	AddNode(Graph, Ability, Ability->GetClass(), Ability, 0, Row);
}

UAbilityGraphNode* FAbilityGraphBuilder::AddNode(UEdGraph* Graph, UObject* Item, const UStruct* Type, void* Data, const int32 X, int32& Row)
{
	UAbilityGraphNode* Node = NewObject<UAbilityGraphNode>(Graph);
	Node->Item = Item;
	Node->CreateNewGuid();
	Node->NodePosX = X;
	Node->NodePosY = Row * RowHeight;
	Graph->AddNode(Node, false, false);

	// If it got no children, move down a row.
	const int32 FirstRow = Row;
	AddSettings(Node, Type, Data, Row);
	if (Row == FirstRow) ++Row;
	return Node;
}

// Goes through every setting the details panel shows.
void FAbilityGraphBuilder::AddSettings(UAbilityGraphNode* Node, const UStruct* Type, void* Data, int32& Row)
{
	for (TFieldIterator<FProperty> It(Type); It; ++It)
	{
		if (It->HasAnyPropertyFlags(CPF_Edit)) 
			AddValue(Node, *It, It->ContainerPtrToValuePtr<void>(Data), It->GetDisplayNameText().ToString(), Row);
	}
}

// Adds a node for each part in this setting.
void FAbilityGraphBuilder::AddValue(UAbilityGraphNode* Node, const FProperty* Property, void* Value, const FString& Name, int32& Row)
{
	// Skips settings that can't hold parts.
	if (!Property->ContainsInstancedObjectProperty()) return;

	if (const FArrayProperty* Array = CastField<FArrayProperty>(Property))
	{
		FScriptArrayHelper Entries(Array, Value);
		const FStructProperty* EntryStruct = CastField<FStructProperty>(Array->Inner);
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			if (EntryStruct && Array->GetOwner<UClass>())
			{
				// Each entry gets its own node.
				UAbilityGraphNode* Entry = AddChild(Node, Name, Node->Item, EntryStruct->Struct, Entries.GetRawPtr(Index), Row);
				Entry->List = Array;
				Entry->Index = Index;
			}
			else
			{
				AddValue(Node, Array->Inner, Entries.GetRawPtr(Index), Name, Row);
			}
		}
	}
	else if (const FStructProperty* Struct = CastField<FStructProperty>(Property))
	{
		AddSettings(Node, Struct->Struct, Value, Row);
	}
	else if (const FObjectPropertyBase* Slot = CastField<FObjectPropertyBase>(Property))
	{
		if (UObject* Part = Slot->GetObjectPropertyValue(Value))
		{
			AddChild(Node, Name, Part, Part->GetClass(), Part, Row);
		}
		else
		{
			// Nothing picked in this slot, show a warning.
			Node->bHasCompilerMessage = true;
			Node->ErrorType = EMessageSeverity::Warning;
			Node->ErrorMsg = TEXT("Empty slot in ") + Name;
		}
	}
}

// Adds a node and wires Parent to it.
UAbilityGraphNode* FAbilityGraphBuilder::AddChild(UAbilityGraphNode* Parent, const FString& Name, UObject* Item, const UStruct* Type, void* Data, int32& Row)
{
	UEdGraphPin* Out = Parent->FindPin(Name, EGPD_Output);
	if (!Out) Out = Parent->CreatePin(EGPD_Output, TEXT("Part"), FName(Name));

	UAbilityGraphNode* Child = AddNode(Parent->GetGraph(), Item, Type, Data, Parent->NodePosX + ColumnWidth, Row);
	Child->Holder = Parent->Item;
	Out->MakeLinkTo(Child->CreatePin(EGPD_Input, TEXT("Part"), NAME_None));
	return Child;
}
