#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"
#include "Runtime/Core/Public/Misc/CommandLine.h"

FAngelscriptBinds::FBind Bind_FCommandLine(FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::FNamespace ns("FCommandLine");

	FAngelscriptBinds::BindGlobalFunction("FString Get()", []()
	{
		return FString(FCommandLine::Get());
	});
});