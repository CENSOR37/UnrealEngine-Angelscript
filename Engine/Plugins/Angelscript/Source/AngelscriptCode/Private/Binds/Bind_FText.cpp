#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "AngelscriptDocs.h"

#include "Containers/UnrealString.h"
#include "UObject/TextProperty.h"

#include "Helper_CppType.h"
#include "Helper_ToString.h"

struct FTextType : TAngelscriptCppPropertyType<FTextProperty>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FText");
	}

	bool GetDebuggerValue(const FAngelscriptTypeUsage& Usage, void* Address, struct FDebuggerValue& Value) const override
	{
		FText& NativeValue = Usage.ResolvePrimitive<FText>(Address);

		Value.Type = Usage.GetAngelscriptDeclaration();
		Value.Usage = Usage;
		Value.Address = Address;
		Value.Value = TEXT("FText: \"") + NativeValue.ToString() + TEXT("\"");

		return true;
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}

	bool CanCompare(const FAngelscriptTypeUsage& Usage) const override
	{
		return true;
	}

	bool IsValueEqual(const FAngelscriptTypeUsage& Usage, void* SourcePtr, void* DestinationPtr) const override
	{
		// We use the 'is it the same locale string' compare here, instead of
		// the lexical compare, because properties of this type should not be
		// considered equal for reload purposes if they are the same string but
		// point to different locale entries.
		return (*(FText*)SourcePtr).IdenticalTo(*(FText*)DestinationPtr);
	}
};

FAngelscriptBinds::FBind Bind_FText(FAngelscriptBinds::EOrder::Early, []
{
	// Register text type
	auto FText_ = FAngelscriptBinds::ValueClass<FText>("FText", FBindFlags());
	FAngelscriptType::Register(MakeShared<FTextType>());

	FText_.Constructor("void f()", [](FText* Address)
	{
		new(Address) FText();
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FText_, "FText");

	FText_.Constructor("void f(const FText& Other)", [](FText* Address, const FText& Other)
	{
		new(Address) FText(Other);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FText_, "FText");

	FText_.Destructor("void f()", [](FText& Str)
	{
		Str.~FText();
	});
	SCRIPT_TRIVIAL_NATIVE_DESTRUCTOR(FText_, "FText");

	FText_.Method("bool IsEmpty() const", METHOD_TRIVIAL(FText, IsEmpty));
	FText_.Method("bool IsEmptyOrWhitespace() const", METHOD_TRIVIAL(FText, IsEmptyOrWhitespace));
	FText_.Method("bool IsTransient() const", METHOD_TRIVIAL(FText, IsTransient));
	FText_.Method("bool IsCultureInvariant() const", METHOD_TRIVIAL(FText, IsCultureInvariant));
	FText_.Method("bool IsInitializedFromString() const", METHOD_TRIVIAL(FText, IsInitializedFromString));
	FText_.Method("bool IsFromStringTable() const", METHOD_TRIVIAL(FText, IsFromStringTable));
	FText_.Method("bool IdenticalTo(const FText& Other) const", METHOD_TRIVIAL(FText, IdenticalTo));

	FText_.Method("FText& opAssign(const FText& Other)", METHODPR_TRIVIAL(FText&, FText, operator=, (const FText&)));

	FToStringHelper::Register(TEXT("FText"), [](void* Ptr, FString& Str)
	{
		Str += ((FText*)Ptr)->ToString();
	});
});

FAngelscriptBinds::FBind Bind_FText_Operations(FAngelscriptBinds::EOrder::Late, []
{
	auto FText_ = FAngelscriptBinds::ExistingClass("FText");

	{
		FAngelscriptBinds::FNamespace ns("FText");
		FAngelscriptBinds::BindGlobalFunction("FText FromName(const FName& Val)", FUNC_TRIVIAL(FText::FromName));
		FAngelscriptBinds::BindGlobalFunction("FText FromString(const FString& Val)", FUNCPR_TRIVIAL(FText, FText::FromString, (const FString&)));
	}

	FAngelscriptBinds::BindGlobalFunction("FText NSLOCTEXT(const FString& Namespace, const FString& Key, const FString& Text)",
	[](const FString& Namespace, const FString& Key, const FString& Text) -> FText
	{
		// Call the internal function directly here so we don't gather this line for localization
		return FInternationalization::ForUseOnlyByLocMacroAndGraphNodeTextLiterals_CreateText(*Text, *Namespace, *Key);
	});
	SCRIPT_BIND_DOCUMENTATION(
	 "Function for using localization texts in Angelscript. Emulates NSLOCTEXT macro.\n"
	 "Only string literals can be used as input arguments from Angelscript.\n"
	 "Using variables (like FString) will run but will cause errors when strings are gathered for localization.")

});