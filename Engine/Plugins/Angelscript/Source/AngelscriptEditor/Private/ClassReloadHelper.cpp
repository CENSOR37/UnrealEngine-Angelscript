#include "ClassReloadHelper.h"
#include "AngelscriptManager.h"

#include "Serialization/ArchiveReplaceObjectRef.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/StructureEditorUtils.h"
#include "BlueprintCompilationManager.h"
#include "K2Node.h"
#include "K2Node_Event.h"
#include "K2Node_MacroInstance.h"

#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"

UAngelscriptReferenceReplacementHelper* ReplaceHelper = nullptr;

void FClassReloadHelper::FReloadState::PerformReinstance()
{
	// We never go into the reinstance path in an initial compile, there's no point
	if (!FAngelscriptManager::Get().bIsInitialCompileFinished)
		return;

	// Init our replace helper that ReparentHierarchies will try to replace stuff in later
	if (ReplaceHelper == nullptr)
	{
		ReplaceHelper = NewObject<UAngelscriptReferenceReplacementHelper>(GetTransientPackage());
		ReplaceHelper->AddToRoot();
	}

	TArray<UBlueprint*> DependencyBPs;
	TArray<UK2Node*> AllNodes;

	// Go through all blueprints and find any that are using a struct
	// or delegate that we have replaced, and change their pins
	// to point to the new ones instead.
	{
		TMap<UObject*, UObject*> ClassReplaceList;
		for (auto& Elem : ReloadClasses)
			ClassReplaceList.Add(Elem.Key, Elem.Value);
		for (auto& Elem : ReloadStructs)
			ClassReplaceList.Add(Elem.Key, Elem.Value);

		auto ReplacePinType = [&](FEdGraphPinType& PinType) -> bool
		{
			if (PinType.PinCategory != UEdGraphSchema_K2::PC_Struct)
				return false;

			UScriptStruct* Struct = Cast<UScriptStruct>(PinType.PinSubCategoryObject.Get());
			if (Struct == nullptr)
				return false;

			UScriptStruct** NewStruct = ReloadStructs.Find(Struct);
			if (NewStruct == nullptr)
				return false;

			PinType.PinSubCategoryObject = *NewStruct;
			return true;
		};

		for (TObjectIterator<UBlueprint> BlueprintIt; BlueprintIt; ++BlueprintIt)
		{
			UBlueprint* BP = *BlueprintIt;

			AllNodes.Reset();
			FBlueprintEditorUtils::GetAllNodesOfClass(BP, AllNodes);

			bool bHasDependency = false;
			for (UK2Node* Node : AllNodes)
			{
				TArray<UStruct*> Dependencies;
				if (Node->HasExternalDependencies(&Dependencies))
				{
					for (UStruct* Struct : Dependencies)
					{
						if (ReloadClasses.Contains((UClass*)Struct))
							bHasDependency = true;
						if (ReloadStructs.Contains((UScriptStruct*)Struct))
							bHasDependency = true;

						if (bHasDependency)
							break;
					}
				}

				for (auto* Pin : Node->Pins)
				{
					bHasDependency |= ReplacePinType(Pin->PinType);
				}

				if (auto* EditableBase = Cast<UK2Node_EditablePinBase>(Node))
				{
					for (auto Desc : EditableBase->UserDefinedPins)
					{
						bHasDependency |= ReplacePinType(Desc->PinType);
					}
				}

				if (auto* Event = Cast<UK2Node_Event>(Node))
				{
					if (auto* Function = Cast<UDelegateFunction>(Event->GetTiedSignatureFunction()))
					{
						if (NewDelegates.Contains(Function) || ReloadDelegates.Contains(Function))
						{
							bHasDependency = true;
						}
					}
				}

				if (auto* MacroInst = Cast<UK2Node_MacroInstance>(Node))
				{
					bHasDependency |= ReplacePinType(MacroInst->ResolvedWildcardType);
				}
			}

			for (auto& Variable : BP->NewVariables)
			{
				bHasDependency |= ReplacePinType(Variable.VarType);
			}

			// Check if the blueprint references any of our replacing classes at all
			FArchiveReplaceObjectRef<UObject> ReplaceObjectArch(BP, ClassReplaceList, false, true, true);
			if (ReplaceObjectArch.GetCount())
				bHasDependency = true;

			if (bHasDependency)
				DependencyBPs.Add(BP);
		}

		for (auto& Struct : ReloadStructs)
		{
			FStructureEditorUtils::BroadcastPreChange(Struct.Key);

			// Update struct pointers in DataTable with newly generated replacements.
			TArray<UDataTable*> Tables = GetTablesDependentOnStruct(Struct.Key);
			for (UDataTable* Table : Tables)
			{
				Table->RowStruct = Struct.Value;
			}
		}
	}

	// Do a full-on garbage collection step to make sure old stuff is gone
	// before we start reinstancing things we no longer need.
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);

	// Call into unreal's standard reinstancing system to
	// actually recreate objects using the old classes.
	FBlueprintCompilationManager::ReparentHierarchies(ReloadClasses);

	// Do a full-on garbage collection step to make sure old stuff is gone
	// by the time we recompile blueprints below.
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);

	// Make sure all blueprints that had dependencies to structs or delegates
	// are now properly recompiled.
	if (DependencyBPs.Num() != 0)
	{
		TSet<UClass*> NewlyCreatedClasses;
		for (auto& Elem : ReloadClasses)
			NewlyCreatedClasses.Add(Elem.Value);
		TSet<UScriptStruct*> NewlyCreatedStructs;
		for (auto& Elem : ReloadStructs)
			NewlyCreatedStructs.Add(Elem.Value);

		// Refresh nodes in blueprint graphs that depend on stuff we've reloaded.
		// If we don't do this then we will get errors until the nodes are manually refreshed!
		auto RefreshRelevantNodesInBP = [&](UBlueprint* BP)
		{
			AllNodes.Reset();
			FBlueprintEditorUtils::GetAllNodesOfClass(BP, AllNodes);

			auto CheckRefresh = [&](FEdGraphPinType& PinType) -> bool
			{
				if (PinType.PinCategory != UEdGraphSchema_K2::PC_Struct)
					return false;

				UScriptStruct* Struct = Cast<UScriptStruct>(PinType.PinSubCategoryObject.Get());
				return NewlyCreatedStructs.Contains(Struct);
			};

			for (UK2Node* Node : AllNodes)
			{
				TArray<UStruct*> Dependencies;
				bool bShouldRefresh = false;

				if (Node->HasExternalDependencies(&Dependencies))
				{
					for (UStruct* Struct : Dependencies)
					{
						if (NewlyCreatedClasses.Contains((UClass*)Struct))
						{
							bShouldRefresh = true;
							break;
						}
						if (NewlyCreatedStructs.Contains((UScriptStruct*)Struct))
						{
							bShouldRefresh = true;
							break;
						}
					}
				}

				if (NewlyCreatedStructs.Num() != 0 && !bShouldRefresh)
				{
					for (auto* Pin : Node->Pins)
					{
						bShouldRefresh |= CheckRefresh(Pin->PinType);
					}
				}

				if (auto* EditableBase = Cast<UK2Node_EditablePinBase>(Node))
				{
					for (auto Desc : EditableBase->UserDefinedPins)
					{
						bShouldRefresh |= CheckRefresh(Desc->PinType);
					}
				}

				if (auto* Event = Cast<UK2Node_Event>(Node))
				{
					if (auto* Function = Cast<UDelegateFunction>(Event->GetTiedSignatureFunction()))
					{
						if (NewDelegates.Contains(Function) || ReloadDelegates.Contains(Function))
						{
							bShouldRefresh = true;
						}
					}
				}

				if (auto* MacroInst = Cast<UK2Node_MacroInstance>(Node))
				{
					bShouldRefresh |= CheckRefresh(MacroInst->ResolvedWildcardType);
				}

				if (bShouldRefresh)
				{
					const UEdGraphSchema* Schema = Node->GetGraph()->GetSchema();
					Schema->ReconstructNode(*Node, true);
				}
			}
		};

		// Trigger a compile of all blueprints that we detected dependencies to our class in
		for (UBlueprint* BP : DependencyBPs)
		{
			RefreshRelevantNodesInBP(BP);
			FBlueprintCompilationManager::QueueForCompilation(BP);
		}

		FBlueprintCompilationManager::FlushCompilationQueueAndReinstance();
	}

	for (auto& Struct : ReloadStructs)
	{
		FStructureEditorUtils::BroadcastPostChange(Struct.Value);
	}

	// We want to force-update all the property editing UI now that we've done this reload.
	//  The easiest way to do that is to send this NotifyCustomizationModuleChanged, since
	//  all this does is a refresh on the UI, but there's no separate 'force refresh'.
	FPropertyEditorModule* PropertyModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor");
	if (PropertyModule)
		PropertyModule->NotifyCustomizationModuleChanged();
}

void UAngelscriptReferenceReplacementHelper::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	if (InThis->HasAnyFlags(RF_ClassDefaultObject))
		return;

	UAssetEditorSubsystem* SubSystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();

	TArray<UObject*> OpenAssets = SubSystem->GetAllEditedAssets();
	Collector.AddReferencedObjects(OpenAssets);
}

void UAngelscriptReferenceReplacementHelper::Serialize(FStructuredArchive::FRecord Record)
{
	UObject::Serialize(Record);
	if (HasAnyFlags(RF_ClassDefaultObject))
		return;

	FArchive& UnderlyingArchive = Record.GetUnderlyingArchive();

	if (UnderlyingArchive.IsObjectReferenceCollector())
	{
		// Workaround to replace references to open assets in the asset editor subsystem.
		// If we don't do this, we will have stale object pointers, because it doesn't GC them.
		UAssetEditorSubsystem* SubSystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();

		TArray<UObject*> OpenAssets = SubSystem->GetAllEditedAssets();
		for (UObject* OriginalAsset : OpenAssets)
		{
			UObject* ReplacedAsset = OriginalAsset;
			UnderlyingArchive << ReplacedAsset;

			if (ReplacedAsset != OriginalAsset)
			{
				auto Editors = SubSystem->FindEditorsForAsset(OriginalAsset);
				for (auto* EditorInstance : Editors)
				{
					SubSystem->NotifyAssetClosed(OriginalAsset, EditorInstance);
					SubSystem->NotifyAssetOpened(ReplacedAsset, EditorInstance);
				}
			}
		}
	}
}

