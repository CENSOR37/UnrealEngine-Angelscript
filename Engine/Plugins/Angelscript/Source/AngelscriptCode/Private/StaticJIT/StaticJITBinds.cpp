#include "StaticJIT/StaticJITBinds.h"
#if AS_CAN_GENERATE_JIT
#include "AngelscriptBinds.h"
#include "UObject/Class.h"
#include "Templates/Casts.h"
#include "Misc/App.h"
#include "UObject/Package.h"

#include "HAL/FileManager.h"


static TMap<asIScriptFunction*, FScriptFunctionNativeForm*> GScriptNativeForms;

FScriptFunctionNativeForm* FScriptFunctionNativeForm::GetNativeForm(class asIScriptFunction* ScriptFunction)
{
	auto** Item = GScriptNativeForms.Find(ScriptFunction);
	if (Item != nullptr)
		return *Item;
	else
		return nullptr;
}

int32 FNativeFunctionContext::AppendArgumentsTo(FString& CallCode, int32 ArgumentStart)
{
	for (const FString& Arg : ArgumentValues)
	{
		if (ArgumentStart != 0)
			CallCode += TEXT(", ");
		CallCode += Arg;
		ArgumentStart += 1;
	}

	return ArgumentValues.Num();
}

struct FScriptNativeConstructor : public FScriptFunctionNativeForm
{
	const ANSICHAR* Name;
	bool bTrivial;
	const ANSICHAR* CustomForm;
	
	FScriptNativeConstructor(const ANSICHAR* InName, bool InTrivial, const ANSICHAR* InCustomForm)
		: Name(InName), bTrivial(InTrivial), CustomForm(InCustomForm)
	{
	}

	bool ShouldIgnoreObjectArgument() const override
	{
		return true;
	}

	bool IsTrivialFunction() const override
	{
		return bTrivial;
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);

		FNativeFunctionCall Call;
		Call.CallCode = FString::Printf(TEXT("new (%s) %s("), *Context.ObjectAddress, ANSI_TO_TCHAR(Name));
		Context.AppendArgumentsTo(Call.CallCode);
		if (CustomForm != nullptr)
			Call.CallCode += ANSI_TO_TCHAR(CustomForm);
		Call.CallCode += TEXT(")");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeConstructor(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial, const ANSICHAR* CustomForm)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeConstructor(Name, bTrivial, CustomForm));
}

struct FScriptNativeDestructor : public FScriptFunctionNativeForm
{
	const ANSICHAR* Name;
	bool bTrivial;
	
	FScriptNativeDestructor(const ANSICHAR* InName, bool InTrivial)
		: Name(InName), bTrivial(InTrivial)
	{
	}

	bool ShouldIgnoreObjectArgument() const override
	{
		return true;
	}

	bool IsTrivialFunction() const override
	{
		return bTrivial;
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);
		check(Context.ArgumentValues.Num() == 0);

		FNativeFunctionCall Call;
		Call.CallCode = FString::Printf(TEXT("((%s*)%s)->~%s()"),
			ANSI_TO_TCHAR(Name),
			*Context.ObjectAddress,
			ANSI_TO_TCHAR(Name)
		);

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeDestructor(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeDestructor(Name, bTrivial));
}

struct FScriptNativeAssignment : public FScriptFunctionNativeForm
{
	const ANSICHAR* Name;
	bool bTrivial;
	
	FScriptNativeAssignment(const ANSICHAR* InName, bool InTrivial)
		: Name(InName), bTrivial(InTrivial)
	{
	}

	bool ShouldIgnoreObjectArgument() const override
	{
		return true;
	}

	bool IsTrivialFunction() const override
	{
		return bTrivial;
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ArgumentValues.Num() == 1);

		FNativeFunctionCall Call;
		Call.CallCode = FString::Printf(TEXT("(*((%s*)%s) = %s)"),
			ANSI_TO_TCHAR(Name),
			*Context.ObjectAddress,
			*Context.ArgumentValues[0]
		);

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeAssignment(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeAssignment(Name, bTrivial));
}

struct FScriptNativeUObjectCast : public FScriptFunctionNativeForm
{
	FString TargetType;
	bool bGuaranteed;
	
	FScriptNativeUObjectCast(const FString& InTargetType, bool InGuaranteed)
		: TargetType(InTargetType), bGuaranteed(InGuaranteed)
	{
	}

	bool ShouldIgnoreObjectArgument() const override
	{
		return true;
	}

	bool IsTrivialFunction() const override
	{
		return true;
	}

	bool CanCallNative(const FNativeFunctionContext& Context) const override
	{
		if (bGuaranteed)
			return true;

		if (Context.LastPushedTypeInfo == nullptr)
			return false;
		if ((Context.LastPushedTypeInfo->GetFlags() & asOBJ_REF) == 0)
			return false;

		FAngelscriptTypeUsage Usage;
		Usage = FAngelscriptTypeUsage::FromTypeId(Context.LastPushedTypeInfo->GetTypeId());

		if (Usage.IsValid())
		{
			FAngelscriptType::FCppForm CppForm;
			Usage.GetCppForm(CppForm);
			if (!CppForm.CppType.Len() != 0)
				return false;
			return true;
		}
		else
		{
			return false;
		}
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		check(Context.ObjectAddress.Len() != 0);

		FNativeFunctionCall Call;

		if (bGuaranteed)
		{
			check(Context.ArgumentValues.Num() == 0);

			Call.CallCode = FString::Printf(TEXT("(%s*)%s"),
				*TargetType,
				*Context.ObjectAddress
			);
		}
		else
		{
			check(Context.ArgumentValues.Num() == 2);

			FAngelscriptTypeUsage Usage;
			Usage = FAngelscriptTypeUsage::FromTypeId(Context.LastPushedTypeInfo->GetTypeId());

			FAngelscriptType::FCppForm CppForm;
			Usage.GetCppForm(CppForm);

			FString NativeClassName = CppForm.CppType;
			NativeClassName.RemoveFromEnd(TEXT("*"));

			Call.Header = CppForm.CppHeader;
			Call.CallCode = FString::Printf(TEXT("*((void**)%s) = Cast<%s>(%s)"),
				*Context.ArgumentValues[0],
				*NativeClassName,
				*Context.ObjectAddress
			);

			Call.bHandledReturnValue = true;
			check(Context.ReturnValueAddress.Len() == 0);
		}

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeUObjectCast(FAngelscriptBinds& Binds, const FString& TargetType, bool bGuaranteed)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeUObjectCast(TargetType, bGuaranteed));
}

struct FScriptNativeMethod : public FScriptFunctionNativeForm
{
	const ANSICHAR* Name;
	bool bTrivial;
	
	FScriptNativeMethod(const ANSICHAR* InName, bool InTrivial)
		: Name(InName), bTrivial(InTrivial)
	{
	}

	bool ShouldIgnoreObjectArgument() const override
	{
		return true;
	}

	bool IsTrivialFunction() const override
	{
		return bTrivial;
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		FNativeFunctionCall Call;
		Call.CallCode = FString::Printf(TEXT("%s->%s("), *Context.ObjectAddress, ANSI_TO_TCHAR(Name));
		Context.AppendArgumentsTo(Call.CallCode);
		Call.CallCode += TEXT(")");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeMethod(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeMethod(Name, bTrivial));
}

struct FScriptNativeFunction : public FScriptFunctionNativeForm
{
	const ANSICHAR* Name;
	bool bTrivial;
	
	FScriptNativeFunction(const ANSICHAR* InName, bool InTrivial)
		: Name(InName), bTrivial(InTrivial)
	{
	}

	bool IsTrivialFunction() const override
	{
		return bTrivial;
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		FNativeFunctionCall Call;
		Call.CallCode = FString::Printf(TEXT("%s("), ANSI_TO_TCHAR(Name));
		Context.AppendArgumentsTo(Call.CallCode);
		Call.CallCode += TEXT(")");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeFunction(const ANSICHAR* Name, bool bTrivial)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeFunction(Name, bTrivial));
}

struct FScriptNativeUFunction : public FScriptFunctionNativeForm
{
	UFunction* Function;
	FString Name;
	
	FScriptNativeUFunction(UFunction* InFunction, const FString& InName)
		: Function(InFunction)
		, Name(InName)
	{
	}

	bool CanCallNative(const FNativeFunctionContext& Context) const override
	{
		if (Function->HasAnyFunctionFlags(FUNC_Static))
		{
			UClass* InClass = CastChecked<UClass>(Function->GetOuter());
			FString Header = FAngelscriptBindDatabase::GetHeaderForClass(InClass);
			if (Header.Len() == 0)
				return false;
		}
		if (Function->HasAnyFunctionFlags(FUNC_Private))
			return false;
		if (Function->HasAnyFunctionFlags(FUNC_Protected))
			return false;
#if !IS_MONOLITHIC
		// In non-monolithic builds we can only directly call stuff we've whitelisted,
		// because we may not be linking the game module to them.
		UPackage* InPackage = Function->GetOutermost();
		FString PackageName = InPackage->GetPathName();
		if (PackageName == FString(TEXT("/Script/")) + FApp::GetProjectName())
			return true;
		if (PackageName == TEXT("/Script/Engine"))
			return true;
		return false;
#else
		return true;
#endif
	}

	FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const override
	{
		FNativeFunctionCall Call;

		if (Function->HasAnyFunctionFlags(FUNC_Static))
		{
			UClass* InClass = CastChecked<UClass>(Function->GetOuter());
			Call.Header = FAngelscriptBindDatabase::GetHeaderForClass(InClass);
			if (Call.Header.Len() != 0)
				Call.Header = FString::Printf(TEXT("#include \"%s\""), *Call.Header);


			FString ClassName = InClass->GetPrefixCPP();
			ClassName += InClass->GetName();

			Call.CallCode = FString::Printf(TEXT("%s::%s("),
				*ClassName,
				*Name);

			Context.AppendArgumentsTo(Call.CallCode);
			Call.CallCode += TEXT(")");
		}
		else
		{
			Call.CallCode = FString::Printf(TEXT("%s->%s("), *Context.ObjectAddress, *Name);
			Context.AppendArgumentsTo(Call.CallCode);
			Call.CallCode += TEXT(")");
		}

		return Call;
	}
};

void FScriptFunctionNativeForm::BindUFunction(class UFunction* Function, const FString& Name)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeUFunction(Function, Name));
}

#endif // AS_CAN_GENERATE_JIT