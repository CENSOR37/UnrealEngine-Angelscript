#pragma once

#include "CoreMinimal.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayTag.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_NetworkSyncPoint.h"
#include "Abilities/GameplayAbility.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GameplayTasks/Classes/GameplayTask.h"

#include "AngelscriptAbilityTaskLibrary.generated.h"

UCLASS()
class ANGELSCRIPTGAS_API UAngelscriptAbilityTaskLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_PlayMontageAndWait* PlayMontageAndWait(UGameplayAbility* OwningAbility,	FName TaskInstanceName, UAnimMontage* MontageToPlay, float Rate = 1.f, FName StartSection = NAME_None, bool bStopWhenAbilityEnds = true, float AnimRootMotionTranslationScale = 1.f)
	{
		return UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(OwningAbility, TaskInstanceName, MontageToPlay, Rate, StartSection, bStopWhenAbilityEnds, AnimRootMotionTranslationScale);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayEvent* WaitGameplayEvent(UGameplayAbility* OwningAbility, FGameplayTag EventTag, AActor* OptionalExternalTarget = nullptr, bool OnlyTriggerOnce = false, bool OnlyMatchExact = true)		
	{
		return UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(OwningAbility, EventTag, OptionalExternalTarget, OnlyTriggerOnce, OnlyMatchExact);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitDelay* WaitDelay(UGameplayAbility* OwningAbility, float Time)
	{
		return UAbilityTask_WaitDelay::WaitDelay(OwningAbility, Time);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayTagAdded* WaitGameplayTagAdd(UGameplayAbility* OwningAbility, FGameplayTag Tag,	AActor* InOptionalExternalTarget = nullptr, bool OnlyTriggerOnce = false)
	{
		return UAbilityTask_WaitGameplayTagAdded::WaitGameplayTagAdd(OwningAbility, Tag, InOptionalExternalTarget, OnlyTriggerOnce);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_WaitGameplayTagRemoved* WaitGameplayTagRemove(UGameplayAbility* OwningAbility, FGameplayTag Tag, AActor* InOptionalExternalTarget = nullptr, bool OnlyTriggerOnce = false)
	{
		return UAbilityTask_WaitGameplayTagRemoved::WaitGameplayTagRemove(OwningAbility, Tag, InOptionalExternalTarget, OnlyTriggerOnce);
	}

	UFUNCTION(ScriptCallable, Category = "Ability|Tasks")
	static UAbilityTask_NetworkSyncPoint* WaitNetSync(UGameplayAbility* OwningAbility, EAbilityTaskNetSyncType SyncType)
	{
		return UAbilityTask_NetworkSyncPoint::WaitNetSync(OwningAbility, SyncType);
	}
};
