#include "Misc/DefaultValueHelper.h"

#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_StructType.h"
#include "Helper_ToString.h"
#include "WorldCollision.h"

FAngelscriptBinds::FBind Bind_FCollisionShape(FAngelscriptBinds::EOrder::Late, []
{
	auto ECollisionShape_ = FAngelscriptBinds::Enum("ECollisionShape");
	ECollisionShape_["Line"] = static_cast<int32>(ECollisionShape::Type::Line);
	ECollisionShape_["Box"] = static_cast<int32>(ECollisionShape::Type::Box);
	ECollisionShape_["Capsule"] = static_cast<int32>(ECollisionShape::Type::Capsule);
	ECollisionShape_["Sphere"] = static_cast<int32>(ECollisionShape::Type::Sphere);

	auto FCollisionShape_ = FAngelscriptBinds::ExistingClass("FCollisionShape");

	FCollisionShape_.Property("ECollisionShape ShapeType", &FCollisionShape::ShapeType);

	FCollisionShape_.Method("bool IsLine() const", METHOD_TRIVIAL(FCollisionShape, IsLine));
	FCollisionShape_.Method("bool IsBox() const", METHOD_TRIVIAL(FCollisionShape, IsBox));
	FCollisionShape_.Method("bool IsCapsule() const", METHOD_TRIVIAL(FCollisionShape, IsCapsule));
	FCollisionShape_.Method("bool IsSphere() const", METHOD_TRIVIAL(FCollisionShape, IsSphere));
	FCollisionShape_.Method("void SetBox(const FVector& HalfExtent)", METHOD_TRIVIAL(FCollisionShape, SetBox));
	FCollisionShape_.Method("void SetSphere(const float Radius)", METHOD_TRIVIAL(FCollisionShape, SetSphere));
	FCollisionShape_.Method("void SetCapsule(const float Radius, const float HalfHeight)", METHODPR_TRIVIAL(void, FCollisionShape, SetCapsule, (const float, const float)));
	FCollisionShape_.Method("void SetCapsule(const FVector& Extent)", METHODPR_TRIVIAL(void, FCollisionShape, SetCapsule, (const FVector&)));
	FCollisionShape_.Method("bool IsNearlyZero() const", METHOD_TRIVIAL(FCollisionShape, IsNearlyZero));
	FCollisionShape_.Method("FVector GetExtent() const", METHOD_TRIVIAL(FCollisionShape, GetExtent));
	FCollisionShape_.Method("float GetCapsuleAxisHalfLength() const", METHOD_TRIVIAL(FCollisionShape, GetCapsuleAxisHalfLength));
	FCollisionShape_.Method("FVector GetBox() const", METHOD_TRIVIAL(FCollisionShape, GetBox));
	FCollisionShape_.Method("float GetSphereRadius() const", METHOD_TRIVIAL(FCollisionShape, GetSphereRadius));
	FCollisionShape_.Method("float GetCapsuleRadius() const", METHOD_TRIVIAL(FCollisionShape, GetCapsuleRadius));
	FCollisionShape_.Method("float GetCapsuleHalfHeight() const", METHOD_TRIVIAL(FCollisionShape, GetCapsuleHalfHeight));
	
	{
		FAngelscriptBinds::FNamespace ns("FCollisionShape");

		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeBox(const FVector& BoxHalfExtent)", FUNC_TRIVIAL(FCollisionShape::MakeBox));
		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeSphere(const float SphereRadius)", FUNC_TRIVIAL(FCollisionShape::MakeSphere));
		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeCapsule(const float CapsuleRadius, const float CapsuleHalfHeight)", FUNCPR_TRIVIAL(FCollisionShape, FCollisionShape::MakeCapsule, (const float, const float)));
		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeCapsule(const FVector& Extent)", FUNCPR_TRIVIAL(FCollisionShape, FCollisionShape::MakeCapsule, (const FVector&)));

		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeShape(const FCollisionShape& OriginalShape, const FVector& Inflation)", FUNC_TRIVIAL(FCollisionShape::MakeShape));
	}
});