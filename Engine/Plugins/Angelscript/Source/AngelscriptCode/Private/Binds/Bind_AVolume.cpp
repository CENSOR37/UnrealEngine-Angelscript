#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Runtime/Engine/Classes/GameFramework/Volume.h"

FAngelscriptBinds::FBind Bind_AVolume(FAngelscriptBinds::EOrder::Late, []
{
	auto AVolume_ = FAngelscriptBinds::ReferenceClass("AVolume");

	AVolume_.Method("bool EncompassesPoint(FVector Point, float SphereRadius=0.f, float &out OutDistanceToPoint = 0) const", METHOD_TRIVIAL(AVolume, EncompassesPoint));
});