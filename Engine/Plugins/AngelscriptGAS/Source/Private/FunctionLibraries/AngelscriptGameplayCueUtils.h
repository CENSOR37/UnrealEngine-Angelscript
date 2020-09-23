#pragma once

#include "CoreMinimal.h"

#include "GameplayAbilities/Public/AbilitySystemGlobals.h"
#include "GameplayAbilities/Public/GameplayCueManager.h"

#include "AngelscriptGameplayCueUtils.generated.h"

UCLASS()
class ANGELSCRIPTGAS_API UAngelscriptGameplayCueUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Angelscript|Gameplay Cues")
	static void AddLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters)
	{
		if (TargetActor && UAbilitySystemGlobals::Get().GetGameplayCueManager())
		{
			UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::OnActive, Parameters);
			// Because if we don't call WhileActive UE4 won't treat the GC as fully handled and the cleanup won't run
			UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::WhileActive, Parameters);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Angelscript|Gameplay Cues")
	static void RemoveLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters)
	{
		if (TargetActor && UAbilitySystemGlobals::Get().GetGameplayCueManager())
		{
			UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::Removed, Parameters);
		}
	}

	UFUNCTION(BlueprintCallable, Category = "Angelscript|Gameplay Cues")
	static void ExecuteLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters)
	{
		if (TargetActor && UAbilitySystemGlobals::Get().GetGameplayCueManager())
		{
			UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::Executed, Parameters);
		}
	}
};
