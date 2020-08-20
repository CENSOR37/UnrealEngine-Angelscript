#pragma once

#include "CoreMinimal.h"

#include "AngelscriptAttributeSet.h"

#include "AbilitySystemComponent.h"
#include "GameplayAbilities/Public/AttributeSet.h"
#include "GameplayAbilities/Public/Abilities/GameplayAbilityTypes.h"
#include "GameplayTagContainer.h"
#include "GameplayEffectTypes.h"
#include "Runtime/Engine/Classes/Kismet/BlueprintFunctionLibrary.h"

#include "AngelscriptAbilitySystemUtils.generated.h"

/************************************************************************/
/* Mixin                                                                */
/************************************************************************/
UCLASS(Meta = (ScriptMixin = "FAngelscriptGameplayAttributeData"))
class ANGELSCRIPTGAS_API UAngelscriptGameplayAttributeDataMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ability System")
	static void Initialize(FAngelscriptGameplayAttributeData& Data, float InitialData)
	{
		Data.SetBaseValue(InitialData);
		Data.SetCurrentValue(InitialData);
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System")
	void SetCurrentValue(FAngelscriptGameplayAttributeData& Data, float NewValue)
	{
		Data.SetCurrentValue(NewValue);
	}

	UFUNCTION(BlueprintCallable, Category = "Ability System")
	void SetBaseValue(FAngelscriptGameplayAttributeData& Data, float NewValue)
	{
		Data.SetBaseValue(NewValue);
	}

	UFUNCTION(BlueprintPure, Category = "Ability System")
	float GetBaseValue(FAngelscriptGameplayAttributeData& Data)
	{
		return Data.GetBaseValue();
	}

	UFUNCTION(BlueprintPure, Category = "Ability System")
	float GetCurrentValue(FAngelscriptGameplayAttributeData& Data)
	{
		return Data.GetCurrentValue();
	}
};

UCLASS(Meta = (ScriptMixin = "FGameplayEffectContextHandle"))
class ANGELSCRIPTGAS_API UGameplayEffectContextHandleLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void Clear(FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void AddInstigator(FGameplayEffectContextHandle& Handle, AActor* InInstigator, AActor* InEffectCauser);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void SetAbility(FGameplayEffectContextHandle& Handle, UGameplayAbility* InGameplayAbility);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void AddSourceObject(FGameplayEffectContextHandle& Handle, UObject* NewSourceObject);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void AddHitResult(FGameplayEffectContextHandle& Handle, const FHitResult& InHitResult, bool bReset);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void AddOrigin(FGameplayEffectContextHandle& Handle, FVector InOrigin);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void AddActors(FGameplayEffectContextHandle& Handle, const TArray<AActor*>& InActors, bool bReset);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static TArray<AActor*> GetActors(FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Context")
	static void GetOwnedGameplayTags(const FGameplayEffectContextHandle& Handle, FGameplayTagContainer& ActorTagContainer, FGameplayTagContainer& SpecTagContainer);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static bool IsValid(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static AActor* GetInstigator(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static int32 GetAbilityLevel(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static AActor* GetEffectCauser(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static AActor* GetOriginalInstigator(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static UAbilitySystemComponent* GetOriginalInstigatorAbilitySystemComponent(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static UObject* GetSourceObject(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static bool IsLocallyControlled(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static bool IsLocallyControlledPlayer(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static FVector GetOrigin(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static bool HasOrigin(const FGameplayEffectContextHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Ability System | Context")
	static bool GetHitResult(const FGameplayEffectContextHandle& Handle, FHitResult& OutHitResult);
};

UCLASS(Meta = (ScriptMixin = "FGameplayAbilityActorInfo"))
class ANGELSCRIPTGAS_API UGameplayAbilityActorInfoLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static AActor* GetOwnerActor(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static AActor* GetAvatarActor(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static APlayerController* GetPlayerController(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static UAbilitySystemComponent* GetAbilitySystemComponent(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static USkeletalMeshComponent* GetSkeletalMeshComponent(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static UAnimInstance* GetAnimInstance(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static UMovementComponent* GetMovementComponent(const FGameplayAbilityActorInfo& Info);

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static bool IsLocallyControlled(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static bool IsLocallyControlledPlayer(const FGameplayAbilityActorInfo& Info);
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static bool IsNetAuthority(const FGameplayAbilityActorInfo& Info);
};

UCLASS(Meta = (ScriptMixin = "UAbilitySystemComponent"))
class ANGELSCRIPTGAS_API UAngelscriptAbilitySystemComponentMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void ExecuteGameplayCueWithEffectContext(UAbilitySystemComponent* AbilitySystemComponent, FGameplayTag GameplayCueTag, FGameplayEffectContextHandle EffectContext);
	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void ExecuteGameplayCueWithParameters(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void AddGameplayCueWithEffectContext(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, FGameplayEffectContextHandle EffectContext);
	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void AddGameplayCueWithParameters(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void RemoveGameplayCue(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void RemoveAllGameplayCues(UAbilitySystemComponent* AbilitySystemComponent);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Cues")
	static void InitDefaultGameplayCueParameters(UAbilitySystemComponent* AbilitySystemComponent, FGameplayCueParameters& Parameters);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void AddLooseGameplayTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag& GameplayTag, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void AddLooseGameplayTags(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& GameplayTags, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void RemoveLooseGameplayTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag& GameplayTag, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void RemoveLooseGameplayTags(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& GameplayTags, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Ability System | Gameplay Tags")
	static void GetOwnedGameplayTags(const UAbilitySystemComponent* AbilitySystemComponent, FGameplayTagContainer& TagContainer);
};

UCLASS(Meta = (ScriptMixin = "FGameplayCueParameters"))
class ANGELSCRIPTGAS_API UAngelscriptGameplayCueParametersMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gameplay Cue")
	static void SetInstigator(FGameplayCueParameters& GameplayCueParams, AActor* Instigator);
	UFUNCTION(BlueprintCallable, Category = "Gameplay Cue")
	static void SetEffectCauser(FGameplayCueParameters& GameplayCueParams, AActor* EffectCauser);
	UFUNCTION(BlueprintCallable, Category = "Gameplay Cue")
	static void SetSourceObject(FGameplayCueParameters& GameplayCueParams, const UObject* SourceObject);
	UFUNCTION(BlueprintCallable, Category = "Gameplay Cue")
	static void SetPhysicalMaterial(FGameplayCueParameters& GameplayCueParams, const UPhysicalMaterial* PhysicalMaterial);
	UFUNCTION(BlueprintCallable, Category = "Gameplay Cue")
	static void SetTargetAttachComponent(FGameplayCueParameters& GameplayCueParams, USceneComponent* TargetAttachComponent);

	UFUNCTION(BlueprintPure, Category = "Gameplay Cue")
	static AActor* GetInstigator(const FGameplayCueParameters& GameplayCueParams);
	UFUNCTION(BlueprintPure, Category = "Gameplay Cue")
	static AActor* GetEffectCauser(const FGameplayCueParameters& GameplayCueParams);
	UFUNCTION(BlueprintPure, Category = "Gameplay Cue")
	static USceneComponent* GetTargetAttachComponent(const FGameplayCueParameters& GameplayCueParams);
};

/************************************************************************/
/* Blueprint Function Libraries                                         */
/************************************************************************/
UCLASS()
class ANGELSCRIPTGAS_API UAngelscriptGameplayCueUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Angelscript|Gameplay Cues")
	static void AddLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters);

	UFUNCTION(BlueprintCallable, Category = "Angelscript|Gameplay Cues")
	static void RemoveLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters);

	UFUNCTION(BlueprintCallable, Category = "Angelscript|Gameplay Cues")
	static void ExecuteLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters);
};
