#include "DiscoverTests.h"

#include <functional>

#include "AngelscriptManager.h"
#include "Containers/UnrealString.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

namespace
{

typedef TFunction<bool(asIScriptFunction *)> OneArgFunctionFilter;

// Filters AS functions as NameStartsWith*(ArgType&*);
OneArgFunctionFilter CreateOneArgFilter(
	const char* NameStartsWith, const char* ArgType)
{
	return [=](asIScriptFunction *F) {
		if (FCStringAnsi::Strncmp(NameStartsWith, F->GetName(), FCStringAnsi::Strlen(NameStartsWith)) != 0)
		{
			return false;
		}
		if (F->GetParamCount() != 1)
		{
			return false;
		}

		int TypeId;
		asDWORD Flags;

		if (F->GetParam(0, &TypeId, &Flags) != asSUCCESS)
		{
			return false;
		}
		asITypeInfo *Type = F->GetEngine()->GetTypeInfoById(TypeId);
		if (FCStringAnsi::Strcmp(Type->GetName(), ArgType) != 0)
		{
			return false;
		}
		bool bIsNonConstRef =
			(Flags & asTM_INOUTREF) == asTM_INOUTREF && (Flags & asTM_CONST) == 0;
		if (!bIsNonConstRef)
		{
			return false;
		}
		return true;
	};
}

void DiscoverWithFilter(
	const FAngelscriptModuleDesc &Module,
	TMap<FString, asIScriptFunction *> &Result,
	OneArgFunctionFilter Filter)
{
#if WITH_EDITOR
	const asIScriptModule *ScriptModule = Module.ScriptModule;
	if (!ScriptModule)
	{
		UE_LOG(Angelscript, Log,
			   TEXT("Skipping test discovery in %s (not compiling?)"),
			   *Module.ModuleName);
		return;
	}

	for (asUINT i = 0, iEnd = ScriptModule->GetFunctionCount(); i < iEnd; ++i)
	{
		asIScriptFunction *Function = ScriptModule->GetFunctionByIndex(i);
		if (Filter(Function))
		{
			Result.Add(Function->GetName(), Function);
		}
	}
#endif
}

} // namespace

void DiscoverUnitTests(
	const FAngelscriptModuleDesc &Module,
	TMap<FString, asIScriptFunction *> &UnitTestFunctions)
{
	OneArgFunctionFilter Filter = CreateOneArgFilter("Test_", "FUnitTest");
	DiscoverWithFilter(Module, UnitTestFunctions, Filter);
}

void DiscoverIntegrationTests(
	const FAngelscriptModuleDesc &Module,
	TMap<FString, asIScriptFunction *> &IntegrationTestFunctions)
{
	OneArgFunctionFilter Filter = CreateOneArgFilter("IntegrationTest_", "FIntegrationTest");
	DiscoverWithFilter(Module, IntegrationTestFunctions, Filter);
}
