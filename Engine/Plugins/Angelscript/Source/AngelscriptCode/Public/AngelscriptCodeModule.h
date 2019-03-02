#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

typedef TArray<FName> FAngelscriptDebugBreakOptions;
DECLARE_DELEGATE_RetVal(class ULevel*, FAngelscriptGetDynamicSpawnLevel);
DECLARE_DELEGATE_RetVal_TwoParams(bool, FAngelscriptDebugCheckBreakOptions, const FAngelscriptDebugBreakOptions&, UObject*);
DECLARE_DELEGATE_TwoParams(FAngelscriptDebugObjectSuffix, UObject*, FString&);
DECLARE_DELEGATE_OneParam(FAngelscriptComponentCreated, class UActorComponent*);

class ANGELSCRIPTCODE_API FAngelscriptCodeModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override;

	virtual void ShutdownModule() override;

	static FAngelscriptGetDynamicSpawnLevel& GetDynamicSpawnLevel();
	static FAngelscriptDebugCheckBreakOptions& GetDebugCheckBreakOptions();
	static FAngelscriptDebugObjectSuffix& GetDebugObjectSuffix();
	static FAngelscriptComponentCreated& GetComponentCreated();

	static void InitializeAngelscript();

private:

};