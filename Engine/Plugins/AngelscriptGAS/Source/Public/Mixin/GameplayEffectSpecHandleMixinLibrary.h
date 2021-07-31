#pragma once

#include "CoreMinimal.h"

#include "GameplayAbilities/Public/GameplayEffect.h"
#include "GameplayAbilities/Public/GameplayEffectTypes.h"

#include "GameplayEffectSpecHandleMixinLibrary.generated.h"

UCLASS(Meta = (ScriptMixin = "FGameplayEffectSpecHandle"))
class ANGELSCRIPTGAS_API UGameplayEffectSpecHandleMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static bool IsValid(FGameplayEffectSpecHandle& Handle)
	{
		return Handle.Data.IsValid();
	}

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FGameplayEffectSpec& GetSpec(FGameplayEffectSpecHandle& Handle)
	{
		ensureMsgf(Handle.Data.IsValid(), TEXT("FGameplayEffectSpecHandle contained invalid spec! Should never happen!"));
		return *Handle.Data.Get();
	}
};
