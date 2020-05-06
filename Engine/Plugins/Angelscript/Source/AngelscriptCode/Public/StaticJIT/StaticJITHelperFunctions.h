#pragma once
#include "CoreMinimal.h"

struct ANGELSCRIPTCODE_API FStaticJITHelperFunctions
{
	FORCEINLINE static bool FName_Equals(const FName& A, const FName& B)
	{
		return A == B;
	}
};
