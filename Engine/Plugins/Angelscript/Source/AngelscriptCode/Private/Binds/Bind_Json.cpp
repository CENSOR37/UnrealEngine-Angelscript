#include "Dom/JsonValue.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

struct FJsonValueContainer
{
	TSharedPtr<FJsonValue> Value;

	EJson GetType() const
	{
		if (Value.IsValid())
			return Value->Type;
		else
			return EJson::None;
	}

	bool TryGetNumberD(double& OutNumber) const
	{
		if (Value.IsValid())
			return Value->TryGetNumber(OutNumber);
		else
			return false;
	}

	bool TryGetNumberF(float& OutNumber) const
	{
		if (Value.IsValid())
			return Value->TryGetNumber(OutNumber);
		else
			return false;
	}

	bool TryGetNumberI(int32& OutNumber) const
	{
		if (Value.IsValid())
			return Value->TryGetNumber(OutNumber);
		else
			return false;
	}

	bool TryGetNumberI64(int64& OutNumber) const
	{
		if (Value.IsValid())
			return Value->TryGetNumber(OutNumber);
		else
			return false;
	}

	bool TryGetString(FString& OutString) const
	{
		if (Value.IsValid())
			return Value->TryGetString(OutString);
		else
			return false;
	}

	bool TryGetBool(bool& OutBool) const
	{
		if (Value.IsValid())
			return Value->TryGetBool(OutBool);
		else
			return false;
	}

	bool TryGetArray(struct FJsonValueArrayContainer& OutArray) const;

	bool TryGetObject(struct FJsonObjectContainer& Object) const;

	bool IsNull() const
	{
		if (Value.IsValid())
			return Value->Type == EJson::Null || Value->Type == EJson::None;
		else
			return false;
	}

};

struct FJsonObjectContainer
{
	TSharedPtr<FJsonObject> JsonObject;

	bool IsValid() const
	{
		return JsonObject.IsValid();
	}

	bool HasField(const FString& FieldName) const
	{
		return JsonObject.IsValid() && JsonObject->HasField(FieldName);
	}

	void SetStringField(const FString& FieldName, const FString& StringValue)
	{
		if (JsonObject.IsValid())
		{
			JsonObject->SetStringField(FieldName, StringValue);
		}
	}

	void SetNumberField(const FString& FieldName, double Number)
	{
		if (JsonObject.IsValid())
		{
			JsonObject->SetNumberField(FieldName, Number);
		}
	}

	void SetField(const FString& FieldName, const FJsonValueContainer& Value)
	{
		if (JsonObject.IsValid())
		{
			JsonObject->SetField(FieldName, Value.Value);
		}
	}

	// TODO : expand FJsonObjectContainer to support every field type create/access method
};

struct FJsonValueArrayContainer
{
	TArray<TSharedPtr<FJsonValue>> Array;

	void Empty()
	{
		Array.Empty();
	}

	void AddNull()
	{
		Array.Add(MakeShared<FJsonValueNull>());
	}

	void AddString(const FString& Str)
	{
		Array.Add(MakeShared<FJsonValueString>(Str));
	}

	void AddNumberInt(int32 I)
	{
		Array.Add(MakeShared<FJsonValueNumber>(I));
	}

	void AddNumberDouble(double D)
	{
		Array.Add(MakeShared<FJsonValueNumber>(D));
	}

	void AddBoolean(bool B)
	{
		Array.Add(MakeShared<FJsonValueBoolean>(B));
	}

	void AddArray(const FJsonValueArrayContainer& ArrayValue)
	{
		Array.Add(MakeShared<FJsonValueArray>(ArrayValue.Array));
	}

	void AddObject(const FJsonObjectContainer& ObjectValue)
	{
		Array.Add(MakeShared<FJsonValueObject>(ObjectValue.JsonObject));
	}

	void AddValue(const FJsonValueContainer& Value)
	{
		Array.Add(Value.Value);
	}

	int32 Num() const
	{
		return Array.Num();
	}

	FJsonValueContainer GetValueAt(int32 Index) const
	{
		if (!Array.IsValidIndex(Index))
		{
			FAngelscriptManager::Throw("Array index is out of bounds");
			return {};
		}

		return { Array[Index] };
	}

	// TODO : expand FJsonValueArrayContainer to support every value create/access method

};

bool FJsonValueContainer::TryGetArray(FJsonValueArrayContainer& OutArray) const
{
	if (Value.IsValid())
	{
		const TArray<TSharedPtr<FJsonValue>>* ArrayValue;
		if (Value->TryGetArray(ArrayValue))
		{
			OutArray.Array = *ArrayValue;
			return true;
		}
	}
	return false;
}

bool FJsonValueContainer::TryGetObject(FJsonObjectContainer& Object) const
{
	if (Value.IsValid())
	{
		const TSharedPtr<FJsonObject>* ObjectValue;
		if (Value->TryGetObject(ObjectValue))
		{
			Object.JsonObject = *ObjectValue;
			return true;
		}
	}
	
	return false;
}


FAngelscriptBinds::FBind Bind_JsonClasses(FAngelscriptBinds::EOrder::Late, []
	{
		auto EJsonValueType = FAngelscriptBinds::Enum("EJsonType");
		EJsonValueType["None"] = EJson::None;
		EJsonValueType["Null"] = EJson::Null;
		EJsonValueType["String"] = EJson::String;
		EJsonValueType["Number"] = EJson::Number;
		EJsonValueType["Boolean"] = EJson::Boolean;
		EJsonValueType["Array"] = EJson::Array;
		EJsonValueType["Object"] = EJson::Object;

		auto JsonValue = FAngelscriptBinds::ValueClass<FJsonValueContainer>("FJsonValue", {});
		JsonValue.Constructor("void f()", [](FJsonValueContainer* Address)
			{
				new(Address) FJsonValueContainer();
			});
		JsonValue.Destructor("void f()", [](FJsonValueContainer& Obj)
			{
				Obj.~FJsonValueContainer();
			});
		JsonValue.Method("EJsonType GetType() const", &FJsonValueContainer::GetType);
		JsonValue.Method("bool TryGetNumber(double& OutNumber) const", &FJsonValueContainer::TryGetNumberD);
		JsonValue.Method("bool TryGetNumber(float& OutNumber) const", &FJsonValueContainer::TryGetNumberF);
		JsonValue.Method("bool TryGetNumber(int32& OutNumber) const", &FJsonValueContainer::TryGetNumberI);
		JsonValue.Method("bool TryGetNumber(int64& OutNumber) const", &FJsonValueContainer::TryGetNumberI64);
		JsonValue.Method("bool TryGetString(FString& OutString) const", &FJsonValueContainer::TryGetString);
		JsonValue.Method("bool TryGetBool(bool& OutBool) const", &FJsonValueContainer::TryGetBool);
		JsonValue.Method("bool IsNull() const", &FJsonValueContainer::IsNull);

		auto JsonValueArray = FAngelscriptBinds::ValueClass<FJsonValueArrayContainer>("FJsonArray", {});
		JsonValueArray.Constructor("void f()", [](FJsonValueArrayContainer* Address)
			{
				new(Address) FJsonValueArrayContainer();
			});
		JsonValueArray.Destructor("void f()", [](FJsonValueArrayContainer& Obj)
			{
				Obj.~FJsonValueArrayContainer();
			});
		JsonValueArray.Method("void Empty()", &FJsonValueArrayContainer::Empty);
		JsonValueArray.Method("void AddString(const FString& Str)", &FJsonValueArrayContainer::AddString);
		JsonValueArray.Method("void AddNumber(int32 I)", &FJsonValueArrayContainer::AddNumberInt);
		JsonValueArray.Method("void AddNumber(double D)", &FJsonValueArrayContainer::AddNumberDouble);
		JsonValueArray.Method("int32 Num() const", &FJsonValueArrayContainer::Num);
		JsonValueArray.Method("FJsonValue GetValueAt(int32 Index) const", &FJsonValueArrayContainer::GetValueAt);

		auto JsonObject = FAngelscriptBinds::ValueClass<FJsonObjectContainer>("FJsonObject", {});
		JsonObject.Constructor("void f(FJsonObject InObject)", [](FJsonObjectContainer* Address, const FJsonObjectContainer& InObject)
			{
				new(Address) FJsonObjectContainer();
				Address->JsonObject = InObject.JsonObject;
			});
		JsonObject.Constructor("void f()", [](FJsonObjectContainer* Address)
			{
				new(Address) FJsonObjectContainer();
				Address->JsonObject = MakeShared<FJsonObject>();
			});
		JsonObject.Destructor("void f()", [](FJsonObjectContainer& Obj)
			{
				Obj.~FJsonObjectContainer();
			});
		JsonObject.Method("bool HasField(const FString& FieldName) const", &FJsonObjectContainer::HasField);
		JsonObject.Method("bool TryGetObjectField(const FString& FieldName, FJsonObject& OutObject) const",
			[](const FJsonObjectContainer& Object, const FString& FieldName, FJsonObjectContainer& OutObject)
			{
				const TSharedPtr<FJsonObject> *ResultPtr;
				if (!Object.JsonObject.IsValid() || !Object.JsonObject->TryGetObjectField(FieldName, ResultPtr) || !ResultPtr)
				{
					return false;
				}
				OutObject.JsonObject =  *ResultPtr;
				return true;
			}
		);
		JsonObject.Method("bool TryGetArrayField(const FString& FieldName, FJsonArray& OutArray) const",
			[](const FJsonObjectContainer& Object, const FString&FieldName, FJsonValueArrayContainer& OutArray)
			{
				const TArray<TSharedPtr<FJsonValue>>* Array;
				if (!Object.JsonObject.IsValid() || !Object.JsonObject->TryGetArrayField(FieldName, Array))
					return false;
				OutArray.Array = *Array;
				return true;
			});
		JsonObject.Method("void SetStringField(const FString& FieldName, const FString& StringValue)", &FJsonObjectContainer::SetStringField);
		JsonObject.Method("void SetNumberField(const FString& FieldName, double Number)", &FJsonObjectContainer::SetNumberField);
		JsonObject.Method("void SetArrayField(const FString& FieldName, const FJsonArray& InArray)",
			[](FJsonObjectContainer* Object, const FString& FieldName, const FJsonValueArrayContainer& Array)
			{
				if (Object->JsonObject.IsValid())
				{
					Object->JsonObject->SetArrayField(FieldName, Array.Array);
				}
			});
		JsonObject.Method("void SetObjectField(const FString& FieldName, const FJsonObject& InObject)",
			[](FJsonObjectContainer* Object, const FString& FieldName, const FJsonObjectContainer& InObject)
			{
				if (Object->JsonObject.IsValid())
				{
					Object->JsonObject->SetObjectField(FieldName, InObject.JsonObject);
				}
			});
		JsonObject.Method("void EraseFieldValues()",
			[](FJsonObjectContainer* Object)
			{
				if (Object->JsonObject.IsValid())
				{
					Object->JsonObject->Values.Empty();
				}
			});
		JsonObject.Method("FJsonObject CreateObjectField(const FString& FieldName)",
			[](FJsonObjectContainer* Object, const FString& FieldName) -> FJsonObjectContainer
			{
				FJsonObjectContainer Result;
				if (Object->JsonObject.IsValid())
				{
					Result.JsonObject = MakeShared<FJsonObject>();
					Object->JsonObject->SetObjectField(FieldName, Result.JsonObject);
				}
				return Result;
			});
		JsonObject.Method("bool LoadFromString(const FString& JsonStr)",
			[](FJsonObjectContainer* Object, const FString& JsonStr) -> bool
			{
				if (Object->JsonObject.IsValid())
				{
					auto JsonReader = TJsonReaderFactory<>::Create(JsonStr);
					return FJsonSerializer::Deserialize(JsonReader, Object->JsonObject);
				}
				return false;
			});
		JsonObject.Method("FString SaveToString() const",
			[](FJsonObjectContainer* Object) -> FString
			{
				if (Object->JsonObject.IsValid())
				{
					FString Result;
					auto JsonWriter = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Result, 0);
					if (bool Success = FJsonSerializer::Serialize(Object->JsonObject.ToSharedRef(), JsonWriter, true))
						return Result;
				}
				return TEXT("");
			});
			
		// Binds that depend on arrays and objects for values
		JsonValue.Method("bool TryGetArray(FJsonArray& OutArray) const", &FJsonValueContainer::TryGetArray);
		JsonValue.Method("bool TryGetObject(FJsonObject& Object) const", &FJsonValueContainer::TryGetObject);

		{
			FAngelscriptBinds::FNamespace ns("Json");
			FAngelscriptBinds::BindGlobalFunction("FString ValueTypeToString(EJsonType T)",
				[](EJson T) -> FString
				{
					switch (T)
					{
					case EJson::None:
						return TEXT("None");
					case EJson::Null:
						return TEXT("Null");
					case EJson::String:
						return TEXT("String");
					case EJson::Number:
						return TEXT("Number");
					case EJson::Boolean:
						return TEXT("Boolean");
					case EJson::Array:
						return TEXT("Array");
					case EJson::Object:
						return TEXT("Object");
					default:
						return TEXT("<Invalid Type>");
					}
				});

			FAngelscriptBinds::BindGlobalFunction("FJsonObject ParseString(const FString& JsonStr)",
				[](const FString& JsonStr) -> FJsonObjectContainer
				{
					TSharedPtr<FJsonObject> ParsedObject = MakeShared<FJsonObject>();
					auto JsonReader = TJsonReaderFactory<>::Create(JsonStr);
					if (FJsonSerializer::Deserialize(JsonReader, ParsedObject))
						return { ParsedObject };
					else
						return { };
				});
		}
});
