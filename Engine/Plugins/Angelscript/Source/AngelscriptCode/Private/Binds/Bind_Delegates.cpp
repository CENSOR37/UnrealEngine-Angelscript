#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "AngelscriptType.h"

#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

#include "Helper_CppType.h"

struct FDelegateOps
{
	UDelegateFunction* SignatureFunction;
};

// From Bind_BlueprintEvent.cpp
extern void BindDelegateEvent(FAngelscriptBinds& Delegate_, UFunction* Function, bool bIsMulticast);

struct FScriptDelegateType : TAngelscriptCppType<FScriptDelegate>
{
	FString Name;
	UDelegateFunction* Function;

	FScriptDelegateType(const FString& InName, UDelegateFunction* InFunction)
		: Name(InName)
		, Function(InFunction)
	{
	}

	FScriptDelegateType()
		: Name(TEXT("_FScriptDelegate"))
		, Function(nullptr)
	{}

	FORCEINLINE UDelegateFunction* GetSignature(const FAngelscriptTypeUsage& Usage) const
	{
		if (Function != nullptr)
			return Function;
		check(Usage.ScriptClass != nullptr);
		void* UserData = Usage.ScriptClass->GetUserData();
		check(UserData != FAngelscriptType::TAG_UserData_Delegate);
		check(UserData != FAngelscriptType::TAG_UserData_Multicast_Delegate);
		return (UDelegateFunction*)UserData;
	}

	FORCEINLINE UDelegateFunction* GetSignatureMaybeTagged(const FAngelscriptTypeUsage& Usage) const
	{
		if (Function != nullptr)
			return Function;
		check(Usage.ScriptClass != nullptr);
		void* UserData = Usage.ScriptClass->GetUserData();
		if (UserData == FAngelscriptType::TAG_UserData_Delegate)
			return nullptr;
		if (UserData == FAngelscriptType::TAG_UserData_Multicast_Delegate)
			return nullptr;
		return (UDelegateFunction*)UserData;
	}

	void* GetData() const override
	{
		return Function;
	}

	FString GetAngelscriptTypeName() const override
	{
		return Name;
	}

	bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override
	{
		return true;
	}

	UProperty* CreateProperty(const FAngelscriptTypeUsage& Usage, const FPropertyParams& Params) const override
	{
		auto* Prop = NewObject<UDelegateProperty>(Params.Outer, Params.PropertyName, RF_Public);
		Prop->SignatureFunction = GetSignature(Usage);
		return Prop;
	}

	bool CanBeArgument(const FAngelscriptTypeUsage& Usage) const override
	{
		return true;
	}

	void SetArgument(const FAngelscriptTypeUsage& Usage, int32 ArgumentIndex, class asIScriptContext* Context, struct FFrame& Stack, const FArgData& Data) const override
	{
		FScriptDelegate* ValuePtr = (FScriptDelegate*)Data.StackPtr;
		new(ValuePtr) FScriptDelegate();

		if (Usage.bIsReference)
		{
			FScriptDelegate& ObjRef = Stack.StepCompiledInRef<UDelegateProperty, FScriptDelegate>(ValuePtr);
			Context->SetArgAddress(ArgumentIndex, &ObjRef);
		}
		else
		{
			Stack.StepCompiledIn<UDelegateProperty>(ValuePtr);
			Context->SetArgObject(ArgumentIndex, ValuePtr);
		}
	}

	bool CanBeReturned(const FAngelscriptTypeUsage& Usage) const override
	{
		return !Usage.bIsReference;
	}

	void GetReturnValue(const FAngelscriptTypeUsage& Usage, class asIScriptContext* Context, void* Destination) const override
	{
		void* ReturnedObject = Context->GetReturnObject();
		if (ReturnedObject == nullptr)
			return;
		*(FScriptDelegate*)Destination = *(FScriptDelegate*)ReturnedObject;
	}

	bool CanQueryPropertyType() const override
	{
		return false;
	}

	bool ImplementsProperty(const FAngelscriptTypeUsage& Usage, UProperty* Property) const override
	{
		auto* DelegateProp = Cast<UDelegateProperty>(Property);
		if (DelegateProp == nullptr)
			return false;
		auto* Signature = GetSignatureMaybeTagged(Usage);
		if (Signature != nullptr)
		{
			return DelegateProp->SignatureFunction == Signature;
		}
		else
		{
			check(Usage.ScriptClass != nullptr);
			FString CheckName = ANSI_TO_TCHAR(Usage.ScriptClass->GetName());
			return DelegateProp->SignatureFunction->GetFName().GetPlainNameString() == CheckName;
		}
	}

	bool DefaultValue_AngelscriptFallback(const FAngelscriptTypeUsage& Usage, FString& OutAngelscriptValue) const
	{
		OutAngelscriptValue = Name + TEXT("()");
		return true;
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		if (Function == nullptr)
			return false;

		OutCppForm.CppType = Name;
		OutCppForm.bNativeCannotBeGeneric = true;
		return true;
	}
};

inline static FString CreateAngelscriptNameForDelegate(UDelegateFunction* Function)
{
	FString Decl = TEXT("F");
	Decl += Function->GetName();
	Decl.RemoveFromEnd(TEXT("__DelegateSignature"));

	// Delegates declared inside classes get suffixed with the class they're in,
	// so we don't run into conflicts binding them globally.
	if (Function->GetOuter()->IsA<UClass>())
		Decl += TEXT("__") + Function->GetOuter()->GetName();

	return Decl;
}

void DeclareDelegate(UDelegateFunction* Function)
{
	FString Decl = CreateAngelscriptNameForDelegate(Function);

	FAngelscriptType::Register(MakeShared<FScriptDelegateType>(Decl, Function));

	FBindFlags BindFlags;
	BindFlags.ExtraFlags = asOBJ_APP_CLASS_ALLINTS;
	auto Delegate_ = FAngelscriptBinds::ValueClass<FScriptDelegate>(Decl, BindFlags);
	Delegate_.Constructor("void f()", [](FScriptDelegate* Delegate)
	{
		new(Delegate) FScriptDelegate();
	});

	Delegate_.Destructor("void f()", [](FScriptDelegate* Delegate)
	{
		Delegate->~FScriptDelegate();
	});

	FString CopyDecl = FString::Printf(TEXT("void f(const %s& Other)"), *Decl);
	Delegate_.Constructor(CopyDecl, [](FScriptDelegate* Delegate, FScriptDelegate* Other)
	{
		new(Delegate) FScriptDelegate(*Other);
	});

	FString AssignDecl = FString::Printf(TEXT("%s& opAssign(const %s& Other)"), *Decl, *Decl);
	Delegate_.Method(AssignDecl, [](FScriptDelegate* Delegate, FScriptDelegate* Other)
	{
		*Delegate = *Other;
	});
}

// Build a debug string for a
FString GetSignatureStringForFunction(UFunction* Function)
{
	FString Name;
	if (auto* DelegateFunc = Cast<UDelegateFunction>(Function))
		Name = CreateAngelscriptNameForDelegate(DelegateFunc);
	else
		Name = Function->GetName();

	FString ReturnType = TEXT("void");
	FString Arguments;

	for (TFieldIterator<UProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
	{
		UProperty* Property = *It;
		FAngelscriptTypeUsage Type = FAngelscriptTypeUsage::FromProperty(Property);

		if( Property->PropertyFlags & CPF_ReturnParm )
		{
			ReturnType = Type.GetAngelscriptDeclaration();
		}
		else
		{
			if (Arguments.Len() != 0)
				Arguments += TEXT(", ");
			Arguments += Type.GetAngelscriptDeclaration();
			Arguments += TEXT(" ");
			Arguments += Property->GetName();
		}
	}

	return FString::Printf(TEXT("%s %s(%s)"),
		*ReturnType, *Name, *Arguments);
}

void BindDelegateUFunction(FScriptDelegate* Delegate, UObject* InObject, const FName& InFunctionName)
{
	if (InObject == nullptr)
	{
		FAngelscriptManager::Throw("Null object passed to BindUFunction.");
		return;
	}

	UFunction* CallFunction = InObject->FindFunction(InFunctionName);
	if (CallFunction == nullptr)
	{
		const FString Debug = FString::Printf(TEXT("\nCould not find function %s\nIs it declared UFUNCTION()?"), *InFunctionName.ToString());
		FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Debug));
		return;
	}

	FDelegateOps* Ops = FAngelscriptManager::GetCurrentFunctionUserData<FDelegateOps>();
	if (!CallFunction->IsSignatureCompatibleWith(Ops->SignatureFunction))
	{
		FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
			*GetSignatureStringForFunction(Ops->SignatureFunction), *GetSignatureStringForFunction(CallFunction));
		FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
		return;
	}

	Delegate->BindUFunction(InObject, InFunctionName);
}

void DeclareDelegateOperations(UDelegateFunction* Function)
{
	FDelegateOps* Ops = new FDelegateOps;
	Ops->SignatureFunction = Function;

	FString Decl = CreateAngelscriptNameForDelegate(Function);

	auto Delegate_ = FAngelscriptBinds::ExistingClass(Decl);

	Delegate_.Method("bool IsBound() const", [](FScriptDelegate* Delegate)
	{
		return Delegate->IsBound();
	});
	SCRIPT_NATIVE_DELEGATE_ISBOUND();

	Delegate_.Method("UObject GetUObject() const", [](FScriptDelegate* Delegate)
	{
		return Delegate->GetUObject();
	});

	Delegate_.Method("FName GetFunctionName() const", [](FScriptDelegate* Delegate)
	{
		return Delegate->GetFunctionName();
	});

	Delegate_.Method("void Clear()", [](FScriptDelegate* Delegate)
	{
		return Delegate->Clear();
	});

	Delegate_.Constructor("void f(UObject Object, const FName& FunctionName)",
	[](FScriptDelegate* Delegate, UObject* InObject, const FName& InFunctionName)
	{
		new(Delegate) FScriptDelegate();
		BindDelegateUFunction(Delegate, InObject, InFunctionName);
	}, Ops);

	Delegate_.Method("void BindUFunction(UObject Object, const FName& FunctionName)", BindDelegateUFunction, Ops);
	Delegate_.Method("void BindUFunction(const FName& FunctionName)",
	[](FScriptDelegate* Delegate, const FName& InFunctionName)
	{
		auto* Global = FAngelscriptManager::Get().FindGlobalFunction(InFunctionName);
		if (Global == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		UObject* InObject = Global->Object.Get();
		UFunction* CallFunction = Global->Function.Get();
		if (InObject == nullptr || CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		BindDelegateUFunction(Delegate, InObject, InFunctionName);
	}, Ops);

	BindDelegateEvent(Delegate_, Function, false);
}

struct FMulticastScriptDelegateType : TAngelscriptCppType<FMulticastScriptDelegate>
{
	FString Name;
	UDelegateFunction* Function;

	FMulticastScriptDelegateType(const FString& InName, UDelegateFunction* InFunction)
		: Name(InName)
		, Function(InFunction)
	{
	}

	FMulticastScriptDelegateType()
		: Name(TEXT("_FMulticastScriptDelegate"))
		, Function(nullptr)
	{}

	FORCEINLINE UDelegateFunction* GetSignature(const FAngelscriptTypeUsage& Usage) const
	{
		if (Function != nullptr)
			return Function;
		check(Usage.ScriptClass != nullptr);
		void* UserData = Usage.ScriptClass->GetUserData();
		check(UserData != FAngelscriptType::TAG_UserData_Delegate);
		check(UserData != FAngelscriptType::TAG_UserData_Multicast_Delegate);
		return (UDelegateFunction*)UserData;
	}

	FORCEINLINE UDelegateFunction* GetSignatureMaybeTagged(const FAngelscriptTypeUsage& Usage) const
	{
		if (Function != nullptr)
			return Function;
		check(Usage.ScriptClass != nullptr);
		void* UserData = Usage.ScriptClass->GetUserData();
		if (UserData == FAngelscriptType::TAG_UserData_Delegate)
			return nullptr;
		if (UserData == FAngelscriptType::TAG_UserData_Multicast_Delegate)
			return nullptr;
		return (UDelegateFunction*)UserData;
	}

	void* GetData() const override
	{
		return Function;
	}

	FString GetAngelscriptTypeName() const override
	{
		return Name;
	}

	bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override
	{
		return true;
	}

	UProperty* CreateProperty(const FAngelscriptTypeUsage& Usage, const FPropertyParams& Params) const override
	{
		auto* Prop = NewObject<UMulticastInlineDelegateProperty>(Params.Outer, Params.PropertyName, RF_Public);
		Prop->SignatureFunction = GetSignature(Usage);
		Prop->SetPropertyFlags(CPF_BlueprintAssignable | CPF_BlueprintCallable);
		return Prop;
	}

	bool CanBeArgument(const FAngelscriptTypeUsage& Usage) const override
	{
		return !Usage.bIsReference;
	}

	void SetArgument(const FAngelscriptTypeUsage& Usage, int32 ArgumentIndex, class asIScriptContext* Context, struct FFrame& Stack, const FArgData& Data) const override
	{
		FMulticastScriptDelegate* ValuePtr = (FMulticastScriptDelegate*)Data.StackPtr;
		new(ValuePtr) FMulticastScriptDelegate();

		if (Usage.bIsReference)
		{
			FMulticastScriptDelegate& ObjRef = Stack.StepCompiledInRef<UMulticastInlineDelegateProperty, FMulticastScriptDelegate>(ValuePtr);
			Context->SetArgAddress(ArgumentIndex, &ObjRef);
		}
		else
		{
			Stack.StepCompiledIn<UMulticastInlineDelegateProperty>(ValuePtr);
			Context->SetArgObject(ArgumentIndex, ValuePtr);
		}
	}

	bool CanBeReturned(const FAngelscriptTypeUsage& Usage) const override
	{
		return !Usage.bIsReference;
	}

	void GetReturnValue(const FAngelscriptTypeUsage& Usage, class asIScriptContext* Context, void* Destination) const override
	{
		void* ReturnedObject = Context->GetReturnObject();
		if (ReturnedObject == nullptr)
			return;
		*(FMulticastScriptDelegate*)Destination = *(FMulticastScriptDelegate*)ReturnedObject;
	}

	bool CanQueryPropertyType() const override
	{
		return false;
	}

	bool ImplementsProperty(const FAngelscriptTypeUsage& Usage, UProperty* Property) const override
	{
		auto* DelegateProp = Cast<UMulticastInlineDelegateProperty>(Property);
		if (DelegateProp == nullptr)
			return false;
		auto* Signature = GetSignatureMaybeTagged(Usage);
		if (Signature != nullptr)
		{
			return DelegateProp->SignatureFunction == Signature;
		}
		else
		{
			check(Usage.ScriptClass != nullptr);
			FString CheckName = ANSI_TO_TCHAR(Usage.ScriptClass->GetName());
			return DelegateProp->SignatureFunction->GetFName().GetPlainNameString() == CheckName;
		}
	}

	bool DefaultValue_AngelscriptFallback(const FAngelscriptTypeUsage& Usage, FString& OutAngelscriptValue) const
	{
		OutAngelscriptValue = Name + TEXT("()");
		return true;
	}

	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override
	{
		if (Function == nullptr)
			return false;

		OutCppForm.CppType = Name;
		OutCppForm.bNativeCannotBeGeneric = true;
		return true;
	}
};

void DeclareMulticastDelegate(UDelegateFunction* Function)
{
	FString Decl = CreateAngelscriptNameForDelegate(Function);

	FAngelscriptType::Register(MakeShared<FMulticastScriptDelegateType>(Decl, Function));

	auto Delegate_ = FAngelscriptBinds::ValueClass<FMulticastScriptDelegate>(Decl, FBindFlags());
	Delegate_.Constructor("void f()", [](FMulticastScriptDelegate* Delegate)
	{
		new(Delegate) FMulticastScriptDelegate();
	});

	Delegate_.Destructor("void f()", [](FMulticastScriptDelegate* Delegate)
	{
		Delegate->~FMulticastScriptDelegate();
	});

	FString CopyDecl = FString::Printf(TEXT("void f(const %s& Other)"), *Decl);
	Delegate_.Constructor(CopyDecl, [](FMulticastScriptDelegate* Delegate, FMulticastScriptDelegate* Other)
	{
		new(Delegate) FMulticastScriptDelegate(*Other);
	});

	FString AssignDecl = FString::Printf(TEXT("%s& opAssign(const %s& Other)"), *Decl, *Decl);
	Delegate_.Method(AssignDecl, [](FMulticastScriptDelegate* Delegate, FMulticastScriptDelegate* Other)
	{
		*Delegate = *Other;
	});
}

void AddMulticastDelegateUFunction(FMulticastScriptDelegate* Delegate, UObject* InObject, const FName& InFunctionName)
{
	if (InObject == nullptr)
	{
		FAngelscriptManager::Throw("Null object passed to BindUFunction.");
		return;
	}

	UFunction* CallFunction = InObject->FindFunction(InFunctionName);
	if (CallFunction == nullptr)
	{
		FAngelscriptManager::Throw("Could not find function with this name. Is it declared UFUNCTION()?");
		return;
	}

	FDelegateOps* Ops = FAngelscriptManager::GetCurrentFunctionUserData<FDelegateOps>();
	if (!CallFunction->IsSignatureCompatibleWith(Ops->SignatureFunction))
	{
		FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
			*GetSignatureStringForFunction(Ops->SignatureFunction), *GetSignatureStringForFunction(CallFunction));
		FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
		return;
	}

	FScriptDelegate InnerDelegate;
	InnerDelegate.BindUFunction(InObject, InFunctionName);

	Delegate->AddUnique(InnerDelegate);
}

void DeclareMulticastDelegateOperations(UDelegateFunction* Function)
{
	FDelegateOps* Ops = new FDelegateOps;
	Ops->SignatureFunction = Function;

	FString Decl = CreateAngelscriptNameForDelegate(Function);

	auto Delegate_ = FAngelscriptBinds::ExistingClass(Decl);

	Delegate_.Method("bool IsBound() const", [](FMulticastScriptDelegate* Delegate)
	{
		return Delegate->IsBound();
	});
	SCRIPT_NATIVE_MULTICAST_ISBOUND();

	Delegate_.Method("void Clear()", [](FMulticastScriptDelegate* Delegate)
	{
		return Delegate->Clear();
	});

	Delegate_.Method("void AddUFunction(const UObject Object, const FName& FunctionName)", AddMulticastDelegateUFunction, Ops);
	Delegate_.Method("void AddUFunction(const FName& FunctionName)",
	[](FMulticastScriptDelegate* Delegate, const FName& InFunctionName)
	{
		auto* Global = FAngelscriptManager::Get().FindGlobalFunction(InFunctionName);
		if (Global == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		UObject* InObject = Global->Object.Get();
		UFunction* CallFunction = Global->Function.Get();
		if (InObject == nullptr || CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		AddMulticastDelegateUFunction(Delegate, InObject, InFunctionName);
	}, Ops);

	Delegate_.Method("void Unbind(UObject Object, const FName& FunctionName)",
	[](FMulticastScriptDelegate* Delegate, UObject* Object, const FName& InFunctionName)
	{
		Delegate->Remove(Object, InFunctionName);
	});

	Delegate_.Method("void UnbindObject(UObject Object)",
	[](FMulticastScriptDelegate* Delegate, UObject* Object, const FName& InFunctionName)
	{
		Delegate->RemoveAll(Object);
	});

	BindDelegateEvent(Delegate_, Function, true);
}

struct FScriptSparseDelegateType : public FAngelscriptType
{
	FString Name;
	USparseDelegateFunction* Function;

	FScriptSparseDelegateType(const FString& InName, USparseDelegateFunction* InFunction)
		: Name(InName)
		, Function(InFunction)
	{
	}

	FScriptSparseDelegateType()
		: Function(nullptr)
	{}

	FORCEINLINE USparseDelegateFunction* GetSignature(const FAngelscriptTypeUsage& Usage) const
	{
		if (Function != nullptr)
			return Function;
		check(Usage.ScriptClass != nullptr);
		void* UserData = Usage.ScriptClass->GetUserData();
		check(UserData != FAngelscriptType::TAG_UserData_Delegate);
		check(UserData != FAngelscriptType::TAG_UserData_Multicast_Delegate);
		return (USparseDelegateFunction*)UserData;
	}

	void* GetData() const override
	{
		return Function;
	}

	FString GetAngelscriptTypeName() const override
	{
		return Name;
	}

	bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override
	{
		return true;
	}

	UProperty* CreateProperty(const FAngelscriptTypeUsage& Usage, const FPropertyParams& Params) const override
	{
		auto* Prop = NewObject<UMulticastSparseDelegateProperty>(Params.Outer, Params.PropertyName, RF_Public);
		Prop->SignatureFunction = GetSignature(Usage);
		Prop->SetPropertyFlags(CPF_BlueprintAssignable | CPF_BlueprintCallable);
		return Prop;
	}

	bool CanBeArgument(const FAngelscriptTypeUsage& Usage) const override
	{
		return false;
	}

	bool CanBeReturned(const FAngelscriptTypeUsage& Usage) const override
	{
		return false;
	}

	bool CanQueryPropertyType() const override
	{
		return false;
	}

	bool ImplementsProperty(const FAngelscriptTypeUsage& Usage, UProperty* Property) const override
	{
		auto* DelegateProp = Cast<UMulticastSparseDelegateProperty>(Property);
		if (DelegateProp == nullptr)
			return false;
		auto* Signature = GetSignature(Usage);
		return DelegateProp->SignatureFunction == Signature;
	}

	bool CanCopy(const FAngelscriptTypeUsage& Usage) const override { return false; }
	bool CanCompare(const FAngelscriptTypeUsage& Usage) const override { return false; }

	bool CanConstruct(const FAngelscriptTypeUsage& Usage) const override { return true; }
	bool NeedConstruct(const FAngelscriptTypeUsage& Usage) const override { return false; }

	bool CanDestruct(const FAngelscriptTypeUsage& Usage) const override { return true; }
	bool NeedDestruct(const FAngelscriptTypeUsage& Usage) const override { return false; }

	int32 GetValueSize(const FAngelscriptTypeUsage& Usage) const override
	{
		return sizeof(FSparseDelegate);
	}

	int32 GetValueAlignment(const FAngelscriptTypeUsage& Usage) const
	{
		return alignof(FSparseDelegate);
	}
};

void DeclareSparseDelegate(USparseDelegateFunction* Function)
{
	FString Decl = CreateAngelscriptNameForDelegate(Function);

	FAngelscriptType::Register(MakeShared<FScriptSparseDelegateType>(Decl, Function));

	auto Delegate_ = FAngelscriptBinds::ValueClass<FSparseDelegate>(Decl, FBindFlags());
	Delegate_.Constructor("void f()", [](FSparseDelegate* Delegate)
	{
		new(Delegate) FSparseDelegate();
	});

	Delegate_.Destructor("void f()", [](FSparseDelegate* Delegate)
	{
		Delegate->~FSparseDelegate();
	});
}

void AddSparseDelegateUFunction(FSparseDelegate* Delegate, UObject* InObject, const FName& InFunctionName)
{
	if (InObject == nullptr)
	{
		FAngelscriptManager::Throw("Null object passed to BindUFunction.");
		return;
	}

	UFunction* CallFunction = InObject->FindFunction(InFunctionName);
	if (CallFunction == nullptr)
	{
		FAngelscriptManager::Throw("Could not find function with this name. Is it declared UFUNCTION()?");
		return;
	}

	FDelegateOps* Ops = FAngelscriptManager::GetCurrentFunctionUserData<FDelegateOps>();
	if (!CallFunction->IsSignatureCompatibleWith(Ops->SignatureFunction))
	{
		FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
			*GetSignatureStringForFunction(Ops->SignatureFunction), *GetSignatureStringForFunction(CallFunction));
		FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
		return;
	}

	FScriptDelegate InnerDelegate;
	InnerDelegate.BindUFunction(InObject, InFunctionName);

	USparseDelegateFunction* SparseDelegateFunc = CastChecked<USparseDelegateFunction>(Ops->SignatureFunction);
	UObject* OwningObject = FSparseDelegateStorage::ResolveSparseOwner(*Delegate, SparseDelegateFunc->OwningClassName, SparseDelegateFunc->DelegateName);

	Delegate->__Internal_AddUnique(OwningObject, SparseDelegateFunc->DelegateName, InnerDelegate);
}

void DeclareSparseDelegateOperations(USparseDelegateFunction* Function)
{
	FDelegateOps* Ops = new FDelegateOps;
	Ops->SignatureFunction = Function;

	FString Decl = CreateAngelscriptNameForDelegate(Function);

	auto Delegate_ = FAngelscriptBinds::ExistingClass(Decl);

	Delegate_.Method("bool IsBound() const", [](FSparseDelegate* Delegate)
	{
		return Delegate->IsBound();
	});

	Delegate_.Method("void Clear()", [](FSparseDelegate* Delegate)
	{
		FDelegateOps* Ops = FAngelscriptManager::GetCurrentFunctionUserData<FDelegateOps>();

		USparseDelegateFunction* SparseDelegateFunc = CastChecked<USparseDelegateFunction>(Ops->SignatureFunction);
		UObject* OwningObject = FSparseDelegateStorage::ResolveSparseOwner(*Delegate, SparseDelegateFunc->OwningClassName, SparseDelegateFunc->DelegateName);

		Delegate->__Internal_Clear(OwningObject, SparseDelegateFunc->DelegateName);
	}, Ops);

	Delegate_.Method("void AddUFunction(UObject Object, const FName& FunctionName)", AddSparseDelegateUFunction, Ops);

	Delegate_.Method("void Unbind(UObject Object, const FName& FunctionName)",
	[](FSparseDelegate* Delegate, UObject* Object, const FName& InFunctionName)
	{
		FDelegateOps* Ops = FAngelscriptManager::GetCurrentFunctionUserData<FDelegateOps>();

		FScriptDelegate InnerDelegate;
		InnerDelegate.BindUFunction(Object, InFunctionName);

		USparseDelegateFunction* SparseDelegateFunc = CastChecked<USparseDelegateFunction>(Ops->SignatureFunction);
		UObject* OwningObject = FSparseDelegateStorage::ResolveSparseOwner(*Delegate, SparseDelegateFunc->OwningClassName, SparseDelegateFunc->DelegateName);

		Delegate->__Internal_Remove(OwningObject, SparseDelegateFunc->DelegateName, InnerDelegate);

	}, Ops);

	Delegate_.Method("void UnbindObject(UObject Object)",
	[](FSparseDelegate* Delegate, UObject* Object, const FName& InFunctionName)
	{
		FDelegateOps* Ops = FAngelscriptManager::GetCurrentFunctionUserData<FDelegateOps>();

		USparseDelegateFunction* SparseDelegateFunc = CastChecked<USparseDelegateFunction>(Ops->SignatureFunction);
		UObject* OwningObject = FSparseDelegateStorage::ResolveSparseOwner(*Delegate, SparseDelegateFunc->OwningClassName, SparseDelegateFunc->DelegateName);

		FSparseDelegateStorage::RemoveAll(OwningObject, SparseDelegateFunc->DelegateName, Object);
	}, Ops);
}

FAngelscriptBinds::FBind Bind_Delegate_Declarations(FAngelscriptBinds::EOrder::Early, []
{
	FAngelscriptScopeTimer Timer(TEXT("delegate declarations"));

	auto DelegateInternal = MakeShared<FScriptDelegateType>();
	FAngelscriptType::SetScriptDelegate(DelegateInternal);
	FAngelscriptType::Register(DelegateInternal);

	auto MulticastInternal = MakeShared<FMulticastScriptDelegateType>();
	FAngelscriptType::SetScriptMulticastDelegate(MulticastInternal);
	FAngelscriptType::Register(MulticastInternal);

	for (UDelegateFunction* Function : TObjectRange<UDelegateFunction>())
	{
		if (!Function->HasAnyFunctionFlags(FUNC_MulticastDelegate))
			DeclareDelegate(Function);
		else if (auto* SparseFunction = Cast<USparseDelegateFunction>(Function))
			DeclareSparseDelegate(SparseFunction);
		else 
			DeclareMulticastDelegate(Function);
	}

	FAngelscriptType::RegisterTypeFinder([](UProperty* Property, FAngelscriptTypeUsage& Usage) -> bool
	{
		UDelegateProperty* DelegateProperty = Cast<UDelegateProperty>(Property);
		if (DelegateProperty == nullptr)
			return false;

		auto Type = FAngelscriptType::GetByData(DelegateProperty->SignatureFunction);
		if (Type.IsValid())
		{
			Usage.Type = Type;
			return true;
		}

		return false;
	});

	FAngelscriptType::RegisterTypeFinder([](UProperty* Property, FAngelscriptTypeUsage& Usage) -> bool
	{
		UMulticastDelegateProperty* DelegateProperty = Cast<UMulticastDelegateProperty>(Property);
		if (DelegateProperty == nullptr)
			return false;

		auto Type = FAngelscriptType::GetByData(DelegateProperty->SignatureFunction);
		if (Type.IsValid())
		{
			Usage.Type = Type;
			return true;
		}

		return false;
	});

	FBindFlags BindFlags;
	BindFlags.ExtraFlags = asOBJ_APP_CLASS_ALLINTS;

	auto Delegate_ = FAngelscriptBinds::ValueClass<FScriptDelegate>("_FScriptDelegate", BindFlags);
	Delegate_.Constructor("void f()", [](FScriptDelegate* Delegate)
	{
		new(Delegate) FScriptDelegate();
	});

	Delegate_.Destructor("void f()", [](FScriptDelegate* Delegate)
	{
		Delegate->~FScriptDelegate();
	});

	Delegate_.Constructor("void f(const _FScriptDelegate& Other)",
	[](FScriptDelegate* Delegate, FScriptDelegate* Other)
	{
		new(Delegate) FScriptDelegate(*Other);
	});

	Delegate_.Method("_FScriptDelegate& opAssign(const _FScriptDelegate& Other)",
	[](FScriptDelegate* Delegate, FScriptDelegate* Other)
	{
		*Delegate = *Other;
	});

	Delegate_.Method("bool IsBound() const",
	[](FScriptDelegate* Delegate)
	{
		return Delegate->IsBound();
	});
	SCRIPT_NATIVE_DELEGATE_ISBOUND();

	Delegate_.Method("void Clear()",
	[](FScriptDelegate* Delegate)
	{
		Delegate->Clear();
	});

	auto MulticastDelegate_ = FAngelscriptBinds::ValueClass<FMulticastScriptDelegate>("_FMulticastScriptDelegate", FBindFlags());
	MulticastDelegate_.Constructor("void f()", [](FMulticastScriptDelegate* Delegate)
	{
		new(Delegate) FMulticastScriptDelegate();
	});


	MulticastDelegate_.Destructor("void f()", [](FMulticastScriptDelegate* Delegate)
	{
		Delegate->~FMulticastScriptDelegate();
	});

	MulticastDelegate_.Constructor("void f(const _FMulticastScriptDelegate& Other)",
	[](FMulticastScriptDelegate* Delegate, FMulticastScriptDelegate* Other)
	{
		new(Delegate) FMulticastScriptDelegate(*Other);
	});

	MulticastDelegate_.Method("_FMulticastScriptDelegate& opAssign(const _FMulticastScriptDelegate& Other)",
	[](FMulticastScriptDelegate* Delegate, FMulticastScriptDelegate* Other)
	{
		*Delegate = *Other;
	});

	MulticastDelegate_.Method("bool IsBound() const",
	[](FMulticastScriptDelegate* Delegate)
	{
		return Delegate->IsBound();
	});
	SCRIPT_NATIVE_MULTICAST_ISBOUND();

	MulticastDelegate_.Method("void Clear()",
	[](FMulticastScriptDelegate* Delegate)
	{
		Delegate->Clear();
	});
});

FAngelscriptBinds::FBind Bind_Delegates(FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptScopeTimer Timer(TEXT("delegate bindings"));

	for (UDelegateFunction* Function : TObjectRange<UDelegateFunction>())
	{
		if (!Function->HasAnyFunctionFlags(FUNC_MulticastDelegate))
			DeclareDelegateOperations(Function);
		else if (auto* SparseFunction = Cast<USparseDelegateFunction>(Function))
			DeclareSparseDelegateOperations(SparseFunction);
		else
			DeclareMulticastDelegateOperations(Function);
	}

	// A way to look up the delegate signature from an arbitrary script delegate type,
	// this is used by auto-generated code to bind to generic script delegates.
	FAngelscriptBinds::BindGlobalFunction("UDelegateFunction __DelegateSignature(?&)",
	[](void* Ptr, int TypeId)
	{
		asITypeInfo* Type = FAngelscriptManager::Get().Engine->GetTypeInfoById(TypeId);
		check(Type);
		check(Type->GetFlags() & asOBJ_VALUE);
		return Type->GetUserData();
	});

	auto MulticastDelegate_ = FAngelscriptBinds::ExistingClass("_FMulticastScriptDelegate");
	MulticastDelegate_.Method("void AddUFunction(const UObject Object, const FName& FunctionName, UDelegateFunction Signature)",
	[](FMulticastScriptDelegate* Delegate, UObject* InObject, const FName& InFunctionName, UDelegateFunction* Signature)
	{
		if (InObject == nullptr)
		{
			FAngelscriptManager::Throw("Null object passed to AddUFunction.");
			return;
		}

		if (Signature == nullptr)
		{
			FAngelscriptManager::Throw("Null signature passed to AddUFunction.");
			return;
		}

		UFunction* CallFunction = InObject->FindFunction(InFunctionName);
		if (CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find function in object with this name. Is it declared UFUNCTION()?");
			return;
		}

		if (!CallFunction->IsSignatureCompatibleWith(Signature))
		{
			FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
				*GetSignatureStringForFunction(Signature), *GetSignatureStringForFunction(CallFunction));
			FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
			return;
		}

		FScriptDelegate InnerDelegate;
		InnerDelegate.BindUFunction(InObject, InFunctionName);

		Delegate->AddUnique(InnerDelegate);
	});

	MulticastDelegate_.Method("void AddUFunction(const FName& FunctionName, UDelegateFunction Signature)",
	[](FMulticastScriptDelegate* Delegate, const FName& InFunctionName, UDelegateFunction* Signature)
	{
		if (Signature == nullptr)
		{
			FAngelscriptManager::Throw("Null signature passed to AddUFunction.");
			return;
		}

		auto* Global = FAngelscriptManager::Get().FindGlobalFunction(InFunctionName, true);
		if (Global == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		UObject* InObject = Global->Object.Get();
		UFunction* CallFunction = Global->Function.Get();
		if (InObject == nullptr || CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		if (!CallFunction->IsSignatureCompatibleWith(Signature))
		{
			FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
				*GetSignatureStringForFunction(Signature), *GetSignatureStringForFunction(CallFunction));
			FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
			return;
		}

		FScriptDelegate InnerDelegate;
		InnerDelegate.BindUFunction(InObject, InFunctionName);

		Delegate->AddUnique(InnerDelegate);
	});

	MulticastDelegate_.Method("void Unbind(UObject Object, const FName& FunctionName)",
	[](FMulticastScriptDelegate* Delegate, UObject* Object, const FName& InFunctionName)
	{
		Delegate->Remove(Object, InFunctionName);
	});

	MulticastDelegate_.Method("void UnbindObject(UObject Object)",
	[](FMulticastScriptDelegate* Delegate, UObject* Object, const FName& InFunctionName)
	{
		Delegate->RemoveAll(Object);
	});

	auto Delegate_ = FAngelscriptBinds::ExistingClass("_FScriptDelegate");
	Delegate_.Method("void BindUFunction(UObject Object, const FName& FunctionName, UDelegateFunction Signature)",
	[](FScriptDelegate* Delegate, UObject* InObject, const FName& InFunctionName, UDelegateFunction* Signature)
	{
		if (InObject == nullptr)
		{
			FAngelscriptManager::Throw("Null object passed to BindUFunction.");
			return;
		}

		if (Signature == nullptr)
		{
			FAngelscriptManager::Throw("Null signature passed to BindUFunction.");
			return;
		}

		UFunction* CallFunction = InObject->FindFunction(InFunctionName);
		if (CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find function in object with this name. Is it declared UFUNCTION()?");
			return;
		}

		if (!CallFunction->IsSignatureCompatibleWith(Signature))
		{
			FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
				*GetSignatureStringForFunction(Signature), *GetSignatureStringForFunction(CallFunction));
			FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
			return;
		}

		Delegate->BindUFunction(InObject, InFunctionName);
	});

	Delegate_.Constructor("void f(UObject Object, const FName& FunctionName, UDelegateFunction Signature)",
	[](FScriptDelegate* Delegate, UObject* InObject, const FName& InFunctionName, UDelegateFunction* Signature)
	{
		new(Delegate) FScriptDelegate();

		if (InObject == nullptr)
		{
			FAngelscriptManager::Throw("Null object passed to BindUFunction.");
			return;
		}

		if (Signature == nullptr)
		{
			FAngelscriptManager::Throw("Null signature passed to BindUFunction.");
			return;
		}

		UFunction* CallFunction = InObject->FindFunction(InFunctionName);
		if (CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find function in object with this name. Is it declared UFUNCTION()?");
			return;
		}

		if (!CallFunction->IsSignatureCompatibleWith(Signature))
		{
			FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
				*GetSignatureStringForFunction(Signature), *GetSignatureStringForFunction(CallFunction));
			FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
			return;
		}

		Delegate->BindUFunction(InObject, InFunctionName);
	});

	Delegate_.Method("void BindUFunction(const FName& FunctionName, UDelegateFunction Signature)",
	[](FScriptDelegate* Delegate, const FName& InFunctionName, UDelegateFunction* Signature)
	{
		if (Signature == nullptr)
		{
			FAngelscriptManager::Throw("Null signature passed to BindUFunction.");
			return;
		}

		auto* Global = FAngelscriptManager::Get().FindGlobalFunction(InFunctionName, true);
		if (Global == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		UObject* InObject = Global->Object.Get();
		UFunction* CallFunction = Global->Function.Get();
		if (InObject == nullptr || CallFunction == nullptr)
		{
			FAngelscriptManager::Throw("Could not find global function with this name.");
			return;
		}

		if (!CallFunction->IsSignatureCompatibleWith(Signature))
		{
			FString Message = FString::Printf(TEXT("Specified function is not compatible with delegate function.\n\nDelegate: %s\n\nAttempted Bind: %s"),
				*GetSignatureStringForFunction(Signature), *GetSignatureStringForFunction(CallFunction));
			FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Message));
			return;
		}

		Delegate->BindUFunction(InObject, InFunctionName);
	});

	Delegate_.Method("UObject GetUObject() const", [](FScriptDelegate* Delegate)
	{
		return Delegate->GetUObject();
	});

	Delegate_.Method("FName GetFunctionName() const", [](FScriptDelegate* Delegate)
	{
		return Delegate->GetFunctionName();
	});
});
