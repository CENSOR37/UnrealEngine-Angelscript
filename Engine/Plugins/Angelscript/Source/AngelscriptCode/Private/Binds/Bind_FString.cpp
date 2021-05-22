#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Containers/UnrealString.h"

#include "Helper_CppType.h"
#include "Helper_GetTypeInfo.h"
#include "Helper_ToString.h"

struct FStringType : TAngelscriptCppPropertyType<FStrProperty>
{
	FString GetAngelscriptTypeName() const override
	{
		return TEXT("FString");
	}

	bool DefaultValue_UnrealToAngelscript(const FAngelscriptTypeUsage& Usage, const FString& InValue, FString& OutValue) const override
	{
		OutValue = FString::Printf(TEXT("\"%s\""), *OutValue);
		return true;
	}

	bool DefaultValue_AngelscriptToUnreal(const FAngelscriptTypeUsage& Usage, const FString& InValue, FString& OutValue) const override
	{
		OutValue = InValue.TrimQuotes();
		return true;
	}

	bool GetDebuggerValue(const FAngelscriptTypeUsage& Usage, void* Address, struct FDebuggerValue& Value) const override
	{
		FString& NativeValue = Usage.ResolvePrimitive<FString>(Address);

		Value.Type = Usage.GetAngelscriptDeclaration();
		Value.Usage = Usage;
		Value.Address = Address;
		Value.Value = TEXT("\"") + NativeValue + TEXT("\"");

		return true;
	}

	bool GetStringIdentifier(const FAngelscriptTypeUsage& Usage, void* Address, FString& OutString) const override
	{
		OutString = *(FString*)Address;
		return true;
	}

	bool FromStringIdentifier(const FAngelscriptTypeUsage& Usage, const FString& InString, void* BufferPtr) const
	{
		new(BufferPtr) FString(InString);
		return true;
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		OutCppForm.CppType = GetAngelscriptTypeName();
		return true;
	}

	virtual bool IsOrdered(const FAngelscriptTypeUsage& Usage) const override
	{
		return true;
	}

	virtual int32 CompareOrder(const FAngelscriptTypeUsage& Usage, void* Value, void* OtherValue) const override
	{
		FString& A = Usage.ResolvePrimitive<FString>(Value);
		FString& B = Usage.ResolvePrimitive<FString>(OtherValue);
		return A.Compare(B);
	}
};

template <typename InternalType, typename ExternalType>
FORCEINLINE static bool AddPrimitiveFormatOrderedArgument(FStringFormatOrderedArguments& OutFormatOrderedArguments, const void* Ptr)
{
	const InternalType Value = *reinterpret_cast<const ExternalType*>(Ptr);
	OutFormatOrderedArguments.Emplace(FStringFormatArg(Value));
	return true;
}

static bool AddFormatOrderedArgument(FStringFormatOrderedArguments& OutFormatOrderedArguments, const void* Ptr, int TypeId)
{
	// primitive types
	switch (TypeId & asTYPEID_MASK_SEQNBR)
	{
	case asTYPEID_INT8:		return AddPrimitiveFormatOrderedArgument<int32, int8>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_INT16:	return AddPrimitiveFormatOrderedArgument<int32, int16>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_INT32:	return AddPrimitiveFormatOrderedArgument<int32, int32>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_INT64:	return AddPrimitiveFormatOrderedArgument<int64, int64>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_UINT8:	return AddPrimitiveFormatOrderedArgument<uint32, uint8>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_UINT16:	return AddPrimitiveFormatOrderedArgument<uint32, uint16>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_UINT32:	return AddPrimitiveFormatOrderedArgument<uint32, uint32>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_UINT64:	return AddPrimitiveFormatOrderedArgument<uint64, uint64>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_FLOAT:	return AddPrimitiveFormatOrderedArgument<double, float>(OutFormatOrderedArguments, Ptr);
	case asTYPEID_DOUBLE:	return AddPrimitiveFormatOrderedArgument<double, double>(OutFormatOrderedArguments, Ptr);
	}

	// custom types
	asITypeInfo* TypeInfo = FAngelscriptManager::Get().Engine->GetTypeInfoById(TypeId);
	if (ensure(TypeInfo != nullptr))
	{
		// enum
		if ((TypeInfo->GetFlags() & asOBJ_ENUM) != 0)
		{
			const uint32 Value = *reinterpret_cast<const uint8*>(Ptr);
			OutFormatOrderedArguments.Emplace(FStringFormatArg(Value));
			return true;
		}

		// fstring
		if (TypeInfo == TGetStaticTypeInfo<FString>::TypeInfo)
		{
			const FString& Value = *reinterpret_cast<const FString*>(Ptr);
			OutFormatOrderedArguments.Emplace(FStringFormatArg(Value));
			return true;
		}

		const FString Message = FString::Printf(TEXT("Invalid argument type passed to FText::Format: %s"), ANSI_TO_TCHAR(TypeInfo->GetName()));
		FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
		return false;
	}

	FAngelscriptManager::Throw("Invalid argument type passed to FText::Format");
	return false;
}

static void Generic_FormatString(asIScriptGeneric* Generic)
{
	const FString& Format = *reinterpret_cast<FString*>(Generic->GetArgAddress(0));

	bool bSuccess = true;
	FStringFormatOrderedArguments FormatOrderedArguments;
	for (int i = 1; bSuccess && i < Generic->GetArgCount(); ++i)
	{
		bSuccess &= AddFormatOrderedArgument(FormatOrderedArguments, Generic->GetArgAddress(i), Generic->GetArgTypeId(i));
	}

	const FString OutString = bSuccess ? FString::Format(*Format, FormatOrderedArguments) : FString();
	new (Generic->GetAddressOfReturnLocation()) FString(OutString);
}

FAngelscriptBinds::FBind Bind_FString(FAngelscriptBinds::EOrder::Early, []
{
	// Register string type
	auto FString_ = FAngelscriptBinds::ValueClass<FString>("FString", FBindFlags());
	FAngelscriptType::Register(MakeShared<FStringType>());

	TGetStaticTypeInfo<FString>::TypeInfo = FString_.GetTypeInfo();

	FString_.Constructor("void f()", [](FString* Address)
	{
		new(Address) FString();
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FString_, "FString");

	FString_.Constructor("void f(const FString& Other)", [](FString* Address, const FString& Other)
	{
		new(Address) FString(Other);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FString_, "FString");

	FString_.Destructor("void f()", [](FString& Str)
	{
		Str.~FString();
	});
	SCRIPT_TRIVIAL_NATIVE_DESTRUCTOR(FString_, "FString");
	
	// Bind operator overloads
	FString_.Method("FString& opAssign(const FString& Other)", METHODPR_TRIVIAL(FString&, FString, operator=, (const FString&)));
	FString_.Method("FString& opAddAssign(const FString& Other)", METHODPR_TRIVIAL(FString&, FString, operator+=, (const FString&)));
	FString_.Method("bool opEquals(const FString& Other) const", [](const FString& Left, const FString& Right) -> bool
	{
		return Left == Right;
	});
	FString_.Method("FString opAdd(const FString& Other) const", [](const FString& Left, const FString& Right)
	{
		return Left + Right;
	});

	FString_.Method("int16& opIndex(uint Index)", METHODPR_TRIVIAL(TCHAR&, FString, operator[], (int32)));
	FString_.Method("const int16& opIndex(uint Index) const", METHODPR_TRIVIAL(TCHAR&, FString, operator[], (int32)));

	// Manipulation as array
	FString_.Method("void Empty(int Slack = 0)", METHOD_TRIVIAL(FString, Empty));
	FString_.Method("bool IsEmpty() const", METHOD_TRIVIAL(FString, IsEmpty));
	FString_.Method("void Reset(int NewReservedSize = 0)", METHOD_TRIVIAL(FString, Reset));
	FString_.Method("void Reserve(int Count)", METHOD_TRIVIAL(FString, Reserve));
	FString_.Method("void Shrink()", METHOD_TRIVIAL(FString, Shrink));
	FString_.Method("void IsValidIndex(int Index) const", METHOD_TRIVIAL(FString, IsValidIndex));

	// Handling as string
	FString_.Method("int Len() const", METHOD_TRIVIAL(FString, Len));
	FString_.Method("bool IsNumeric() const", METHOD_TRIVIAL(FString, IsNumeric));
	FString_.Method("FString Reverse() const", METHOD_TRIVIAL(FString, Reverse));

	// Substring handling
	FString_.Method("bool RemoveFromStart(const FString& Prefix, ESearchCase SearchCase = ESearchCase::IgnoreCase)", METHODPR_TRIVIAL(bool, FString, RemoveFromStart, (const FString&,ESearchCase::Type)));
	FString_.Method("bool RemoveFromEnd(const FString& Suffix, ESearchCase SearchCase = ESearchCase::IgnoreCase)", METHODPR_TRIVIAL(bool, FString, RemoveFromEnd, (const FString&,ESearchCase::Type)));

	FString_.Method("FString Left(int Count) const", METHODPR_TRIVIAL(FString, FString, Left, (int32) const &));
	FString_.Method("FString LeftChop(int Count) const", METHODPR_TRIVIAL(FString, FString, LeftChop, (int32) const &));
	FString_.Method("FString Right(int Count) const", METHODPR_TRIVIAL(FString, FString, Right, (int32) const &));
	FString_.Method("FString RightChop(int Count) const", METHODPR_TRIVIAL(FString, FString, RightChop, (int32) const &));
	FString_.Method("FString Mid(int Start, int Count = -1) const", METHODPR_TRIVIAL(FString, FString, Mid, (int32, int32) const &));

	FString_.Method("bool Split(const FString& Needle, FString& OutLeft, FString& OutRight, "
		"ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart) const",
	[](const FString& Str, const FString& Needle, FString& OutLeft, FString& OutRight, ESearchCase::Type SearchCase, ESearchDir::Type SearchDir)
	{
		return Str.Split(Needle, &OutLeft, &OutRight, SearchCase, SearchDir);
	});

	FString_.Method("FString Replace(const FString& From, const FString& To, ESearchCase SearchCase = ESearchCase::IgnoreCase) const",
	[](const FString& Str, const FString& From, const FString& To, ESearchCase::Type SearchCase) -> FString
	{
		return Str.Replace(*From, *To, SearchCase);
	});

	// Substring finding
	FString_.Method(
		"int Find(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, "
		"ESearchDir SearchDir = ESearchDir::FromStart, int StartPosition=-1) const",
		METHODPR_TRIVIAL(int32, FString, Find, (const FString&, ESearchCase::Type, ESearchDir::Type, int32)const));

	FString_.Method(
		"bool Contains(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, "
		"ESearchDir SearchDir = ESearchDir::FromStart) const",
		METHODPR_TRIVIAL(bool, FString, Contains, (const FString&, ESearchCase::Type, ESearchDir::Type)const));

	FString_.Method("bool FindChar(int16 Char, int& Index) const", METHOD_TRIVIAL(FString, FindChar));
	FString_.Method("bool FindLastChar(int16 Char, int& Index) const", METHOD_TRIVIAL(FString, FindLastChar));

	FString_.Method("bool StartsWith(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase) const",
		METHODPR_TRIVIAL(bool, FString, StartsWith, (const FString&, ESearchCase::Type)const));

	FString_.Method("bool EndsWith(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase) const",
		METHODPR_TRIVIAL(bool, FString, EndsWith, (const FString&, ESearchCase::Type)const));

	FString_.Method("bool MatchesWildcard(const FString& Wildcard, ESearchCase SearchCase = ESearchCase::IgnoreCase) const",
		METHODPR_TRIVIAL(bool, FString, MatchesWildcard, (const FString&, ESearchCase::Type)const));

	// Case handling
	FString_.Method("FString ToUpper() const", [](const FString& Str) -> FString
	{
		return Str.ToUpper();
	});

	FString_.Method("FString ToLower() const", [](const FString& Str) -> FString
	{
		return Str.ToLower();
	});

	// Whitespace handling
	FString_.Method("FString LeftPad(int Count) const", METHOD_TRIVIAL(FString, LeftPad));
	FString_.Method("FString RightPad(int Count) const", METHOD_TRIVIAL(FString, RightPad));
	FString_.Method("FString TrimQuotes(bool& OutQuotesRemoved) const", METHODPR_TRIVIAL(FString, FString, TrimQuotes, (bool*) const &));

	FString_.Method("FString TrimStartAndEnd() const", [](const FString& Str) -> FString
	{
		return Str.TrimStartAndEnd();
	});

	FString_.Method("FString TrimStart() const", [](const FString& Str) -> FString
	{
		return Str.TrimStart();
	});

	FString_.Method("FString TrimEnd() const", [](const FString& Str) -> FString
	{
		return Str.TrimEnd();
	});

	FString_.Method("int32 Compare(const FString& Other, ESearchCase::Type SearchCase = ESearchCase::CaseSensitive) const", METHODPR_TRIVIAL(int32, FString, Compare, (const FString&, ESearchCase::Type) const));

	// Conversion
	FString_.Method("bool ToBool() const", METHOD_TRIVIAL(FString, ToBool));

	class FStringFactory : public asIStringFactory
	{
		const void* GetStringConstant(const char* Data, asUINT Length) override
		{
			FUTF8ToTCHAR Convertor(Data, Length);
			auto* Str = new FString();
			Str->AppendChars(Convertor.Get(), Convertor.Length());
			return Str;
		}

		int ReleaseStringConstant(const void* Str) override
		{
			delete (FString*)Str;
			return 0;
		}

		int GetRawStringData(const void* Str, char* Data, asUINT* Length) const override
		{
			FString* UnrealString = (FString*)Str;
			if (UnrealString->Len() == 0)
			{
				if (Length != nullptr)
					*Length = 0;
				return 0;
			}

			FTCHARToUTF8 Convertor(&(*UnrealString)[0], UnrealString->Len());

			if (Length != nullptr)
			{
				*Length = Convertor.Length();
			}
			if (Data != nullptr)
			{
				FMemory::Memcpy(Data, Convertor.Get(), Convertor.Length());
			}

			return 0;
		}
	};

	FString_.Method("FString ToDisplayName(bool bIsBool = false) const", 
	[](FString& Str, bool bIsBool) -> FString
	{
		return FName::NameToDisplayString(Str, bIsBool);
	});

	// Register string factory with engine
	FAngelscriptManager::Get().Engine->RegisterStringFactory("FString", new FStringFactory());
});

struct FToStringType
{
	FString TypeName;
	asITypeInfo* TypeInfo = nullptr;
	FToStringHelper::FToStringFunction ToString;
	bool bImplicitConversion;
	bool bIsHandleType;
};

static TArray<FToStringType>& GetToStringList()
{
	static TArray<FToStringType> List;
	return List;
}

void FToStringHelper::Register(const FString& TypeName, FToStringHelper::FToStringFunction ToString, bool bImplicitConversion, bool bIsHandleType)
{
	GetToStringList().Add({TypeName, nullptr, ToString, bImplicitConversion, bIsHandleType});
}

static FString Type_ToString(void* Obj)
{
	auto Func = (FToStringHelper::FToStringFunction)FAngelscriptManager::GetCurrentFunctionUserDataPtr();
	FString Str;
	Func(Obj, Str);
	return Str;
}

void FToStringHelper::Generic_AppendToString(FString& AppendTo, void* ValuePtr, int TypeId)
{
	asITypeInfo* TypeInfo = FAngelscriptManager::Get().Engine->GetTypeInfoById(TypeId);

	// If it's a UObject, print its name
	if (TypeInfo != nullptr && (TypeInfo->GetFlags() & asOBJ_REF) != 0)
	{
		UObject* Object = *(UObject**)ValuePtr;
		if (Object == nullptr)
			AppendTo += TEXT("nullptr");
		else
			AppendTo += FString::Printf(TEXT("%s (%s)"), *Object->GetName(), *Object->GetClass()->GetName());
		return;
	}

	// If it's an enum, print it like that
	if (TypeInfo != nullptr && (TypeInfo->GetFlags() & asOBJ_ENUM) != 0)
	{
		asUINT EnumCount = TypeInfo->GetEnumValueCount();
		if (EnumCount == 0)
		{
			AppendTo += FString::Printf(
				TEXT("%s::%d"),
				ANSI_TO_TCHAR(TypeInfo->GetName()),
				*(uint8*)ValuePtr
			);
			return;
		}

		for(asUINT i = 0; i < EnumCount; ++i)
		{
			int EnumValue;
			const char* ValueName = TypeInfo->GetEnumValueByIndex(i, &EnumValue);
			if (EnumValue == *(uint8*)ValuePtr && ValueName != nullptr)
			{
				AppendTo += FString::Printf(
					TEXT("%s::%s (%d)"),
					ANSI_TO_TCHAR(TypeInfo->GetName()),
					ANSI_TO_TCHAR(ValueName),
					EnumValue
				);
				return;
			}
		}

		if (EnumCount != 0)
		{
			AppendTo += FString::Printf(
				TEXT("Invalid %s (%d)"),
				ANSI_TO_TCHAR(TypeInfo->GetName()),
				*(uint8*)ValuePtr
			);
			return;
		}
	}

	// See if we have any ToString helper functions
	if (TypeInfo != nullptr && (TypeInfo->GetFlags() & asOBJ_VALUE))
	{
		for (auto& ToString : GetToStringList())
		{
			if (ToString.TypeInfo == TypeInfo)
			{
				ToString.ToString(ValuePtr, AppendTo);
				return;
			}
		}
	}

	FAngelscriptManager::Throw("Invalid type to append to string.");
};

FAngelscriptBinds::FBind Bind_FString_Conversion((int32)FAngelscriptBinds::EOrder::Late+10, []
{
	auto FString_ = FAngelscriptBinds::ExistingClass("FString");

	for (auto& ToString : GetToStringList())
	{
		FString QualifiedType = ToString.TypeName;
		FString ObjectType = ToString.TypeName;

		if (!ToString.bIsHandleType)
			QualifiedType += TEXT("&");


		{
			FString Decl = FString::Printf(TEXT("FString opAdd(const %s Value) const"), *QualifiedType);
			FString_.Method(Decl, [](FString& Str, void* Value) -> FString
			{
				FString OutValue = Str;

				auto Func = (FToStringHelper::FToStringFunction)FAngelscriptManager::GetCurrentFunctionUserDataPtr();
				Func(Value, OutValue);

				return OutValue;
			}, (void*)ToString.ToString);
		}

		{
			FString Decl = FString::Printf(TEXT("FString& opAddAssign(const %s Value)"), *QualifiedType);
			FString_.Method(Decl, [](FString& Str, void* Value) -> FString&
			{
				auto Func = (FToStringHelper::FToStringFunction)FAngelscriptManager::GetCurrentFunctionUserDataPtr();
				Func(Value, Str);
				return Str;
			}, (void*)ToString.ToString);
		}

		auto* Type = FAngelscriptManager::Get().Engine->GetTypeInfoByName(TCHAR_TO_ANSI(*ObjectType));
		if (Type != nullptr)
		{
			ToString.TypeInfo = Type;
			FAngelscriptBinds::BindMethodDirect(Type->GetName(), "FString ToString() const",
				asFUNCTION(Type_ToString), asCALL_CDECL_OBJFIRST, (void*)ToString.ToString);
		}

		if (ToString.bImplicitConversion)
		{
			FString Decl = FString::Printf(TEXT("void f(const %s Value)"), *QualifiedType);
			FString_.Constructor(Decl, [](FString* Str, void* Value)
			{
				new(Str) FString();
				auto Func = (FToStringHelper::FToStringFunction)FAngelscriptManager::GetCurrentFunctionUserDataPtr();
				Func(Value, *Str);
			}, (void*)ToString.ToString);
		}
	}

	// Static conversion
	{
		FAngelscriptBinds::FNamespace ns("FString");

		FAngelscriptBinds::BindGlobalFunction("FString Join(const TArray<FString>& StringArray, const FString& Separator)",
		[](const TArray<FString>& StringArray, const FString& Separator) {
			return FString::Join(StringArray, *Separator);
		});

		FAngelscriptBinds::BindGlobalGenericFunction("FString Format(const FString& Format, const ?& Arg0)", &Generic_FormatString);
		FAngelscriptBinds::BindGlobalGenericFunction("FString Format(const FString& Format, const ?& Arg0, const ?& Arg1)", &Generic_FormatString);
		FAngelscriptBinds::BindGlobalGenericFunction("FString Format(const FString& Format, const ?& Arg0, const ?& Arg1, const ?& Arg2)", &Generic_FormatString);
		FAngelscriptBinds::BindGlobalGenericFunction("FString Format(const FString& Format, const ?& Arg0, const ?& Arg1, const ?& Arg2, const ?& Arg3)", &Generic_FormatString);
		FAngelscriptBinds::BindGlobalGenericFunction("FString Format(const FString& Format, const ?& Arg0, const ?& Arg1, const ?& Arg2, const ?& Arg3, const ?& Arg4)", &Generic_FormatString);
	}

	FString_.Method("FString opAdd(const ?& Value) const",
	[](const FString& Str, void* ValuePtr, int TypeId) -> FString
	{
		FString NewStr = Str;
		FToStringHelper::Generic_AppendToString(NewStr, ValuePtr, TypeId);
		return NewStr;
	});

	FString_.Method("FString& opAddAssign(const ?& Value) const",
	[](FString& Str, void* ValuePtr, int TypeId) -> FString&
	{
		FToStringHelper::Generic_AppendToString(Str, ValuePtr, TypeId);
		return Str;
	});

	// Array parsing
	FString_.Method("int ParseIntoArray(TArray<FString>& OutArray, const FString& Delimiter, bool bCullEmpty = true) const",
	[](const FString& Str, TArray<FString>& OutArray, const FString& Delimiter, bool bCullEmpty) -> int
	{
		return Str.ParseIntoArray(OutArray, *Delimiter, bCullEmpty);
	});

	FString_.Method("int ParseIntoArray(TArray<FString>& OutArray, const TArray<FString>& Delimiters, bool bCullEmpty = true) const",
	[](const FString& Str, TArray<FString>& OutArray, const TArray<FString>& Delimiters, bool bCullEmpty) -> int
	{
		if (Delimiters.Num() > 16)
		{
			FAngelscriptManager::Throw("More than 16 delimiters is not supported by ParseIntoArray.");
			return 0;
		}

		const TCHAR* DelimList[16];
		for (int32 i = 0, Count = Delimiters.Num(); i < Count; ++i)
			DelimList[i] = *Delimiters[i];

		return Str.ParseIntoArray(OutArray, DelimList, Delimiters.Num(), bCullEmpty);
	});
});
