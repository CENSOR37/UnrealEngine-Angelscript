#pragma once

#include "CoreMinimal.h"
#include "Templates/SharedPointer.h"
#include "Containers/Array.h"

struct FAngelscriptManager;
struct FAngelscriptModuleDesc;

/**
 * Returns true if all unit tests pass.
 *
 * This function does not invoke the Unreal automation framework, which
 * means it can run on hot reload. Unit tests can't have latent actions
 * or other features that use the automation framework.
 *
 * Args:
 *   ModulesWithTests: AS modules that have Test_ functions.
 *   AngelscriptManager: The manager instance.
 */
bool RunAngelscriptUnitTests(
    const TArray<TSharedRef<FAngelscriptModuleDesc>>& ModulesWithTests,
    FAngelscriptManager* AngelscriptManager);
