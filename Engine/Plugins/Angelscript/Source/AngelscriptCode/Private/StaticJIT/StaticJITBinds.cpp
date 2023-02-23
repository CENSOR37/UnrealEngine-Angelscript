#include "StaticJIT/StaticJITBinds.h"
#include "StaticJIT/AngelscriptBytecodes.h"
#if AS_CAN_GENERATE_JIT
#include "StaticJIT/AngelscriptStaticJIT.h"
#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "UObject/Class.h"
#include "Templates/Casts.h"
#include "Misc/App.h"
#include "UObject/Package.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "as_scriptengine.h"
#include "as_callfunc.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

#include "HAL/FileManager.h"


static TMap<asIScriptFunction*, FScriptFunctionNativeForm*> GScriptNativeForms;

FScriptFunctionNativeForm* FScriptFunctionNativeForm::GetNativeForm(class asIScriptFunction* ScriptFunction)
{
	auto* ObjectType = ((asCScriptFunction*)ScriptFunction)->objectType;
	if (ObjectType != nullptr && ObjectType->templateBaseType != nullptr)
	{
		// Look up the template base type's function for the native call, since that's the
		// one we will have registered the native form for.
		// Note that this has the assumption that the methods are always in the same order!
		int32 MethodIndex = ObjectType->methods.IndexOf(ScriptFunction->GetId());
		if (MethodIndex != -1)
		{
			return GetNativeForm(ObjectType->engine->scriptFunctions[ObjectType->templateBaseType->methods[MethodIndex]]);
		}
	}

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

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return bTrivial && (Method != EScriptFunctionCallMethod::PointerCall);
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
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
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

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return bTrivial && (Method != EScriptFunctionCallMethod::PointerCall);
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
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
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

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return bTrivial && (Method != EScriptFunctionCallMethod::PointerCall);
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
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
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

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return (Method != EScriptFunctionCallMethod::PointerCall);
	}

	bool CanSkipObjectNullCheck(EScriptFunctionCallMethod Method) const override
	{
		return (Method == EScriptFunctionCallMethod::CustomCall);
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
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
			return true;
		else
			return false;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);

		FNativeFunctionCall Call;

		if (bGuaranteed)
		{
			check(Context.ArgumentValues.Num() == 0);

			Call.CallCode = FString::Printf(TEXT("%s* CastedObject = (%s*)%s"),
				*TargetType,
				*TargetType,
				*Context.ObjectAddress
			);
			Call.ReturnValue = TEXT("CastedObject");
		}
		else
		{
			check(Context.ArgumentValues.Num() == 2);

			FAngelscriptTypeUsage Usage;
			Usage = FAngelscriptTypeUsage::FromTypeId(Context.LastPushedTypeInfo->GetTypeId());

			FAngelscriptType::FCppForm CppForm;
			Usage.GetCppForm(CppForm);

			if (!CppForm.CppType.IsEmpty())
			{
				// We're casting to a native class, so we can use a real unreal cast, yay!
				FString NativeClassName = CppForm.CppType;
				NativeClassName.RemoveFromEnd(TEXT("*"));

				Call.Header = CppForm.CppHeader;
				Call.CallCode = FString::Printf(TEXT("*((void**)%s) = Cast<%s>((UObject*)%s)"),
					*Context.ArgumentValues[0],
					*NativeClassName,
					*Context.ObjectAddress
				);

				Call.bHandledReturnValue = true;
				check(Context.ReturnValueAddress.Len() == 0);
			}
			else
			{
				// We're casting to a script type, so retrieve the UClass that it's for and do the cast
				JITContext.Line("UObject* CastObject = (UObject*)({0});", Context.ObjectAddress);
				JITContext.Line("UClass* DestClass = (UClass*)(({0})->plainUserData);", 
					JITContext.ReferenceTypeInfo(Context.LastPushedTypeInfo));

				Call.CallCode = FString::Printf(
					TEXT("*((void**)%s) = (CastObject && CastObject->IsA(DestClass)) ? (void*)(CastObject) : nullptr"),
					*Context.ArgumentValues[0]
				);

				Call.bHandledReturnValue = true;
				check(Context.ReturnValueAddress.Len() == 0);
			}
		}

		return Call;
	}
};

void FScriptFunctionNativeForm::BindNativeUObjectCast(FAngelscriptBinds& Binds, const FString& TargetType, bool bGuaranteed)
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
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

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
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
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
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

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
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
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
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
			FString Header = FAngelscriptBindDatabase::GetSourceHeader(InClass);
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
			Call.Header = FAngelscriptBindDatabase::GetSourceHeader(InClass);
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
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeUFunction(Function, Name));
}

struct FScriptNativeTArrayNum : public FScriptFunctionNativeForm
{
	FScriptNativeTArrayNum()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);

		FNativeFunctionCall Call;
		Call.Header = TEXT("#include \"AngelscriptBinds/Bind_TArray_Structs.h\"");
		Call.CallCode = FString::Printf(
			TEXT("int32 Num = ((FScriptArray*)%s)->Num();"),
			*Context.ObjectAddress
		);
		Call.ReturnValue = TEXT("Num");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindTArrayNum(FAngelscriptBinds& Binds)
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeTArrayNum());
}

struct FScriptNativeTArrayIndex : public FScriptFunctionNativeForm
{
	FScriptNativeTArrayIndex()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);
		check(Context.ArgumentValues.Num() == 1);
		check(Context.ObjectType.Usage.SubTypes.Num() == 1);

		int32 Stride = Context.ObjectType.Usage.SubTypes[0].GetValueSize();
		check(IsAligned(Stride, Context.ObjectType.Usage.SubTypes[0].GetValueAlignment()));

		JITContext.Line("FScriptArray* Arr = (FScriptArray*){0};", Context.ObjectAddress);
		JITContext.Line("uint32 Index = value_as<uint32>({0});", Context.ArgumentValues[0]);
		JITContext.Line("if (Index >= (uint32)Arr->Num())");
		JITContext.Line("{");
		JITContext.Line(" SCRIPT_OUT_OF_BOUNDS_EXCEPTION();");
		JITContext.Line(" return false;");
		JITContext.Line("}");
		JITContext.Line("void* ElementRef = (void*)((SIZE_T)Arr->GetData() + (SIZE_T)(Index * {0}));", Stride);

		FNativeFunctionCall Call;
		Call.Header = TEXT("#include \"AngelscriptBinds/Bind_TArray_Structs.h\"");
		Call.ReturnValue = TEXT("ElementRef");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindTArrayIndex(FAngelscriptBinds& Binds)
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeTArrayIndex());
}

struct FScriptNativeTArrayIteratorProceed : public FScriptFunctionNativeForm
{
	FScriptNativeTArrayIteratorProceed()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);
		check(Context.ArgumentValues.Num() == 0);
		check(Context.ObjectType.Usage.SubTypes.Num() == 1);

		int32 Stride = Context.ObjectType.Usage.SubTypes[0].GetValueSize();
		check(IsAligned(Stride, Context.ObjectType.Usage.SubTypes[0].GetValueAlignment()));

		JITContext.Line("FArrayIterator* It = (FArrayIterator*){0};", Context.ObjectAddress);
		JITContext.Line("uint32 Num = (uint32)It->Array->Num();");
		JITContext.Line("if (It->Index >= Num)");
		JITContext.Line("{");
		JITContext.Line(" SCRIPT_OUT_OF_BOUNDS_EXCEPTION();");
		JITContext.Line(" return false;");
		JITContext.Line("}");
		JITContext.Line("uint32 RetIndex = It->Index;");
		JITContext.Line("uint32 NewIndex = RetIndex + 1;");
		JITContext.Line("It->bCanProceed = NewIndex < Num;");
		JITContext.Line("It->Index = NewIndex;");
		JITContext.Line("void* ElementRef = (void*)((SIZE_T)It->Array->GetData() + (SIZE_T)(RetIndex * {0}));", Stride);

		FNativeFunctionCall Call;
		Call.Header = TEXT("#include \"AngelscriptBinds/Bind_TArray_Structs.h\"");
		Call.ReturnValue = TEXT("ElementRef");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindTArrayIteratorProceed(FAngelscriptBinds& Binds)
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeTArrayIteratorProceed());
}

struct FScriptNativeTArrayIteratorCreate : public FScriptFunctionNativeForm
{
	FScriptNativeTArrayIteratorCreate()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() != 0);
		check(Context.ArgumentValues.Num() == 0);
		check(Context.ObjectType.Usage.SubTypes.Num() == 1);

		int32 Stride = Context.ObjectType.Usage.SubTypes[0].GetValueSize();
		check(IsAligned(Stride, Context.ObjectType.Usage.SubTypes[0].GetValueAlignment()));

		JITContext.Line("FArrayIterator* It = (FArrayIterator*){0};", Context.ReturnValueAddress);
		JITContext.Line("It->Array = (FScriptArray*){0};", Context.ObjectAddress);
		JITContext.Line("It->Stride = {0};", Stride);
		JITContext.Line("It->Index = 0;");
		JITContext.Line("It->bCanProceed = ((FScriptArray*){0})->Num() > 0;", Context.ObjectAddress);

		FNativeFunctionCall Call;
		Call.Header = TEXT("#include \"AngelscriptBinds/Bind_TArray_Structs.h\"");
		Call.bHandledReturnValue = true;

		return Call;
	}
};

void FScriptFunctionNativeForm::BindTArrayIteratorCreate(FAngelscriptBinds& Binds)
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeTArrayIteratorCreate());
}

const ANSICHAR* FScriptFunctionNativeForm::AllocateAnsiTypeName(const FString& TypeName)
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return nullptr;

	auto* Buffer = new TArray<ANSICHAR>();
	*Buffer = StringToArray<ANSICHAR, TCHAR>(&TypeName[0], TypeName.Len());
	Buffer->Add('\0');
	return Buffer->GetData();
}

struct FScriptNativeDelegateIsBound : public FScriptFunctionNativeForm
{
	FScriptNativeDelegateIsBound()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);
		check(Context.ArgumentValues.Num() == 0);

		JITContext.Line("FScriptDelegate* DelegateObj = (FScriptDelegate*){0};", Context.ObjectAddress);
		JITContext.Line("bool bDelegateIsBound = DelegateObj->IsBound();");

		FNativeFunctionCall Call;
		Call.Header = TEXT("#include \"UObject/ScriptDelegates.h\"");
		Call.ReturnValue = TEXT("bDelegateIsBound");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindDelegateIsBound()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeDelegateIsBound());
}

struct FScriptNativeMulticastIsBound : public FScriptFunctionNativeForm
{
	FScriptNativeMulticastIsBound()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		check(Context.ObjectAddress.Len() != 0);
		check(Context.ReturnValueAddress.Len() == 0);
		check(Context.ArgumentValues.Num() == 0);

		JITContext.Line("FMulticastScriptDelegate* DelegateObj = (FMulticastScriptDelegate*){0};", Context.ObjectAddress);
		JITContext.Line("bool bDelegateIsBound = DelegateObj->IsBound();");

		FNativeFunctionCall Call;
		Call.Header = TEXT("#include \"UObject/ScriptDelegates.h\"");
		Call.ReturnValue = TEXT("bDelegateIsBound");

		return Call;
	}
};

void FScriptFunctionNativeForm::BindMulticastIsBound()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeMulticastIsBound());
}

struct FScriptNativePushArg : public FScriptFunctionNativeForm
{
	FScriptNativePushArg()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		extern FNativeFunctionCall GenerateCustomCall_PushArg(FNativeFunctionContext& Context, FStaticJITContext& JITContext, bool bIsRef);
		return GenerateCustomCall_PushArg(Context, JITContext, false);
	}
};

void FScriptFunctionNativeForm::BindPushArg()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativePushArg());
}

struct FScriptNativePushArgRef : public FScriptFunctionNativeForm
{
	FScriptNativePushArgRef()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		extern FNativeFunctionCall GenerateCustomCall_PushArg(FNativeFunctionContext& Context, FStaticJITContext& JITContext, bool bIsRef);
		return GenerateCustomCall_PushArg(Context, JITContext, true);
	}
};

void FScriptFunctionNativeForm::BindPushArgRef()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativePushArgRef());
}

struct FScriptNativeDelegateExecute : public FScriptFunctionNativeForm
{
	FScriptNativeDelegateExecute()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		extern FNativeFunctionCall GenerateCustomCall_DelegateExecute(FNativeFunctionContext& Context, FStaticJITContext& JITContext);
		return GenerateCustomCall_DelegateExecute(Context, JITContext);
	}
};

void FScriptFunctionNativeForm::BindDelegateExecute()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeDelegateExecute());
}

struct FScriptNativeMulticastExecute : public FScriptFunctionNativeForm
{
	FScriptNativeMulticastExecute()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		extern FNativeFunctionCall GenerateCustomCall_MulticastExecute(FNativeFunctionContext& Context, FStaticJITContext& JITContext);
		return GenerateCustomCall_MulticastExecute(Context, JITContext);
	}
};

void FScriptFunctionNativeForm::BindMulticastExecute()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeMulticastExecute());
}

struct FScriptNativeEventFunctionExecute : public FScriptFunctionNativeForm
{
	FScriptNativeEventFunctionExecute()
	{
	}

	bool CanCallCustom(const FNativeFunctionContext& Context) const override
	{
		return true;
	}

	bool IsTrivialFunction(EScriptFunctionCallMethod Method) const override
	{
		return true;
	}

	FNativeFunctionCall GenerateCustomCall(FNativeFunctionContext& Context, FStaticJITContext& JITContext) const override
	{
		extern FNativeFunctionCall GenerateCustomCall_EventFunctionExecute(FNativeFunctionContext& Context, FStaticJITContext& JITContext);
		return GenerateCustomCall_EventFunctionExecute(Context, JITContext);
	}
};

void FScriptFunctionNativeForm::BindEventFunctionExecute()
{
	if (!FAngelscriptManager::bGeneratePrecompiledData)
		return;
	GScriptNativeForms.Add(FAngelscriptBinds::GetPreviousBind(), new FScriptNativeEventFunctionExecute());
}

#endif // AS_CAN_GENERATE_JIT