#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "IAssetRegistry.h"
#include "AssetRegistryModule.h"

IAssetRegistry& GetAssetRegistry()
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	return AssetRegistryModule.Get();
}

FAngelscriptBinds::FBind Bind_AssetRegistry(FAngelscriptBinds::EOrder::Late, []
{
	{
		FAngelscriptBinds::FNamespace ns("AssetRegistry");

		FAngelscriptBinds::BindGlobalFunction(
			"bool HasAssets(const FName PackagePath, const bool bRecursive = false)",
			[](const FName PackagePath, const bool bRecursive = false) -> bool {
				return GetAssetRegistry().HasAssets(PackagePath, bRecursive);
			}
		);

		FAngelscriptBinds::BindGlobalFunction(
			"bool GetAssetsByPackageName(FName PackageName, TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false)", 
			[](FName PackageName, TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false) -> bool {
				return GetAssetRegistry().GetAssetsByPackageName(PackageName, OutAssetData, bIncludeOnlyOnDiskAssets);
			}
		);

		FAngelscriptBinds::BindGlobalFunction(
			"bool GetAssetsByPath(FName PackagePath, TArray<FAssetData>& OutAssetData, bool bRecursive = false, bool bIncludeOnlyOnDiskAssets = false)",
			[](FName PackagePath, TArray<FAssetData>& OutAssetData, bool bRecursive = false, bool bIncludeOnlyOnDiskAssets = false) -> bool {
				return GetAssetRegistry().GetAssetsByPath(PackagePath, OutAssetData, bRecursive, bIncludeOnlyOnDiskAssets);
			}
		);

		FAngelscriptBinds::BindGlobalFunction(
			"bool GetAssetsByClass(FName ClassName, TArray<FAssetData>& OutAssetData, bool bSearchSubClasses = false)",
			[](FName ClassName, TArray<FAssetData>& OutAssetData, bool bSearchSubClasses = false) -> bool {
				return GetAssetRegistry().GetAssetsByClass(ClassName, OutAssetData, bSearchSubClasses);
			}
		);

		FAngelscriptBinds::BindGlobalFunction(
			"bool GetAssetsByTags(const TArray<FName>& AssetTags, TArray<FAssetData>& OutAssetData)",
			[](const TArray<FName>& AssetTags, TArray<FAssetData>& OutAssetData) -> bool {
				return GetAssetRegistry().GetAssetsByTags(AssetTags, OutAssetData);
			}
		);

		FAngelscriptBinds::BindGlobalFunction(
			"FAssetData GetAssetByObjectPath(const FName ObjectPath, bool bIncludeOnlyOnDiskAssets = false)",
			[](const FName ObjectPath, bool bIncludeOnlyOnDiskAssets = false) -> FAssetData {
				return GetAssetRegistry().GetAssetByObjectPath(ObjectPath, bIncludeOnlyOnDiskAssets);
			}
		);

		FAngelscriptBinds::BindGlobalFunction(
			"bool GetAllAssets(TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false)",
			[](TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false) -> bool {
				return GetAssetRegistry().GetAllAssets(OutAssetData, bIncludeOnlyOnDiskAssets);
			}
		);
	}
});