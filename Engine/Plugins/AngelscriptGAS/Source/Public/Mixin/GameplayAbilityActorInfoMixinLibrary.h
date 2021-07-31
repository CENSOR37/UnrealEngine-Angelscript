#pragma once

#include "CoreMinimal.h"

#include "GameplayAbilities/Public/Abilities/GameplayAbilityTypes.h"

#include "GameplayAbilityActorInfoMixinLibrary.generated.h"

UCLASS(Meta = (ScriptMixin = "FGameplayAbilityActorInfo"))
class ANGELSCRIPTGAS_API UGameplayAbilityActorInfoMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static AActor* GetOwnerActor(const FGameplayAbilityActorInfo& Info)
	{
		return Info.OwnerActor.IsValid() ? Info.OwnerActor.Get() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static AActor* GetAvatarActor(const FGameplayAbilityActorInfo& Info)
	{
		return Info.AvatarActor.IsValid() ? Info.AvatarActor.Get() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static APlayerController* GetPlayerController(const FGameplayAbilityActorInfo& Info)
	{
		return Info.PlayerController.IsValid() ? Info.PlayerController.Get() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static UAbilitySystemComponent* GetAbilitySystemComponent(const FGameplayAbilityActorInfo& Info)
	{
		return Info.AbilitySystemComponent.IsValid() ? Info.AbilitySystemComponent.Get() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static USkeletalMeshComponent* GetSkeletalMeshComponent(const FGameplayAbilityActorInfo& Info)
	{
		return Info.SkeletalMeshComponent.IsValid() ? Info.SkeletalMeshComponent.Get() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static UAnimInstance* GetAnimInstance(const FGameplayAbilityActorInfo& Info)
	{
		return Info.GetAnimInstance();
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static UMovementComponent* GetMovementComponent(const FGameplayAbilityActorInfo& Info)
	{
		return Info.MovementComponent.IsValid() ? Info.MovementComponent.Get() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static bool IsLocallyControlled(const FGameplayAbilityActorInfo& Info)
	{
		return Info.IsLocallyControlled();
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static bool IsLocallyControlledPlayer(const FGameplayAbilityActorInfo& Info)
	{
		return Info.IsLocallyControlledPlayer();
	}

	UFUNCTION(BlueprintPure, Category = "Ability System | Actor Info")
	static bool IsNetAuthority(const FGameplayAbilityActorInfo& Info)
	{
		return Info.IsNetAuthority();
	}
};
