#include "AbilityGraphEditor.h"
#include "AbilityGraphBuilder.h"
#include "AbilityGraphDeleter.h"
#include "AbilityGraphNode.h"
#include "AbilityGraphSchema.h"
#include "EdGraph/EdGraph.h"
#include "Framework/Commands/GenericCommands.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "Widgets/Docking/SDockTab.h"
#include "Systems/Mike/Combat/Abilities/AbilityDefinition.h"

void FAbilityGraphEditor::Init(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UAbilityDefinition* InAbility)
{
	Ability = InAbility;
	Graph = NewObject<UEdGraph>(GetTransientPackage());
	Graph->Schema = UAbilityGraphSchema::StaticClass();

	GraphCommands = MakeShared<FUICommandList>();
	GraphCommands->MapAction(FGenericCommands::Get().Delete, FExecuteAction::CreateSP(this, &FAbilityGraphEditor::DeleteSelected));

	SGraphEditor::FGraphEditorEvents Events;
	Events.OnSelectionChanged = SGraphEditor::FOnSelectionChanged::CreateSP(this, &FAbilityGraphEditor::HandleSelectionChanged);
	Events.OnCreateNodeOrPinMenu = SGraphEditor::FOnCreateNodeOrPinMenu::CreateSP(this, &FAbilityGraphEditor::HandleRightClick);
	GraphWidget = SNew(SGraphEditor).GraphToEdit(Graph).GraphEvents(Events).AdditionalCommands(GraphCommands).IsEditable(false).ShowGraphStateOverlay(false);

	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	Details->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateSP(this, &FAbilityGraphEditor::IsSettingVisible));
	Details->SetObject(Ability);
	
	const TSharedRef<FTabManager::FLayout> Layout = FTabManager::NewLayout("AbilityGraphEditor_v2")
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
		->Split(FTabManager::NewStack()->SetSizeCoefficient(0.65f)->AddTab(GraphTab, ETabState::OpenedTab)->SetHideTabWell(true))
		->Split(FTabManager::NewStack()->SetSizeCoefficient(0.35f)->AddTab(DetailsTab, ETabState::OpenedTab)));
	
	InitAssetEditor(Mode, Host, TEXT("AbilityGraphEditorApp"), Layout, true, true, Ability);
	TabManager->SetCanDoDragOperation(false); // a dragged-out tab would make a window that can't close

	FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FAbilityGraphEditor::HandlePropertyChanged);
	Rebuild();
	GraphWidget->ZoomToFit(false);
}

void FAbilityGraphEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);
	
	auto& GraphEntry = InTabManager->RegisterTabSpawner(GraphTab, FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&)
	{
		return SNew(SDockTab).CanEverClose(true)[GraphWidget.ToSharedRef()];
	}));
	GraphEntry.SetDisplayName(INVTEXT("Graph")).SetGroup(AssetEditorTabsCategory.ToSharedRef());
	
	auto& DetailsEntry = InTabManager->RegisterTabSpawner(DetailsTab, FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&)
	{
		return SNew(SDockTab).CanEverClose(false)[Details.ToSharedRef()];
	}));
	DetailsEntry.SetDisplayName(INVTEXT("Details"));
}

void FAbilityGraphEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(GraphTab);
	InTabManager->UnregisterTabSpawner(DetailsTab);
}

void FAbilityGraphEditor::Rebuild()
{
	// Stops HandleSelectionChanged reacting to the rebuild.
	TGuardValue Guard(bRebuilding, true);
	GraphWidget->ClearSelectionSet();
	FAbilityGraphBuilder::Build(Graph, Ability);
	GraphWidget->NotifyGraphChanged();
	
	for (UEdGraphNode* GraphNode : Graph->Nodes) // Select again the nodes the details panel shows.
	{
		const UAbilityGraphNode* Node = CastChecked<UAbilityGraphNode>(GraphNode);
		if (Node->List == ShownList && Node->Index == ShownIndex && Details->GetSelectedObjects().Contains(Node->Item.Get())) 
			GraphWidget->SetNodeSelection(GraphNode, true);
	}
}

void FAbilityGraphEditor::HandleSelectionChanged(const FGraphPanelSelectionSet& Selection)
{
	if (bRebuilding) return;

	ShownList = nullptr;
	ShownIndex = INDEX_NONE;
	TArray<UObject*> Items;
	
	for (UObject* Selected : Selection)
	{
		const UAbilityGraphNode* Node = CastChecked<UAbilityGraphNode>(Selected);
		Items.AddUnique(Node->Item);
		
		if (Selection.Num() == 1) // One entry node selected, show only that entry.
		{
			ShownList = Node->List;
			ShownIndex = Node->Index;
		}
	}
	
	if (Items.IsEmpty()) Items.Add(Ability);
	Details->SetObjects(Items, true);
}

void FAbilityGraphEditor::HandlePropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (Event.ChangeType == EPropertyChangeType::Interactive) return;
	if (Object && (Object == Ability || Object->IsIn(Ability))) Rebuild();
}

bool FAbilityGraphEditor::IsSettingVisible(const FPropertyAndParent& Setting) const
{
	if (!ShownList || &Setting.Property == ShownList) return true; // showing everything, or this row is the list itself

	// Show the row only if it's inside that entry.
	const int32 ListLevel = Setting.ParentProperties.Find(ShownList);
	if (ListLevel == INDEX_NONE) return false;
	const int32 Entry = ListLevel == 0 ? Setting.ArrayIndex : Setting.ParentArrayIndices[ListLevel - 1];
	return Entry == ShownIndex;
}

FActionMenuContent FAbilityGraphEditor::HandleRightClick(UEdGraph*, const UEdGraphNode* Node, const UEdGraphPin*, FMenuBuilder* Menu, bool)
{
	if (!Node || !CastChecked<UAbilityGraphNode>(Node)->Holder) return FActionMenuContent(); // no menu for empty space or the ability

	UEdGraphNode* Clicked = const_cast<UEdGraphNode*>(Node);
	if (!GraphWidget->GetSelectedNodes().Contains(Clicked))
	{
		GraphWidget->ClearSelectionSet();
		GraphWidget->SetNodeSelection(Clicked, true);
	}
	Menu->AddMenuEntry(FGenericCommands::Get().Delete);
	return FActionMenuContent(Menu->MakeWidget());
}

void FAbilityGraphEditor::DeleteSelected()
{
	if (UObject* Shown = FAbilityGraphDeleter::Delete(Graph, GraphWidget->GetSelectedNodes()))
	{
		ShownList = nullptr;
		ShownIndex = INDEX_NONE;
		Details->SetObject(Shown, true);
		Rebuild();
	}
}
