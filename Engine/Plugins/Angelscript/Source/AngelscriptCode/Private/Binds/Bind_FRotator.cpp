#include "Misc/DefaultValueHelper.h"

#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_StructType.h"
#include "Helper_ToString.h"

struct FRotatorType : TAngelscriptBaseStructType<FRotator>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FRotator");
	}

	bool DefaultValue_UnrealToAngelscript(const FAngelscriptTypeUsage& Usage, const FString& InValue, FString& OutValue) const override
	{
		if (InValue == TEXT(""))
		{
			OutValue = TEXT("FRotator()");
			return true;
		}
		FRotator Value;
		if (FDefaultValueHelper::ParseRotator(InValue, Value))
		{
			OutValue = FString::Printf(TEXT("FRotator(%f,%f,%f)"), Value.Pitch, Value.Yaw, Value.Roll);
			return true;
		}
		return false;
	}

	bool DefaultValue_AngelscriptToUnreal(const FAngelscriptTypeUsage& Usage, const FString& CppForm, FString& OutForm) const override
	{
		if (FDefaultValueHelper::Is( CppForm, TEXT("FRotator::ZeroRotator") ))
		{
			return true;
		}
		FString Parameters;
		if( FDefaultValueHelper::GetParameters(CppForm, TEXT("FRotator"), Parameters) )
		{
			FRotator Rotator;
			if(FDefaultValueHelper::ParseRotator(Parameters, Rotator))
			{
				OutForm = FString::Printf(TEXT("%f,%f,%f"),
					Rotator.Pitch, Rotator.Yaw, Rotator.Roll);
			}
		}

		return !OutForm.IsEmpty();
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}
};

FAngelscriptBinds::FBind Bind_FRotator(FAngelscriptBinds::EOrder::Early, []
{
	FBindFlags Flags;
	Flags.bPOD = true;
	Flags.ExtraFlags = asOBJ_APP_CLASS_ALLFLOATS;

	auto FRotator_ = FAngelscriptBinds::ValueClass<FRotator>("FRotator", Flags);
	FAngelscriptType::Register(MakeShared<FRotatorType>());

	FRotator_.Constructor("void f(float Pitch, float Yaw, float Roll)", [](FRotator* Address, float Pitch, float Yaw, float Roll)
	{
		new(Address) FRotator(Pitch, Yaw, Roll);
	});

	FRotator_.Constructor("void f()", [](FRotator* Address)
	{
		new(Address) FRotator(0.f);
	});

	FRotator_.Constructor("void f(float F)", [](FRotator* Address, float F)
	{
		new(Address) FRotator(F);
	});

	FRotator_.Constructor("void f(const FRotator& Other)", [](FRotator* Address, const FRotator& Other)
	{
		new(Address) FRotator(Other);
	});

	FRotator_.Property("float Pitch", &FRotator::Pitch);
	FRotator_.Property("float Yaw", &FRotator::Yaw);
	FRotator_.Property("float Roll", &FRotator::Roll);

	FRotator_.Method("FRotator& opAssign(const FRotator& Other)", [](FRotator* Rotator, const FRotator& Other) -> FRotator*
	{
		*Rotator = Other;
		return Rotator;
	});

	FRotator_.Method("FRotator opAdd(const FRotator& R) const", &FRotator::operator+);
	FRotator_.Method("FRotator opAddAssign(const FRotator& R)", &FRotator::operator+=);

	FRotator_.Method("FRotator opSub(const FRotator& R) const", &FRotator::operator-);
	FRotator_.Method("FRotator opSubAssign(const FRotator& R)", &FRotator::operator-=);

	FRotator_.Method("FRotator opMul(float Scale) const", &FRotator::operator*);
	FRotator_.Method("FRotator opMulAssign(float Scale)", &FRotator::operator*=);

	FRotator_.Method("bool opEquals(const FRotator& R) const", &FRotator::operator==);

	FRotator_.Method("bool IsNearlyZero(float Tolerance = KINDA_SMALL_NUMBER) const", &FRotator::IsNearlyZero);
	FRotator_.Method("bool IsZero() const", &FRotator::IsZero);

	FRotator_.Method("bool Equals(const FRotator& R, float Tolerance=KINDA_SMALL_NUMBER) const", &FRotator::Equals);
	FRotator_.Method("FRotator GetInverse() const", &FRotator::GetInverse);

	FRotator_.Method("FRotator Clamp() const", &FRotator::Clamp);
	FRotator_.Method("FRotator GetNormalized() const", &FRotator::GetNormalized);
	FRotator_.Method("FRotator GetDenormalized() const", &FRotator::GetDenormalized);
	FRotator_.Method("void GetWindingAndRemainder(FRotator& Winding, FRotator& Remainder) const", &FRotator::GetWindingAndRemainder);

	FRotator_.Method("void Normalize()", &FRotator::Normalize);
	FRotator_.Method("bool ContainsNaN()", &FRotator::ContainsNaN);

	{
		FAngelscriptBinds::FNamespace ns("FRotator");
		FAngelscriptBinds::BindGlobalVariable("const FRotator ZeroRotator", &FRotator::ZeroRotator);
		FAngelscriptBinds::BindGlobalFunction("float NormalizeAxis(float Angle)", &FRotator::NormalizeAxis);
		FAngelscriptBinds::BindGlobalFunction("float ClampAxis(float Angle)", &FRotator::ClampAxis);
	}

	FToStringHelper::Register(TEXT("FRotator"), [](void* Ptr, FString& Str)
	{
		Str += ((FRotator*)Ptr)->ToString();
	});

	FRotator_.Method("FRotator Compose(FRotator& B) const",
		[](const FRotator& A, FRotator& B)
	{
		const FQuat AQuat(A);
		const FQuat BQuat(B);

		return FRotator(BQuat*AQuat);
	});
});

FAngelscriptBinds::FBind Bind_FRotator_Interaction(FAngelscriptBinds::EOrder::Late, []
{
	auto FRotator_ = FAngelscriptBinds::ExistingClass("FRotator");

	{
		FAngelscriptBinds::FNamespace ns("FRotator");
		FAngelscriptBinds::BindGlobalFunction("FRotator MakeFromEuler(const FVector& Euler)", &FRotator::MakeFromEuler);
	}

	FRotator_.Method("FVector Vector() const", &FRotator::Vector);
	FRotator_.Method("FQuat Quaternion() const", &FRotator::Quaternion);
	FRotator_.Method("FVector Euler() const", &FRotator::Euler);

	FRotator_.Method("FVector GetForwardVector() const", [](const FRotator& InRot) -> FVector
	{
		return InRot.Vector();
	});

	FRotator_.Method("FVector GetRightVector() const", [](const FRotator& InRot) -> FVector
	{
		return FRotationMatrix(InRot).GetScaledAxis(EAxis::Y);
	});

	FRotator_.Method("FVector GetUpVector() const", [](const FRotator& InRot) -> FVector
	{
		return FRotationMatrix(InRot).GetScaledAxis(EAxis::Z);
	});

	FRotator_.Method("FVector RotateVector(const FVector& V) const", &FRotator::RotateVector);
	FRotator_.Method("FVector UnrotateVector(const FVector& V) const", &FRotator::UnrotateVector);

	FRotator_.Constructor("void f(const FQuat& Quat)", [](FRotator* Address, const FQuat& Quat)
	{
		new(Address) FRotator(Quat);
	});
});

FAngelscriptBinds::FBind Bind_FRotator_Conversion(FAngelscriptBinds::EOrder::Late, []
{
	auto FRotator_ = FAngelscriptBinds::ExistingClass("FRotator");

	FRotator_.Method("FString ToColorString() const",
	[](const FRotator& Rotator)
	{
		FString PitchString = FString::Printf(TEXT("<Green>P=%3.3f </>"), Rotator.Pitch);
		FString YawString = FString::Printf(TEXT("<Blue>Y=%3.3f </>"), Rotator.Yaw);
		FString RollString = FString::Printf(TEXT("<Red>R=%3.3f </>"), Rotator.Roll);
		return YawString + PitchString + RollString;
	});
});