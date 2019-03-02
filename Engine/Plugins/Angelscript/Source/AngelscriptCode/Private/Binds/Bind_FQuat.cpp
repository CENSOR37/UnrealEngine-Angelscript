#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_StructType.h"
#include "Helper_ToString.h"

struct FQuatType : TAngelscriptBaseStructType<FQuat>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FQuat");
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}
};

FAngelscriptBinds::FBind Bind_FQuat(FAngelscriptBinds::EOrder::Early, []
{
	FBindFlags Flags;
	Flags.bPOD = true;
	//Flags.ExtraFlags = asOBJ_APP_CLASS_ALLFLOATS;
	Flags.ExtraFlags = asOBJ_APP_CLASS_PASSMEM;

	auto FQuat_ = FAngelscriptBinds::ValueClass<FQuat>("FQuat", Flags);
	FAngelscriptType::Register(MakeShared<FQuatType>());

	FQuat_.Constructor("void f()", [](FQuat* Address)
	{
		new(Address) FQuat(0.f, 0.f, 0.f, 1.f);
	});

	FQuat_.Constructor("void f(const FQuat& Q)", [](FQuat* Address, const FQuat& Q)
	{
		new(Address) FQuat(Q);
	});

	FQuat_.Constructor("void f(float X, float Y, float Z, float W)", [](FQuat* Address, float X, float Y, float Z, float W)
	{
		new(Address) FQuat(X, Y, Z, W);
	});

	FQuat_.Method("FQuat& opAssign(const FQuat& Other)", &FQuat::operator=);
	FQuat_.Method("FQuat opAdd(const FQuat& Other) const", &FQuat::operator+);
	FQuat_.Method("FQuat opSub(const FQuat& Other) const", &FQuat::operator-);
	FQuat_.Method("FQuat opAddAssign(const FQuat& Other) const", &FQuat::operator+=);
	FQuat_.Method("FQuat opSubAssign(const FQuat& Other) const", &FQuat::operator-=);

	FQuat_.Method("bool opEquals(const FQuat& Other) const", &FQuat::operator==);
	FQuat_.Method("bool Equals(const FQuat& Other, float Tolerance=KINDA_SMALL_NUMBER) const", &FQuat::Equals);
	FQuat_.Method("bool IsIdentity(float Tolerance=SMALL_NUMBER) const", &FQuat::IsIdentity);

	FQuat_.Method("FQuat opMul(const FQuat& Other) const", METHODPR(FQuat, FQuat, operator*, (const FQuat&)const));
	FQuat_.Method("FQuat opMulAssign(const FQuat& Other)", METHODPR(FQuat, FQuat, operator*=, (const FQuat&)));

	FQuat_.Method("FQuat opMul(float Scale) const", METHODPR(FQuat, FQuat, operator*, (const float)const));
	FQuat_.Method("FQuat opMulAssign(float Scale)", METHODPR(FQuat, FQuat, operator*=, (const float)));

	FQuat_.Method("FQuat opDiv(float Scale) const", METHODPR(FQuat, FQuat, operator/, (const float)const));
	FQuat_.Method("FQuat opDivAssign(float Scale)", METHODPR(FQuat, FQuat, operator/=, (const float)));

	FQuat_.Method("void Normalize(float Tolerance = SMALL_NUMBER)", &FQuat::Normalize);
	FQuat_.Method("FQuat GetNormalized(float Tolerance = SMALL_NUMBER) const", &FQuat::GetNormalized);
	FQuat_.Method("bool IsNormalized() const", &FQuat::IsNormalized);

	FQuat_.Method("float Size() const", &FQuat::Size);
	FQuat_.Method("float SizeSquared() const", &FQuat::SizeSquared);
	FQuat_.Method("float GetAngle() const", &FQuat::GetAngle);

	FQuat_.Method("FQuat Log() const", &FQuat::Log);
	FQuat_.Method("FQuat Exp() const", &FQuat::Exp);
	FQuat_.Method("FQuat Inverse() const", &FQuat::Inverse);
	FQuat_.Method("float AngularDistance(const FQuat& Q) const", &FQuat::AngularDistance);

	FQuat_.Property("float X", &FQuat::X);
	FQuat_.Property("float Y", &FQuat::Y);
	FQuat_.Property("float Z", &FQuat::Z);
	FQuat_.Property("float W", &FQuat::W);

	FQuat_.Method("bool ContainsNaN() const", &FQuat::ContainsNaN);

	FToStringHelper::Register(TEXT("FQuat"), [](void* Ptr, FString& Str)
	{
		Str += ((FQuat*)Ptr)->ToString();
	});
});

FAngelscriptBinds::FBind Bind_FQuat_Interactions(FAngelscriptBinds::EOrder::Late, []
{
	auto FQuat_ = FAngelscriptBinds::ExistingClass("FQuat");

	FQuat_.Constructor("void f(const FRotator& R)", [](FQuat* Address, const FRotator& R)
	{
		new(Address) FQuat(R);
	});

	FQuat_.Constructor("void f(FVector Axis, float AngleRad)", [](FQuat* Address, FVector Axis, float AngleRad)
	{
		new(Address) FQuat(Axis, AngleRad);
	});

	FQuat_.Method("void ToAxisAndAngle(FVector& Axis, float& Angle) const", &FQuat::ToAxisAndAngle);
	FQuat_.Method("FVector opMul(const FVector& Other) const", METHODPR(FVector, FQuat, operator*, (const FVector&)const));
	FQuat_.Method("FVector Euler() const", &FQuat::Euler);

	FQuat_.Method("FVector RotateVector(FVector V) const", &FQuat::RotateVector);
	FQuat_.Method("FVector UnrotateVector(FVector V) const", &FQuat::UnrotateVector);

	{
		FAngelscriptBinds::FNamespace ns("FQuat");
		FAngelscriptBinds::BindGlobalVariable("const FQuat Identity", &FQuat::Identity);
		FAngelscriptBinds::BindGlobalFunction("FQuat MakeFromEuler(const FVector& Euler)", &FQuat::MakeFromEuler);
		FAngelscriptBinds::BindGlobalFunction("FQuat FindBetween(const FVector& Vector1, const FVector& Vector2)", &FQuat::FindBetween);
		FAngelscriptBinds::BindGlobalFunction("FQuat FindBetweenVectors(const FVector& Vector1, const FVector& Vector2)", &FQuat::FindBetweenVectors);
		FAngelscriptBinds::BindGlobalFunction("FQuat FindBetweenNormals(const FVector& Normal1, const FVector& Normal2)", &FQuat::FindBetweenNormals);
		FAngelscriptBinds::BindGlobalFunction("FQuat FastLerp(const FQuat& A, const FQuat& B, const float Alpha)", &FQuat::FastLerp);
		FAngelscriptBinds::BindGlobalFunction("FQuat FastBilerp(const FQuat& P00, const FQuat& P10, const FQuat& P01, const FQuat& P11, float FracX, float FracY)", &FQuat::FastBilerp);
		FAngelscriptBinds::BindGlobalFunction("FQuat Slerp_NotNormalized(const FQuat& Quat1, const FQuat& Quat2, float Slerp)", &FQuat::Slerp_NotNormalized);
		FAngelscriptBinds::BindGlobalFunction("FQuat Slerp(const FQuat& Quat1, const FQuat& Quat2, float Slerp)", &FQuat::Slerp);
		FAngelscriptBinds::BindGlobalFunction("FQuat SlerpFullPath_NotNormalized(const FQuat& Quat1, const FQuat& Quat2, float Slerp)", &FQuat::SlerpFullPath_NotNormalized);
		FAngelscriptBinds::BindGlobalFunction("FQuat SlerpFullPath(const FQuat& Quat1, const FQuat& Quat2, float Slerp)", &FQuat::SlerpFullPath);
		FAngelscriptBinds::BindGlobalFunction("FQuat Squad(const FQuat& Quat1, const FQuat& Tang1, const FQuat& Quat2, const FQuat& Tang2, float Alpha)", &FQuat::Squad);
		FAngelscriptBinds::BindGlobalFunction("FQuat SquadFullPath(const FQuat& Quat1, const FQuat& Tang1, const FQuat& Quat2, const FQuat& Tang2, float Alpha)", &FQuat::SquadFullPath);
		FAngelscriptBinds::BindGlobalFunction("void CalcTangents(const FQuat& PrevP, const FQuat& P, const FQuat& NextP, float Tension, FQuat& OutTan)", &FQuat::CalcTangents);
	}

	FQuat_.Method("FVector GetAxisX() const", &FQuat::GetAxisX);
	FQuat_.Method("FVector GetAxisY() const", &FQuat::GetAxisY);
	FQuat_.Method("FVector GetAxisZ() const", &FQuat::GetAxisZ);
	FQuat_.Method("FVector GetForwardVector() const", &FQuat::GetForwardVector);
	FQuat_.Method("FVector GetRightVector() const", &FQuat::GetRightVector);
	FQuat_.Method("FVector GetUpVector() const", &FQuat::GetUpVector);
	FQuat_.Method("FVector Vector() const", &FQuat::Vector);
	FQuat_.Method("FVector GetRotationAxis() const", &FQuat::GetRotationAxis);

	FQuat_.Method("FRotator Rotator() const", &FQuat::Rotator);

	FQuat_.Method("void ToSwingTwist(const FVector& InTwistAxis, FQuat& OutSwing, FQuat& OutTwist) const", &FQuat::ToSwingTwist);
});
