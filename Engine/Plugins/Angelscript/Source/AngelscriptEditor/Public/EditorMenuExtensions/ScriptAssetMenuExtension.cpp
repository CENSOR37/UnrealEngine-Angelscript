#include "ScriptAssetMenuExtension.h"
#include "ScriptEditorPrompts.h"

TArray<UFunction*> UScriptAssetMenuExtension::GatherExtensionFunctions() const
{
	// Don't allow any functions if none of the actors are supported
	if (CurrentSelection.SelectedAssets.Num() != 0)
	{
		bool bAnyAssetSupported = false;
		for (const FAssetData& Asset : CurrentSelection.SelectedAssets)
		{
			if (!SupportsAsset(Asset))
				continue;

			if (SupportedClasses.Num() != 0)
			{
				bool bIsSupportedClass = false;
				for (auto SupportedClass : SupportedClasses)
				{
					if (Asset.IsInstanceOf(SupportedClass.Get()))
					{
						bIsSupportedClass = true;
					}
				}

				 if (!bIsSupportedClass)
					 continue;
			}

			bAnyAssetSupported = true;
			break;
		}

		if (!bAnyAssetSupported)
			return TArray<UFunction*>();
	}

	return Super::GatherExtensionFunctions();
}

void UScriptAssetMenuExtension::CallFunctionOnSelection(UFunction* Function, FExtenderSelection Selection) const
{
	UStruct* AssetDataStruct = FindObject<UStruct>(nullptr, TEXT("/Script/CoreUObject.AssetData"));

	TArray<TSharedPtr<FStructOnScope>> CallWithStructs;
	for (const FAssetData& Asset : Selection.SelectedAssets)
	{
		if (!SupportsAsset(Asset))
			continue;

		if (SupportedClasses.Num() != 0)
		{
			bool bIsSupportedClass = false;
			for (auto SupportedClass : SupportedClasses)
			{
				if (Asset.IsInstanceOf(SupportedClass.Get()))
				{
					bIsSupportedClass = true;
				}
			}

			 if (!bIsSupportedClass)
				 continue;
		}

		CallWithStructs.Add(MakeShared<FStructOnScope>(AssetDataStruct, (uint8*)&Asset));
	}

	FScriptEditorPromptOptions Options;
	FScriptEditorPrompts::ShowPromptToCallFunction(
		this,
		Function->GetFName(),
		Options,
		CallWithStructs
	);
}