#pragma once
#include "CoreMinimal.h"

#if WITH_EDITOR
#define AS_DOC(FunctionId, Documentation) FAngelscriptDocs::AddUnrealDocumentation(FunctionId, Documentation);
#else
#define AS_DOC(...) 
#endif

class asIScriptEngine;

struct FAngelscriptDocs
{
	static void AddUnrealDocumentation(int FunctionId, const FString& Documentation, const FString& Category, UFunction* Function);
	static const FString& GetUnrealDocumentation(int FunctionId);
	static const struct FPassedDoc& GetFullUnrealDocumentation(int FunctionId);
	static void DumpDocumentation(asIScriptEngine* Engine);

	static UFunction* LookupAngelscriptFunction(int FunctionId);
};