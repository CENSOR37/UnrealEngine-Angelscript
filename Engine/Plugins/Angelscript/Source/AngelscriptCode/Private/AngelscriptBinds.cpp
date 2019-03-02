#include "AngelscriptBinds.h"

#include "AngelscriptManager.h"

#include "AngelscriptInclude.h"

struct FBindFunction
{
	int32 BindOrder;
	TFunction<void()> Function;

	bool operator<(const FBindFunction& Other) const
	{
		return BindOrder < Other.BindOrder;
	}
};

static TArray<FBindFunction>& GetBindArray()
{
	static TArray<FBindFunction> BindArray;
	return BindArray;
}

void FAngelscriptBinds::RegisterBinds(int32 BindOrder, TFunction<void()> Function)
{
	GetBindArray().Add({BindOrder, Function});
}

void FAngelscriptBinds::CallBinds()
{
	GetBindArray().Sort();
	for (auto& Function : GetBindArray())
		Function.Function();
}

FAngelscriptBinds FAngelscriptBinds::ReferenceClass(const ANSICHAR* Name)
{
	return FAngelscriptBinds(Name, asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE, 0);
}

FAngelscriptBinds FAngelscriptBinds::ExistingClass(const ANSICHAR* Name)
{
	return FAngelscriptBinds(Name);
}

int FAngelscriptBinds::GetStructFlags(UScriptStruct* StructType)
{
	auto* Ops = StructType->GetCppStructOps();

	bool HasConstructor;
	bool HasDestructor;
	bool HasAssignmentOperator;
	bool HasCopyConstructor;

	Ops->GetCppTraits(HasConstructor, HasDestructor, HasAssignmentOperator, HasCopyConstructor);

	asDWORD flags = asOBJ_APP_CLASS;
	if( HasConstructor )
		flags |= asOBJ_APP_CLASS_CONSTRUCTOR;
	if( HasDestructor )
		flags |= asOBJ_APP_CLASS_DESTRUCTOR;
	if( HasAssignmentOperator )
		flags |= asOBJ_APP_CLASS_ASSIGNMENT;
	if( HasCopyConstructor )
		flags |= asOBJ_APP_CLASS_COPY_CONSTRUCTOR;

	return flags;
}

FAngelscriptBinds FAngelscriptBinds::ValueClass(const ANSICHAR* Name, FBindFlags Flags, int32 Size)
{
	auto asFlags = asOBJ_VALUE | Flags.ExtraFlags;
	if (Flags.bPOD)
		asFlags |= asOBJ_POD;
	if (Flags.bTemplate)
		asFlags |= asOBJ_TEMPLATE;

	auto Binds = FAngelscriptBinds(Name, asFlags, Size);
	if (Flags.bTemplate && Flags.TemplateType)
	{
		auto& Manager = FAngelscriptManager::Get();
		int32 TemplatePos = Binds.ClassName.Find(TEXT("<"));
		Binds.ClassName = Binds.ClassName.Left(TemplatePos);
		Binds.ScriptType = Manager.Engine->GetTypeInfoByName(TCHAR_TO_ANSI(*Binds.ClassName));
		Binds.ClassName += ANSI_TO_TCHAR(Flags.TemplateType);
	}

	if (Flags.Alignment != -1)
		Binds.ScriptType->alignment = Flags.Alignment;
	return Binds;
}

FAngelscriptBinds::FAngelscriptBinds(const ANSICHAR* Name, int32 Flags, int32 Size)
	: ClassName(ANSI_TO_TCHAR(Name))
{
	auto& Manager = FAngelscriptManager::Get();
	int TypeId = Manager.Engine->RegisterObjectType(TCHAR_TO_ANSI(*ClassName), Size, Flags);
	ScriptType = Manager.Engine->GetTypeInfoById(TypeId);
}

FAngelscriptBinds::FAngelscriptBinds(const ANSICHAR* Name)
	: ClassName(ANSI_TO_TCHAR(Name))
{
}

void FAngelscriptBinds::GenericMethod(const ANSICHAR* Signature, void(CDECL *Fun)(asIScriptGeneric*), void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterObjectMethod(TCHAR_TO_ANSI(*ClassName), Signature, asFUNCTION(Fun), asCALL_GENERIC);
	OnBind(FunctionId, UserData);
}

void FAngelscriptBinds::BindBehaviour(asEBehaviours Beh, const ANSICHAR* Signature, asSFuncPtr Ptr)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterObjectBehaviour(TCHAR_TO_ANSI(*ClassName), Beh, Signature, Ptr, asCALL_THISCALL);
	OnBind(FunctionId, nullptr);
}

int FAngelscriptBinds::PreviouslyBoundFunction = -1;
asIScriptFunction* FAngelscriptBinds::GetPreviousBind()
{
	if (PreviouslyBoundFunction == -1)
		return nullptr;

	auto& Manager = FAngelscriptManager::Get();
	return Manager.Engine->GetFunctionById(PreviouslyBoundFunction);
}

void FAngelscriptBinds::OnBind(int FunctionId, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	if (UserData != nullptr)
	{
		asIScriptFunction* ScriptFunction = Manager.Engine->GetFunctionById(FunctionId);
		if(ScriptFunction != nullptr)
			ScriptFunction->SetUserData(UserData);
	}
	
	PreviouslyBoundFunction = FunctionId;
}

void FAngelscriptBinds::BindExternBehaviour(asEBehaviours Beh, const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterObjectBehaviour(TCHAR_TO_ANSI(*ClassName), Beh, Signature, Ptr, asCALL_CDECL_OBJFIRST);
	OnBind(FunctionId, UserData);
}

void FAngelscriptBinds::BindStaticBehaviour(asEBehaviours Beh, const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterObjectBehaviour(TCHAR_TO_ANSI(*ClassName), Beh, Signature, Ptr, asCALL_CDECL);
	OnBind(FunctionId, UserData);
}

void FAngelscriptBinds::BindMethod(const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterObjectMethod(TCHAR_TO_ANSI(*ClassName), Signature, Ptr, asCALL_THISCALL);
	OnBind(FunctionId, UserData);
}

int FAngelscriptBinds::BindMethodDirect(const ANSICHAR* ClassName, const ANSICHAR* Signature, asSFuncPtr Function, asECallConvTypes CallConv, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int32 FunctionId = Manager.Engine->RegisterObjectMethod(ClassName, Signature, Function, CallConv);
	OnBind(FunctionId, UserData);
	return FunctionId;
}

int FAngelscriptBinds::BindExternMethod(const ANSICHAR* Signature, asSFuncPtr Ptr, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterObjectMethod(TCHAR_TO_ANSI(*ClassName), Signature, Ptr, asCALL_CDECL_OBJFIRST);
	OnBind(FunctionId, UserData);

	return FunctionId;
}

void FAngelscriptBinds::BindProperty(const ANSICHAR* Signature, size_t Offset)
{
	auto& Manager = FAngelscriptManager::Get();
	Manager.Engine->RegisterObjectProperty(TCHAR_TO_ANSI(*ClassName), Signature, Offset);
}

int FAngelscriptBinds::BindGlobalFunction(const ANSICHAR* Signature, asSFuncPtr Function, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterGlobalFunction(Signature, Function, asCALL_CDECL);
	OnBind(FunctionId, UserData);

	return FunctionId;
}

int FAngelscriptBinds::BindGlobalFunction(const ANSICHAR* Signature, asSFuncPtr Function, const ANSICHAR* FuncName, bool bTrivial, void* UserData)
{
	int Result = BindGlobalFunction(Signature, Function, UserData);
	SCRIPT_NATIVE_FUNCTION(FuncName, bTrivial);
	return Result;
}

int FAngelscriptBinds::BindGlobalFunctionDirect(const ANSICHAR* Signature, asSFuncPtr Function, asECallConvTypes CallConv, void* UserData)
{
	auto& Manager = FAngelscriptManager::Get();
	int FunctionId = Manager.Engine->RegisterGlobalFunction(Signature, Function, CallConv);
	OnBind(FunctionId, UserData);

	return FunctionId;
}

void FAngelscriptBinds::BindGlobalVariable(const ANSICHAR* Signature, const void* Address)
{
	auto& Manager = FAngelscriptManager::Get();
	Manager.Engine->RegisterGlobalProperty(Signature, (void*)Address);
}

FAngelscriptBinds::FEnumBind::FEnumBind(const ANSICHAR* Name)
{
	EnumName = ANSI_TO_TCHAR(Name);

	auto& Manager = FAngelscriptManager::Get();
	auto* PrevNamespace = Manager.Engine->GetDefaultNamespace();

	Manager.Engine->RegisterEnum(Name);
}

void FAngelscriptBinds::FEnumBind::FEnumElement::operator=(int32 Value)
{
	auto& Manager = FAngelscriptManager::Get();
	auto* PrevNamespace = Manager.Engine->GetDefaultNamespace();

	auto AnsiEnumName = TCHAR_TO_ANSI(*Bind->EnumName);
	Manager.Engine->RegisterEnumValue(AnsiEnumName, Name, Value);
}

FAngelscriptBinds::FNamespace::FNamespace(const ANSICHAR* Name)
{
	auto& Manager = FAngelscriptManager::Get();
	PrevNamespace = ANSI_TO_TCHAR(Manager.Engine->GetDefaultNamespace());
	Manager.Engine->SetDefaultNamespace(Name);
}

FAngelscriptBinds::FNamespace::~FNamespace()
{
	auto& Manager = FAngelscriptManager::Get();
	Manager.Engine->SetDefaultNamespace(TCHAR_TO_ANSI(*PrevNamespace));
}

asITypeInfo* FAngelscriptBinds::GetTypeInfo()
{
	if (ScriptType == nullptr && ClassName.Len() != 0)
	{
		auto& Manager = FAngelscriptManager::Get();
		ScriptType = Manager.Engine->GetTypeInfoByName(TCHAR_TO_ANSI(*ClassName));
	}
	return ScriptType;
}

bool FAngelscriptBinds::HasMethod(const FString& MethodName)
{
	auto* Type = GetTypeInfo();
	if (!ensure(Type != nullptr))
		return false;
	return Type->GetMethodByName(TCHAR_TO_ANSI(*MethodName)) != nullptr;
}

bool FAngelscriptBinds::HasGetter(const FString& PropertyName)
{
	return HasMethod(TEXT("Get") + PropertyName);
}

bool FAngelscriptBinds::HasSetter(const FString& PropertyName)
{
	return HasMethod(TEXT("Set") + PropertyName);
}