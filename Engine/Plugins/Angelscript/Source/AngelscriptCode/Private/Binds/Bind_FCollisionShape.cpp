#include "Misc/DefaultValueHelper.h"

#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Helper_CppType.h"

#include "CollisionShape.h"

FAngelscriptBinds::FBind Bind_CollisionShape((int32)FAngelscriptBinds::EOrder::Early - 1, []
{
	auto CollisionShape_ = FAngelscriptBinds::Enum("ECollisionShape");
	CollisionShape_["Line"]    = ECollisionShape::Line;
	CollisionShape_["Box"]     = ECollisionShape::Box;
	CollisionShape_["Sphere"]  = ECollisionShape::Sphere;
	CollisionShape_["Capsule"] = ECollisionShape::Capsule;
});

struct FCollisionShapeType : TAngelscriptCppType<FCollisionShape>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FCollisionShape");
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}
};

FAngelscriptBinds::FBind Bind_FCollisionShape_Early(FAngelscriptBinds::EOrder::Early, []
{
	FBindFlags Flags;
	Flags.bPOD = true;

	auto FCollisionShape_ = FAngelscriptBinds::ValueClass<FCollisionShape>("FCollisionShape", Flags);
	FAngelscriptType::Register(MakeShared<FCollisionShapeType>());

	FCollisionShape_.Constructor("void f()", [](FCollisionShape* Address)
	{
		new(Address) FCollisionShape();
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FCollisionShape_, "FCollisionShape");

	FCollisionShape_.Property("ECollisionShape ShapeType", &FCollisionShape::ShapeType);
});

FAngelscriptBinds::FBind Bind_FCollisionShape_Late(FAngelscriptBinds::EOrder::Late, []
{
	auto FCollisionShape_ = FAngelscriptBinds::ExistingClass("FCollisionShape");

	FCollisionShape_.Method("bool IsLine() const", METHOD_TRIVIAL(FCollisionShape, IsLine));
	FCollisionShape_.Method("bool IsBox() const", METHOD_TRIVIAL(FCollisionShape, IsBox));
	FCollisionShape_.Method("bool IsSphere() const", METHOD_TRIVIAL(FCollisionShape, IsSphere));
	FCollisionShape_.Method("bool IsCapsule() const", METHOD_TRIVIAL(FCollisionShape, IsCapsule));
	FCollisionShape_.Method("void SetBox(const FVector& HalfExtent)", METHOD_TRIVIAL(FCollisionShape, IsCapsule));
	FCollisionShape_.Method("void SetSphere(float Radius)", METHOD_TRIVIAL(FCollisionShape, SetSphere));
	FCollisionShape_.Method("void SetCapsule(float Radius, float HalfHeight)", METHODPR_TRIVIAL(void, FCollisionShape, SetCapsule, (const float, const float)));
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
		FAngelscriptBinds::BindGlobalFunction("float MinBoxExtent()", FUNC_TRIVIAL(FCollisionShape::MinBoxExtent));
		FAngelscriptBinds::BindGlobalFunction("float MinSphereRadius()", FUNC_TRIVIAL(FCollisionShape::MinSphereRadius));
		FAngelscriptBinds::BindGlobalFunction("float MinCapsuleRadius()", FUNC_TRIVIAL(FCollisionShape::MinCapsuleRadius));
		FAngelscriptBinds::BindGlobalFunction("float MinCapsuleAxisHalfHeight()", FUNC_TRIVIAL(FCollisionShape::MinCapsuleAxisHalfHeight));

		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeBox(const FVector& BoxHalfExtent)", FUNC_TRIVIAL(FCollisionShape::MakeBox));
		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeSphere(float SphereRadius)", FUNC_TRIVIAL(FCollisionShape::MakeSphere));
		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeCapsule(float CapsuleRadius, float CapsuleHalfHeight)", FUNCPR_TRIVIAL(FCollisionShape, FCollisionShape::MakeCapsule, (const float, const float)));
		FAngelscriptBinds::BindGlobalFunction("FCollisionShape MakeCapsule(const FVector& Extent)", FUNCPR_TRIVIAL(FCollisionShape, FCollisionShape::MakeCapsule, (const FVector&)));
	}
});