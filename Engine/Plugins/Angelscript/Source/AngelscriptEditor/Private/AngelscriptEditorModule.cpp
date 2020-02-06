#include "AngelscriptEditorModule.h"
#include "ClassReloadHelper.h"

#include "AngelscriptManager.h"

#include "HAL/FileManager.h"
#include "Modules/ModuleManager.h"
#include "IDirectoryWatcher.h"
#include "DirectoryWatcherModule.h"

IMPLEMENT_MODULE(FAngelscriptEditorModule, AngelscriptEditor);

extern void RegisterAngelscriptSourceNavigation();

void OnScriptFileChanges(const TArray<FFileChangeData>& Changes)
{
	// Ignore file changes before initialization finishes
	if (!FAngelscriptManager::IsInitialized())
		return;

	FString ScriptRootPath = FAngelscriptManager::GetScriptRootDirectory();
	ScriptRootPath += TEXT("/"); // Needed for MakePathRelativeTo to work

	for (const FFileChangeData& Change : Changes)
	{
		if (!Change.Filename.EndsWith(TEXT(".as")))
			continue;

		if (Change.Action == FFileChangeData::EFileChangeAction::FCA_Added
			|| Change.Action == FFileChangeData::EFileChangeAction::FCA_Modified)
		{
			FString RelativePath = Change.Filename;
			FPaths::MakePathRelativeTo(RelativePath, *ScriptRootPath);

			FAngelscriptManager::Get().FileChangesDetectedForReload.AddUnique(RelativePath);
		}
	}
}

void FAngelscriptEditorModule::StartupModule()
{
	FClassReloadHelper::Init();
	RegisterAngelscriptSourceNavigation();

	// Register a directory watch on the script directory so we know when to reload
	FDirectoryWatcherModule& DirectoryWatcherModule = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>("DirectoryWatcher");
	IDirectoryWatcher* DirectoryWatcher = DirectoryWatcherModule.Get();

	if (ensure(DirectoryWatcher != nullptr))
	{
		FString RootPath = FAngelscriptManager::MakeScriptRootDirectoryPath();
		auto& FileManager = IFileManager::Get();
		if (!FileManager.DirectoryExists(*RootPath))
			FileManager.MakeDirectory(*RootPath, true);

		FDelegateHandle WatchHandle;
		DirectoryWatcher->RegisterDirectoryChangedCallback_Handle(
			*RootPath,
			IDirectoryWatcher::FDirectoryChanged::CreateStatic(&OnScriptFileChanges),
			WatchHandle);
	}
}

void FAngelscriptEditorModule::ShutdownModule()
{
}
