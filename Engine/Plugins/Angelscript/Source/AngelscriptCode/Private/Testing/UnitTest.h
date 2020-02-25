#pragma once

#include "CoreMinimal.h"
#include "Templates/SharedPointer.h"
#include "Containers/Array.h"


class asIScriptModule;
class asIScriptFunction;
struct FAngelscriptManager;
struct FAngelscriptModuleDesc;

// Collect all Test functions from ScriptModule and save them for a later call to RunAngelscriptUnitTests
void SaveUnitTestFunctions(const FAngelscriptModuleDesc& Module, TArray<asIScriptFunction*>& TestFunctions);

// Returns true if all unit tests pass.
bool RunAngelscriptUnitTests(const TArray<TSharedRef<FAngelscriptModuleDesc>>& ModulesToTest, FAngelscriptManager* AngelscriptManager);
