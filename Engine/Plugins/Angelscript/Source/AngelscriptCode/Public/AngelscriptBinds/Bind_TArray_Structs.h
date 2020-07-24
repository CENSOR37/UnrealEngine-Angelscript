#pragma once
#include "CoreMinimal.h"
#include "Containers/ScriptArray.h"

struct ANGELSCRIPTCODE_API FArrayIterator
{
	FScriptArray* Array;
	uint32 Stride;
	uint32 Index;
	bool bCanProceed;

	FArrayIterator() {}
	FArrayIterator& operator=(const FArrayIterator& Other) = default;
};
