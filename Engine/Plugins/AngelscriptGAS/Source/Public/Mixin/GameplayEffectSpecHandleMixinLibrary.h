#pragma once

#include "CoreMinimal.h"

#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"

#include "GameplayEffectSpecHandleMixinLibrary.generated.h"

UCLASS(Meta = (ScriptMixin = "FGameplayEffectSpecHandle"))
class ANGELSCRIPTGAS_API UGameplayEffectSpecHandleMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static bool IsValid(const FGameplayEffectSpecHandle& Handle)
	{
		return Handle.IsValid();
	}

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FGameplayEffectSpec& GetSpec(FGameplayEffectSpecHandle& Handle)
	{
		ensureMsgf(Handle.Data.IsValid(), TEXT("FGameplayEffectSpecHandle contained invalid spec! Should never happen!"));
		return *Handle.Data.Get();
	}

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec", meta=(ScriptName="GetSpec"))
	static const FGameplayEffectSpec& GetSpec_Const(const FGameplayEffectSpecHandle& Handle)
	{
		ensureMsgf(Handle.Data.IsValid(), TEXT("FGameplayEffectSpecHandle contained invalid spec! Should never happen!"));
		return *Handle.Data.Get();
	}
};
