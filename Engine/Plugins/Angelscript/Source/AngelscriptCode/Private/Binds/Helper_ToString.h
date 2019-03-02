#pragma once
#include "CoreMinimal.h"

struct FToStringHelper
{
	typedef void(*FToStringFunction)(void*, FString&);

	template<typename T>
	static void Register(const FString& TypeName, T ToString, bool bImplicitConversion = false)
	{
		Register(TypeName, (FToStringFunction)ToString, bImplicitConversion);
	}

	static void Register(const FString& TypeName, FToStringFunction ToString, bool bImplicitConversion = false);
};