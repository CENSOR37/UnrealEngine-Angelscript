#include "AngelscriptEditorModule.h"
#include "ClassReloadHelper.h"
#include "AngelscriptSettings.h"

#include "AngelscriptCodeModule.h"
#include "AngelscriptManager.h"
#include "AngelscriptBinds/Bind_FGameplayTag.h"

#include "ISettingsModule.h"
#include "HAL/FileManager.h"
#include "Modules/ModuleManager.h"
#include "IDirectoryWatcher.h"
#include "DirectoryWatcherModule.h"
#include "IContentBrowserSingleton.h"
#include "ContentBrowserModule.h"
#include "IAssetRegistry.h"
#include "AssetRegistryModule.h"
#include "Framework/Application/MenuStack.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LevelEditor.h"
#include "GameplayTagsModule.h"

#include "Editor.h"

IMPLEMENT_MODULE(FAngelscriptEditorModule, AngelscriptEditor);

extern void RegisterAngelscriptSourceNavigation();

void OnScriptFileChanges(const TArray<FFileChangeData>& Changes)
{
	// Ignore file changes before initialization finishes
	if (!FAngelscriptManager::IsInitialized())
		return;

	for (const FFileChangeData& Change : Changes)
	{
		if (!Change.Filename.EndsWith(TEXT(".as")))
			continue;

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

		if (Change.Action == FFileChangeData::EFileChangeAction::FCA_Removed)
			FAngelscriptManager::Get().FileDeletionsDetectedForReload.AddUnique(FAngelscriptManager::FFilenamePair{ AbsolutePath, RelativePath });
		else
			FAngelscriptManager::Get().FileChangesDetectedForReload.AddUnique(FAngelscriptManager::FFilenamePair{ AbsolutePath, RelativePath });
	}
}

void FAngelscriptEditorModule::StartupModule()
{
	FClassReloadHelper::Init();
	RegisterAngelscriptSourceNavigation();

	IGameplayTagsModule::OnTagSettingsChanged.AddRaw(this, &FAngelscriptEditorModule::ReloadTags);
	IGameplayTagsModule::OnGameplayTagTreeChanged.AddRaw(this, &FAngelscriptEditorModule::ReloadTags);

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
				WatchHandle);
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

			if (AssetPaths.Num() == 1)
			{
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
