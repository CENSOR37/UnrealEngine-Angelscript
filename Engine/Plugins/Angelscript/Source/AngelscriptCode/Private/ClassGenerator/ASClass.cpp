#include "ClassGenerator/ASClass.h"

#include "AngelscriptManager.h"

#include "UObject/Package.h"
#include "UObject/ScriptMacros.h"
#include "UObject/UObjectThreadContext.h"

#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"

#include "StartAngelscriptHeaders.h"
#include "as_config.h"
#include "as_scriptengine.h"
#include "as_scriptobject.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

#ifdef _MSC_VER
#pragma warning(disable : 4191)
#endif

#if !WITH_ANGELSCRIPT_HAZE
#define AS_ENSURE ensureMsgf
#else
#define AS_ENSURE devEnsure
#endif

int32 AngelScriptOptimizeEditorCDOConstruction = 0;
static FAutoConsoleVariableRef CVarAngelScriptOptimizeEditorCDOConstruction(TEXT("as.OptimizeEditorCDOConstruction"), AngelScriptOptimizeEditorCDOConstruction, TEXT("0 - Always run AngelScript constructors. 1 - Skip running certain AngelScript constructors when in the editor to speed up editor loading."), ECVF_ReadOnly);

UObject* UASClass::OverrideConstructingObject = nullptr;

UASClass::UASClass(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FORCEINLINE void CheckGameThreadExecution(UASFunction* Function)
{
#if !UE_BUILD_TEST && !UE_BUILD_SHIPPING
	// During initial compile we are allowed to do gamethread stuff in other threads
	if (!FAngelscriptManager::bIsInitialCompileFinished)
		return;

#if WITH_EDITOR
	auto* ConstructingObject = UASClass::GetConstructingASObject();
	if (!IsInGameThread() || ConstructingObject != nullptr)
#else
	if (!IsInGameThread())
#endif
	{
		AS_ENSURE(false,
			TEXT("BlueprintEvent/BlueprintOverride %s is being called from a `default` statement or a different thread.\n")
			TEXT("This is not allowed unless declared as thread safe. (default statements can run in the async loading thread)"),
			*Function->GetPathName());
	}
#endif
}

FORCEINLINE static asCScriptFunction* ResolveScriptVirtual(UASFunction* Function, UObject* Object)
{
	asCScriptFunction* VirtualScriptFunction = (asCScriptFunction*)Function->ScriptFunction;
	if (VirtualScriptFunction->funcType != asFUNC_VIRTUAL)
		return VirtualScriptFunction;

	asCObjectType* ObjectType = (asCObjectType*)Object->GetClass()->ScriptTypePtr;
	check(ObjectType != nullptr);
	check(VirtualScriptFunction->vfTableIdx >= 0);
	check(VirtualScriptFunction->vfTableIdx < (int)ObjectType->virtualFunctionTable.GetLength());

	return ObjectType->virtualFunctionTable[VirtualScriptFunction->vfTableIdx];
}

template<bool TThreadSafe>
static FORCEINLINE_DEBUGGABLE void AngelscriptCall(UASFunction* ASFunction, UObject* Object, FFrame& Stack, RESULT_DECL)
{
	AS_LLM_SCOPE

#if AS_CAN_HOTRELOAD
	if (ASFunction->ScriptFunction == nullptr)
		return;
#endif

	if (!TThreadSafe)
		CheckGameThreadExecution(ASFunction);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(ASFunction, Object);
	auto* JitFunction = RealFunction->jitFunction;
	if (JitFunction != nullptr && !TThreadSafe)
	{
		UObject* NewWorldContext = nullptr;
		FScriptExecution Execution(FAngelscriptManager::GameThreadTLD, RealFunction);

		uint8* ArgStack = (uint8*)FMemory_Alloca(ASFunction->ArgStackSize);

		int32 ArgumentCount = ASFunction->Arguments.Num();
		asDWORD* VMArgs = (asDWORD*)FMemory_Alloca(8 * ArgumentCount + 16);
		asDWORD* VMArgStart = VMArgs;

		if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
		{
			NewWorldContext = Object;
			*(void**)VMArgs = Object;
			VMArgs += 2;
		}

		if (ASFunction->ReturnArgument.SizeOfVMValue == -2)
		{
			check(RealFunction->DoesReturnOnStack());
			*(void**)VMArgs = RESULT_PARAM;
			VMArgs += 2;
		}
		else if (ASFunction->ReturnArgument.SizeOfVMValue == 0)
		{
			check(RealFunction->DoesReturnOnStack());

			// The BP VM already initialized the return value, so we need to destruct it,
			// because it will be re-initialized by the AS VM
			ASFunction->ReturnArgument.Type.DestructValue(RESULT_PARAM);

			*(void**)VMArgs = RESULT_PARAM;
			VMArgs += 2;
		}

		for (int32 i = 0; i < ArgumentCount; ++i)
		{
			auto& Arg = ASFunction->Arguments[i];
			switch (Arg.SizeOfVMValue)
			{
				case -3:
				{
					void* Ptr = nullptr;
					Stack.StepCompiledIn<FProperty>(&Ptr);

					NewWorldContext = (UObject*)Ptr;
					*(void**)VMArgs = Ptr;
					VMArgs += 2;

					AS_ENSURE(NewWorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
				}
				break;
				case -1:
				{
					void* Ptr = nullptr;
					Stack.StepCompiledIn<FProperty>(&Ptr);

					*(void**)VMArgs = Ptr;
					VMArgs += 2;
				}
				break;
				case -2:
				{
					void* StackPtr = ArgStack + Arg.StackOffset;

					uint8& RefValue = Stack.StepCompiledInRef<FProperty, uint8>(StackPtr);

					*(void**)VMArgs = &RefValue;
					VMArgs += 2;
				}
				break;
				case 0:
				{
					void* StackPtr = ArgStack + Arg.StackOffset;
					Arg.Type.ConstructValue(StackPtr);

					uint8& RefValue = Stack.StepCompiledInRef<FProperty, uint8>(StackPtr);
					*(void**)VMArgs = &RefValue;
					VMArgs += 2;
				}
				break;
				case 1:
				{
					asDWORD Value = 0;
					Stack.StepCompiledIn<FProperty>(&Value);

					*(asDWORD*)VMArgs = Value;
					VMArgs += 1;
				}
				break;
				case 2:
				{
					asQWORD Value = 0;
					Stack.StepCompiledIn<FProperty>(&Value);

					*(asQWORD*)VMArgs = Value;
					VMArgs += 2;
				}
				break;
				default:
					UE_ASSUME(false);
				break;
			}

		}

		if (ASFunction->bIsWorldContextGenerated)
		{
			P_GET_OBJECT(UObject, ArgWorldContext);
			NewWorldContext = ArgWorldContext;

			AS_ENSURE(NewWorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
		}

		P_FINISH;

		asQWORD OutValue = 0;
		FAngelscriptGameThreadScopeWorldContext WorldContext(NewWorldContext);
		(JitFunction)(Execution, VMArgStart, &OutValue);

		switch (ASFunction->ReturnArgument.SizeOfVMValue)
		{
		case -3:
		break;
		case -2:
		break;
		case 0:
		break;
		case 1:
			*(asBYTE*)RESULT_PARAM = (asBYTE)(asDWORD&)OutValue;
		break;
		case 2:
			*(asWORD*)RESULT_PARAM = (asWORD)(asDWORD&)OutValue;
		break;
		case 4:
			*(asDWORD*)RESULT_PARAM = (asDWORD&)OutValue;
		break;
		case 8:
			*(asQWORD*)RESULT_PARAM = OutValue;
		break;
		default:
			UE_ASSUME(false);
		break;
		}

		for (int32 i = 0, Num = ASFunction->DestroyArguments.Num(); i < Num; ++i)
		{
			auto& Arg = ASFunction->DestroyArguments[i];
			Arg.Type.DestructValue(ArgStack + Arg.StackOffset);
		}
	}
	else
	{
		uint8* ArgStack = (uint8*)FMemory_Alloca(ASFunction->ArgStackSize);

		FAngelscriptPooledContextBase Context;
		Context->Prepare(RealFunction);

		const bool bInGameThread = !TThreadSafe || IsInGameThread();
		bool bChangedWorldContext = false;
		UObject* PrevWorldContext = nullptr;

		for (int32 i = 0, Num = ASFunction->Arguments.Num(); i < Num; ++i)
		{
			auto& Arg = ASFunction->Arguments[i];

			FAngelscriptType::FArgData Data;
			Data.StackPtr = ArgStack + Arg.StackOffset;

			Arg.Type.SetArgument(i, Context, Stack, Data);
		}

		if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
		{
			if (bInGameThread)
			{
				PrevWorldContext = (UObject*)FAngelscriptManager::CurrentWorldContext;
				FAngelscriptManager::AssignWorldContext(Object);
				bChangedWorldContext = true;
			}
			Context->SetObject(Object);
		}
		else if (ASFunction->bIsWorldContextGenerated)
		{
			check(ASFunction->WorldContextIndex == ASFunction->Arguments.Num());

			P_GET_OBJECT(UObject, WorldContext);

			if (bInGameThread)
			{
				PrevWorldContext = (UObject*)FAngelscriptManager::CurrentWorldContext;
				FAngelscriptManager::AssignWorldContext(WorldContext);
				bChangedWorldContext = true;

				AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
			}
		}
		else if (ASFunction->WorldContextIndex >= 0)
		{
			UObject* WorldContext = *(UObject**)Context->GetAddressOfArg(ASFunction->WorldContextIndex);

			if (bInGameThread)
			{
				PrevWorldContext = (UObject*)FAngelscriptManager::CurrentWorldContext;
				FAngelscriptManager::AssignWorldContext(WorldContext);
				bChangedWorldContext = true;

				AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
			}
		}
		else
		{
			// All static functions need a world context pin right now
			check(false);
		}

		P_FINISH;

		Context->Execute();

		if (ASFunction->ReturnArgument.Property != nullptr)
		{
			ASFunction->ReturnArgument.Type.GetReturnValue(Context, RESULT_PARAM);
		}

		for (int32 i = 0, Num = ASFunction->DestroyArguments.Num(); i < Num; ++i)
		{
			auto& Arg = ASFunction->DestroyArguments[i];
			Arg.Type.DestructValue(ArgStack + Arg.StackOffset);
		}

		if (!TThreadSafe || bChangedWorldContext)
			FAngelscriptManager::AssignWorldContext(PrevWorldContext);
	}
}

template<bool TThreadSafe>
static FORCEINLINE_DEBUGGABLE void AngelscriptCallDirect(UASFunction* ASFunction, UObject* Object, void* Parms)
{
	AS_LLM_SCOPE

#if AS_CAN_HOTRELOAD
	if (ASFunction->ScriptFunction == nullptr)
		return;
#endif

	if (!TThreadSafe)
		CheckGameThreadExecution(ASFunction);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(ASFunction, Object);
	auto* JitFunction = RealFunction->jitFunction_ParmsEntry;
	if (JitFunction != nullptr && !TThreadSafe)
	{
		UObject* NewWorldContext = nullptr;
		if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
		{
			NewWorldContext = Object;
		}
		else
		{
			check(ASFunction->WorldContextIndex >= 0);
			NewWorldContext = *(UObject**)((SIZE_T)Parms + ASFunction->WorldContextOffsetInParms);
		}

		FAngelscriptGameThreadScopeWorldContext WorldContext(NewWorldContext);
		FScriptExecution Execution(FAngelscriptManager::GameThreadTLD, RealFunction);

		(JitFunction)(Execution, Object, Parms);
		return;
	}

	FAngelscriptPooledContextBase Context;
	Context->Prepare(RealFunction);

	const bool bInGameThread = !TThreadSafe || IsInGameThread();
	bool bChangedWorldContext = false;
	UObject* PrevWorldContext = nullptr;

	for(int32 i = 0, Num = ASFunction->Arguments.Num(); i < Num; ++i)
	{
		auto& Arg = ASFunction->Arguments[i];
		void* ValuePtr = (void*)((SIZE_T)Parms + Arg.PosInParmStruct);

		switch (Arg.SizeOfParmValue)
		{
		case 0:
			// Special case for references to values in the parameter struct
			Context->SetArgAddress(i, ValuePtr);
		break;
		case 1:
			Context->SetArgByte(i, *(asBYTE*)ValuePtr);
		break;
		case 2:
			Context->SetArgWord(i, *(asWORD*)ValuePtr);
		break;
		case 4:
			Context->SetArgDWord(i, *(asDWORD*)ValuePtr);
		break;
		case 8:
			Context->SetArgQWord(i, *(asQWORD*)ValuePtr);
		break;
		default:
			UE_ASSUME(false);
		break;
		}
	}

	if (!ASFunction->HasAnyFunctionFlags(FUNC_Static))
	{
		if (bInGameThread)
		{
			PrevWorldContext = (UObject*)FAngelscriptManager::CurrentWorldContext;
			FAngelscriptManager::AssignWorldContext(Object);
			bChangedWorldContext = true;
		}
		Context->SetObject(Object);
	}
	else if(ASFunction->bIsWorldContextGenerated)
	{
		UObject* WorldContext = *(UObject**)((SIZE_T)Parms + ASFunction->WorldContextOffsetInParms);
		check(ASFunction->WorldContextIndex == ASFunction->Arguments.Num());

		if (bInGameThread)
		{
			PrevWorldContext = (UObject*)FAngelscriptManager::CurrentWorldContext;
			FAngelscriptManager::AssignWorldContext(WorldContext);
			bChangedWorldContext = true;

			AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
		}
	}
	else if (ASFunction->WorldContextIndex >= 0)
	{
		UObject* WorldContext = *(UObject**)Context->GetAddressOfArg(ASFunction->WorldContextIndex);

		if (bInGameThread)
		{
			PrevWorldContext = (UObject*)FAngelscriptManager::CurrentWorldContext;
			FAngelscriptManager::AssignWorldContext(WorldContext);
			bChangedWorldContext = true;

			AS_ENSURE(WorldContext != nullptr, TEXT("Null WorldContext passed into static function call '%s'"), *ASFunction->GetName());
		}
	}
	else
	{
		// All static functions need a world context pin right now
		check(false);
	}

	Context->Execute();

	if (ASFunction->ReturnArgument.Property != nullptr)
	{
		void* RetPtr = (void*)((SIZE_T)Parms + ASFunction->ReturnArgument.PosInParmStruct);
		switch (ASFunction->ReturnArgument.SizeOfParmValue)
		{
		case -1:
			// Special case for object pointers, these are returned in a different register
			*(void**)RetPtr = Context->GetReturnObject();
		break;
		case 0:
		{
			// Special case for value types, we need to actually copy these back into the parm struct
			void* RetValue = Context->GetReturnAddress();

			// We may not have a return address, if the angelscript function threw an
			// exception for example.
			if (RetValue != nullptr)
			{
				if (ASFunction->ReturnArgument.Type.NeedCopy())
					ASFunction->ReturnArgument.Type.CopyValue(RetValue, RetPtr);
				else
					FMemory::Memcpy(RetPtr, RetValue, ASFunction->ReturnArgument.Type.GetValueSize());
			}
		}
		break;
		case 1:
			*(uint8*)RetPtr = Context->GetReturnByte();
		break;
		case 2:
			*(uint16*)RetPtr = Context->GetReturnWord();
		break;
		case 4:
			*(uint32*)RetPtr = Context->GetReturnDWord();
		break;
		case 8:
			*(uint64*)RetPtr = Context->GetReturnQWord();
		break;
		default:
			UE_ASSUME(false);
		break;
		}
	}

	if (!TThreadSafe || bChangedWorldContext)
	{
		FAngelscriptManager::AssignWorldContext(PrevWorldContext);
	}
}

FORCEINLINE void MakeRawJITCall_NoParam(UObject* Object, asIScriptFunction* InFunction)
{
	AS_LLM_SCOPE

	auto* ScriptFunction = (asCScriptFunction*)(InFunction);
	auto* JitFunction = ScriptFunction->jitFunction_Raw;

	check(FAngelscriptManager::GameThreadTLD == asCThreadManager::GetLocalData());

	FAngelscriptGameThreadScopeWorldContext WorldContext(Object);
	FScriptExecution Execution(FAngelscriptManager::GameThreadTLD, ScriptFunction);

	using TFuncPtr = bool(*)(FScriptExecution&, void*);
	((TFuncPtr)(JitFunction))(
		Execution, Object
	);
}

template<typename TArgument>
FORCEINLINE void MakeRawJITCall_Arg(UObject* Object, asIScriptFunction* InFunction, TArgument ArgValue)
{
	AS_LLM_SCOPE

	auto* ScriptFunction = (asCScriptFunction*)(InFunction);
	auto* JitFunction = ScriptFunction->jitFunction_Raw;

	check(FAngelscriptManager::GameThreadTLD == asCThreadManager::GetLocalData());

	FAngelscriptGameThreadScopeWorldContext WorldContext(Object);
	FScriptExecution Execution(FAngelscriptManager::GameThreadTLD, ScriptFunction);

	using TFuncPtr = bool(*)(FScriptExecution&, void*, TArgument Arg);
	((TFuncPtr)(JitFunction))(
		Execution, Object, ArgValue
	);
}

template<typename TReturnValue>
FORCEINLINE TReturnValue MakeRawJITCall_ReturnValue(UObject* Object, asIScriptFunction* InFunction)
{
	AS_LLM_SCOPE

	auto* ScriptFunction = (asCScriptFunction*)(InFunction);
	auto* JitFunction = ScriptFunction->jitFunction_Raw;

	check(FAngelscriptManager::GameThreadTLD == asCThreadManager::GetLocalData());

	FAngelscriptGameThreadScopeWorldContext WorldContext(Object);
	FScriptExecution Execution(FAngelscriptManager::GameThreadTLD, ScriptFunction);

	TReturnValue ReturnValue{};
	using TFuncPtr = bool(*)(FScriptExecution&, void*, void*);
	((TFuncPtr)(JitFunction))(
		Execution, &ReturnValue, Object
	);

	return ReturnValue;
}

template<typename TArgument, typename TReturnValue>
FORCEINLINE TReturnValue MakeRawJITCall_Arg_ReturnValue(UObject* Object, asIScriptFunction* InFunction, TArgument ArgValue)
{
	AS_LLM_SCOPE

	auto* ScriptFunction = (asCScriptFunction*)(InFunction);
	auto* JitFunction = ScriptFunction->jitFunction_Raw;

	check(FAngelscriptManager::GameThreadTLD == asCThreadManager::GetLocalData());

	FAngelscriptGameThreadScopeWorldContext WorldContext(Object);
	FScriptExecution Execution(FAngelscriptManager::GameThreadTLD, ScriptFunction);

	TReturnValue ReturnValue{};
	using TFuncPtr = bool(*)(FScriptExecution&, void*, void*, TArgument Arg);
	((TFuncPtr)(JitFunction))(
		Execution, &ReturnValue, Object, ArgValue
	);
	
	return ReturnValue;
}

void UASFunction::FinalizeArguments()
{
	ArgStackSize = 0;
	for (int32 i = 0, Num = Arguments.Num(); i < Num; ++i)
	{
		auto& Arg = Arguments[i];

		int32 ArgSize = Arg.Type.GetValueSize();
		int32 ArgAlign = Arg.Type.GetValueAlignment();

		int32 AlignOffset = (Align(ArgStackSize, ArgAlign) - ArgStackSize);
		ArgStackSize += AlignOffset;

		Arg.StackOffset = ArgStackSize;
		Arg.PosInParmStruct = Arg.Property->GetOffset_ForUFunction();

		if (Arg.Type.bIsReference)
		{
			Arg.SizeOfParmValue = 0;
			if (Arg.Type.IsObjectPointer())
				Arg.SizeOfVMValue = -2;
			else
				Arg.SizeOfVMValue = Arg.Type.NeedConstruct() ? 0 : -2;
		}
		else if (Arg.Type.IsObjectPointer())
		{
			Arg.SizeOfParmValue = 8;
			Arg.SizeOfVMValue = -1;

			if (WorldContextIndex == i)
				Arg.SizeOfVMValue = -3;
		}
		else
		{
			check(Arg.Type.IsPrimitive());

			Arg.SizeOfParmValue = Arg.Type.GetValueSize();

			if (Arg.Type.GetValueSize() > 4)
				Arg.SizeOfVMValue = 2;
			else
				Arg.SizeOfVMValue = 1;
		}

		if (Arg.Type.CanDestruct() && Arg.Type.NeedDestruct())
		{
			check(Arg.SizeOfVMValue == 0);
			DestroyArguments.Add(Arg);
		}

		ArgStackSize += ArgSize;
	}

	if (ReturnArgument.Property != nullptr)
	{
		ReturnArgument.PosInParmStruct = ReturnArgument.Property->GetOffset_ForUFunction();

		if (ReturnArgument.Type.bIsReference)
		{
			ReturnArgument.SizeOfParmValue = 0;
			ReturnArgument.SizeOfVMValue = 8;
		}
		else if (ReturnArgument.Type.IsObjectPointer())
		{
			ReturnArgument.SizeOfParmValue = -1;
			ReturnArgument.SizeOfVMValue = 8;
		}
		else if (ReturnArgument.Type.IsPrimitive())
		{
			ReturnArgument.SizeOfParmValue = ReturnArgument.Type.GetValueSize();
			ReturnArgument.SizeOfVMValue = ReturnArgument.Type.GetValueSize();
		}
		else
		{
			ReturnArgument.SizeOfParmValue = 0;
			ReturnArgument.SizeOfVMValue = ReturnArgument.Type.NeedDestruct() ? 0 : -2;
		}
	}
	else
	{
		ReturnArgument.SizeOfVMValue = -3;
	}
}

void UASClass::GetLifetimeScriptReplicationList(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	for (TFieldIterator<FProperty> It(this, EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		FProperty * Prop = *It;
		if (Prop != NULL && Prop->GetPropertyFlags() & CPF_Net)
		{
			OutLifetimeProps.AddUnique(FLifetimeProperty(Prop->RepIndex, Prop->GetBlueprintReplicationCondition()));
		}
	}

	UASClass* SuperScriptClass = Cast<UASClass>(GetSuperStruct());
	if (SuperScriptClass != NULL)
	{
		SuperScriptClass->GetLifetimeScriptReplicationList(OutLifetimeProps);
	}
}

UClass* UASClass::GetMostUpToDateClass()
{
	if (NewerVersion == nullptr)
		return this;
	else
		return NewerVersion;
}

UASClass* UASClass::GetFirstASClass(UClass* Class)
{
	UClass* Parent = Class;
	while (Parent != nullptr)
	{
		if (Cast<UASClass>(Parent) != nullptr)
			return (UASClass*)Parent;
		Parent = Parent->GetSuperClass();
	}
	return nullptr;
}

UASClass* UASClass::GetFirstASClass(UObject* Object)
{
	UClass* Parent = Object->GetClass();
	while (Parent != nullptr)
	{
		if (Cast<UASClass>(Parent) != nullptr)
			return (UASClass*)Parent;
		Parent = Parent->GetSuperClass();
	}
	return nullptr;
}

void UASClass::RuntimeDestroyObject(UObject* Object)
{
#if WITH_AS_DEBUGVALUES
	if (Object->Debug != nullptr)
		DebugValues.Free(Object->Debug);
#endif

	if (ScriptTypePtr == nullptr)
		return;
#if WITH_EDITOR
	if (Object->HasAnyFlags(RF_CreateNoDefaults))
		return;
#endif // WITH_EDITOR

	auto* ScriptObject = (asCScriptObject*)(Object);
	ScriptObject->CallDestructor((asCObjectType*)ScriptTypePtr);
}

bool UASClass::IsFunctionImplementedInScript(FName InFunctionName) const
{
	UFunction* Function = FindFunctionByName(InFunctionName);
	return Function && Function->GetOuterUClass() && Function->GetOuterUClass()->bIsScriptClass;
}

static TArray<FObjectInitializer> CurrentObjectInitializers;

UObject* UASClass::GetConstructingASObject()
{
	if (UASClass::OverrideConstructingObject != nullptr)
		return UASClass::OverrideConstructingObject;

	FUObjectThreadContext& ThreadContext = FUObjectThreadContext::Get();
	auto* Initializer = ThreadContext.TopInitializer();
	if (Initializer == nullptr)
		return nullptr;
	UObject* Object = Initializer->GetObj();
	if (Object == nullptr)
		return nullptr;
	if (Object->GetClass()->ScriptTypePtr == nullptr)
		return nullptr;
	return Object;
}

static thread_local UObject* GASDefaultConstructorOuter = nullptr;
UASClass::FScopeSetDefaultConstructorOuter::FScopeSetDefaultConstructorOuter(UObject* NewOuter)
{
	PrevOuter = GASDefaultConstructorOuter;
	GASDefaultConstructorOuter = NewOuter;
}

UASClass::FScopeSetDefaultConstructorOuter::~FScopeSetDefaultConstructorOuter()
{
	GASDefaultConstructorOuter = PrevOuter;
}

UObject* UASClass::GetDefaultConstructorOuter()
{
	return GASDefaultConstructorOuter != nullptr ? GASDefaultConstructorOuter : GetTransientPackage();
}

void* UASClass::AllocScriptObject(class asITypeInfo* ScriptType, size_t Size)
{
	if (ScriptType->GetFlags() & asOBJ_VALUE)
	{
		void* Mem = FMemory::Malloc(Size, ScriptType->alignment);
		FMemory::Memzero(Mem, Size);
		return Mem;
	}

	UASClass* Class = (UASClass*)ScriptType->GetUserData();
	/*
	
		This code comes from StaticConstructObject_Internal.

		In order to split it into an allocate and a native construct part
		it has been copied and split into AllocScriptObject and FinishConstructObject.

	*/

	auto* InClass = Class;
	auto* InOuter = GetDefaultConstructorOuter();
	auto InName = NAME_None;
	auto InFlags = RF_SkipRuntimeConstruct;
	auto InternalSetFlags = EInternalObjectFlags::None;
	UObject* InTemplate = nullptr;
	bool bCopyTransientsFromClassDefaults = false;
	FObjectInstancingGraph* InInstanceGraph = nullptr;
	bool bAssumeTemplateIsArchetype = false;

	UObject* Result = NULL;

	if (InOuter == GetTransientPackage())
		InFlags |= RF_Transient;

	// Subobjects are always created in the constructor, no need to re-create them unless their archetype != CDO or they're blueprint generated.
	// If the existing subobject is to be re-used it can't have BeginDestroy called on it so we need to pass this information to StaticAllocateObject.	
	const bool bIsNativeClass = InClass->HasAnyClassFlags(CLASS_Native | CLASS_Intrinsic);
	const bool bIsNativeFromCDO = bIsNativeClass &&
		(
			!InTemplate || 
			(InName != NAME_None && (bAssumeTemplateIsArchetype || InTemplate == UObject::GetArchetypeFromRequiredInfo(InClass, InOuter, InName, InFlags)))
		);
	const bool bCanRecycleSubObjects = false; // No recycling, we won't know we've done it in FinishConstructObject
	bool bRecycledSubobject = false;	
	Result = StaticAllocateObject(InClass, InOuter, InName, InFlags, InternalSetFlags, bCanRecycleSubObjects, &bRecycledSubobject);
	check(Result != NULL);

	// We delay destroying the initializer until we know our constructor has been called,
	// since it's script calling the constructor instead of our ClassConstructor static function.
	FObjectInitializer& Initializer = CurrentObjectInitializers.Emplace_GetRef(
		Result, nullptr, false, true, nullptr
	);

	(*Class->ClassConstructor)( Initializer );

	return Result;
}

static FORCEINLINE_DEBUGGABLE void ExecuteDefaultsFunctions(UObject* Object, UASClass* Class)
{
	UASClass* DefaultsClass = Class;
	UASClass* ParentDefaults = Cast<UASClass>(Class->GetSuperClass());

	if (ParentDefaults == nullptr)
	{
		if (Class->DefaultsFunction != nullptr)
		{
			FAngelscriptContext Context(Object);
			Context->Prepare(Class->DefaultsFunction);
			Context->SetObject(Object);
			Context->Execute();
		}
	}
	else
	{
		TArray<asIScriptFunction*, TFixedAllocator<32>> DefaultsFunctions;
		while (DefaultsClass != nullptr)
		{
			if (DefaultsClass->DefaultsFunction != nullptr)
				DefaultsFunctions.Add(DefaultsClass->DefaultsFunction);
			DefaultsClass = Cast<UASClass>(DefaultsClass->GetSuperClass());
		}

		for (int32 i = DefaultsFunctions.Num() - 1; i >= 0; --i)
		{
			FAngelscriptContext Context(Object);
			Context->Prepare(DefaultsFunctions[i]);
			Context->SetObject(Object);
			Context->Execute();
		}
	}
}

static FORCEINLINE_DEBUGGABLE void ExecuteConstructFunction(UObject* Object, UASClass* Class)
{
	if (Class->ConstructFunction != nullptr)
	{
		FAngelscriptContext Context(Object);
		Context->Prepare(Class->ConstructFunction);
		Context->SetObject(Object);
		Context->Execute();
	}
}

void UASClass::FinishConstructObject(class asIScriptObject* ScriptObject, class asITypeInfo* ScriptType)
{
	UObject* Object = FAngelscriptManager::AngelscriptToUObject(ScriptObject);

	if (Object->HasAnyFlags(RF_SkipRuntimeConstruct))
	{
		UASClass* TopClass = UASClass::GetFirstASClass(Object);

#if AS_CAN_HOTRELOAD
		bool bIsInTree = false;
		UASClass* CheckClass = TopClass;
		while (CheckClass != nullptr)
		{
			if (CheckClass->ScriptTypePtr == ScriptType)
			{
				bIsInTree = true;
				break;
			}
			CheckClass = Cast<UASClass>(CheckClass->GetSuperClass());
		}

		if (!bIsInTree)
		{
			Object->ClearFlags(RF_SkipRuntimeConstruct);
			CurrentObjectInitializers.RemoveAt(CurrentObjectInitializers.Num() - 1, 1, false);
			return;
		}
#endif

		if (TopClass->ScriptTypePtr == ScriptType)
		{
			CurrentObjectInitializers.RemoveAt(CurrentObjectInitializers.Num() - 1, 1, false);

			// Run the defaults function now that we've finished constructing the childmost script class
			if (!Object->HasAnyFlags(RF_CreateNoDefaults))
				ExecuteDefaultsFunctions(Object, TopClass);
		}
	}
}

void UASClass::EnsureObjectFullyConstructed(UObject* Object)
{
#if WITH_EDITOR
	if (!Object->HasAnyFlags(RF_CreateNoDefaults))
		return;

	if (auto* SuperClass = Object->GetClass()->GetSuperClass())
		UASClass::EnsureObjectFullyConstructed(SuperClass->GetDefaultObject());

	if (auto* ScriptClass = Cast<UASClass>(Object->GetClass()))
	{
		// Make sure all the default subobjects we create in script are also initialized
		TArray<UObject*> AllSubObjects;
		GetObjectsWithOuter(Object, AllSubObjects);

		for (UObject* SubObject : AllSubObjects)
			UASClass::EnsureObjectFullyConstructed(SubObject);

		// Fully initialize this object
		TGuardValue<UObject*> ScopedConstructingObject(UASClass::OverrideConstructingObject, Object);

		ExecuteConstructFunction(Object, ScriptClass);
		ExecuteDefaultsFunctions(Object, ScriptClass);
	}
	else
		ensure(false);

	Object->ClearFlags(RF_CreateNoDefaults);
#endif
}

static FName META_NAME_SkipConstructorOptimization("SkipConstructorOptimization");

static FORCEINLINE_DEBUGGABLE void DefaultConstructFunction(UObject* Object, UASClass* Class, const FObjectInitializer& Initializer)
{
#if WITH_EDITOR
	if(AngelScriptOptimizeEditorCDOConstruction == 1)
	{
		/* 
			The stuff below is a pretty weird hack for improving editor startup performance.

			Essentially, we're keeping CDOs for script types in an uninitialized state to prevent them
			from loading stuff until we create an instance that actually inherits from them.

			This is not a problem in cooked because CDOs are not allowed to load anything there,
			but in editor we need to load assets as they are used, so this will allow us to avoid
			loading a bunch of assets we won't necessarily need.
		*/

		bool bCreatingCDO = false;

		const bool bForceInit = Object->GetClass()->HasMetaData(META_NAME_SkipConstructorOptimization);
		const bool bRequiresInit = bForceInit || (Object->GetClass()->HasAnyClassFlags(CLASS_Config) && !Object->IsA<AActor>() && !Object->IsA<UActorComponent>());

		const bool bIsCDO = Object->HasAnyFlags(RF_ClassDefaultObject);
		const bool bIsArchetype = Object->HasAnyFlags(RF_ArchetypeObject);
		const bool bIsASClass = Object->GetClass()->bIsScriptClass;
		if (bIsASClass && bIsCDO)
		{
			// CDOs for script classes
			bCreatingCDO = true;
		}
		else if (bIsASClass && bIsArchetype)
		{
			// Archetypes of components inside CDOs for script actor classes
			UObject* OuterObject = Object->GetOuter();
			if (OuterObject != nullptr && OuterObject->GetClass()->bIsScriptClass && OuterObject->HasAnyFlags(RF_ClassDefaultObject))
				bCreatingCDO = true;
		}

		if (bCreatingCDO && !bRequiresInit && !FAngelscriptManager::Get().bIsInitialCompileFinished && Class->bAllowIncompleteInstances)
		{
			// Don't execute the defaults function of CDOs or archetypes inside
			// script objects, we don't want to load the assets until we need them.
			Object->SetFlags(RF_CreateNoDefaults);
			return;
		}
		else
		{
			// We're creating something that may be using CDOs or archetypes
			// that do not have any defaults created, so make sure we initialize
			// their defaults right now before we apply our own.
			UASClass::EnsureObjectFullyConstructed(Class->GetDefaultObject());
			if(auto* Archetype = Initializer.GetArchetype())
				UASClass::EnsureObjectFullyConstructed(Archetype);
		}
	}
#endif

	if (!Object->HasAnyFlags(RF_SkipRuntimeConstruct))
	{
		ExecuteConstructFunction(Object, Class);

		if (!Object->HasAnyFlags(RF_CreateNoDefaults))
			ExecuteDefaultsFunctions(Object, Class);
	}
}

static FORCEINLINE_DEBUGGABLE void ApplyOverrideComponents(const FObjectInitializer& Initializer, AActor* Actor, UASClass* ScriptClass)
{
	// Parent class should get a chance to override components first
	if (UASClass* ParentClass = Cast<UASClass>(ScriptClass->GetSuperClass()))
	{
		ApplyOverrideComponents(Initializer, Actor, ParentClass);
	}

	for(int32 i = 0, Count = ScriptClass->OverrideComponents.Num(); i < Count; ++i)
	{
		auto& Override = ScriptClass->OverrideComponents[i];
		Initializer.SetDefaultSubobjectClass(Override.OverrideComponentName, Override.ComponentClass);
	}
}

static FORCEINLINE_DEBUGGABLE void CreateDefaultComponents(const FObjectInitializer& Initializer, AActor* Actor, UASClass* ScriptClass)
{
	// Parent class should get a chance to create components first
	if (UASClass* ParentClass = Cast<UASClass>(ScriptClass->GetSuperClass()))
	{
		CreateDefaultComponents(Initializer, Actor, ParentClass);
	}

	TArray<TPair<USceneComponent*, int32>, TInlineAllocator<4>> DelayedComponentAttach;
	for(int32 i = 0, Count = ScriptClass->DefaultComponents.Num(); i < Count; ++i)
	{
		auto& DefaultComponent = ScriptClass->DefaultComponents[i];

		UActorComponent* Component;

		if (WITH_EDITOR && DefaultComponent.bEditorOnly)
		{
			Component = (UActorComponent*)Initializer.CreateEditorOnlyDefaultSubobject(
				Actor,
				DefaultComponent.ComponentName,
				DefaultComponent.ComponentClass,
				false
			);
		}
		else
		{
			Component = (UActorComponent*)Initializer.CreateDefaultSubobject(
				Actor,
				DefaultComponent.ComponentName,
				DefaultComponent.ComponentClass,
				DefaultComponent.ComponentClass,
				true,
				false
			);
		}

		// Set the new component on the variable in the script class
		UActorComponent** VariablePtr = (UActorComponent**)((SIZE_T)Actor + DefaultComponent.VariableOffset);
		*VariablePtr = Component;

		// Handle attachments for scene components
		if (auto* SceneComponent = Cast<USceneComponent>(Component))
		{
			if (DefaultComponent.bIsRoot)
			{
				auto* PreviousRoot = Actor->GetRootComponent();

				// Component should become the root component
				SceneComponent->SetupAttachment(nullptr);
				Actor->SetRootComponent(SceneComponent);

				// Attach previous root component to this component
				if (PreviousRoot != nullptr)
					PreviousRoot->SetupAttachment(SceneComponent);
			}
			else if (DefaultComponent.Attach == NAME_None)
			{
				if (Actor->GetRootComponent() == nullptr)
				{
					// Component should become the root component, since we don't have any
					SceneComponent->SetupAttachment(nullptr);
					Actor->SetRootComponent(SceneComponent);
				}
				else
				{
					// Component should automatically be attached to the existing root component
					SceneComponent->SetupAttachment(Actor->GetRootComponent(), DefaultComponent.AttachSocket);
				}
			}
			else
			{
				// Attach the component later, when all components have been created
				DelayedComponentAttach.Add( TPair<USceneComponent*, int32>{ SceneComponent, i } );
			}
		}
	}

	for (auto& DelayedAttach : DelayedComponentAttach)
	{
		auto& DefaultComponent = ScriptClass->DefaultComponents[DelayedAttach.Value];

		// Find the component to attach to
		USceneComponent* AttachTo = nullptr;
		for (auto* CheckComponent : Actor->GetComponents())
		{
			if (CheckComponent->GetFName() == DefaultComponent.Attach)
			{
				if (auto* CheckSceneComponent = Cast<USceneComponent>(CheckComponent))
				{
					AttachTo = CheckSceneComponent;
					break;
				}
			}
		}

		// If we can't find the thing to attach to, attach to the root instead
		if (AttachTo == nullptr)
		{
			if (Actor->GetRootComponent() != nullptr)
			{
				DelayedAttach.Key->SetupAttachment(Actor->GetRootComponent(), DefaultComponent.AttachSocket);
			}
			else
			{
				DelayedAttach.Key->SetupAttachment(nullptr);
				Actor->SetRootComponent(DelayedAttach.Key);
			}
		}
		else
		{
			DelayedAttach.Key->SetupAttachment(AttachTo, DefaultComponent.AttachSocket);
		}
	}

	// Fill any override component variables with the right components
	for(int32 i = 0, Count = ScriptClass->OverrideComponents.Num(); i < Count; ++i)
	{
		auto& Override = ScriptClass->OverrideComponents[i];
		UActorComponent** VariablePtr = (UActorComponent**)((SIZE_T)Actor + Override.VariableOffset);

		for (auto* CheckComponent : Actor->GetComponents())
		{
			if (CheckComponent->GetFName() == Override.OverrideComponentName)
			{
				*VariablePtr = CheckComponent;
				break;
			}
		}
	}
}

void UASClass::StaticActorConstructor(const FObjectInitializer& Initializer)
{
	UObject* Object = Initializer.GetObj();
	UASClass* Class = GetFirstASClass(Object);
	asCObjectType* ScriptType = (asCObjectType*)Class->ScriptTypePtr;
	AActor* Actor = (AActor*)Object;

	// Apply override components
	ApplyOverrideComponents(Initializer, Actor, Class);

	// We need to run the C++ constructor first so everything is valid
	Class->CodeSuperClass->ClassConstructor(Initializer);
	Actor->PrimaryActorTick.bCanEverTick = Class->bCanEverTick;
	Actor->PrimaryActorTick.bStartWithTickEnabled = Class->bStartWithTickEnabled;

	// Construct the C++ part of the angelscript scriptobject
	if (!Object->HasAnyFlags(RF_SkipRuntimeConstruct) && ScriptType != nullptr)
		new(Object) asCScriptObject(ScriptType);

#if WITH_AS_DEBUGVALUES
	// Init the object's debug value
	Object->Debug = Class->DebugValues.Instantiate(Object);
#endif

	// Construct any default components we have marked in our hierarchy
	CreateDefaultComponents(Initializer, Actor, Class);

	// Call the script constructor function
	DefaultConstructFunction(Object, Class, Initializer);
}

void UASClass::StaticComponentConstructor(const FObjectInitializer& Initializer)
{
	UObject* Object = Initializer.GetObj();
	UASClass* Class = GetFirstASClass(Object);
	asCObjectType* ScriptType = (asCObjectType*)Class->ScriptTypePtr;
	UActorComponent* Component = (UActorComponent*)Object;

	// We need to run the C++ constructor first so everything is valid
	Class->CodeSuperClass->ClassConstructor(Initializer);
	Component->PrimaryComponentTick.bCanEverTick = Class->bCanEverTick;
	Component->PrimaryComponentTick.bStartWithTickEnabled = Class->bStartWithTickEnabled;

	// Construct the C++ part of the angelscript scriptobject
	if (!Object->HasAnyFlags(RF_SkipRuntimeConstruct) && ScriptType != nullptr)
		new(Object) asCScriptObject(ScriptType);

#if WITH_AS_DEBUGVALUES
	// Init the object's debug value
	Object->Debug = Class->DebugValues.Instantiate(Object);
#endif

	// Call the script constructor function
	DefaultConstructFunction(Object, Class, Initializer);
}

void UASClass::StaticObjectConstructor(const FObjectInitializer& Initializer)
{
	UObject* Object = Initializer.GetObj();
	UASClass* Class = GetFirstASClass(Object);
	asCObjectType* ScriptType = (asCObjectType*)Class->ScriptTypePtr;

	// We need to run the C++ constructor first so everything is valid
	Class->CodeSuperClass->ClassConstructor(Initializer);

#if WITH_AS_DEBUGVALUES
	// Init the object's debug value
	Object->Debug = Class->DebugValues.Instantiate(Object);
#endif

	// Construct the C++ part of the angelscript scriptobject
	if (!Object->HasAnyFlags(RF_SkipRuntimeConstruct) && ScriptType != nullptr)
		new(Object) asCScriptObject(ScriptType);

	// Call the script constructor function
	DefaultConstructFunction(Object, Class, Initializer);
}

FString UASClass::GetSourceFilePath() const
{
	if (ScriptTypePtr == nullptr)
		return TEXT("");
	auto& Manager = FAngelscriptManager::Get();
	auto Module = Manager.GetModule(((asITypeInfo*)ScriptTypePtr)->GetModule());
	if (!Module.IsValid())
		return TEXT("");
	if (Module->Code.Num() == 0)
		return TEXT("");
	return Module->Code[0].AbsoluteFilename;
}

bool UASClass::IsDeveloperOnly() const
{
	auto& Manager = FAngelscriptManager::Get();
	auto Module = Manager.GetModule(((asITypeInfo*)ScriptTypePtr)->GetModule());
	if (!Module.IsValid())
		return false;
	return Module->ModuleName.StartsWith(TEXT("Dev."))
		|| Module->ModuleName.StartsWith(TEXT("Editor."));
}

FString UASFunction::GetSourceFilePath() const
{
	if (ScriptFunction == nullptr)
		return TEXT("");
	auto& Manager = FAngelscriptManager::Get();
	auto Module = Manager.GetModule(ScriptFunction->GetModule());
	if (!Module.IsValid())
		return TEXT("");
	if (Module->Code.Num() == 0)
		return TEXT("");
	return Module->Code[0].AbsoluteFilename;
}

int UASFunction::GetSourceLineNumber() const
{
	if (ScriptFunction == nullptr)
		return -1;

	auto* RealFunc = ((asCScriptFunction*)ScriptFunction);
	if (RealFunc->funcType == asFUNC_VIRTUAL)
	{
		auto* FuncClass = (asCObjectType*)RealFunc->GetObjectType();
		if (FuncClass != nullptr)
		{
			RealFunc = FuncClass->virtualFunctionTable[RealFunc->vfTableIdx];
		}
	}


	auto* scriptData = RealFunc->scriptData;
	if (scriptData == nullptr)
		return -1;

	return scriptData->declaredAt & 0xFFFFF;
}

uint8 UASFunction::OptimizedCall_ByteReturn(UObject* Object)
{
	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 1);

		return MakeRawJITCall_ReturnValue<asBYTE>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();

		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 1);

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			return 0;

		return Context->GetReturnByte();
	}
}

void UASFunction::OptimizedCall_FloatArg(UObject* Object, float Argument)
{
	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		MakeRawJITCall_Arg<float>(Object, RealFunction, Argument);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);
		check(Arguments[0].PosInParmStruct == 0);
		check(Arguments[0].SizeOfParmValue == 4);

		Context->m_regs.stackFramePointer[AS_PTR_SIZE] = (asDWORD&)Argument;

		Context->Execute();
	}
}

void UASFunction::OptimizedCall(UObject* Object)
{
	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		MakeRawJITCall_NoParam(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();
	}
}

uint8 UASFunction::OptimizedCall_RefArg_ByteReturn(UObject* Object, void* Argument)
{
	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		return MakeRawJITCall_Arg_ReturnValue<void*,uint8>(Object, RealFunction, Argument);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->SetArgAddress(0, Argument);

		Context->Execute();
		
		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			return 0;

		return Context->GetReturnByte();
	}
}

void UASFunction::OptimizedCall_RefArg(UObject* Object, void* Argument)
{
	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		MakeRawJITCall_Arg<void*>(Object, RealFunction, Argument);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->SetArgAddress(0, Argument);

		Context->Execute();
	}
}


UASFunction* UASFunction::AllocateFunctionFor(UClass* InClass, FName ObjectName, TSharedPtr<FAngelscriptFunctionDesc> FunctionDesc)
{
	asCScriptFunction* ScriptFunction = (asCScriptFunction*)FunctionDesc->ScriptFunction;
	const bool bHasRawJitFunction = ScriptFunction != nullptr && ScriptFunction->jitFunction_Raw != nullptr;

	// Thread safe functions must go through the most generic path for calls
	if (FunctionDesc->bThreadSafe)
		return NewObject<UASFunction>(InClass, ObjectName, RF_Public);

	if (!FunctionDesc->bIsStatic)
	{
		// void ScriptFunction();
		if (!FunctionDesc->ReturnType.IsValid()
			&& FunctionDesc->Arguments.Num() == 0)
		{
			return NewObject<UASFunction_NoParams>(InClass, ObjectName, RF_Public);
		}

		// void ScriptFunction({PRIMITIVE} Value);
		if (!FunctionDesc->ReturnType.IsValid()
			&& FunctionDesc->Arguments.Num() == 1
			&& !FunctionDesc->Arguments[0].Type.bIsReference
			&& FunctionDesc->Arguments[0].Type.IsPrimitive())
		{
			int32 ArgSize = FunctionDesc->Arguments[0].Type.GetValueSize();
			if (ArgSize == 1)
			{
				return NewObject<UASFunction_ByteArg>(InClass, ObjectName, RF_Public);
			}
			else if (ArgSize == 4)
			{
				if (FunctionDesc->Arguments[0].Type.Type == FAngelscriptType::ScriptFloatType())
					return NewObject<UASFunction_FloatArg>(InClass, ObjectName, RF_Public);
				else
					return NewObject<UASFunction_DWordArg>(InClass, ObjectName, RF_Public);
			}
		}

		// void ScriptFunction({TYPE}& Value);
		if (!FunctionDesc->ReturnType.IsValid()
			&& FunctionDesc->Arguments.Num() == 1
			&& FunctionDesc->Arguments[0].Type.bIsReference)
		{
			return NewObject<UASFunction_ReferenceArg>(InClass, ObjectName, RF_Public);
		}

		// {PRIMITIVE} ScriptFunction();
		if (FunctionDesc->ReturnType.IsValid()
			&& !FunctionDesc->ReturnType.bIsReference
			&& FunctionDesc->ReturnType.IsPrimitive()
			&& FunctionDesc->Arguments.Num() == 0)
		{
			int32 ReturnSize = FunctionDesc->ReturnType.GetValueSize();
			if (ReturnSize == 1)
			{
				return NewObject<UASFunction_ByteReturn>(InClass, ObjectName, RF_Public);
			}
			else if (ReturnSize == 4)
			{
				if (FunctionDesc->ReturnType.Type == FAngelscriptType::ScriptFloatType())
					return NewObject<UASFunction_FloatReturn>(InClass, ObjectName, RF_Public);
				else
					return NewObject<UASFunction_DWordReturn>(InClass, ObjectName, RF_Public);
			}
		}

		// UObject ScriptFunction();
		if (FunctionDesc->ReturnType.IsValid()
			&& !FunctionDesc->ReturnType.bIsReference
			&& FunctionDesc->ReturnType.IsObjectPointer()
			&& FunctionDesc->Arguments.Num() == 0)
		{
			return NewObject<UASFunction_ObjectReturn>(InClass, ObjectName, RF_Public);
		}
	}

	// Fallback generic path for any non-thread-safe functions otherwise
	return NewObject<UASFunction_NotThreadSafe>(InClass, ObjectName, RF_Public);
}

void UASFunction::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
	AngelscriptCall<true>(this, Object, Stack, RESULT_PARAM);
}

void UASFunction::RuntimeCallEvent(UObject* Object, void* Parms)
{
	AngelscriptCallDirect<true>(this, Object, Parms);
}

UFunction* UASFunction::GetRuntimeValidateFunction()
{
	return ValidateFunction;
}

void UASFunction_NotThreadSafe::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
	AngelscriptCall<false>(this, Object, Stack, RESULT_PARAM);
}

void UASFunction_NotThreadSafe::RuntimeCallEvent(UObject* Object, void* Parms)
{
	AngelscriptCallDirect<false>(this, Object, Parms);
}

void UASFunction_NoParams::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		P_FINISH;

		MakeRawJITCall_NoParam(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		P_FINISH;
		Context->Execute();
	}
}

void UASFunction_NoParams::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		MakeRawJITCall_NoParam(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();
	}
}

void UASFunction_DWordArg::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		asDWORD ArgumentValue;
		Stack.StepCompiledIn<FProperty>(&ArgumentValue);

		P_FINISH;

		MakeRawJITCall_Arg<asDWORD>(Object, RealFunction, ArgumentValue);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);

		asDWORD ArgumentValue;
		Stack.StepCompiledIn<FProperty>(&ArgumentValue);
		Context->m_regs.stackFramePointer[AS_PTR_SIZE] = ArgumentValue;

		P_FINISH;
		Context->Execute();
	}
}

void UASFunction_DWordArg::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		asDWORD ArgumentValue = *(asDWORD*)Parms;
		MakeRawJITCall_Arg<asDWORD>(Object, RealFunction, ArgumentValue);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);
		check(Arguments[0].PosInParmStruct == 0);
		check(Arguments[0].SizeOfParmValue == 4);

		Context->m_regs.stackFramePointer[AS_PTR_SIZE] = *(asDWORD*)Parms;

		Context->Execute();
	}
}

void UASFunction_FloatArg::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		float ArgumentValue;
		Stack.StepCompiledIn<FProperty>(&ArgumentValue);

		P_FINISH;

		MakeRawJITCall_Arg<float>(Object, RealFunction, ArgumentValue);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);

		asDWORD ArgumentValue;
		Stack.StepCompiledIn<FProperty>(&ArgumentValue);
		Context->m_regs.stackFramePointer[AS_PTR_SIZE] = ArgumentValue;

		P_FINISH;
		Context->Execute();
	}
}

void UASFunction_FloatArg::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		float ArgumentValue = *(float*)Parms;
		MakeRawJITCall_Arg<float>(Object, RealFunction, ArgumentValue);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);
		check(Arguments[0].PosInParmStruct == 0);
		check(Arguments[0].SizeOfParmValue == 4);

		Context->m_regs.stackFramePointer[AS_PTR_SIZE] = *(asDWORD*)Parms;

		Context->Execute();
	}
}

void UASFunction_ByteArg::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		asDWORD ArgumentValue;
		Stack.StepCompiledIn<FProperty>(&ArgumentValue);

		P_FINISH;

		MakeRawJITCall_Arg<asBYTE>(Object, RealFunction, (asBYTE&)ArgumentValue);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);

		asDWORD ArgumentValue;
		Stack.StepCompiledIn<FProperty>(&ArgumentValue);
		*(asBYTE*)&Context->m_regs.stackFramePointer[AS_PTR_SIZE] = *(asBYTE*)&ArgumentValue;

		P_FINISH;
		Context->Execute();
	}
}

void UASFunction_ByteArg::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		MakeRawJITCall_Arg<asBYTE>(Object, RealFunction, *(asBYTE*)Parms);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Context->m_returnValueSize == 0);
		check(Arguments[0].PosInParmStruct == 0);
		check(Arguments[0].SizeOfParmValue == 1);

		*(asBYTE*)&Context->m_regs.stackFramePointer[AS_PTR_SIZE] = *(asBYTE*)Parms;

		Context->Execute();
	}
}

void UASFunction_ReferenceArg::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
	AngelscriptCall<false>(this, Object, Stack, RESULT_PARAM);
}

void UASFunction_ReferenceArg::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
		return;
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		MakeRawJITCall_Arg<void*>(Object, RealFunction, Parms);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		check(Arguments[0].PosInParmStruct == 0);

		*(asPWORD*)&Context->m_regs.stackFramePointer[AS_PTR_SIZE] = (asPWORD)Parms;

		Context->Execute();
	}
}

void UASFunction_ObjectReturn::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(UObject**)RESULT_PARAM = nullptr;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		P_FINISH;

		*(UObject**)RESULT_PARAM = MakeRawJITCall_ReturnValue<UObject*>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		P_FINISH;
		Context->Execute();

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(UObject**)RESULT_PARAM = nullptr;
		else
			*(UObject**)RESULT_PARAM = (UObject*)Context->GetReturnAddress();
	}
}

void UASFunction_ObjectReturn::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(UObject**)Parms = nullptr;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == -1);

		*(UObject**)Parms = MakeRawJITCall_ReturnValue<UObject*>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();

		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == -1);

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(UObject**)Parms = nullptr;
		else
			*(UObject**)Parms = (UObject*)Context->GetReturnAddress();
	}
}

void UASFunction_DWordReturn::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(asDWORD*)RESULT_PARAM = 0;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		P_FINISH;

		*(asDWORD*)RESULT_PARAM = MakeRawJITCall_ReturnValue<asDWORD>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		P_FINISH;
		Context->Execute();


		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(asDWORD*)RESULT_PARAM = 0;
		else
			*(asDWORD*)RESULT_PARAM = Context->GetReturnDWord();
	}
}

void UASFunction_DWordReturn::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(asDWORD*)Parms = 0;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 4);

		*(asDWORD*)Parms = MakeRawJITCall_ReturnValue<asDWORD>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();

		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 4);

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(asDWORD*)Parms = 0;
		else
			*(asDWORD*)Parms = Context->GetReturnDWord();
	}
}

void UASFunction_FloatReturn::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(float*)RESULT_PARAM = 0.f;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		P_FINISH;

		*(float*)RESULT_PARAM = MakeRawJITCall_ReturnValue<float>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		P_FINISH;
		Context->Execute();

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(float*)RESULT_PARAM = 0.f;
		else
			*(float*)RESULT_PARAM = Context->GetReturnFloat();
	}
}

void UASFunction_FloatReturn::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(float*)Parms = 0.f;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 4);

		*(float*)Parms = MakeRawJITCall_ReturnValue<float>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();

		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 4);

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(float*)Parms = 0.f;
		else
			*(float*)Parms = Context->GetReturnFloat();
	}
}

void UASFunction_ByteReturn::RuntimeCallFunction(UObject* Object, FFrame& Stack, RESULT_DECL)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(asBYTE*)RESULT_PARAM = 0;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		P_FINISH;

		*(asBYTE*)RESULT_PARAM = MakeRawJITCall_ReturnValue<asBYTE>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);

		P_FINISH;
		Context->Execute();

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(asBYTE*)RESULT_PARAM = 0;
		else
			*(asBYTE*)RESULT_PARAM = Context->GetReturnByte();
	}
}

void UASFunction_ByteReturn::RuntimeCallEvent(UObject* Object, void* Parms)
{
#if AS_CAN_HOTRELOAD
	if (ScriptFunction == nullptr)
	{
		*(asBYTE*)Parms = 0;
		return;
	}
#endif

	CheckGameThreadExecution(this);

	asCScriptFunction* RealFunction = ResolveScriptVirtual(this, Object);
	if (RealFunction->jitFunction_Raw != nullptr)
	{
		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 1);

		*(asBYTE*)Parms = MakeRawJITCall_ReturnValue<asBYTE>(Object, RealFunction);
	}
	else
	{
		AS_LLM_SCOPE
		FAngelscriptGameThreadContext Context(Object);
		Context->Prepare(RealFunction);
		Context->SetObject(Object);
		Context->Execute();

		check(ReturnArgument.PosInParmStruct == 0);
		check(ReturnArgument.SizeOfParmValue == 1);

		if (Context->m_status == asEContextState::asEXECUTION_EXCEPTION)
			*(asBYTE*)Parms = 0;
		else
			*(asBYTE*)Parms = Context->GetReturnByte();
	}
}
