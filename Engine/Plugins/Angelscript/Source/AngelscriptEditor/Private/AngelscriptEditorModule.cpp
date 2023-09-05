#include "AngelscriptEditorModule.h"
#include "ClassReloadHelper.h"
#include "AngelscriptSettings.h"

#include "AngelscriptCodeModule.h"
#include "AngelscriptManager.h"
#include "AngelscriptBinds/Bind_FGameplayTag.h"
#include "EditorMenuExtensions/ScriptEditorMenuExtension.h"

#include "ISettingsModule.h"
#include "HAL/FileManager.h"
#include "Modules/ModuleManager.h"
#include "IDirectoryWatcher.h"
#include "DirectoryWatcherModule.h"
#include "IContentBrowserSingleton.h"
#include "ContentBrowserModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Framework/Application/MenuStack.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LevelEditor.h"
#include "GameplayTagsModule.h"
#include "Misc/ScopedSlowTask.h"

#include "AngelscriptContentBrowserDataSource.h"
#include "IContentBrowserDataModule.h"
#include "ContentBrowserDataSubsystem.h"

#include "Editor.h"

IMPLEMENT_MODULE(FAngelscriptEditorModule, AngelscriptEditor);

extern void RegisterAngelscriptSourceNavigation();

void OnScriptFileChanges(const TArray<FFileChangeData>& Changes)
{
	// Ignore file changes before initialization finishes
	if (!FAngelscriptManager::IsInitialized())
		return;

	IFileManager& FileManager = IFileManager::Get();
	for (const FFileChangeData& Change : Changes)
	{
		FString AbsolutePath = FPaths::ConvertRelativePathToFull(Change.Filename);
		FString RelativePath;

		// Scan through all root paths in order, this will mimic module lookup.
		for (const auto& RootPath : FAngelscriptManager::Get().AllRootPaths)
		{
			if (AbsolutePath.StartsWith(RootPath))
			{
				RelativePath = AbsolutePath;
				FPaths::MakePathRelativeTo(RelativePath, *(RootPath + TEXT("/")));
				break;
			}
		}

		if (RelativePath.IsEmpty()) // Could not find a matching root
			continue;

		FAngelscriptManager& AngelscriptManager = FAngelscriptManager::Get();
		AngelscriptManager.LastFileChangeDetectedTime = FPlatformTime::Seconds();

		if (Change.Filename.EndsWith(TEXT(".as")))
		{
			if (Change.Action == FFileChangeData::EFileChangeAction::FCA_Removed)
				AngelscriptManager.FileDeletionsDetectedForReload.AddUnique(FAngelscriptManager::FFilenamePair{ AbsolutePath, RelativePath });
			else
				AngelscriptManager.FileChangesDetectedForReload.AddUnique(FAngelscriptManager::FFilenamePair{ AbsolutePath, RelativePath });
		}
		else
		{
			// Windows unfortunately does not emit notifications for all the files when a folder is deleted or moved,
			// so we have to handle that case ourselves.

			if (Change.Action == FFileChangeData::EFileChangeAction::FCA_Removed)
			{
				// A folder got deleted, find all the script files we've previously loaded in this folder
				FString AbsoluteFolderPath = AbsolutePath / TEXT("");
				for (auto Module : AngelscriptManager.GetActiveModules())
				{
					for (const auto& CodeSection : Module->Code)
					{
						if (CodeSection.AbsoluteFilename.StartsWith(AbsoluteFolderPath))
						{
							AngelscriptManager.FileDeletionsDetectedForReload.AddUnique(FAngelscriptManager::FFilenamePair{
								CodeSection.AbsoluteFilename, CodeSection.RelativeFilename });
						}
					}
				}
			}
			else if (Change.Action == FFileChangeData::EFileChangeAction::FCA_Added && FileManager.DirectoryExists(*AbsolutePath))
			{
				// We added a new folder, find all the scripts in it and mark them to be loaded
				TArray<FAngelscriptManager::FFilenamePair> ContainedScriptFiles;
				FAngelscriptManager::FindScriptFiles(FileManager, RelativePath, AbsolutePath,
					TEXT("*.as"), ContainedScriptFiles, false, false);

				for (auto ScriptFile : ContainedScriptFiles)
					AngelscriptManager.FileChangesDetectedForReload.AddUnique(ScriptFile);
			}
		}
	}
}

void ForceEditorWindowToFront()
{
	TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
	if (!ParentWindow.IsValid())
	{
		TSharedPtr<SDockTab> LevelEditorTab = FModuleManager::Get().GetModuleChecked<FLevelEditorModule>("LevelEditor").GetLevelEditorTab();
		ParentWindow = LevelEditorTab->GetParentWindow();
		check(ParentWindow.IsValid());
	}
	if (ParentWindow.IsValid())
	{
		ParentWindow->HACK_ForceToFront();
	}
}

void OnEngineInitDone()
{
	// Register the content browser data source
	auto* DataSource = NewObject<UAngelscriptContentBrowserDataSource>(GetTransientPackage(), "AngelscriptData", RF_MarkAsRootSet | RF_Transient);
	DataSource->Initialize();

	UContentBrowserDataSubsystem* ContentBrowserData = IContentBrowserDataModule::Get().GetSubsystem();
	ContentBrowserData->ActivateDataSource("AngelscriptData");
}

void FAngelscriptEditorModule::StartupModule()
{
	FClassReloadHelper::Init();
	RegisterAngelscriptSourceNavigation();

	if (FAngelscriptManager::bIsInitialCompileFinished)
		FComponentTypeRegistry::Get().Invalidate();

	IGameplayTagsModule::OnTagSettingsChanged.AddRaw(this, &FAngelscriptEditorModule::ReloadTags);
	IGameplayTagsModule::OnGameplayTagTreeChanged.AddRaw(this, &FAngelscriptEditorModule::ReloadTags);
	FCoreDelegates::OnPostEngineInit.AddStatic(&OnEngineInitDone);

	UScriptEditorMenuExtension::InitializeExtensions();

	// Register a directory watch on the script directory so we know when to reload
	FDirectoryWatcherModule& DirectoryWatcherModule = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>("DirectoryWatcher");
	IDirectoryWatcher* DirectoryWatcher = DirectoryWatcherModule.Get();

	if (ensure(DirectoryWatcher != nullptr))
	{
		TArray<FString> AllRootPaths = FAngelscriptManager::MakeAllScriptRoots();
		for (const auto& RootPath : AllRootPaths)
		{
			FDelegateHandle WatchHandle;
			DirectoryWatcher->RegisterDirectoryChangedCallback_Handle(
				*RootPath,
				IDirectoryWatcher::FDirectoryChanged::CreateStatic(&OnScriptFileChanges),
				WatchHandle,
				IDirectoryWatcher::IncludeDirectoryChanges);
		}
	}

	// Register the angelscript settings that can be edited in project settings
	ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings");
	if (SettingsModule)
	{
		SettingsModule->RegisterSettings(
			"Project", "Plugins", "Angelscript", 
			NSLOCTEXT("Angelscript", "AngelscriptSettingsTitle", "Angelscript"),
			NSLOCTEXT("Angelscript", "AngelscriptSettingsDescription", "Configuration for behavior of the angelscript compiler and script engine."),
			GetMutableDefault<UAngelscriptSettings>()
		);
	}

	// Helper to pop open the content browser or asset editor from the debug server
	FAngelscriptCodeModule::GetDebugListAssets().AddLambda(
		[](TArray<FString> AssetPaths)
		{
			// Ignore open blueprint messages until everything is initialized
			if (!FAngelscriptManager::IsInitialized())
				return;
			if (!FAngelscriptManager::Get().bIsInitialCompileFinished)
				return;

			ForceEditorWindowToFront();

			if (AssetPaths.Num() == 1)
			{
				// Show a progress bar after a short while, we might need to wait for assets to load
				FScopedSlowTask ProgressBar(2.f, FText::FromString(FString::Printf(TEXT("Opening %s"), *AssetPaths[0])));
				ProgressBar.EnterProgressFrame(0.5f);
				ProgressBar.MakeDialog(false, true);

				GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(AssetPaths[0]);
			}
			else
			{
				TArray<FAssetData> AssetData;

				FContentBrowserModule& ContentBrowserModule = FModuleManager::Get().LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
				FAssetRegistryModule& AssetRegistryModule = FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
				IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

				FAssetPickerConfig AssetPickerConfig;
				AssetPickerConfig.OnAssetDoubleClicked = FOnAssetSelected::CreateLambda([](const FAssetData& AssetData)
				{
					if (UObject* ObjectToEdit = AssetData.GetAsset())
					{
						GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(ObjectToEdit);
					}
				});

				AssetPickerConfig.OnAssetEnterPressed = FOnAssetEnterPressed::CreateLambda([](const TArray<FAssetData>& SelectedAssets)
				{
					for (auto AssetIt = SelectedAssets.CreateConstIterator(); AssetIt; ++AssetIt)
					{
						if (UObject* ObjectToEdit = AssetIt->GetAsset())
						{
							GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(ObjectToEdit);
						}
					}
				});

				AssetPickerConfig.InitialAssetViewType = EAssetViewType::List;
				AssetPickerConfig.bAllowNullSelection = false;
				AssetPickerConfig.bShowBottomToolbar = true;
				AssetPickerConfig.bAutohideSearchBar = false;
				AssetPickerConfig.bCanShowClasses = false;
				AssetPickerConfig.bAddFilterUI = true;
				AssetPickerConfig.SaveSettingsName = TEXT("GlobalAssetPicker");

				for (const FString& Path : AssetPaths)
				{
					AssetPickerConfig.Filter.PackageNames.Add(*Path);
				}

				const FVector2D AssetPickerSize(600.0f, 586.0f);

				// Create the contents of the popup
				auto ActualWidget = SNew(SBox)
				.WidthOverride(AssetPickerSize.X)
				.HeightOverride(AssetPickerSize.Y)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.FillHeight(1.0f)
					[
						ContentBrowserModule.Get().CreateAssetPicker(AssetPickerConfig)
					]
				];

				// Wrap the picker widget in a multibox-style menu body
				FMenuBuilder MenuBuilder(/*BShouldCloseAfterSelection=*/ false, /*CommandList=*/ nullptr);
				MenuBuilder.BeginSection("AssetPickerOpenAsset", NSLOCTEXT("GlobalAssetPicker", "WindowTitle", "Open Asset"));
				MenuBuilder.AddWidget(ActualWidget, FText::GetEmpty(), /*bNoIndent=*/ true);
				MenuBuilder.EndSection();

				// Determine where the pop-up should open
				TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
				FVector2D WindowPosition = FSlateApplication::Get().GetCursorPos();
				if (!ParentWindow.IsValid())
				{
					TSharedPtr<SDockTab> LevelEditorTab = FModuleManager::Get().GetModuleChecked<FLevelEditorModule>("LevelEditor").GetLevelEditorTab();
					ParentWindow = LevelEditorTab->GetParentWindow();
					check(ParentWindow.IsValid());
				}

				if (ParentWindow.IsValid())
				{
					FSlateRect ParentMonitorRect = ParentWindow->GetFullScreenInfo();
					const FVector2D MonitorCenter((ParentMonitorRect.Right + ParentMonitorRect.Left) * 0.5f, (ParentMonitorRect.Top + ParentMonitorRect.Bottom) * 0.5f);
					WindowPosition = MonitorCenter - AssetPickerSize * 0.5f;

					// Open the pop-up
					FPopupTransitionEffect TransitionEffect(FPopupTransitionEffect::None);
					FSlateApplication::Get().PushMenu(ParentWindow.ToSharedRef(), FWidgetPath(), MenuBuilder.MakeWidget(), WindowPosition, TransitionEffect, /*bFocusImmediately=*/ true);
				}
			}
		}
	);
}

void FAngelscriptEditorModule::ShutdownModule()
{
}

void FAngelscriptEditorModule::ReloadTags()
{
	AngelscriptReloadGameplayTags();
}
