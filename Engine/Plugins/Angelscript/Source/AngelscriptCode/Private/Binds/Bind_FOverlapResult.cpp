#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

FAngelscriptBinds::FBind Bind_FOverlapResult(FAngelscriptBinds::EOrder::Late, []
{
	auto FOverlapResult_ = FAngelscriptBinds::ExistingClass("FOverlapResult");
	
	FOverlapResult_.Method("AActor GetActor() const", [](const FOverlapResult* OverlapResult)->AActor*
	{
		return OverlapResult->GetActor();
	});

	FOverlapResult_.Method("UPrimitiveComponent GetComponent() const", [](const FOverlapResult* OverlapResult)->UPrimitiveComponent*
	{
		return OverlapResult->GetComponent();
	});
});