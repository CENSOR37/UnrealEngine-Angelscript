#include "AngelscriptBinds.h"
#include "AngelscriptDocs.h"
#include "AngelscriptManager.h"
#include "ClassGenerator/ASClass.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

constexpr size_t SmallOptionalSize = 32;

struct alignas(FScriptArray) FScriptOptional
{
	explicit FScriptOptional()
	{
		FMemory::Memzero(this, sizeof(FScriptOptional));
	}

	void Destroy(bool bIsPrimitive)
	{
		if (!bIsPrimitive)
		{
			GetScriptArray().~FScriptArray();
		}
	}

	bool IsSet(bool bIsPrimitive)
	{
		return bIsPrimitive ? Storage.StackStorage.bIsSet : GetScriptArray().Num() > 0;
	}

	void* GetData(bool bIsPrimitive)
	{
		return bIsPrimitive ? &Storage.StackStorage.Data : GetScriptArray().GetData();
	}

	void PrepareSet(bool bIsPrimitive, int32 TypeSize, int32 Alignment)
	{
		if (IsSet(bIsPrimitive))
		{
			return;
		}

		if (bIsPrimitive)
		{
			Storage.StackStorage.bIsSet = true;
		}
		else
		{
			GetScriptArray().ResizeTo(1, TypeSize, Alignment);
			GetScriptArray().Add(1, TypeSize, Alignment);
		}
	}

	void FinishReset(bool bIsPrimitive, int32 TypeSize, int32 Alignment)
	{
		if (bIsPrimitive)
		{
			Storage.StackStorage.bIsSet = false;
		}
		else
		{
			GetScriptArray().Empty(1, TypeSize, Alignment);
		}
	}

	FScriptArray& GetScriptArray()
	{
		return reinterpret_cast<FScriptArray&>(*Storage.HeapStorage);
	}

private:
	union FStorage
	{
		struct
		{
			TAlignedBytes<SmallOptionalSize, 1> Data;
			bool bIsSet : 1;
		} StackStorage;

		int8_t HeapStorage[sizeof(FScriptArray)];
	} Storage;
};

struct ANGELSCRIPTCODE_API FOptionalOperations
{
	FOptionalOperations() {}

	explicit FOptionalOperations(const FAngelscriptTypeUsage& Usage)
	{
		bValid = Usage.IsValid() && Usage.CanConstruct() && Usage.CanDestruct() && Usage.CanCopy();

		if (!bValid)
		{
			return;
		}

		Type = Usage;
		bNeedConstruct = Usage.NeedConstruct();
		bNeedDestruct = Usage.NeedDestruct();
		bNeedCopy = Usage.NeedCopy();
		TypeSize = Usage.GetValueSize();
		Alignment = Usage.GetValueAlignment();
	}

	static FOptionalOperations* ValidateOptionalOperations(asITypeInfo* TemplateType, asCString* ErrorMessage)
	{
		if (FOptionalOperations* Ops = static_cast<FOptionalOperations*>(TemplateType->GetUserData()))
		{
			return Ops->bValid ? Ops : nullptr;
		}

		const FAngelscriptTypeUsage Type = FAngelscriptTypeUsage::FromTypeId(TemplateType->GetSubTypeId(0));

		if (!Type.CanBeTemplateSubType())
		{
			if (ErrorMessage != nullptr)
				*ErrorMessage = "Containers cannot be nested in other containers";
			return nullptr;
		}

		FOptionalOperations* Ops = new FOptionalOperations(Type);
		TemplateType->SetUserData(Ops);

		return Ops->bValid ? Ops : nullptr;
	}

	static bool DetermineIsPrimitive(const FAngelscriptTypeUsage& Type)
	{
		return !(Type.HasReferences()
				|| Type.GetValueSize() > SmallOptionalSize
				|| Type.GetValueAlignment() > alignof(FScriptArray));
	}

	static FORCEINLINE_DEBUGGABLE const FOptionalOperations& GetOperations()
	{
		asCScriptFunction* Function = static_cast<asCScriptFunction*>(asGetActiveFunction());
		check(Function != nullptr);
		check(Function->objectType->plainUserData != 0);
		return *reinterpret_cast<FOptionalOperations*>(Function->objectType->plainUserData);
	}

	FORCEINLINE_DEBUGGABLE void Set(FScriptOptional& Optional, void* Data) const
	{
		const bool bIsSet = Optional.IsSet(IsPrimitive());

		// Initialize the optional's memory and set it to "Set"
		Optional.PrepareSet(IsPrimitive(), TypeSize, Alignment);

		void* DestinationPtr = Optional.GetData(IsPrimitive());

		// We only need to construct our value if we weren't set previously.
		if (bNeedConstruct && !bIsSet)
		{
			Type.ConstructValue(DestinationPtr);
		}

		if (bNeedCopy)
		{
			Type.CopyValue(Data, DestinationPtr);
		}
		else
		{
			FMemory::Memcpy(DestinationPtr, Data, TypeSize);
		}

	}

	FORCEINLINE_DEBUGGABLE void* Get(FScriptOptional& Optional) const
	{
		if (!Optional.IsSet(IsPrimitive()))
		{
			FAngelscriptManager::Throw("Get() called on Optional when not set! Check the optional with IsSet() first.");
			return nullptr;
		}

		return Optional.GetData(IsPrimitive());
	}

	FORCEINLINE_DEBUGGABLE void Reset(FScriptOptional& Optional) const
	{
		if (!Optional.IsSet(IsPrimitive()))
		{
			return;
		}

		void* Data = Optional.GetData(IsPrimitive());

		if (bNeedDestruct)
		{
			Type.DestructValue(Data);
		}

		Optional.FinishReset(IsPrimitive(), TypeSize, Alignment);
	}

	FORCEINLINE_DEBUGGABLE const FAngelscriptTypeUsage& GetType() const
	{
		return Type;
	}

	// We need to lazily determine if we're a primitive type due to
	// not all reflection data being available at the time of ValidateOptionalOperations
	FORCEINLINE_DEBUGGABLE bool IsPrimitive() const
	{
		if (bIsPrimitive.IsSet())
		{
			return bIsPrimitive.GetValue();
		}

		bIsPrimitive = DetermineIsPrimitive(Type);
		return bIsPrimitive.GetValue();
	}

private:
	FAngelscriptTypeUsage Type;
	bool bNeedDestruct = false;
	bool bNeedConstruct = false;
	bool bNeedCopy = false;
	int32 TypeSize = 0;
	int32 Alignment = 0;
	mutable TOptional<bool> bIsPrimitive;

	bool bValid = false;
};

struct ANGELSCRIPTCODE_API FAngelscriptOptionalType final : FAngelscriptType
{
	virtual FString GetAngelscriptTypeName() const override
	{
		return TEXT("TOptional");
	}

	FOptionalOperations* GetOperationsFromUsage(const FAngelscriptTypeUsage& Usage) const
	{
		if (Usage.ScriptClass != nullptr)
		{
			return reinterpret_cast<FOptionalOperations*>(((asCObjectType*)Usage.ScriptClass)->plainUserData);
		}
		else
		{
			static FOptionalOperations LocalOperations;
			LocalOperations = FOptionalOperations(Usage);
			return &LocalOperations;
		}
	}

	virtual bool CanQueryPropertyType() const override { return false; }
	virtual bool CanBeTemplateSubType() const override { return false; }
	virtual bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override { return false; }
	virtual bool RequiresProperty(const FAngelscriptTypeUsage& Usage) const override { return false; }
	virtual bool MatchesProperty(const FAngelscriptTypeUsage& Usage, const FProperty* Property, EPropertyMatchType MatchType) const override { return false; }

	virtual bool HasReferences(const FAngelscriptTypeUsage& Usage) const override
	{
		return Usage.SubTypes.Num() == 1 && Usage.SubTypes[0].HasReferences();
	}

	void EmitReferenceInfo(const FAngelscriptTypeUsage& Usage, FGCReferenceParams& Params) const 
	{
		check(HasReferences(Usage));

		if (Usage.SubTypes[0].Type->IsObjectPointer())
		{
			Params.Class->EmitObjectReference(Params.AtOffset, Params.Names.Top(), GCRT_ArrayObject);
		}
		else
		{
			FGCStackSizeHelperScope StackScope(*Params.StackSizeHelper, nullptr);

			Params.Class->EmitObjectReference(Params.AtOffset, Params.Names.Top(), GCRT_ArrayStruct);

			Params.Class->ReferenceTokenStream.EmitStride(Usage.SubTypes[0].Type->GetValueSize(Usage.SubTypes[0]));
			const uint32 SkipIndexIndex = Params.Class->ReferenceTokenStream.EmitSkipIndexPlaceholder();

			FGCReferenceParams InnerParams = Params;
			InnerParams.AtOffset = 0;
			Usage.SubTypes[0].EmitReferenceInfo(InnerParams);

			const uint32 SkipIndex = Params.Class->ReferenceTokenStream.EmitReturn();
			Params.Class->ReferenceTokenStream.UpdateSkipIndexPlaceholder(SkipIndexIndex, SkipIndex);
		}
	}

	virtual bool CanCopy(const FAngelscriptTypeUsage& Usage) const override
	{
    	return Usage.SubTypes.Num() == 1 && Usage.SubTypes[0].CanCopy()
			&& Usage.SubTypes[0].CanConstruct() && Usage.SubTypes[0].CanDestruct();
    }

	virtual bool NeedCopy(const FAngelscriptTypeUsage& Usage) const override { return true; }

	virtual void CopyValue(const FAngelscriptTypeUsage& Usage, void* SourcePtr, void* DestinationPtr) const override
	{
		FScriptOptional& SourceOptional = *static_cast<FScriptOptional*>(SourcePtr);
		FScriptOptional& DestOptional = *static_cast<FScriptOptional*>(DestinationPtr);

		FOptionalOperations* Ops = GetOperationsFromUsage(Usage);
		if (Ops == nullptr)
			return;

		if (SourceOptional.IsSet(Ops->IsPrimitive()))
		{
			Ops->Set(DestOptional, Ops->Get(SourceOptional));
		}
		else
		{
			Ops->Reset(DestOptional);
		}
	}

	virtual bool CanConstruct(const FAngelscriptTypeUsage& Usage) const override
	{
		return Usage.SubTypes.Num() == 1;
	}

	virtual bool NeedConstruct(const FAngelscriptTypeUsage& Usage) const override { return true; }

	virtual void ConstructValue(const FAngelscriptTypeUsage& Usage, void* DestinationPtr) const override
	{
		new(DestinationPtr) FScriptOptional();
	}

	virtual bool CanDestruct(const FAngelscriptTypeUsage& Usage) const override
	{
		return Usage.SubTypes.Num() == 1 && Usage.SubTypes[0].CanDestruct();
	}

	virtual bool NeedDestruct(const FAngelscriptTypeUsage& Usage) const override { return true; }

	virtual void DestructValue(const FAngelscriptTypeUsage& Usage, void* DestinationPtr) const override
	{
		FScriptOptional& Optional = *static_cast<FScriptOptional*>(DestinationPtr);

		FOptionalOperations* Ops = GetOperationsFromUsage(Usage);
		if (Ops == nullptr)
			return;
		Ops->Reset(Optional);
		Optional.Destroy(Ops->IsPrimitive());
	}

	virtual int32 GetValueSize(const FAngelscriptTypeUsage& Usage) const override
	{
		return sizeof(FScriptOptional);
	}

	virtual int32 GetValueAlignment(const FAngelscriptTypeUsage& Usage) const override
	{
		return alignof(FScriptOptional);
	}

	virtual bool CanBeArgument(const FAngelscriptTypeUsage& Usage) const override { return false; }

	virtual void SetArgument(const FAngelscriptTypeUsage& Usage, int32 ArgumentIndex, class asIScriptContext* Context, struct FFrame& Stack, const FArgData& Data) const override
	{
		check(false);
	}

	virtual bool CanBeReturned(const FAngelscriptTypeUsage& Usage) const override { return true; }

	virtual void GetReturnValue(const FAngelscriptTypeUsage& Usage, class asIScriptContext* Context, void* Destination) const override
	{
		if (Usage.bIsReference)
		{
			*static_cast<void**>(Destination) = Context->GetReturnAddress();
		}
		else
		{
			if (void* ReturnedObject = Context->GetReturnObject())
			{
				CopyValue(Usage, ReturnedObject, Destination);
			}
		}
	}

	virtual bool GetDebuggerValue(const FAngelscriptTypeUsage& Usage, void* Address, struct FDebuggerValue& Value) const override
	{
		if (Usage.SubTypes.Num() != 1)
		{
			return false;
		}

		const FAngelscriptTypeUsage& SubType = Usage.SubTypes[0];
		FScriptOptional& Optional = Usage.ResolvePrimitive<FScriptOptional>(Address);

		Value.Usage = Usage;
		Value.Address = Address;
		Value.bHasMembers = true;
		Value.Type = Usage.GetAngelscriptDeclaration();

		if (!Optional.IsSet(FOptionalOperations::DetermineIsPrimitive(SubType)))
		{
			Value.Value = TEXT("Unset");
		}
		else
		{
			Value.Value = TEXT("Set");
		}

		return true;
	}

	virtual bool GetDebuggerScope(const FAngelscriptTypeUsage& Usage, void* Address, struct FDebuggerScope& Scope) const override
	{
		if (Usage.SubTypes.Num() != 1)
		{
			return false;
		}

		const FAngelscriptTypeUsage& SubType = Usage.SubTypes[0];
		FScriptOptional& Optional = Usage.ResolvePrimitive<FScriptOptional>(Address);

		const bool bIsPrimitive = FOptionalOperations::DetermineIsPrimitive(SubType);
		if (Optional.IsSet(bIsPrimitive))
		{
			void* Data = Optional.GetData(bIsPrimitive);

			FDebuggerValue Value;
			if (SubType.GetDebuggerValue(Data, Value))
			{
				Value.Name = TEXT("Value");
				Scope.Values.Add(MoveTemp(Value));
			}

			return true;
		}

		return false;
	}

	virtual bool GetDebuggerMember(const FAngelscriptTypeUsage& Usage, void* Address, const FString& Member, struct FDebuggerValue& Value) const override
	{
		if (Usage.SubTypes.Num() != 1)
		{
			return false;
		}

		const FAngelscriptTypeUsage& SubType = Usage.SubTypes[0];
		FScriptOptional& Optional = Usage.ResolvePrimitive<FScriptOptional>(Address);

		const bool bIsPrimitive = FOptionalOperations::DetermineIsPrimitive(SubType);

		check(Optional.IsSet(bIsPrimitive));
		check(Member == TEXT("Value"));

		void* Data = Optional.GetData(bIsPrimitive);

		if (SubType.GetDebuggerValue(Data, Value))
		{
			Value.Name = TEXT("Value");
			return true;
		}

		return false;
	}
};

FAngelscriptBinds::FBind Bind_TOptional(FAngelscriptBinds::EOrder::Early, []
{
	FAngelscriptType::Register(MakeShared<FAngelscriptOptionalType>());

	FBindFlags Flags;
	Flags.bTemplate = true;
	Flags.TemplateType = "<T>";
	auto TOptional_ = FAngelscriptBinds::ValueClass<FScriptOptional>("TOptional<class T>", Flags);

	TOptional_.Constructor("void f()", [](FScriptOptional* Address)
	{
		new(Address) FScriptOptional();
	});

	TOptional_.Constructor("void f(const T& Other)", [](FScriptOptional* Address, void* Other)
	{
		auto& Ops = FOptionalOperations::GetOperations();
		new(Address) FScriptOptional();
		Ops.Set(*Address, Other);
	});
	SCRIPT_BIND_DOCUMENTATION("Initialize the optional with a valid value.\n")

	TOptional_.Destructor("void f()", [](FScriptOptional& Optional)
	{
		auto& Ops = FOptionalOperations::GetOperations();
		Ops.Reset(Optional);
		Optional.Destroy(Ops.IsPrimitive());
	});

	TOptional_.TemplateCallback("bool f(int&in Type, int&out ErrorMessage)",
		[](asITypeInfo* TemplateType, asCString* ErrorMessage) -> bool
	{
		return FOptionalOperations::ValidateOptionalOperations(TemplateType, ErrorMessage) != nullptr;
	});

	TOptional_.Method("TOptional<T>& opAssign(const TOptional<T>& Other)", [](FScriptOptional& DestinationOptional, FScriptOptional& SourceOptional) -> FScriptOptional&
	{
		auto& Ops = FOptionalOperations::GetOperations();

		if (SourceOptional.IsSet(Ops.IsPrimitive()))
		{
			Ops.Set(DestinationOptional, Ops.Get(SourceOptional));
		}
		else
		{
			Ops.Reset(DestinationOptional);
		}

		return DestinationOptional;
	});

	TOptional_.Method("bool opEquals(const TOptional<T>& Other) const", [](FScriptOptional& A, FScriptOptional& B) -> bool
	{
		auto& Ops = FOptionalOperations::GetOperations();

		if (!Ops.GetType().CanCompare())
		{
			FAngelscriptManager::Throw("Cannot compare element type for equality.");
			return false;
		}

		const bool IsPrimitive = Ops.IsPrimitive();

		if (A.IsSet(IsPrimitive) != B.IsSet(IsPrimitive))
		{
			return false;
		}

		if (A.IsSet(IsPrimitive) && B.IsSet(IsPrimitive))
		{
			if (!Ops.GetType().IsValueEqual(Ops.Get(A), Ops.Get(B)))
			{
				return false;
			}
		}

		return true;
	});

	TOptional_.Method("bool IsSet() const", [](FScriptOptional& Optional) -> bool
	{
		auto& Ops = FOptionalOperations::GetOperations();
		return Optional.IsSet(Ops.IsPrimitive());
	});
	SCRIPT_BIND_DOCUMENTATION("Returns if the optional has a valid value. This must be true in order for Get() or GetValue() to be called.\n")

	TOptional_.Method("void Set(const T&in if_handle_then_const Value) const", [](FScriptOptional& Optional, void* Value)
	{
		auto& Ops = FOptionalOperations::GetOperations();
		Ops.Set(Optional, Value);
	});

	TOptional_.Method("const T& GetValue() const", [](FScriptOptional& Optional) -> void*
	{
		auto& Ops = FOptionalOperations::GetOperations();
		return Ops.Get(Optional);
	});
	SCRIPT_BIND_DOCUMENTATION("Gets a const reference to the optional's set value. IsSet() must return true for this function to be called.\n")

	TOptional_.Method("T& GetValue()", [](FScriptOptional& Optional) -> void*
	{
		auto& Ops = FOptionalOperations::GetOperations();
		return Ops.Get(Optional);
	});
	SCRIPT_BIND_DOCUMENTATION("Gets a non-const reference to the optional's set value. IsSet() must return true for this function to be called.\n")

	TOptional_.Method("const T& Get(const T& DefaultValue) const", [](FScriptOptional& Optional, void* DefaultValue) -> void*
	{
		auto& Ops = FOptionalOperations::GetOperations();
		return Optional.IsSet(Ops.IsPrimitive()) ? Ops.Get(Optional) : DefaultValue;
	});
	SCRIPT_BIND_DOCUMENTATION("If set returns the optional's set value, otherwise returns DefaultValue")

	TOptional_.Method("void Reset()", [](FScriptOptional& Optional)
	{
		auto& Ops = FOptionalOperations::GetOperations();
		Ops.Reset(Optional);
	});
	SCRIPT_BIND_DOCUMENTATION("Destruct the value inside the optional and unset it.\n")
});
