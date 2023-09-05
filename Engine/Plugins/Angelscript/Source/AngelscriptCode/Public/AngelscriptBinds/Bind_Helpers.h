#pragma once
#include "CoreMinimal.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

struct ANGELSCRIPTCODE_API FAngelscriptBindHelpers
{
	static UObject* GetObjectFromProperty(void* Container, asCScriptFunction* Function)
	{
		auto* Prop = (FProperty*)Function->userData;
		return *(UObject**)Prop->ContainerPtrToValuePtr<void>(Container);
	}

	static UObject* GetUnresolvedObjectFromProperty(void* Container, asCScriptFunction* Function)
	{
		auto* Prop = (FProperty*)Function->userData;
		return ((FObjectPtr*)Prop->ContainerPtrToValuePtr<void>(Container))->Get();
	}

	static void* GetValueFromProperty(void* Container, asCScriptFunction* Function)
	{
		auto* Prop = (FProperty*)Function->userData;
		return Prop->ContainerPtrToValuePtr<void>(Container);
	}

	static void SetObjectFromProperty(void* Container, asCScriptFunction* Function, UObject* NewValue)
	{
		auto* Prop = (FProperty*)Function->userData;
		Prop->CopySingleValue(Prop->ContainerPtrToValuePtr<void>(Container), &NewValue);
	}

	static void SetValueFromProperty(void* Container, asCScriptFunction* Function, void* NewValue)
	{
		auto* Prop = (FProperty*)Function->userData;
		Prop->CopySingleValue(Prop->ContainerPtrToValuePtr<void>(Container), NewValue);
	}

	static UClass* GetStaticClassFromClass(asCScriptFunction* Function)
	{
		return (UClass*)Function->userData;
	}

	static bool GetBoolFromProperty(void* Container, asCScriptFunction* Function)
	{
		auto* Prop = (FBoolProperty*)Function->userData;
		return Prop->GetPropertyValue_InContainer(Container);
	}

	static void SetBoolFromProperty(void* Container, asCScriptFunction* Function, bool Value)
	{
		auto* Prop = (FBoolProperty*)Function->userData;
		return Prop->SetPropertyValue_InContainer(Container, Value);
	}
};