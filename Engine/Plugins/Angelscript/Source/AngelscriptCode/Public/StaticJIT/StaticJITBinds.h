#pragma once
#include "CoreMinimal.h"
#include "StaticJITConfig.h"

#if AS_CAN_GENERATE_JIT

struct FAngelscriptBinds;

struct FNativeFunctionContext
{
	// This expression is the address to put the return value at
	//  Can be nothing if return value is handled locally.
	FString ReturnValueAddress;
	// This expression is the object's pointer that we're calling on
	FString ObjectAddress;
	// Expressions for each of the arguments, already casted to their native types
	TArray<FString> ArgumentValues;
	// Last TYPEID that was pushed. Useful for pre-resolving ? arguments
	class asITypeInfo* LastPushedTypeInfo = nullptr;

	int32 AppendArgumentsTo(FString& CallCode, int32 ArgumentStart = 0);
};

struct FNativeFunctionCall
{
	FString CallCode;
	FString ReturnValue;
	FString Header;
	bool bHandledReturnValue = false;
};

struct ANGELSCRIPTCODE_API FScriptFunctionNativeForm
{
	virtual ~FScriptFunctionNativeForm() {}
	virtual FNativeFunctionCall GenerateCall(FNativeFunctionContext& Context) const = 0;
	virtual bool ShouldIgnoreObjectArgument() const { return false; }
	virtual bool IsTrivialFunction() const { return false; }
	virtual bool CanCallNative(const FNativeFunctionContext& Context) const { return true; }

	static FScriptFunctionNativeForm* GetNativeForm(class asIScriptFunction* ScriptFunction);

	static void BindNativeConstructor(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial, const ANSICHAR* CustomForm = nullptr);
	static void BindNativeDestructor(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial);
	static void BindNativeUObjectCast(FAngelscriptBinds& Binds, const FString& TargetType, bool bGuaranteed);
	static void BindNativeAssignment(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial);
	static void BindNativeMethod(FAngelscriptBinds& Binds, const ANSICHAR* Name, bool bTrivial);
	static void BindNativeFunction(const ANSICHAR* Name, bool bTrivial);
	static void BindUFunction(class UFunction* Function, const FString& Name);
};

#define SCRIPT_NATIVE_CONSTRUCTOR(Binds, Name) FScriptFunctionNativeForm::BindNativeConstructor(Binds, Name, false);
#define SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(Binds, Name) FScriptFunctionNativeForm::BindNativeConstructor(Binds, Name, true);
#define SCRIPT_TRIVIAL_NATIVE_DESTRUCTOR(Binds, Name) FScriptFunctionNativeForm::BindNativeDestructor(Binds, Name, true);
#define SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR_CUSTOMFORM(Binds, Name, CustomForm) FScriptFunctionNativeForm::BindNativeConstructor(Binds, Name, true, CustomForm);
#define SCRIPT_TRIVIAL_NATIVE_ASSIGNMENT(Binds, Name) FScriptFunctionNativeForm::BindNativeAssignment(Binds, Name, true);
#define SCRIPT_TRIVIAL_NATIVE_UOBJECT_CAST(Binds, TargetType, Guaranteed) FScriptFunctionNativeForm::BindNativeUObjectCast(Binds, TargetType, Guaranteed);
#define SCRIPT_NATIVE_METHOD(Binds, Name, Trivial) FScriptFunctionNativeForm::BindNativeMethod(Binds, Name, Trivial);
#define SCRIPT_NATIVE_FUNCTION(Name, Trivial) FScriptFunctionNativeForm::BindNativeFunction(Name, Trivial);
#define SCRIPT_NATIVE_UFUNCTION(UnrealFunction, Name) FScriptFunctionNativeForm::BindUFunction(UnrealFunction, Name)

#else // AS_CAN_GENERATE_JIT

#define SCRIPT_NATIVE_CONSTRUCTOR(Binds, Name)
#define SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(Binds, Name)
#define SCRIPT_TRIVIAL_NATIVE_DESTRUCTOR(Binds, Name)
#define SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR_CUSTOMFORM(Binds, Name, CustomForm)
#define SCRIPT_TRIVIAL_NATIVE_ASSIGNMENT(Binds, Name)
#define SCRIPT_TRIVIAL_NATIVE_UOBJECT_CAST(Binds, TargetType, Guaranteed)
#define SCRIPT_NATIVE_METHOD(Binds, Name, Trivial)
#define SCRIPT_NATIVE_FUNCTION(Name, Trivial) 
#define SCRIPT_NATIVE_UFUNCTION(UnrealFunction)

#endif // AS_CAN_GENERATE_JIT