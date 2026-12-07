#pragma once

#include "CoreMinimal.h"
#include "GraphEditor.h"
#include "Toolkits/AssetEditorToolkit.h"

class FArrayProperty;
class IDetailsView;
class UAbilityDefinition;
struct FPropertyAndParent;

/** The window: graph and details panel. */
class FAbilityGraphEditor : public FAssetEditorToolkit
{
public:
	void Init(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UAbilityDefinition* InAbility);

	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual FName GetToolkitFName() const override { return TEXT("AbilityGraphEditor"); }
	virtual FText GetBaseToolkitName() const override { return INVTEXT("Ability"); }
	virtual FString GetWorldCentricTabPrefix() const override { return TEXT("Ability "); }
	virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor::White; }

private:
	static inline const FName GraphTab = TEXT("AbilityGraph");
	static inline const FName DetailsTab = TEXT("AbilityDetails");

	void Rebuild();
	void HandleSelectionChanged(const FGraphPanelSelectionSet& Selection);
	void HandlePropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
	bool IsSettingVisible(const FPropertyAndParent& Setting) const;
	FActionMenuContent HandleRightClick(UEdGraph* InGraph, const UEdGraphNode* Node, const UEdGraphPin* Pin, FMenuBuilder* Menu, bool bDebugging);
	void DeleteSelected();

	TObjectPtr<UAbilityDefinition> Ability;
	TObjectPtr<UEdGraph> Graph;
	TSharedPtr<SGraphEditor> GraphWidget;
	TSharedPtr<IDetailsView> Details;
	TSharedPtr<FUICommandList> GraphCommands;
	const FArrayProperty* ShownList = nullptr;
	int32 ShownIndex = INDEX_NONE;
	bool bRebuilding = false;
};
