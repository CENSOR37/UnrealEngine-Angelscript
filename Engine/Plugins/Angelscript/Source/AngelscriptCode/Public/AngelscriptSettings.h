#pragma once

#include "CoreMinimal.h"

#include "AngelscriptSettings.generated.h"

UENUM()
enum class EAngelscriptPropertyEditSpecifier
{
	EditAnywhere,
	EditInstanceOnly,
	EditDefaultsOnly,
	NotEditable,
};

UENUM()
enum class EAngelscriptPropertyBlueprintSpecifier
{
	BlueprintReadWrite,
	BlueprintReadOnly,
	BlueprintHidden,
};

UCLASS(Config=Engine, DefaultConfig)
class ANGELSCRIPTCODE_API UAngelscriptSettings : public UObject
{
	GENERATED_BODY()
public:
	// Additional preprocessor flags which will be defined when preprocessing angelscript files.
	// Add them e.g. to BaseEngine.ini:
	//   [/Script/AngelscriptCode.AngelscriptSettings]
	//   +PreprocessorFlags="FOO"
	//   +PreprocessorFlags="BAR"
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	TArray<FString> PreprocessorFlags;

	/* Whether to allow Asset() references to be used within script. (Requires editor restart) */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	bool bAllowScriptAssetReferences = true;

	/* Default Edit access specifier for script UPROPERTY()s without explicit Edit specifier. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifier = EAngelscriptPropertyEditSpecifier::EditAnywhere;

	/* Default Blueprint access specifier for script UPROPERTY()s without explicit Blueprint specifier. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	EAngelscriptPropertyBlueprintSpecifier DefaultPropertyBlueprintSpecifier = EAngelscriptPropertyBlueprintSpecifier::BlueprintReadWrite;

	static UAngelscriptSettings& Get()
	{
		return *GetMutableDefault<UAngelscriptSettings>();
	}
};

