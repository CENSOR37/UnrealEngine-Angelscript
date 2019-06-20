#include "Engine/Engine.h"
#include "Engine/World.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

FAngelscriptBinds::FBind Bind_World((int32)FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::BindGlobalVariable("UObject WorldContext", &FAngelscriptManager::CurrentWorldContext);
	FAngelscriptBinds::BindGlobalFunction("UWorld GetCurrentWorld()",
	[]() -> UWorld*
	{
		return GEngine->GetWorldFromContextObject(FAngelscriptManager::CurrentWorldContext, EGetWorldErrorMode::ReturnNull);
	});

	auto UWorld_ = FAngelscriptBinds::ExistingClass("UWorld");
	UWorld_.Method("bool IsGameWorld()", METHOD_TRIVIAL(UWorld, IsGameWorld));

	FAngelscriptBinds::BindGlobalVariable("int GFrameNumber", &GFrameNumber);
});
