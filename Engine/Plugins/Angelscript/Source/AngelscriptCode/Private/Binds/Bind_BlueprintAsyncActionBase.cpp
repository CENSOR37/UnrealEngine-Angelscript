#include "AngelscriptBinds.h"
#include "Kismet/BlueprintAsyncActionBase.h"

#if WITH_EDITORONLY_DATA
AS_FORCE_LINK const FAngelscriptBinds::FBind Bind_BlueprintAsyncActionBase(FAngelscriptBinds::EOrder::Normal, []
{
    // ReSharper disable once CppUE4CodingStandardNamingViolationWarning
    static const FName NAME_Function_BlueprintInternalUseOnly("BlueprintInternalUseOnly");

    // Specifically allow "Activate" function to be called
    if (const UClass* Class = UClass::TryFindTypeSlow<UClass>(FStringView(TEXT("/Script/Engine.BlueprintAsyncActionBase"))))
    {
        if (UFunction* Function = Class->FindFunctionByName("Activate"); Function && Function->HasMetaData(NAME_Function_BlueprintInternalUseOnly))
        {
            Function->RemoveMetaData(NAME_Function_BlueprintInternalUseOnly);            
        }
    }

    // Specifically allow static functions that create tasks to be called
    for (TObjectIterator<UClass> It; It; ++It)
    {
        // Skip non-async actions
        UClass* Class = *It;
        if (!Class->IsChildOf<UBlueprintAsyncActionBase>())
            continue;

        // Iterate function map, and remove internal use flag
        TArray<TObjectPtr<UFunction>> Functions;
        Class->GetFunctionMap().GenerateValueArray(Functions);
        for (UFunction* Function : Functions)
        {
            // We can skip anything that isn't marked as static
            if (!Function->HasAnyFunctionFlags(FUNC_Static))
                continue;

            // We can skip anything that isn't marked as blueprint internal use only
            if (!Function->HasMetaData(NAME_Function_BlueprintInternalUseOnly))
                continue;

            // We can skip anything without a return value
            const FProperty* ReturnProperty = Function->GetReturnProperty();
            if (!ReturnProperty)
                continue;

            // We can skip anything without an object return value that is not the same type as our class
            const FObjectProperty* ObjectProperty = CastField<FObjectProperty>(ReturnProperty);
            if (!ObjectProperty || !ObjectProperty->PropertyClass->IsChildOf(Class))
                continue;

            // Finally remove the flag, sorry in advance to blueprint users
            Function->RemoveMetaData(NAME_Function_BlueprintInternalUseOnly);
        }
    }
});
#endif