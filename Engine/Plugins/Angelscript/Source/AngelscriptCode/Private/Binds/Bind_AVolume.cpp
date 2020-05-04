#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Runtime/Engine/Classes/GameFramework/Volume.h"

FAngelscriptBinds::FBind Bind_AVolume(FAngelscriptBinds::EOrder::Late, []
{
	auto AVolume_ = FAngelscriptBinds::ExistingClass("AVolume");

	AVolume_.Method("bool EncompassesPoint(const FVector& Point, float SphereRadius = 0.f) const",
	[](AVolume* Volume, const FVector& Point, float SphereRadius) -> bool
	{
		return Volume->EncompassesPoint(Point, SphereRadius);
	});

	AVolume_.Method("bool EncompassesPoint(const FVector& Point, float SphereRadius, float& OutDistanceToPoint) const",
	[](AVolume* Volume, const FVector& Point, float SphereRadius, float& OutDistanceToPoint) -> bool
	{
		return Volume->EncompassesPoint(Point, SphereRadius, &OutDistanceToPoint);
	});
});