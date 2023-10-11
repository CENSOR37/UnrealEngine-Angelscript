#pragma once
#include "CoreMinimal.h"

#include <cmath>

#include "Kismet/KismetMathLibrary.h"
#include "AngelscriptManager.h"
#include "StaticJIT/StaticJITHelperFunctions.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "as_scriptfunction.h"
#include "as_callfunc.h"
#include "as_typeinfo.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "as_scriptobject.h"
#include "EndAngelscriptHeaders.h"

#include "AngelscriptBinds/Bind_TArray_Functions.h"

#ifndef AS_FORCE_LINK
#if defined(__GNUC__) || defined(__clang__)
#define AS_FORCE_LINK [[gnu::used, gnu::retain]]
#else
#define AS_FORCE_LINK
#endif
#endif

#define AS_JIT_DEBUG_CALLSTACKS (!UE_BUILD_SHIPPING)

#ifdef _MSC_VER
// Disable some warnings we dgaf about in static jit
#pragma warning(disable : 4101)
#pragma warning(disable : 4102)
#pragma warning(disable : 4191)
#pragma warning(disable : 4996)
PRAGMA_DISABLE_DEPRECATION_WARNINGS
#endif

enum class EJITException : uint8
{
	NullPointer,
	Div0,
	Overflow,
	UnboundFunction,
	OutOfBounds,
};

struct ANGELSCRIPTCODE_API FStaticJITCompiledInfo
{
	FGuid PrecompiledDataGuid;

	FStaticJITCompiledInfo(FGuid Guid);
	static const FStaticJITCompiledInfo* Get();
};

struct ANGELSCRIPTCODE_API FStaticJITFunction
{
	FStaticJITFunction(const FGuid& FunctionGuid,
		asJITFunction VMEntry,
		asJITFunction_ParmsEntry ParmsEntry,
		asJITFunction_Raw RawFunction
	);

	static void ScriptFinishConstruct(FScriptExecution& Execution, asIScriptObject* Object, asITypeInfo* TypeInfo);
	static void ScriptCallNative(FScriptExecution& Execution, asCScriptFunction* Function, asBYTE* l_sp, asQWORD* valueRegister, asPWORD* objectRegister);
	static void SetException(FScriptExecution& Execution, EJITException Exception);
};

struct FJitRef_Function
{
	void* Pointer;
	FJitRef_Function(uint64 FunctionRef);
	FORCEINLINE asCScriptFunction* Get() const { return (asCScriptFunction*)Pointer;  }
};

struct FJitRef_SystemFunctionPointer
{
	union
	{
		asFUNCTION_t Func;
		asMETHOD_t Method;
		void* Pointer;
	};

	FJitRef_SystemFunctionPointer(uint64 FunctionRef);
	FORCEINLINE asFUNCTION_t GetFunction() const { return Func;  }
	FORCEINLINE asMETHOD_t GetMethod() const { return Method;  }
};

struct FJitRef_Type
{
	void* Pointer;
	FJitRef_Type(uint64 TypeRef);
	FORCEINLINE asCTypeInfo* Get() const { return (asCTypeInfo*)Pointer;  }
	FORCEINLINE asCObjectType* GetObjectType() const { return (asCObjectType*)Pointer;  }
};

struct FJitRef_GlobalVar
{
	void* Pointer;
	FJitRef_GlobalVar(uint64 GlobalRef);
	FORCEINLINE void* Get() const { return Pointer;  }
};

struct FJitRef_PropertyOffset
{
	void* Pointer;

	FJitRef_PropertyOffset(uint64 PropertyRef);
	FORCEINLINE short Get() const { return (short&)Pointer;  }
};

struct FUnknownValueType
{
	union
	{
		float FloatValue;
		asDWORD DWordValue;
		asBYTE ByteValue;
		void* PtrValue;
	};
};

struct FScopeInformSystemFunction
{
	asIScriptFunction* PrevActiveFunction;
	asCThreadLocalData* TLD;

	FORCEINLINE FScopeInformSystemFunction(FScriptExecution& Execution, asIScriptFunction* ScriptFunc)
	{
		TLD = Execution.tld;
		PrevActiveFunction = TLD->activeFunction;
		TLD->activeFunction = ScriptFunc;
	}

	FORCEINLINE ~FScopeInformSystemFunction()
	{
		TLD->activeFunction = PrevActiveFunction;
	}
};

#if AS_JIT_DEBUG_CALLSTACKS
struct FScopeJITDebugCallstack
{
	const char* Filename;
	const char* FunctionName;
	void* ThisObject;
	int32 LineNumber;
	FScopeJITDebugCallstack* PrevFrame;
	FScriptExecution& Execution;

	FORCEINLINE FScopeJITDebugCallstack(FScriptExecution& InExecution, const char* InFilename, const char* InFunctionName, int32 InLineNumber, void* InThisObject)
		: Execution(InExecution)
	{
		Filename = InFilename;
		FunctionName = InFunctionName;
		LineNumber = InLineNumber;
		PrevFrame = (FScopeJITDebugCallstack*)Execution.debugCallStack;
		Execution.debugCallStack = this;
		ThisObject = InThisObject;
	}

	FORCEINLINE ~FScopeJITDebugCallstack()
	{
		Execution.debugCallStack = PrevFrame;
	}
};
#endif

template<typename T>
struct TAutoDereference
{
	T* Ptr;

	TAutoDereference(T* InPtr)
		: Ptr(InPtr)
	{}

	TAutoDereference(void* InPtr)
		: Ptr((T*)InPtr)
	{}

	TAutoDereference(const T& InPtr)
		: Ptr((T*)&InPtr)
	{}

	TAutoDereference(T& InPtr)
		: Ptr(&InPtr)
	{}

	FORCEINLINE operator T&()
	{
		return *Ptr;
	}

	FORCEINLINE operator T*()
	{
		return Ptr;
	}

	FORCEINLINE operator void*()
	{
		return Ptr;
	}
};

template<typename OutT, typename InT>
FORCEINLINE OutT value_as(InT InValue)
{
	return (OutT&)(InValue);
}

// This function is FORCENOINLINE to work around an MSVC
// compiler bug where the optimizer would confuse signed and unsigned integers,
// so a integer -1 could get converted to a double of value UINT_MAX.
template<typename OutT, typename InT>
FORCENOINLINE OutT ConvertPrimitiveValue(InT InValue)
{
	return (OutT)(InValue);
}

#define SCRIPT_CALLSTACK_FRAME_SIZE 10

extern FAngelscriptManager* GAngelscriptManager;
#define SCRIPT_ENGINE (GAngelscriptManager->Engine)
#define SCRIPT_TLD (Execution.tld)

#if AS_JIT_DEBUG_CALLSTACKS
#define SCRIPT_DEBUG_CALLSTACK_FRAME(FunctionName, LineNumber) FScopeJITDebugCallstack DebugCallstack(Execution, SCRIPT_DEBUG_FILENAME, FunctionName, LineNumber, nullptr);
#define SCRIPT_DEBUG_CALLSTACK_FRAME_UOBJECT(FunctionName, LineNumber) FScopeJITDebugCallstack DebugCallstack(Execution, SCRIPT_DEBUG_FILENAME, FunctionName, LineNumber, l_This);
#define SCRIPT_DEBUG_CALLSTACK_LINE(InLineNumber) DebugCallstack.LineNumber = InLineNumber;
#else
#define SCRIPT_DEBUG_CALLSTACK_FRAME(FunctionName, LineNumber) 
#define SCRIPT_DEBUG_CALLSTACK_FRAME_UOBJECT(FunctionName, LineNumber) 
#define SCRIPT_DEBUG_CALLSTACK_LINE(LineNumber) 
#endif

#define SCRIPT_NULL_POINTER_EXCEPTION() \
	FStaticJITFunction::SetException(Execution, EJITException::NullPointer);

#define SCRIPT_CALL_NATIVE(Function, StackPosition) \
	FStaticJITFunction::ScriptCallNative(Execution, Function, &l_stack[StackPosition], &l_valueRegister, &l_objectRegister);

#define SCRIPT_FINISH_CONSTRUCT(Object, TypeInfo) \
	FStaticJITFunction::ScriptFinishConstruct(Execution, Object, TypeInfo);

#define SCRIPT_DIV0_EXCEPTION() \
	FStaticJITFunction::SetException(Execution, EJITException::Div0);

#define SCRIPT_OVERFLOW_EXCEPTION() \
	FStaticJITFunction::SetException(Execution, EJITException::Overflow);

#define SCRIPT_UNBOUND_EXCEPTION() \
	FStaticJITFunction::SetException(Execution, EJITException::UnboundFunction);

#define SCRIPT_OUT_OF_BOUNDS_EXCEPTION() \
	FStaticJITFunction::SetException(Execution, EJITException::OutOfBounds);

#if defined(_MSC_VER)
#define SCRIPT_ASSUME_NOT_NULL(V) __assume(V != 0);
#elif defined(__GNUC__) || defined(__clang__)
#define SCRIPT_ASSUME_NOT_NULL(V) __builtin_assume(V != 0);
#else
#define SCRIPT_ASSUME_NOT_NULL(V) 
#endif
