#pragma once

#include "Editor.h"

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
		if (GEditor)
		{
			return GEditor->GetGridSize();
		}
		return 0.f;
	}

	UFUNCTION(ScriptCallable)
	static bool IsPlaying()
	{
		if (GEditor)
		{
			return (GEditor->PlayWorld || GIsPlayInEditorWorld);
		}
		return false;
	}
};
