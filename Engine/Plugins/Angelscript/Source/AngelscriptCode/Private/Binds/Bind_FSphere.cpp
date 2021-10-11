#include "Misc/DefaultValueHelper.h"

#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_CppType.h"

struct FSphereType : TAngelscriptCppType<FSphere>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FSphere");
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}
};

FAngelscriptBinds::FBind Bind_FSphere(FAngelscriptBinds::EOrder::Early, []
{
	FBindFlags Flags;
	Flags.bPOD = true;

	auto FSphere_ = FAngelscriptBinds::ValueClass<FSphere>("FSphere", Flags);
	FAngelscriptType::Register(MakeShared<FSphereType>());

	FSphere_.Constructor("void f()", [](FSphere* Address)
	{
		new(Address) FSphere(ForceInit);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR_CUSTOMFORM(FSphere_, "FSphere", "ForceInit");

	FSphere_.Property("float W", &FSphere::W);
	FSphere_.Method("FSphere opAdd(const FSphere& Other) const", METHODPR_TRIVIAL(FSphere, FSphere, operator+, (const FSphere&) const));
	FSphere_.Method("FSphere& opAddAssign(const FSphere& Other) const", METHODPR_TRIVIAL(FSphere&, FSphere, operator+=, (const FSphere&)));
});

FAngelscriptBinds::FBind Bind_FSphere_Late(FAngelscriptBinds::EOrder::Late, []
{
	auto FSphere_ = FAngelscriptBinds::ExistingClass("FSphere");

	FSphere_.Constructor("void f(FVector InV, float InW)", [](FSphere* Address, FVector InV, float InW)
	{
		new(Address) FSphere(InV, InW);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FSphere_, "FSphere");

	FSphere_.Constructor("void f(const FSphere& Sphere)", [](FSphere* Address, const FSphere& Sphere)
	{
		new(Address) FSphere(Sphere);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FSphere_, "FSphere");

	FSphere_.Constructor("void f(const TArray<FVector>& Points)", [](FSphere* Address, TArray<FVector>& Points)
	{
		new(Address) FSphere(Points.GetData(), Points.Num());
	});

	FSphere_.Property("FVector Center", &FSphere::Center);
	FSphere_.Method("bool Equals(const FSphere& Sphere, float Tolerance = KINDA_SMALL_NUMBER) const", METHODPR_TRIVIAL(bool, FSphere, Equals, (const FSphere&, float) const));
	FSphere_.Method("bool IsInside(const FSphere& Other, float Tolerance = KINDA_SMALL_NUMBER) const", METHODPR_TRIVIAL(bool, FSphere, IsInside, (const FSphere&, float) const));
	FSphere_.Method("bool IsInside(const FVector& In, float Tolerance = KINDA_SMALL_NUMBER) const", METHODPR_TRIVIAL(bool, FSphere, IsInside, (const FVector&, float) const));
	FSphere_.Method("bool Intersects(const FSphere& Other, float Tolerance = KINDA_SMALL_NUMBER) const", METHODPR_TRIVIAL(bool, FSphere, Intersects, (const FSphere&, float) const));
	FSphere_.Method("FSphere TransformBy( const FTransform& M ) const", METHODPR_TRIVIAL(FSphere, FSphere, TransformBy, (const FTransform&) const));
	FSphere_.Method("float GetVolume() const", METHOD_TRIVIAL(FSphere, GetVolume));
});
