#pragma once

#include "CoreMinimal.h"
#include "UObject/Class.h"

// Unfortunately we need Angelscript here, since we need access
// to asSMethodPtr to make the template magic work.
// Dependency inversion on the bind event means we 
// don't really include this file outside the Binds folder
// though, thankfully.
#include "AngelscriptInclude.h"
#include "AngelscriptBindDatabase.h"
#include "StaticJIT/StaticJITBinds.h"

// Need to disable some casting warnings. Trust us MSVC we know what we're doing
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4191)
#endif

#ifdef _MSC_VER
#define CDECL __cdecl
#else
#define CDECL
#endif

#if AS_CAN_GENERATE_JIT
#define METHODPR(Ret,Cls,Name,Args) ((Ret(Cls::*)Args)&Cls::Name), #Cls, #Name, false
#define METHODPR_TRIVIAL(Ret,Cls,Name,Args) ((Ret(Cls::*)Args)&Cls::Name), #Cls, #Name, true
#define METHOD(Cls,Name) (&Cls::Name), #Cls, #Name, false
#define METHOD_TRIVIAL(Cls,Name) (&Cls::Name), #Cls, #Name, true
#define FUNCPR(Ret,Name,Args) ((Ret(*)Args)&Name), #Name, false
#define FUNCPR_TRIVIAL(Ret,Name,Args) ((Ret(*)Args)&Name), #Name, true
#define FUNC(Name) (&Name), #Name, false
#define FUNC_TRIVIAL(Name) (&Name), #Name, true
#else
#define METHODPR(Ret,Cls,Name,Args) ((Ret(Cls::*)Args)&Cls::Name)
#define METHODPR_TRIVIAL(Ret,Cls,Name,Args) ((Ret(Cls::*)Args)&Cls::Name)
#define METHOD(Cls,Name) (&Cls::Name)
#define METHOD_TRIVIAL(Cls,Name) (&Cls::Name)
#define FUNCPR(Ret,Name,Args) ((Ret(*)Args)&Name)
#define FUNCPR_TRIVIAL(Ret,Name,Args) ((Ret(*)Args)&Name)
#define FUNC(Name) (&Name)
#define FUNC_TRIVIAL(Name) (&Name)
#endif

/* Template metamagic for determining function pointer type from lambda. */
template<class> struct TRemoveFuncConst;
template<class Value, class... Args>
struct TRemoveFuncConst<Value(Args...)>
{
	using Type = Value(CDECL *)(Args...);
};

template<class Value, class... Args>
struct TRemoveFuncConst<Value(Args...) const>
{
	using Type = Value(CDECL *)(Args...);
};

template< class > struct TRemoveMethodPtr;
template< class C, class T > struct TRemoveMethodPtr< T C::* >
{
	typedef typename TRemoveFuncConst<T>::Type Type;
};

template< class T > struct TLambdaFuncPtr
{
	typedef typename TRemoveMethodPtr< decltype(&T::operator()) >::Type Type;
};

struct FBindFlags
{
	bool bPOD = false;
	bool bTemplate = false;
	const ANSICHAR* TemplateType = nullptr;
	int Alignment = -1;
	int ExtraFlags = 0;
};

struct ANGELSCRIPTCODE_API FAngelscriptBinds
{
	/* 
	* Class-specific binding.
	*/
	static FAngelscriptBinds ReferenceClass(const ANSICHAR* Name);
	static FAngelscriptBinds ExistingClass(const ANSICHAR* Name);

	template<typename T>
	static FAngelscriptBinds ValueClass(const ANSICHAR* Name, FBindFlags Flags)
	{
		if (Flags.Alignment == -1)
			Flags.Alignment = alignof(T);
		Flags.ExtraFlags |= asGetTypeTraits<T>();
		return ValueClass(Name, Flags, sizeof(T));
	}

	static FAngelscriptBinds ValueClass(const ANSICHAR* Name, UScriptStruct* StructType, FBindFlags Flags)
	{
		/*
		* NOTE: std::is_trivially_copy_constructible() is weird on MVSC compiler.
		* it returns false when the type has a non-trivial destructor, even if the
		* copy constructor is in fact trivial (ie not user specified).
		*
		* Unfortunately, types are passed in registers even if they have a non-trivial
		* destructor, it only checks for trivial copy-constructors, so we have no way
		* of detecting the _K flag to angelscript properly :/
		*
		*  This will break if a small struct has no user-declared copy-constructor,
		*  but does have a user-declared destructor, because MSVC will pass it in 
		*  a register, but angelscript thinks it should go on the stack.
		*/

		auto* Ops = StructType->GetCppStructOps();
		Flags.ExtraFlags |= GetStructFlags(StructType);
		if (Flags.Alignment == -1)
			Flags.Alignment = StructType->GetMinAlignment() ;
		return ValueClass(Name, Flags, Ops->GetSize());
	}

	static FAngelscriptBinds ValueClass(const ANSICHAR* Name, SIZE_T Size, FBindFlags Flags)
	{
		Flags.ExtraFlags |= asOBJ_APP_CLASS_CDAK;
		return ValueClass(Name, Flags, Size);
	}

	static int GetStructFlags(UScriptStruct* StructType);

	template<typename C, typename Value, typename... Args>
	inline void Method(const ANSICHAR* Signature, Value(C::*Fun)(Args...), void* UserData = nullptr)
	{
		return BindMethod(Signature, asSMethodPtr<sizeof(void(C::*)())>::Convert((void(C::*)())(Fun)), UserData);
	}

	template<typename C, typename Value, typename... Args>
	inline void Method(const ANSICHAR* Signature, Value(C::*Fun)(Args...)const, void* UserData = nullptr)
	{
		return BindMethod(Signature, asSMethodPtr<sizeof(void(C::*)())>::Convert((void(C::*)())(Fun)), UserData);
	}

	template<typename Value, typename... Args>
	inline int Method(const ANSICHAR* Signature, Value(CDECL *fun)(Args...), void* UserData = nullptr)
	{
		return BindExternMethod(Signature, asFUNCTION(fun), UserData);
	}

	template<typename C, typename Value, typename... Args>
	inline void Method(const ANSICHAR* Signature, Value(C::*Fun)(Args...)const, const ANSICHAR* MethodClass, const ANSICHAR* MethodName, bool bTrivial, void* UserData = nullptr)
	{
		BindMethod(Signature, asSMethodPtr<sizeof(void(C::*)())>::Convert((void(C::*)())(Fun)), UserData);
		SCRIPT_NATIVE_METHOD(*this, MethodName, bTrivial);
	}

	template<typename C, typename Value, typename... Args>
	inline void Method(const ANSICHAR* Signature, Value(C::*Fun)(Args...), const ANSICHAR* MethodClass, const ANSICHAR* MethodName, bool bTrivial, void* UserData = nullptr)
	{
		BindMethod(Signature, asSMethodPtr<sizeof(void(C::*)())>::Convert((void(C::*)())(Fun)), UserData);
		SCRIPT_NATIVE_METHOD(*this, MethodName, bTrivial);
	}

	template<typename Value, typename... Args>
	inline int Method(const ANSICHAR* Signature, Value(CDECL *fun)(Args...), const ANSICHAR* FuncName, bool bTrivial, void* UserData = nullptr)
	{
		int Result = BindExternMethod(Signature, asFUNCTION(fun), UserData);
		SCRIPT_NATIVE_FUNCTION(FuncName, bTrivial);
		return Result;
	}

	template<typename T>
	inline int Method(const ANSICHAR* Signature, T Function, void* UserData = nullptr)
	{
		return BindExternMethod(Signature, asFUNCTION((typename TLambdaFuncPtr<T>::Type)Function), UserData);
	}

	void GenericMethod(const ANSICHAR* Signature, void(CDECL *Fun)(asIScriptGeneric*), void* UserData);

	template<typename T>
	inline void GenericMethod(const ANSICHAR* Signature, T Function, void* UserData)
	{
		return GenericMethod(Signature, (typename TLambdaFuncPtr<T>::Type)Function, UserData);
	}

	template<typename C, typename T>
	inline void Property(const ANSICHAR* Signature, T C::*Ptr)
	{
		return BindProperty(Signature, (size_t)&(((C*)nullptr)->*Ptr));
	}

	inline void Property(const ANSICHAR* Signature, size_t Offset)
	{
		return BindProperty(Signature, Offset);
	}

	template<typename Value, typename... Args>
	inline void Factory(const ANSICHAR* Signature, Value(CDECL *Fun)(Args...), void* UserData = nullptr)
	{
		return BindStaticBehaviour(asBEHAVE_FACTORY, Signature, asFUNCTION(Fun), UserData);
	}

	template<typename Value, typename... Args>
	inline void Destructor(const ANSICHAR* Signature, Value(CDECL *Fun)(Args...), void* UserData = nullptr)
	{
		return BindExternBehaviour(asBEHAVE_DESTRUCT, Signature, asFUNCTION(Fun), UserData);
	}

	template<typename T>
	inline void Destructor(const ANSICHAR* Signature, T Function, void* UserData = nullptr)
	{
		return Destructor(Signature, (typename TLambdaFuncPtr<T>::Type)Function, UserData);
	}

	template<typename T>
	inline void Factory(const ANSICHAR* Signature, T Function, void* UserData = nullptr)
	{
		return Factory(Signature, (typename TLambdaFuncPtr<T>::Type)Function, UserData);
	}

	template<typename Value, typename... Args>
	inline void Constructor(const ANSICHAR* Signature, Value(CDECL *Fun)(Args...), void* UserData = nullptr)
	{
		return BindExternBehaviour(asBEHAVE_CONSTRUCT, Signature, asFUNCTION(Fun), UserData);
	}

	template<typename T>
	inline void Constructor(const ANSICHAR* Signature, T Function, void* UserData = nullptr)
	{
		return Constructor(Signature, (typename TLambdaFuncPtr<T>::Type)Function, UserData);
	}

	template<typename Value, typename... Args>
	inline void TemplateCallback(const ANSICHAR* Signature, Value(CDECL *Fun)(Args...))
	{
		return BindStaticBehaviour(asBEHAVE_TEMPLATE_CALLBACK, Signature, asFUNCTION(Fun));
	}

	template<typename T>
	inline void TemplateCallback(const ANSICHAR* Signature, T Function)
	{
		return TemplateCallback(Signature, (typename TLambdaFuncPtr<T>::Type)Function);
	}

	/* 
	* Global binding
	*/
	template<typename Value, typename... Args>
	static inline int BindGlobalFunction(const ANSICHAR* Signature, Value(*Fun)(Args...), void* UserData = nullptr)
	{
		return BindGlobalFunction(Signature, asFUNCTION(Fun), UserData);
	}

	template<typename Value, typename... Args>
	static inline int BindGlobalFunction(const ANSICHAR* Signature, Value(*Fun)(Args...), const ANSICHAR* FuncName, bool bTrivial, void* UserData = nullptr)
	{
		return BindGlobalFunction(Signature, asFUNCTION(Fun), FuncName, bTrivial, UserData);
	}

	template<typename T>
	static inline int BindGlobalFunction(const ANSICHAR* Signature, T Function, void* UserData = nullptr)
	{
		return BindGlobalFunction(Signature, asFUNCTION((typename TLambdaFuncPtr<T>::Type)Function), UserData);
	}

	/**
	 * Enum Binding
	 */
	class ANGELSCRIPTCODE_API FEnumBind
	{
	public:
		FEnumBind(const ANSICHAR* Name);
		FString EnumName;

		struct ANGELSCRIPTCODE_API FEnumElement
		{
			FEnumBind* Bind;
			const ANSICHAR* Name;

			void operator=(int32 Value);

			template<typename E>
			void operator=(E Value)
			{
				*this = (int32)Value;
			}
		};

		FEnumElement operator[](const ANSICHAR* Name)
		{
			return FEnumElement{this, Name};
		}
	};

	inline static FEnumBind Enum(const ANSICHAR* Name)
	{
		return FEnumBind(Name);
	}

	/* Register functions to be called at bind-time. */
	enum class EOrder : int32
	{
		Early = -100,
		Normal = 0,
		Late = 100,
	};

	struct ANGELSCRIPTCODE_API FBind
	{
		FBind(int32 BindOrder, TFunction<void()> Function)
		{
			FAngelscriptBinds::RegisterBinds(BindOrder, Function);
		}

		FBind(EOrder BindOrder, TFunction<void()> Function)
		{
			FAngelscriptBinds::RegisterBinds((int32)BindOrder, Function);
		}

		FBind(TFunction<void()> Function)
		{
			FAngelscriptBinds::RegisterBinds(0, Function);
		}
	};

	static void RegisterBinds(int32 BindOrder, TFunction<void()> Function);

	struct ANGELSCRIPTCODE_API FNamespace
	{
		FString PrevNamespace;

		FNamespace(const ANSICHAR* Name);
		~FNamespace();
	};

	static int BindGlobalFunction(const ANSICHAR* Signature, asSFuncPtr Function, void* UserData = nullptr);
	static int BindGlobalFunction(const ANSICHAR* Signature, asSFuncPtr Function, const ANSICHAR* FuncName, bool bTrivial, void* UserData = nullptr);
	static int BindGlobalFunctionDirect(const ANSICHAR* Signature, asSFuncPtr Function, asECallConvTypes CallConv = asCALL_CDECL, void* UserData = nullptr);
	static void BindGlobalVariable(const ANSICHAR* Signature, const void* Address);
	static int BindMethodDirect(const ANSICHAR* ClassName, const ANSICHAR* Signature, asSFuncPtr Function, asECallConvTypes CallConv = asCALL_THISCALL, void* UserData = nullptr);

	asITypeInfo* GetTypeInfo();
	bool HasMethod(const FString& MethodName);
	bool HasGetter(const FString& PropertyName);
	bool HasSetter(const FString& PropertyName);

	static asIScriptFunction* GetPreviousBind();

private:
	static FAngelscriptBinds ValueClass(const ANSICHAR* Name, FBindFlags Flags, int32 Size);


	explicit FAngelscriptBinds(const ANSICHAR* Name, int32 Flags, int32 Size);
	explicit FAngelscriptBinds(const ANSICHAR* Name);

	FString ClassName;
	asITypeInfo* ScriptType = nullptr;

	void BindBehaviour(asEBehaviours Beh, const ANSICHAR* Signature, asSFuncPtr Ptr);
	void BindExternBehaviour(asEBehaviours Beh, const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData = nullptr);
	void BindStaticBehaviour(asEBehaviours Beh, const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData = nullptr);
	void BindMethod(const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData = nullptr);
	int BindExternMethod(const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData = nullptr);
	void BindProperty(const ANSICHAR* Signature, size_t Offset);

	static void OnBind(int FunctionId, void* UserData);
	static int PreviouslyBoundFunction;

	friend struct FAngelscriptManager;
	static void CallBinds();
};

// Re-enable any warnings we disabled
#ifdef _MSC_VER
#pragma warning(pop)
#endif
