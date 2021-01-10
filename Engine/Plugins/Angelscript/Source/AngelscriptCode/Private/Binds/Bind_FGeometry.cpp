#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"

FAngelscriptBinds::FBind Bind_FGeometry(FAngelscriptBinds::EOrder::Late, []
{
	auto FGeometry_ = FAngelscriptBinds::ExistingClass("FGeometry");

	FGeometry_.Method("FVector2D GetLocalSize() const", [](void* Geometry)
	{
		return ((FGeometry*)Geometry)->GetLocalSize();
	});
}); 
