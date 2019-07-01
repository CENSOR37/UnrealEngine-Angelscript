#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_StructType.h"
#include "Helper_ToString.h"

struct FTransformType : TAngelscriptBaseStructType<FTransform>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FTransform");
	}

	bool CanCompare(const FAngelscriptTypeUsage& Usage) const override { return false; }
	bool IsValueEqual(const FAngelscriptTypeUsage& Usage, void* SourcePtr, void* DestinationPtr) const override
	{
		return false;
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}
};

FAngelscriptBinds::FBind Bind_FTransform(FAngelscriptBinds::EOrder::Early, []
{
	FBindFlags Flags;
	Flags.bPOD = true;

	auto FTransform_ = FAngelscriptBinds::ValueClass<FTransform>("FTransform", Flags);
	FAngelscriptType::Register(MakeShared<FTransformType>());

	FTransform_.Constructor("void f()", [](FTransform* Address)
	{
		new(Address) FTransform();
	});

	FTransform_.Constructor("void f(const FTransform& Other)", [](FTransform* Address, const FTransform& Other)
	{
		new(Address) FTransform(Other);
	});

	{
		FAngelscriptBinds::FNamespace ns("FTransform");
		FAngelscriptBinds::BindGlobalVariable("const FTransform Identity", &FTransform::Identity);

		FAngelscriptBinds::BindGlobalFunction("FTransform MakeFromXY(const FVector& XAxis, const FVector& YAxis)", 
		[](const FVector& XAxis, const FVector& YAxis)
		{
			return FTransform(FRotationMatrix::MakeFromXY(XAxis, YAxis));
		});

		FAngelscriptBinds::BindGlobalFunction("FTransform MakeFromXZ(const FVector& XAxis, const FVector& ZAxis)",
		[](const FVector& XAxis, const FVector& ZAxis)
		{
			return FTransform(FRotationMatrix::MakeFromXZ(XAxis, ZAxis));
		});

		FAngelscriptBinds::BindGlobalFunction("FTransform MakeFromYX(const FVector& YAxis, const FVector& XAxis)",
		[](const FVector& YAxis, const FVector& XAxis)
		{
			return FTransform(FRotationMatrix::MakeFromYX(YAxis, XAxis));
		});

		FAngelscriptBinds::BindGlobalFunction("FTransform MakeFromYZ(const FVector& YAxis, const FVector& ZAxis)",
		[](const FVector& YAxis, const FVector& ZAxis)
		{
			return FTransform(FRotationMatrix::MakeFromYZ(YAxis, ZAxis));
		});

		FAngelscriptBinds::BindGlobalFunction("FTransform MakeFromZX(const FVector& ZAxis, const FVector& XAxis)",
		[](const FVector& ZAxis, const FVector& XAxis)
		{
			return FTransform(FRotationMatrix::MakeFromZX(ZAxis, XAxis));
		});

		FAngelscriptBinds::BindGlobalFunction("FTransform MakeFromZY(const FVector& ZAxis, const FVector& YAxis)",
		[](const FVector& ZAxis, const FVector& YAxis)
		{
			return FTransform(FRotationMatrix::MakeFromZY(ZAxis, YAxis));
		});
	}

	FToStringHelper::Register(TEXT("FTransform"), [](void* Ptr, FString& Str)
	{
		Str += ((FTransform*)Ptr)->ToString();
	});
});

FAngelscriptBinds::FBind Bind_FTransform_Interactions(FAngelscriptBinds::EOrder::Late, []
{
	auto FTransform_ = FAngelscriptBinds::ExistingClass("FTransform");

	FTransform_.Constructor("void f(const FVector& InTranslation)", [](FTransform* Address, const FVector& InTranslation)
	{
		new(Address) FTransform(InTranslation);
	});

	FTransform_.Constructor("void f(const FQuat& InRotation)", [](FTransform* Address, const FQuat& InRotation)
	{
		new(Address) FTransform(InRotation);
	});

	FTransform_.Constructor("void f(const FRotator& InRotation)", [](FTransform* Address, const FRotator& InRotation)
	{
		new(Address) FTransform(InRotation);
	});

	FTransform_.Constructor("void f(const FQuat& InRotation, const FVector& InTranslation, const FVector& InScale3D = FVector::OneVector)",
	[](FTransform* Address, const FQuat& InRotation, const FVector& InTranslation, const FVector& InScale3D)
	{
		new(Address) FTransform(InRotation, InTranslation, InScale3D);
	});

	FTransform_.Constructor("void f(const FRotator& InRotation, const FVector& InTranslation, const FVector& InScale3D = FVector::OneVector)",
	[](FTransform* Address, const FRotator& InRotation, const FVector& InTranslation, const FVector& InScale3D)
	{
		new(Address) FTransform(InRotation, InTranslation, InScale3D);
	});

	FTransform_.Constructor("void f(const FVector& InX, const FVector& InY, const FVector& InZ, const FVector& InTranslation)",
	[](FTransform* Address, const FVector& InX, const FVector& InY, const FVector& InZ, const FVector& InTranslation)
	{
		new(Address) FTransform(InX, InY, InZ, InTranslation);
	});

	FTransform_.Method("FTransform& opAssign(const FTransform& Other)", &FTransform::operator=);
	FTransform_.Method("FTransform Inverse() const", &FTransform::Inverse);
	FTransform_.Method("void Blend(const FTransform& Atom1, const FTransform& Atom2, float Alpha)", &FTransform::Blend);
	FTransform_.Method("void BlendWith(const FTransform& OtherAtom, float Alpha)", &FTransform::BlendWith);

	FTransform_.Method("FTransform opMul(const FTransform& Other) const", METHODPR(FTransform, FTransform, operator*, (const FTransform&)const));
	FTransform_.Method("FTransform opMul(const FQuat& Other) const", METHODPR(FTransform, FTransform, operator*, (const FQuat&)const));

	FTransform_.Method("void opMulAssign(const FTransform& Other)", METHODPR(void, FTransform, operator*=, (const FTransform&)));
	FTransform_.Method("void opMulAssign(const FQuat& Other)", METHODPR(void, FTransform, operator*=, (const FQuat&)));

	FTransform_.Method("void ScaleTranslation(const FVector& InScale3D)", METHODPR(void, FTransform, ScaleTranslation, (const FVector&)));
	FTransform_.Method("void ScaleTranslation(const float& Scale)", METHODPR(void, FTransform, ScaleTranslation, (const float&)));
	FTransform_.Method("void RemoveScaling(float Tolerance=SMALL_NUMBER)", &FTransform::RemoveScaling);

	FTransform_.Method("void SetToRelativeTransform(const FTransform& Other)", &FTransform::SetToRelativeTransform);
	FTransform_.Method("void Accumulate(const FTransform& SourceAtom)", METHODPR(void, FTransform, Accumulate, (const FTransform&)));

	FTransform_.Method("float GetMaximumAxisScale() const", &FTransform::GetMaximumAxisScale);
	FTransform_.Method("float GetMinimumAxisScale() const", &FTransform::GetMinimumAxisScale);

	FTransform_.Method("FTransform GetRelativeTransform(const FTransform& Other) const", &FTransform::GetRelativeTransform);
	FTransform_.Method("FTransform GetRelativeTransformReverse(const FTransform& Other) const", &FTransform::GetRelativeTransformReverse);

	FTransform_.Method("FVector TransformPosition(const FVector& V) const", &FTransform::TransformPosition);
	FTransform_.Method("FVector TransformPositionNoScale(const FVector& V) const", &FTransform::TransformPositionNoScale);

	FTransform_.Method("FVector InverseTransformPosition(const FVector& V) const", &FTransform::InverseTransformPosition);
	FTransform_.Method("FVector InverseTransformPositionNoScale(const FVector& V) const", &FTransform::InverseTransformPositionNoScale);

	FTransform_.Method("FVector TransformVector(const FVector& V) const", &FTransform::TransformVector);
	FTransform_.Method("FVector TransformVectorNoScale(const FVector& V) const", &FTransform::TransformVectorNoScale);

	FTransform_.Method("FVector InverseTransformVector(const FVector& V) const", &FTransform::InverseTransformVector);
	FTransform_.Method("FVector InverseTransformVectorNoScale(const FVector& V) const", &FTransform::InverseTransformVectorNoScale);

	FTransform_.Method("FQuat TransformRotation(const FQuat& Q) const", &FTransform::TransformRotation);
	FTransform_.Method("FQuat InverseTransformRotation(const FQuat& Q) const", &FTransform::InverseTransformRotation);

	FTransform_.Method("FVector SubtractTranslations(const FTransform& B) const", &FTransform::SubtractTranslations);

	FTransform_.Method("void NormalizeRotation()", &FTransform::NormalizeRotation);

	FTransform_.Method("bool IsRotationNormalized() const", &FTransform::IsRotationNormalized);

	FTransform_.Method("bool TranslationEquals(const FTransform& Other, float Tolerance = KINDA_SMALL_NUMBER) const", &FTransform::TranslationEquals);

	FTransform_.Method("bool EqualsNoScale(const FTransform& Other, float Tolerance = KINDA_SMALL_NUMBER) const", &FTransform::EqualsNoScale);

	FTransform_.Method("bool Equals(const FTransform& Other, float Tolerance = KINDA_SMALL_NUMBER) const", &FTransform::EqualsNoScale);

	FTransform_.Method("FVector GetLocation() const", &FTransform::GetLocation);

	FTransform_.Method("bool ContainsNaN() const", &FTransform::ContainsNaN);
	FTransform_.Method("bool IsValid() const", &FTransform::IsValid);

	FTransform_.Method("float GetDeterminant() const", &FTransform::GetDeterminant);
	FTransform_.Method("FRotator Rotator() const", &FTransform::Rotator);

	FTransform_.Method("FVector GetTranslation() const", &FTransform::GetTranslation);
	FTransform_.Method("FVector GetScale3D() const", &FTransform::GetScale3D);
	FTransform_.Method("FQuat GetRotation() const", &FTransform::GetRotation);

	FTransform_.Method("void SetLocation(const FVector& Origin)", &FTransform::SetLocation);
	FTransform_.Method("void SetTranslation(const FVector& Origin)", &FTransform::SetTranslation);

	FTransform_.Method("void AddToTranslation(const FVector& Origin)", &FTransform::AddToTranslation);

	FTransform_.Method("void ConcatenateRotation(const FQuat& DeltaRotation)", &FTransform::ConcatenateRotation);

	FTransform_.Method("void SetRotation(const FQuat& NewRotation)", &FTransform::SetRotation);
	FTransform_.Method("void SetRotation(const FRotator& NewRotation)", 
	[](FTransform& Tranform, const FRotator& Rotation)
	{
		Tranform.SetRotation(Rotation.Quaternion());
	});
	
	FTransform_.Method("void SetScale3D(const FVector& NewScale3D)", &FTransform::SetScale3D);
	FTransform_.Method("void SetTranslationAndScale3D(const FVector& NewTranslation, const FVector& NewScale3D)", &FTransform::SetTranslationAndScale3D);
});