#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"

FAngelscriptBinds::FBind Bind_FGeometry(FAngelscriptBinds::EOrder::Late, []
{
	auto FGeometry_ = FAngelscriptBinds::ExistingClass("FGeometry");

	FGeometry_.Method("FVector2D GetLocalSize() const", [](FGeometry* Geometry)
	{
		return Geometry->GetLocalSize();
	});

	FGeometry_.Method("FVector2D GetAbsoluteSize() const", [](FGeometry* Geometry)
	{
		return Geometry->GetAbsoluteSize();
	});

	FGeometry_.Method("FVector2D AbsoluteToLocal(const FVector2D& Position) const",
	[](FGeometry* Geometry, const FVector2D& Position) -> FVector2D
	{
		return Geometry->AbsoluteToLocal(Position);
	});

	FGeometry_.Method("FVector2D LocalToAbsolute(const FVector2D& Position) const",
	[](FGeometry* Geometry, const FVector2D& Position) -> FVector2D
	{
		return Geometry->LocalToAbsolute(Position);
	});

	FGeometry_.Method("FGeometry MakeChild(const FVector2D& Position, const FVector2D& Size) const",
	[](FGeometry* Geometry, const FVector2D& Position, const FVector2D& Size) -> FGeometry
	{
		return Geometry->MakeChild(Size, FSlateLayoutTransform(Position));
	});
}); 
