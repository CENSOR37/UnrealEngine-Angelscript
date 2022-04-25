#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

FAngelscriptBinds::FBind Bind_FAngelscriptGameThreadScopeWorldContext(FAngelscriptBinds::EOrder::Late, []
{
	auto Bind_ = FAngelscriptBinds::ValueClass<FAngelscriptGameThreadScopeWorldContext>("FAngelscriptGameThreadScopeWorldContext", FBindFlags());

	Bind_.Constructor("void f(UObject WorldContext)", [](FAngelscriptGameThreadScopeWorldContext* Address, UObject* WorldContext)
	{
		new(Address) FAngelscriptGameThreadScopeWorldContext(WorldContext);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(Bind_, "FAngelscriptGameThreadScopeWorldContext");

	Bind_.Destructor("void f()", [](FAngelscriptGameThreadScopeWorldContext& Scope)
	{
		Scope.~FAngelscriptGameThreadScopeWorldContext();
	});
	SCRIPT_TRIVIAL_NATIVE_DESTRUCTOR(Bind_, "FAngelscriptGameThreadScopeWorldContext");
});
