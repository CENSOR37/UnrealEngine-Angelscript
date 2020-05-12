#pragma once

#include "Modules/ModuleManager.h"
#include "AssetToolsModule.h"

#include "AssetToolsStatics.generated.h"


/**
 * Creates an AssetTools:: namespace in script with static functions that
 * aren't exposed to Blueprint, and therefore not bound by Angelscript.
 */
UCLASS()
class UAssetToolsStatics : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Creates an asset with the specified name, path, and optional factory
	 *
	 * @param AssetName the name of the new asset
	 * @param PackagePath the package that will contain the new asset
	 * @param AssetClass the class of the new asset
	 * @param Factory optional factory that will build the new asset
	 * @param CallingContext optional name of the module or method calling CreateAsset() - this is passed to the factory
	 * @return the new asset or nullptr if it fails
	 */
	UFUNCTION(ScriptCallable)
	static UObject* CreateAsset(const FString& AssetName, const FString& PackagePath, UClass* AssetClass, UFactory* Factory = nullptr, FName CallingContext = NAME_None)
	{
		FAssetToolsModule& AssetToolsModule = FModuleManager::Get().LoadModuleChecked<FAssetToolsModule>("AssetTools");
		return AssetToolsModule.Get().CreateAsset(AssetName, PackagePath, AssetClass, Factory, CallingContext);
	}
};
