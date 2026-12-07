#include "AbilityGraphDeleter.h"
#include "AbilityGraphNode.h"
#include "EdGraph/EdGraph.h"
#include "ScopedTransaction.h"

UObject* FAbilityGraphDeleter::Delete(const UEdGraph* Graph, const TSet<UObject*>& Selected)
{
	// Back to front, so list positions stay correct.
	TArray<const UAbilityGraphNode*> ToDelete;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		const UAbilityGraphNode* Node = CastChecked<UAbilityGraphNode>(GraphNode);
		if (Node->Holder && Selected.Contains(GraphNode)) ToDelete.Insert(Node, 0);
	}
	if (ToDelete.IsEmpty()) return nullptr;

	const FScopedTransaction Transaction(INVTEXT("Delete"));
	for (const UAbilityGraphNode* Node : ToDelete) DeleteNode(Node);
	return ToDelete.Last()->Holder;
}

// Removes the node and every part under it.
void FAbilityGraphDeleter::DeleteNode(const UAbilityGraphNode* Node)
{
	UObject* Holder = Node->Holder;
	Holder->Modify(); // Snapshot, for Ctrl+Z

	if (Node->List) // Entry node
	{
		// remove the entry from the list.
		FScriptArrayHelper(Node->List, Node->List->ContainerPtrToValuePtr<void>(Holder)).RemoveValues(Node->Index);
	}
	else // Part node
	{
		RemoveFromSettings(Holder->GetClass(), Holder, Node->Item);
	}
	Holder->PostEditChange();
}

// Removes Part from whichever setting holds it.
bool FAbilityGraphDeleter::RemoveFromSettings(const UStruct* Type, void* Data, const UObject* Part)
{
	for (TFieldIterator<FProperty> It(Type); It; ++It)
	{
		if (RemoveFromValue(*It, It->ContainerPtrToValuePtr<void>(Data), Part)) return true;
	}
	return false;
}

// Removes Part from this setting, if it's there.
bool FAbilityGraphDeleter::RemoveFromValue(const FProperty* Property, void* Value, const UObject* Part)
{
	if (const FArrayProperty* Array = CastField<FArrayProperty>(Property))
	{
		FScriptArrayHelper Entries(Array, Value);
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			if (RemoveFromValue(Array->Inner, Entries.GetRawPtr(Index), Part))
			{
				// The part was in this list. Remove its empty entry.
				if (CastField<FObjectPropertyBase>(Array->Inner)) Entries.RemoveValues(Index);
				return true;
			}
		}
	}
	else if (const FStructProperty* Struct = CastField<FStructProperty>(Property))
	{
		return RemoveFromSettings(Struct->Struct, Value, Part);
	}
	else if (const FObjectPropertyBase* Slot = CastField<FObjectPropertyBase>(Property); Slot && Slot->GetObjectPropertyValue(Value) == Part)
	{
		Slot->SetObjectPropertyValue(Value, nullptr);
		return true;
	}
	return false;
}
