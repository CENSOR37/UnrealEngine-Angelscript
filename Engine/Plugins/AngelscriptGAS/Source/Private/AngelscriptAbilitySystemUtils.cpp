#include "AngelscriptAbilitySystemUtils.h"
#include "AbilitySystemGlobals.h"
#include "GameplayCueManager.h"

/************************************************************************/
/* Mixin                                                                */
/************************************************************************/

void UGameplayEffectContextHandleLibrary::Clear(FGameplayEffectContextHandle& Handle) {	Handle.Clear(); }
void UGameplayEffectContextHandleLibrary::AddInstigator(FGameplayEffectContextHandle& Handle, AActor* InInstigator, AActor* InEffectCauser) { if (Handle.IsValid()) { Handle.AddInstigator(InInstigator, InEffectCauser); } }
void UGameplayEffectContextHandleLibrary::SetAbility(FGameplayEffectContextHandle& Handle, UGameplayAbility* InGameplayAbility) { if(Handle.IsValid()) { Handle.SetAbility(InGameplayAbility); } }
void UGameplayEffectContextHandleLibrary::AddSourceObject(FGameplayEffectContextHandle& Handle, UObject* NewSourceObject) { if (Handle.IsValid()) { Handle.AddSourceObject(NewSourceObject); } }
void UGameplayEffectContextHandleLibrary::AddHitResult(FGameplayEffectContextHandle& Handle, const FHitResult& InHitResult, bool bReset) { if (Handle.IsValid()) { Handle.AddHitResult(InHitResult, bReset); } }
void UGameplayEffectContextHandleLibrary::AddOrigin(FGameplayEffectContextHandle& Handle, FVector InOrigin) { if (Handle.IsValid()) { Handle.AddOrigin(InOrigin); } }

bool UGameplayEffectContextHandleLibrary::IsValid(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid(); }
UObject* UGameplayEffectContextHandleLibrary::GetSourceObject(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetSourceObject() : nullptr; }
bool UGameplayEffectContextHandleLibrary::IsLocallyControlled(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.IsLocallyControlled() : false; }
bool UGameplayEffectContextHandleLibrary::IsLocallyControlledPlayer(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.IsLocallyControlledPlayer() : false; }
FVector UGameplayEffectContextHandleLibrary::GetOrigin(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetOrigin() : FVector::ZeroVector; }
bool UGameplayEffectContextHandleLibrary::HasOrigin(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.HasOrigin() : false; }
void UGameplayEffectContextHandleLibrary::GetOwnedGameplayTags(const FGameplayEffectContextHandle& Handle, FGameplayTagContainer& ActorTagContainer, FGameplayTagContainer& SpecTagContainer) { if (Handle.IsValid()) { Handle.GetOwnedGameplayTags(ActorTagContainer, SpecTagContainer); } }
AActor* UGameplayEffectContextHandleLibrary::GetInstigator(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetInstigator() : nullptr; }
int32 UGameplayEffectContextHandleLibrary::GetAbilityLevel(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetAbilityLevel() : 0; }
AActor* UGameplayEffectContextHandleLibrary::GetEffectCauser(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetEffectCauser() : nullptr; }
AActor* UGameplayEffectContextHandleLibrary::GetOriginalInstigator(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetOriginalInstigator() : nullptr; }
UAbilitySystemComponent* UGameplayEffectContextHandleLibrary::GetOriginalInstigatorAbilitySystemComponent(const FGameplayEffectContextHandle& Handle) { return Handle.IsValid() ? Handle.GetOriginalInstigatorAbilitySystemComponent() : nullptr; }

bool UGameplayEffectContextHandleLibrary::GetHitResult(const FGameplayEffectContextHandle& Handle, FHitResult& OutHitResult)
{ 
	if (!Handle.IsValid())
	{
		return false;
	}

	const FHitResult* HitResultPtr = Handle.GetHitResult();
	if (HitResultPtr)
	{
		OutHitResult = *HitResultPtr;
		return true;
	}

	return false;
}

void UGameplayEffectContextHandleLibrary::AddActors(FGameplayEffectContextHandle& Handle, const TArray<AActor*>& InActors, bool bReset) 
{
	if (!Handle.IsValid())
	{
		return;
	}

	TArray<TWeakObjectPtr<AActor>> ActorsToAdd;
	for (AActor* ActorPtr : InActors)
	{
		if (ActorPtr)
		{
			ActorsToAdd.Add(ActorPtr);
		}
	}

	Handle.AddActors(ActorsToAdd, bReset);
}

TArray<AActor*> UGameplayEffectContextHandleLibrary::GetActors(FGameplayEffectContextHandle& Handle) 
{
	TArray<AActor*> OutArray;
	if (!Handle.IsValid())
	{
		return OutArray;
	}

	for (const TWeakObjectPtr<AActor>& ActorPtr : Handle.GetActors())
	{
		if (ActorPtr.IsValid())
		{
			OutArray.Add(ActorPtr.Get());
		}
	}

	return OutArray; 
}

AActor* UGameplayAbilityActorInfoLibrary::GetOwnerActor(const FGameplayAbilityActorInfo& Info)
{
	return Info.OwnerActor.IsValid() ? Info.OwnerActor.Get() : nullptr;
}

AActor* UGameplayAbilityActorInfoLibrary::GetAvatarActor(const FGameplayAbilityActorInfo& Info)
{
	return Info.AvatarActor.IsValid() ? Info.AvatarActor.Get() : nullptr;
}

APlayerController* UGameplayAbilityActorInfoLibrary::GetPlayerController(const FGameplayAbilityActorInfo& Info)
{
	return Info.PlayerController.IsValid() ? Info.PlayerController.Get() : nullptr;
}

UAbilitySystemComponent* UGameplayAbilityActorInfoLibrary::GetAbilitySystemComponent(const FGameplayAbilityActorInfo& Info)
{
	return Info.AbilitySystemComponent.IsValid() ? Info.AbilitySystemComponent.Get() : nullptr;
}

USkeletalMeshComponent* UGameplayAbilityActorInfoLibrary::GetSkeletalMeshComponent(const FGameplayAbilityActorInfo& Info)
{
	return Info.SkeletalMeshComponent.IsValid() ? Info.SkeletalMeshComponent.Get() : nullptr;
}

UAnimInstance* UGameplayAbilityActorInfoLibrary::GetAnimInstance(const FGameplayAbilityActorInfo& Info)
{
	return Info.GetAnimInstance();
}

UMovementComponent* UGameplayAbilityActorInfoLibrary::GetMovementComponent(const FGameplayAbilityActorInfo& Info)
{
	return Info.MovementComponent.IsValid() ? Info.MovementComponent.Get() : nullptr;
}

bool UGameplayAbilityActorInfoLibrary::IsLocallyControlled(const FGameplayAbilityActorInfo& Info)
{
	return Info.IsLocallyControlled();
}

bool UGameplayAbilityActorInfoLibrary::IsLocallyControlledPlayer(const FGameplayAbilityActorInfo& Info)
{
	return Info.IsLocallyControlledPlayer();
}

bool UGameplayAbilityActorInfoLibrary::IsNetAuthority(const FGameplayAbilityActorInfo& Info)
{
	return Info.IsNetAuthority();
}

void UAngelscriptAbilitySystemComponentMixinLibrary::ExecuteGameplayCueWithEffectContext(UAbilitySystemComponent* AbilitySystemComponent, FGameplayTag GameplayCueTag, FGameplayEffectContextHandle EffectContext = FGameplayEffectContextHandle())
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->ExecuteGameplayCue(GameplayCueTag, EffectContext);
	}
}
void UAngelscriptAbilitySystemComponentMixinLibrary::ExecuteGameplayCueWithParameters(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->ExecuteGameplayCue(GameplayCueTag, GameplayCueParameters);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::AddGameplayCueWithEffectContext(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, FGameplayEffectContextHandle EffectContext = FGameplayEffectContextHandle())
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddGameplayCue(GameplayCueTag, EffectContext);
	}
}
void UAngelscriptAbilitySystemComponentMixinLibrary::AddGameplayCueWithParameters(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddGameplayCue(GameplayCueTag, GameplayCueParameters);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::RemoveGameplayCue(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag GameplayCueTag)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveGameplayCue(GameplayCueTag);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::RemoveAllGameplayCues(UAbilitySystemComponent* AbilitySystemComponent)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveAllGameplayCues();
	}
}
void UAngelscriptAbilitySystemComponentMixinLibrary::InitDefaultGameplayCueParameters(UAbilitySystemComponent* AbilitySystemComponent, FGameplayCueParameters& Parameters)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitDefaultGameplayCueParameters(Parameters);
	}
}
void UAngelscriptAbilitySystemComponentMixinLibrary::AddLooseGameplayTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag& GameplayTag, int32 Count)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(GameplayTag, Count);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::AddLooseGameplayTags(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& GameplayTags, int32 Count)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTags(GameplayTags, Count);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::RemoveLooseGameplayTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag& GameplayTag, int32 Count)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(GameplayTag, Count);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::RemoveLooseGameplayTags(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& GameplayTags, int32 Count)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveLooseGameplayTags(GameplayTags, Count);
	}
}

void UAngelscriptAbilitySystemComponentMixinLibrary::GetOwnedGameplayTags(const UAbilitySystemComponent* AbilitySystemComponent, FGameplayTagContainer& TagContainer)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->GetOwnedGameplayTags(TagContainer);
	}
}


void UAngelscriptGameplayCueParametersMixinLibrary::SetInstigator(FGameplayCueParameters& GameplayCueParams, AActor* Instigator)
{
	if (Instigator)
	{
		GameplayCueParams.Instigator = Instigator;
	}
}
void UAngelscriptGameplayCueParametersMixinLibrary::SetEffectCauser(FGameplayCueParameters& GameplayCueParams, AActor* EffectCauser)
{
	if (EffectCauser)
	{
		GameplayCueParams.EffectCauser = EffectCauser;
	}
}
void UAngelscriptGameplayCueParametersMixinLibrary::SetSourceObject(FGameplayCueParameters& GameplayCueParams, const UObject* SourceObject)
{
	if (SourceObject)
	{
		GameplayCueParams.SourceObject = SourceObject;
	}
}
void UAngelscriptGameplayCueParametersMixinLibrary::SetPhysicalMaterial(FGameplayCueParameters& GameplayCueParams, const UPhysicalMaterial* PhysicalMaterial)
{
	if (PhysicalMaterial)
	{
		GameplayCueParams.PhysicalMaterial = PhysicalMaterial;
	}
}
void UAngelscriptGameplayCueParametersMixinLibrary::SetTargetAttachComponent(FGameplayCueParameters& GameplayCueParams, USceneComponent* TargetAttachComponent)
{
	if (TargetAttachComponent)
	{
		GameplayCueParams.TargetAttachComponent = TargetAttachComponent;
	}
}

AActor* UAngelscriptGameplayCueParametersMixinLibrary::GetInstigator(const FGameplayCueParameters& GameplayCueParams)
{
	return GameplayCueParams.GetInstigator();
}
AActor* UAngelscriptGameplayCueParametersMixinLibrary::GetEffectCauser(const FGameplayCueParameters& GameplayCueParams)
{
	return GameplayCueParams.GetEffectCauser();
}
USceneComponent* UAngelscriptGameplayCueParametersMixinLibrary::GetTargetAttachComponent(const FGameplayCueParameters& GameplayCueParams)
{
	return GameplayCueParams.TargetAttachComponent.Get();
}

/************************************************************************/
/* Blueprint Function Libraries                                         */
/************************************************************************/

void UAngelscriptGameplayCueUtils::AddLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters)
{
	if (TargetActor && UAbilitySystemGlobals::Get().GetGameplayCueManager())
	{
		UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::OnActive, Parameters);
		// Because if we don't call WhileActive UE4 won't treat the GC as fully handled and the cleanup won't run
		UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::WhileActive, Parameters);
	}
}
void UAngelscriptGameplayCueUtils::RemoveLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters)
{
	if (TargetActor && UAbilitySystemGlobals::Get().GetGameplayCueManager())
	{
		UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::Removed, Parameters);
	}
}
void UAngelscriptGameplayCueUtils::ExecuteLocalGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters)
{
	if (TargetActor && UAbilitySystemGlobals::Get().GetGameplayCueManager())
	{
		UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Type::Executed, Parameters);
	}
}
