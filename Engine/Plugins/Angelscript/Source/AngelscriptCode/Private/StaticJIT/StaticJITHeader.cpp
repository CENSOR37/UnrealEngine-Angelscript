#include "StaticJIT/StaticJITHeader.h"
#include "AngelscriptStaticJIT.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "as_scriptobject.h"
#include "as_callfunc.h"
#include "as_generic.h"
#include "as_texts.h"
#include "EndAngelscriptHeaders.h"

FStaticJITFunction::FStaticJITFunction(const FGuid& FunctionGuid, asJITFunction InVMEntry, asJITFunction_ParmsEntry InParmsEntry, asJITFunction_Raw InRawFunction)
{
	FJITDatabase::FJITFunctions Funcs;
	Funcs.VMEntry = InVMEntry;
	Funcs.ParmsEntry = InParmsEntry;
	Funcs.RawFunction = InRawFunction;

	auto& JITDatabase = FJITDatabase::Get();
	JITDatabase.Functions.Add(FunctionGuid, Funcs);
}

FJitRef_Function::FJitRef_Function(uint64 FunctionRef)
{
	Pointer = (void*)FunctionRef;

	auto& JITDatabase = FJITDatabase::Get();
	JITDatabase.FunctionLookups.Add(&Pointer);
}

FJitRef_Type::FJitRef_Type(uint64 TypeRef)
{
	Pointer = (void*)TypeRef;

	auto& JITDatabase = FJITDatabase::Get();
	JITDatabase.TypeInfoLookups.Add(&Pointer);
}

FJitRef_GlobalVar::FJitRef_GlobalVar(uint64 GlobalRef)
{
	Pointer = (void*)GlobalRef;

	auto& JITDatabase = FJITDatabase::Get();
	JITDatabase.GlobalVarLookups.Add(&Pointer);
}

FJitRef_PropertyOffset::FJitRef_PropertyOffset(uint64 PropertyRef)
{
	Pointer = (void*)PropertyRef;

	auto& JITDatabase = FJITDatabase::Get();
	JITDatabase.PropertyOffsetLookups.Add(&Pointer);
}

void FStaticJITFunction::SetException(FScriptExecution& Execution, EJITException Exception)
{
	Execution.bExceptionThrown = true;

	if (Exception == EJITException::NullPointer)
		FAngelscriptManager::HandleExceptionFromJIT(TXT_NULL_POINTER_ACCESS);
	else if (Exception == EJITException::Div0)
		FAngelscriptManager::HandleExceptionFromJIT(TXT_DIVIDE_BY_ZERO);
	else if (Exception == EJITException::Overflow)
		FAngelscriptManager::HandleExceptionFromJIT(TXT_DIVIDE_OVERFLOW);
	else if (Exception == EJITException::UnboundFunction)
		FAngelscriptManager::HandleExceptionFromJIT(TXT_UNBOUND_FUNCTION);
	else if (Exception == EJITException::OutOfBounds)
		FAngelscriptManager::HandleExceptionFromJIT("Index out of bounds.");
	else
		FAngelscriptManager::HandleExceptionFromJIT("Unknown exception.");
}

void FStaticJITFunction::ScriptFinishConstruct(FScriptExecution& Execution, asIScriptObject* Object, asITypeInfo* TypeInfo)
{
	Execution.engine->FinishConstructObject(Object, TypeInfo);
}

void FStaticJITFunction::ScriptCallNative(FScriptExecution& Execution, asCScriptFunction* Function, asDWORD* l_sp, asQWORD* valueRegister, asPWORD* objectRegister)
{
	auto* engine = Execution.engine;
	asCScriptFunction* descr = Function;
	asSSystemFunctionInterface *sysFunc = descr->sysFuncIntf;

	int callConv = sysFunc->callConv;
	if (callConv == ICC_GENERIC_FUNC || callConv == ICC_GENERIC_METHOD)
	{
		void (*func)(asIScriptGeneric*) = (void (*)(asIScriptGeneric*))sysFunc->func;
		int popSize = sysFunc->paramSize;
		asDWORD *args = l_sp;

		// Verify the object pointer if it is a class method
		void *currentObject = 0;
		check( sysFunc->callConv == ICC_GENERIC_FUNC || sysFunc->callConv == ICC_GENERIC_METHOD );
		if( sysFunc->callConv == ICC_GENERIC_METHOD )
		{
			// The object pointer should be popped from the context stack
			popSize += AS_PTR_SIZE;

			// Check for null pointer
			currentObject = (void*)*(asPWORD*)(args);
			if( currentObject == 0 )
			{
				FStaticJITFunction::SetException(Execution, EJITException::NullPointer);
				return;
			}

			check( sysFunc->baseOffset == 0 );

			// Skip object pointer
			args += AS_PTR_SIZE;
		}

		if( descr->DoesReturnOnStack() )
		{
			// Skip the address where the return value will be stored
			args += AS_PTR_SIZE;
			popSize += AS_PTR_SIZE;
		}

		asCGeneric gen(engine, descr, currentObject, args);

		auto* tld = Execution.tld;
		auto* prevActiveFunction = tld->activeFunction;
		tld->activeFunction = descr;

		func(&gen);

		tld->activeFunction = prevActiveFunction;

		*valueRegister = gen.returnVal;
		*objectRegister = (asPWORD)gen.objectRegister;

		return;
	}

	asQWORD  retQW             = 0;
	asQWORD  retQW2            = 0;
	asDWORD *args              = l_sp;
	void    *retPointer        = 0;
	int      popSize           = sysFunc->paramSize;

	// TODO: clean-up: CallSystemFunctionNative should have two arguments for object pointers
	//                 objForThiscall is the object pointer that should be used for the thiscall
	//                 objForArg is the object pointer that should be passed as argument when using OBJFIRST or OBJLAST

	// Used to save two object pointers with THISCALL_OBJLAST or THISCALL_OBJFIRST
	void *obj = 0;
	void *secondObj = 0;

#ifdef AS_NO_THISCALL_FUNCTOR_METHOD
	if( callConv >= ICC_THISCALL )
	{
		if(sysFunc->auxiliary)
		{
			// This class method is being called as if it is a global function
			obj = sysFunc->auxiliary;
		}
		else
		{
			// The object pointer should be popped from the context stack
			popSize += AS_PTR_SIZE;

			// Check for null pointer
			obj = (void*)*(asPWORD*)(args);
			if( obj == 0 )
			{
				FStaticJITFunction::SetException(Execution, EJITException::NullPointer);
				return;
			}

			// Add the base offset for multiple inheritance
#if (defined(__GNUC__) && (defined(AS_ARM) || defined(AS_MIPS))) || defined(AS_PSVITA)
			// On GNUC + ARM the lsb of the offset is used to indicate a virtual function
			// and the whole offset is thus shifted one bit left to keep the original
			// offset resolution
			// MIPS also work like ARM in this regard
			obj = (void*)(asPWORD(obj) + (sysFunc->baseOffset>>1));
#else
			obj = (void*)(asPWORD(obj) + sysFunc->baseOffset);
#endif

			// Skip the object pointer
			args += AS_PTR_SIZE;
		}
	}
#else
	if( callConv >= ICC_THISCALL )
	{
		bool continueCheck = true;  // True if need check objectPointer or context stack for object
		int continueCheckIndex = 0; // Index into objectsPtrs to save the object if continueCheck

		if( callConv >= ICC_THISCALL_OBJLAST )
		{
			check( sysFunc->auxiliary != 0 );
			// This class method is being called as object method (sysFunc->auxiliary must be set).
			obj = sysFunc->auxiliary;
			continueCheckIndex = 1;
		}
		else if(sysFunc->auxiliary)
		{
			// This class method is being called as if it is a global function
			obj = sysFunc->auxiliary;
			continueCheck = false;
		}

		if( continueCheck )
		{
			void *tempPtr = 0;

			// The object pointer should be popped from the context stack
			popSize += AS_PTR_SIZE;

			// Check for null pointer
			tempPtr = (void*)*(asPWORD*)(args);
			if( tempPtr == 0 )
			{
				FStaticJITFunction::SetException(Execution, EJITException::NullPointer);
				return;
			}

			// Add the base offset for multiple inheritance
#if (defined(__GNUC__) && (defined(AS_ARM) || defined(AS_MIPS))) || defined(AS_PSVITA)
			// On GNUC + ARM the lsb of the offset is used to indicate a virtual function
			// and the whole offset is thus shifted one bit left to keep the original
			// offset resolution
			// MIPS also work like ARM in this regard
			tempPtr = (void*)(asPWORD(tempPtr) + (sysFunc->baseOffset>>1));
#else
			tempPtr = (void*)(asPWORD(tempPtr) + sysFunc->baseOffset);
#endif

			// Skip the object pointer
			args += AS_PTR_SIZE;

			if( continueCheckIndex )
				secondObj = tempPtr;
			else
			{
				check( obj == 0 );
				obj = tempPtr;
			}
		}
	}
#endif // AS_NO_THISCALL_FUNCTOR_METHOD

	if( descr->DoesReturnOnStack() )
	{
		// Get the address of the location for the return value from the stack
		retPointer = (void*)*(asPWORD*)(args);
		popSize += AS_PTR_SIZE;
		args += AS_PTR_SIZE;
	}

	// For composition we need to add the offset and/or dereference the pointer
	if(obj)
	{
		obj = (void*) ((char*) obj + sysFunc->compositeOffset);
		if(sysFunc->isCompositeIndirect) obj = *((void**)obj);
	}

	auto* tld = Execution.tld;
	auto* prevActiveFunction = tld->activeFunction;
	tld->activeFunction = descr;

	extern asQWORD CallSystemFunctionNative(asCScriptEngine *engine, asCScriptFunction *descr, void *obj, asDWORD *args, void *retPointer, asQWORD &retQW2, void *secondObj);
	retQW = CallSystemFunctionNative(engine, descr, obj, args, sysFunc->hostReturnInMemory ? retPointer : 0, retQW2, secondObj);

	tld->activeFunction = prevActiveFunction;

	// Store the returned value in our stack
	if( (descr->returnType.IsObject() || descr->returnType.IsFuncdef()) && !descr->returnType.IsReference() )
	{
		if( descr->returnType.IsObjectHandle() )
		{
			*objectRegister = (asPWORD)retQW;
		}
		else
		{
			check( retPointer );

			if( !sysFunc->hostReturnInMemory )
			{
				// Copy the returned value to the pointer sent by the script engine
				if( sysFunc->hostReturnSize == 1 )
				{
					*(asDWORD*)retPointer = (asDWORD)retQW;
				}
				else if( sysFunc->hostReturnSize == 2 )
					*(asQWORD*)retPointer = retQW;
				else if( sysFunc->hostReturnSize == 3 )
				{
					*(asQWORD*)retPointer         = retQW;
					*(((asDWORD*)retPointer) + 2) = (asDWORD)retQW2;
				}
				else // if( sysFunc->hostReturnSize == 4 )
				{
					*(asQWORD*)retPointer         = retQW;
					*(((asQWORD*)retPointer) + 1) = retQW2;
				}
			}

			if( Execution.bExceptionThrown )
			{
				// If the function raised a script exception it really shouldn't have
				// initialized the object. However, as it is a soft exception there is
				// no way for the application to not return a value, so instead we simply
				// destroy it here, to pretend it was never created.
				if(CastToObjectType(descr->returnType.GetTypeInfo())->beh.destruct )
					Execution.engine->CallObjectMethod(retPointer, CastToObjectType(descr->returnType.GetTypeInfo())->beh.destruct);
			}
		}
	}
	else
	{
		// Store value in value register
		if( sysFunc->hostReturnSize == 1 )
		{
			*(asDWORD*)valueRegister = (asDWORD)retQW;
		}
		else
		{
			*valueRegister = retQW;
		}
	}
}
