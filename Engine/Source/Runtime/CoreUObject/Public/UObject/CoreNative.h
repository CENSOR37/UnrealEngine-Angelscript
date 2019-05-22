// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

/*=============================================================================
	CoreNative.h: Native function lookup table.
=============================================================================*/

#pragma once

#include "CoreMinimal.h"
#include "UObject/Script.h"
#include "UObject/Object.h"

struct FFrame;

// HAZE FIX(LV): Expose type-erased method pointers to native C++ methods
/*
* These are type-erasure templates for method pointer-to-member function pointers.
* This code is literally copied in from angelscript.h and renamed so unreal can
* generate the code needed to save these, so they can be bound to angelscript.
*/
class FUnknownClass;
typedef void (FUnknownClass::*FTypeErasedMethodPtr)();

typedef void (*FTypeErasedFuncPtr)();

struct FGenericFuncPtr
{
	FORCEINLINE static FGenericFuncPtr Make(uint8 f = 0)
	{
		FGenericFuncPtr Ptr;
		Ptr.Init(f);
		return Ptr;
	}

	FORCEINLINE static FGenericFuncPtr Make(FTypeErasedFuncPtr func)
	{
		FGenericFuncPtr Ptr;
		Ptr.Init(2);
		Ptr.ptr.f.func = func;
		return Ptr;
	}

	FORCEINLINE void Init(uint8 f = 0)
	{
		for( size_t n = 0; n < sizeof(ptr.dummy); n++ )
			ptr.dummy[n] = 0;
		flag = f;
	}

	FORCEINLINE void CopyMethodPtr(const void *mthdPtr, size_t size)
	{
		for( size_t n = 0; n < size; n++ )
			ptr.dummy[n] = reinterpret_cast<const char *>(mthdPtr)[n];
	}

	FORCEINLINE bool IsBound()
	{
		return flag != 0;
	}

	union
	{
		// The largest known method point is 20 bytes (MSVC 64bit),
		// but with 8byte alignment this becomes 24 bytes. So we need
		// to be able to store at least that much.
		struct {FTypeErasedFuncPtr func; char dummy[25-sizeof(FTypeErasedFuncPtr)];} f;
		struct {FTypeErasedMethodPtr   mthd; char dummy[25-sizeof(FTypeErasedMethodPtr)];} m;
		char dummy[25];
	} ptr;
	uint8 flag; // 1 = generic, 2 = global func, 3 = method
};

#define ERASE_ARGUMENT_PACK(...) __VA_ARGS__
#define ERASE_NO_FUNCTION() FGenericFuncPtr{}
#define ERASE_METHOD_PTR(c,m,p,r) FMethodPtrHelper<sizeof(void (c::*)())>::Convert(static_cast<r(c::*)p>(&c::m))
#define ERASE_FUNCTION_PTR(f,p,r) FGenericFuncPtr::Make(reinterpret_cast<FTypeErasedFuncPtr>(size_t(static_cast<r(*)p>(f))))

// Declare a dummy class so that we can determine the size of a simple method pointer
class FDummyClass {};
typedef void (FDummyClass::*FDummyMethodPtr)();
const int DummyMethodPtrSize = sizeof(FDummyMethodPtr);

// Define template
template <int N>
struct FMethodPtrHelper
{
	template<class M>
	FORCEINLINE static FGenericFuncPtr Convert(M Mthd)
	{
		// This version of the function should never be executed, nor compiled,
		// as it would mean that the size of the method pointer cannot be determined.

		int ERROR_UnsupportedMethodPtr[N-100];

		FGenericFuncPtr p;
		p.Init(0);
		return p;
	}
};

// Template specialization
template <>
struct FMethodPtrHelper<DummyMethodPtrSize>
{
	template<class M>
	FORCEINLINE static FGenericFuncPtr Convert(M Mthd)
	{
		// Mark this as a class method
		FGenericFuncPtr p;
		p.Init(3);
		p.CopyMethodPtr(&Mthd, DummyMethodPtrSize);
		return p;
	}
};

#if defined(_MSC_VER)
template <>
struct FMethodPtrHelper<DummyMethodPtrSize+1*sizeof(int)>
{
	template <class M>
	FORCEINLINE static FGenericFuncPtr Convert(M Mthd)
	{
		// Mark this as a class method
		FGenericFuncPtr p;
		p.Init(3);
		p.CopyMethodPtr(&Mthd, DummyMethodPtrSize+sizeof(int));
		return p;
	}
};

template <>
struct FMethodPtrHelper<DummyMethodPtrSize+2*sizeof(int)>
{
	template <class M>
	FORCEINLINE static FGenericFuncPtr Convert(M Mthd)
	{
		// On 32bit platforms with is where a class with virtual inheritance falls.
		// On 64bit platforms we can also fall here if 8byte data alignments is used.

		// Mark this as a class method
		FGenericFuncPtr p;
		p.Init(3);
		p.CopyMethodPtr(&Mthd, DummyMethodPtrSize+2*sizeof(int));

		return p;
	}
};

template <>
struct FMethodPtrHelper<DummyMethodPtrSize+3*sizeof(int)>
{
	template <class M>
	FORCEINLINE static FGenericFuncPtr Convert(M Mthd)
	{
		// Mark this as a class method
		FGenericFuncPtr p;
		p.Init(3);
		p.CopyMethodPtr(&Mthd, DummyMethodPtrSize+3*sizeof(int));
		return p;
	}
};

template <>
struct FMethodPtrHelper<DummyMethodPtrSize+4*sizeof(int)>
{
	template <class M>
	FORCEINLINE static FGenericFuncPtr Convert(M Mthd)
	{
		// On 64bit platforms with 8byte data alignment
		// the unknown class method pointers will come here.

		// Mark this as a class method
		FGenericFuncPtr p;
		p.Init(3);
		p.CopyMethodPtr(&Mthd, DummyMethodPtrSize+4*sizeof(int));
		return p;
	}
};

#endif
// END HAZE FIX

/** The type of a native function callable by script */
typedef void (*FNativeFuncPtr)(UObject* Context, FFrame& TheStack, RESULT_DECL);

// This class is deliberately simple (i.e. POD) to keep generated code size down.
struct FNameNativePtrPair
{
	const char* NameUTF8;
	FNativeFuncPtr Pointer;
	FGenericFuncPtr DirectGenericPtr;
};

extern COREUOBJECT_API FNativeFuncPtr GCasts[];
uint8 COREUOBJECT_API GRegisterCast( int32 CastCode, const FNativeFuncPtr& Func );


/** A struct that maps a string name to a native function */
struct FNativeFunctionRegistrar
{
	FNativeFunctionRegistrar(class UClass* Class, const ANSICHAR* InName, FNativeFuncPtr InPointer)
	{
		RegisterFunction(Class, InName, InPointer);
	}
	static COREUOBJECT_API void RegisterFunction(class UClass* Class, const ANSICHAR* InName, FNativeFuncPtr InPointer);
	// overload for types generated from blueprints, which can have unicode names:
	static COREUOBJECT_API void RegisterFunction(class UClass* Class, const WIDECHAR* InName, FNativeFuncPtr InPointer);

	static COREUOBJECT_API void RegisterFunctions(class UClass* Class, const FNameNativePtrPair* InArray, int32 NumFunctions);
};
