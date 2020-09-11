#pragma once

#include "CoreMinimal.h"

#include "AngelscriptSettings.generated.h"

UCLASS(Config=Engine)
class UAngelscriptSettings : public UObject
{
	GENERATED_BODY()
public:
	// Additional preprocessor flags which will be defined when preprocessing angelscript files.
	// Add them e.g. to BaseEngine.ini:
	//   [/Script/AngelscriptCode.AngelscriptSettings]
	//   +PreprocessorFlags="FOO"
	//   +PreprocessorFlags="BAR"
	UPROPERTY(config)
	TArray<FString> PreprocessorFlags;
};

