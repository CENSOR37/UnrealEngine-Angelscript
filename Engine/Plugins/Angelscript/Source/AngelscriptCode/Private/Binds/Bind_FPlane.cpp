#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"

FAngelscriptBinds::FBind Bind_FPlane(FAngelscriptBinds::EOrder::Late, []
{
	auto FPlane_ = FAngelscriptBinds::ExistingClass("FPlane");

	FPlane_.Constructor("void f(FVector InLocation, FVector InNormal)", [](FHitResult* Address, const FVector& InLocation, const FVector& InNormal)
	{
		new(Address) FPlane(InLocation, InNormal);
	});

	FPlane_.Method("float PlaneDot(FVector Location) const", METHOD_TRIVIAL(FPlane, PlaneDot));	
});