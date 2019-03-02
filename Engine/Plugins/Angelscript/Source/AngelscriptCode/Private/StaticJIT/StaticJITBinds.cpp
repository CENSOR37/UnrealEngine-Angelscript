#include "StaticJIT/StaticJITBinds.h"
#if AS_CAN_GENERATE_JIT
#include "AngelscriptBinds.h"
#include "UObject/Class.h"
#include "Templates/Casts.h"
#include "Misc/App.h"
#include "UObject/Package.h"

#include "HAL/FileManager.h"
#include "SourceCodeNavigation.h"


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
	
	FScriptNativeConstructor(const ANSICHAR* InName, bool InTrivial)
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

		FNativeFunctionCall Call;
		Call.CallCode = FString::Printf(TEXT("new (%s) %s("), *Context.ObjectAddress, ANSI_TO_TCHAR(Name));
		Context.AppendArgumentsTo(Call.CallCode);
		Call.CallCode += TEXT(")");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeConstructor(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial)
{
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeConstructor(Name, bTrivial));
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

	bool CanCallNative() const override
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