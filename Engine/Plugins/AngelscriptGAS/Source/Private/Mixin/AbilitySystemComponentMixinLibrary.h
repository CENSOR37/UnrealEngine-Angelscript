#pragma once

#include "CoreMinimal.h"

#include "GameplayAbilities/Public/AbilitySystemComponent.h"

#include "AbilitySystemComponentMixinLibrary.generated.h"

UCLASS(Meta = (ScriptMixin = "UAbilitySystemComponent"))
class ANGELSCRIPTGAS_API UAbilitySystemComponentMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void ExecuteGameplayCueWithEffectContext(UAbilitySystemComponent* AbilitySystemComponent, FGameplayTag GameplayCueTag, FGameplayEffectContextHandle EffectContext)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->ExecuteGameplayCue(GameplayCueTag, EffectContext);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void ExecuteGameplayCueWithParameters(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->ExecuteGameplayCue(GameplayCueTag, GameplayCueParameters);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void AddGameplayCueWithEffectContext(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, FGameplayEffectContextHandle EffectContext)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->AddGameplayCue(GameplayCueTag, EffectContext);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void AddGameplayCueWithParameters(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->AddGameplayCue(GameplayCueTag, GameplayCueParameters);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void RemoveGameplayCue(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->RemoveGameplayCue(GameplayCueTag);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void RemoveAllGameplayCues(UAbilitySystemComponent* AbilitySystemComponent)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->RemoveAllGameplayCues();
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void InitDefaultGameplayCueParameters(UAbilitySystemComponent* AbilitySystemComponent, FGameplayCueParameters& Parameters)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->InitDefaultGameplayCueParameters(Parameters);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void AddLooseGameplayTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag& GameplayTag, int32 Count = 1)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->AddLooseGameplayTag(GameplayTag, Count);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void AddLooseGameplayTags(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& GameplayTags, int32 Count = 1)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->AddLooseGameplayTags(GameplayTags, Count);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void RemoveLooseGameplayTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag& GameplayTag, int32 Count = 1)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(GameplayTag, Count);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void RemoveLooseGameplayTags(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& GameplayTags, int32 Count = 1)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->RemoveLooseGameplayTags(GameplayTags, Count);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void GetOwnedGameplayTags(const UAbilitySystemComponent* AbilitySystemComponent, FGameplayTagContainer& TagContainer)
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->GetOwnedGameplayTags(TagContainer);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static bool AreAbilityTagsBlocked(const UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& Tags)
	{
		if (AbilitySystemComponent)
		{
			return AbilitySystemComponent->AreAbilityTagsBlocked(Tags);
		}
		return false;
	}
};
