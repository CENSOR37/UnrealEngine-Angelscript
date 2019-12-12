#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Misc/Paths.h"

FAngelscriptBinds::FBind Bind_FPaths(FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::FNamespace ns("FPaths");

	FAngelscriptBinds::BindGlobalFunction("FString ProjectDir()", []() -> FString
	{
		return FPaths::ProjectDir();
	});
});