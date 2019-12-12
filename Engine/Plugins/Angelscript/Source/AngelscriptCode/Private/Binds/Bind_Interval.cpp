#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_StructType.h"
#include "Helper_ToString.h"


#define STR(x) #x
#define DEFINE_AS_INTERVAL_TYPE(IntervalType) \
struct IntervalType##Type : TAngelscriptBaseStructType<IntervalType> \
{ \
	FString GetAngelscriptTypeName() const override \
	{ \
		return TEXT(#IntervalType); \
	} \
\
	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override \
	{ \
		OutCppForm.CppType = GetAngelscriptTypeName(); \
		return true; \
	} \
};

#define BIND_INTERVAL_TYPE(IntervalType, ElementType, InFlags) \
FAngelscriptBinds::FBind Bind_##IntervalType(FAngelscriptBinds::EOrder::Normal, [] \
{\
	FBindFlags Flags; \
	Flags.ExtraFlags = InFlags; \
	Flags.bPOD = true; \
	auto Interval_ = FAngelscriptBinds::ValueClass<IntervalType>(#IntervalType, Flags); \
	Interval_.Constructor("void f()", [](IntervalType* Address) \
		{ \
			new(Address) IntervalType(0, 0); \
		}); \
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR_CUSTOMFORM(Interval_, #IntervalType, "0, 0"); \
	Interval_.Constructor(STR(void f(ElementType InMin, ElementType InMax)), [](IntervalType* Address, ElementType InMin, ElementType InMax) \
		{ \
			new(Address) IntervalType(InMin, InMax); \
		}); \
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(Interval_, #IntervalType); \
	Interval_.Constructor(STR(void f(const IntervalType& Other)), [](IntervalType* Address, const IntervalType& Other) \
		{ \
			new(Address) IntervalType(Other); \
		}); \
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(Interval_, #IntervalType); \
	Interval_.Property(STR(ElementType Min), &IntervalType::Min); \
	Interval_.Property(STR(ElementType Max), &IntervalType::Max); \
\
	Interval_.Method(STR(ElementType Size() const), &IntervalType::Size);\
	Interval_.Method("bool IsValid() const",		&IntervalType::IsValid);\
\
	Interval_.Method(STR(bool Contains(const ElementType& Element) const),  &IntervalType::Contains); \
	Interval_.Method(STR(void Expand(ElementType ExpandAmount)),			&IntervalType::Expand); \
	Interval_.Method(STR(void Include(ElementType X)),						&IntervalType::Include); \
	Interval_.Method(STR(ElementType Interpolate(float Alpha) const),		&IntervalType::Interpolate); \
\
	Interval_.Method(STR(void opAddAssign(ElementType X) const), METHODPR_TRIVIAL(void, IntervalType, operator+=, (ElementType)));\
	Interval_.Method(STR(void opSubAssign(ElementType X) const), METHODPR_TRIVIAL(void, IntervalType, operator-=, (ElementType)));\
\
	FToStringHelper::Register(TEXT(#IntervalType), [](void* Ptr, FString& Str) \
	{ \
		Str += ((IntervalType*)Ptr)->ToString(); \
	}); \
\
	FAngelscriptType::Register(MakeShared<IntervalType##Type>());\
});

DEFINE_AS_INTERVAL_TYPE(FFloatInterval);
BIND_INTERVAL_TYPE(FFloatInterval, float, asOBJ_APP_CLASS_ALLFLOATS);

DEFINE_AS_INTERVAL_TYPE(FInt32Interval);
BIND_INTERVAL_TYPE(FInt32Interval, int32, asOBJ_APP_CLASS_ALLINTS);

#undef STR
#undef DEFINE_AS_INTERVAL_TYPE
#undef BIND_INTERVAL_TYPE