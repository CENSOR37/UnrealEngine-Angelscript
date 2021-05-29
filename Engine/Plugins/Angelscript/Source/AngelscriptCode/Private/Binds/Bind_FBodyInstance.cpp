#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"

FAngelscriptBinds::FBind Bind_FBodyInstance(FAngelscriptBinds::EOrder::Late, []
{
	auto FBodyInstance_ = FAngelscriptBinds::ExistingClass("FBodyInstance");

	FBodyInstance_.Method("UBodySetup GetBodySetup() const", METHOD_TRIVIAL(FBodyInstance, GetBodySetup));
});
