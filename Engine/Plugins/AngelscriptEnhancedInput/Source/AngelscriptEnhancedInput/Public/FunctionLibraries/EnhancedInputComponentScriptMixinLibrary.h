#pragma once
#include "CoreMinimal.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputComponentScriptMixinLibrary.generated.h"

/**
 * ScriptMixin library to bind functions on UEnhancedInputComponent
 * that are not BlueprintCallable by default.
 */
UCLASS(Meta = (ScriptMixin = "UEnhancedInputComponent"))
class UEnhancedInputComponentScriptMixinLibrary : public UObject
{
	GENERATED_BODY()

public:

	/**
	 * Binds a UInputAction assigned via UInputMappingContext to this component.
	 * When the TriggerEvent is triggered, FunctionName will be invoked on the Object
	 */
	UFUNCTION(ScriptCallable)
	static void BindAction(UEnhancedInputComponent* Component, const UInputAction* Action, ETriggerEvent TriggerEvent, UObject* Object, FName FunctionName)
	{
		Component->BindAction(Action, TriggerEvent, Object, FunctionName);
	}
};
