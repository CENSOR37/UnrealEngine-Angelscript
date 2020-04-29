#pragma once

#if WITH_EDITOR
#include "Editor.h"
#endif // WITH_EDITOR

#include "EditorStatics.generated.h"


/**
 * Creates an Editor:: namespace in script with static functions that
 * aren't exposed to Blueprint, and therefore not bound by Angelscript.
 */
UCLASS()
class UEditorStatics : public UObject
{
	GENERATED_BODY()

public:
	/** Returns the size (cm) of the current location grid selected in the editor */
	UFUNCTION(ScriptCallable)
	static float GetGridSize()
	{
#if WITH_EDITOR
		if (GEditor)
		{
			return GEditor->GetGridSize();
		}
#endif // WITH_EDITOR
		return 0.f;
	}
};
