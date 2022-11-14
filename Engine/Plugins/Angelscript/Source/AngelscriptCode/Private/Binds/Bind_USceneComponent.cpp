#include "Components/SceneComponent.h"

#include "UObject/UObjectThreadContext.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

#include "StartAngelscriptHeaders.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"


/**
 * Binds default methods that all USceneComponents have
 */
FAngelscriptBinds::FBind Bind_USceneComponent_Base((int32)FAngelscriptBinds::EOrder::Late-1, []
{
	auto USceneComponent_ = FAngelscriptBinds::ExistingClass("USceneComponent");

	USceneComponent_.Method("FVector GetRelativeLocation() const", [](const USceneComponent* Component)
	{
		return Component->GetRelativeLocation();
	});

	USceneComponent_.Method("FRotator GetRelativeRotation() const", [](const USceneComponent* Component)
	{
		return Component->GetRelativeRotation();
	});

	USceneComponent_.Method("FVector GetRelativeScale3D() const", [](const USceneComponent* Component)
	{
		return Component->GetRelativeScale3D();
	});

	USceneComponent_.Method("void SetRelativeLocation(const FVector& NewLocation)",
	[](USceneComponent* Component, const FVector& NewLocation)
	{
		Component->SetRelativeLocation(NewLocation);
	});

	USceneComponent_.Method("void SetRelativeRotation(const FRotator& NewRotation)",
	[](USceneComponent* Component, const FRotator& NewRotation)
	{
		Component->SetRelativeRotation(NewRotation);
	});

	USceneComponent_.Method("void SetRelativeRotation(const FQuat& NewRotation)",
	[](USceneComponent* Component, const FQuat& NewRotation)
	{
		Component->SetRelativeRotation(NewRotation);
	});

	USceneComponent_.Method("void SetRelativeTransform(const FTransform& NewTransform)",
	[](USceneComponent* Component, const FTransform& NewTransform)
	{
		Component->SetRelativeTransform(NewTransform);
	});

	USceneComponent_.Method("void SetRelativeLocationAndRotation(const FVector& NewLocation, const FRotator& Rotation)",
	[](USceneComponent* Component, const FVector& NewLocation, const FRotator& NewRotation)
	{
		Component->SetRelativeLocationAndRotation(NewLocation, NewRotation);
	});

	USceneComponent_.Method("void SetRelativeLocationAndRotation(const FVector& NewLocation, const FQuat& Rotation)",
	[](USceneComponent* Component, const FVector& NewLocation, const FQuat& NewRotation)
	{
		Component->SetRelativeLocationAndRotation(NewLocation, NewRotation);
	});

	USceneComponent_.Method("FQuat GetSocketQuaternion(const FName& SocketName) const",
		[](const USceneComponent* Component, const FName& SocketName)->FQuat
	{
		return Component->GetSocketQuaternion(SocketName);
	});

	USceneComponent_.Method("FQuat GetComponentQuat() const",
		[](const USceneComponent* Component)->FQuat
	{
		return Component->GetComponentQuat();
	});

	USceneComponent_.Method("void AddRelativeLocation(const FVector& DeltaLocation)",
	[](USceneComponent* Component, const FVector& DeltaLocation)
	{
		Component->AddRelativeLocation(DeltaLocation);
	});

	USceneComponent_.Method("void AddRelativeRotation(const FRotator& DeltaRotation)",
	[](USceneComponent* Component, const FRotator& DeltaRotation)
	{
		Component->AddRelativeRotation(DeltaRotation);
	});

	USceneComponent_.Method("void AddRelativeRotation(const FQuat& DeltaRotation)",
	[](USceneComponent* Component, const FQuat& DeltaRotation)
	{
		Component->AddRelativeRotation(DeltaRotation);
	});

	USceneComponent_.Method("void AddLocalOffset(const FVector& DeltaLocation)",
	[](USceneComponent* Component, const FVector& DeltaLocation)
	{
		Component->AddLocalOffset(DeltaLocation);
	});

	USceneComponent_.Method("void AddLocalRotation(const FRotator& DeltaRotation)",
	[](USceneComponent* Component, const FRotator& DeltaRotation)
	{
		Component->AddLocalRotation(DeltaRotation);
	});

	USceneComponent_.Method("void AddLocalRotation(const FQuat& DeltaRotation)",
	[](USceneComponent* Component, const FQuat& DeltaRotation)
	{
		Component->AddLocalRotation(DeltaRotation);
	});

	USceneComponent_.Method("void AddLocalTransform(const FTransform& DeltaTransform)",
	[](USceneComponent* Component, const FTransform& Delta)
	{
		Component->AddLocalTransform(Delta);
	});

	USceneComponent_.Method("void SetWorldLocation(const FVector& NewLocation)",
	[](USceneComponent* Component, const FVector& NewLocation)
	{
		Component->SetWorldLocation(NewLocation);
	});

	USceneComponent_.Method("void SetWorldRotation(const FRotator& NewRotation)",
	[](USceneComponent* Component, const FRotator& NewRotation)
	{
		Component->SetWorldRotation(NewRotation);
	});

	USceneComponent_.Method("void SetWorldRotation(const FQuat& NewRotation)",
	[](USceneComponent* Component, const FQuat& NewRotation)
	{
		Component->SetWorldRotation(NewRotation);
	});

	USceneComponent_.Method("void SetWorldLocationAndRotation(const FVector& NewLocation, const FRotator& Rotation)",
	[](USceneComponent* Component, const FVector& NewLocation, const FRotator& NewRotation)
	{
		Component->SetWorldLocationAndRotation(NewLocation, NewRotation);
	});

	USceneComponent_.Method("void SetWorldLocationAndRotation(const FVector& NewLocation, const FQuat& Rotation)",
	[](USceneComponent* Component, const FVector& NewLocation, const FQuat& NewRotation)
	{
		Component->SetWorldLocationAndRotation(NewLocation, NewRotation);
	});

	USceneComponent_.Method("void SetWorldTransform(const FTransform& NewTransform)",
	[](USceneComponent* Component, const FTransform& NewTransform)
	{
		Component->SetWorldTransform(NewTransform);
	});

	USceneComponent_.Method("void AddWorldOffset(const FVector& DeltaLocation)",
	[](USceneComponent* Component, const FVector& DeltaLocation)
	{
		Component->AddWorldOffset(DeltaLocation);
	});

	USceneComponent_.Method("void AddWorldRotation(const FRotator& DeltaRotation)",
	[](USceneComponent* Component, const FRotator& DeltaRotation)
	{
		Component->AddWorldRotation(DeltaRotation);
	});

	USceneComponent_.Method("void AddWorldRotation(const FQuat& DeltaRotation)",
	[](USceneComponent* Component, const FQuat& DeltaRotation)
	{
		Component->AddWorldRotation(DeltaRotation);
	});

	USceneComponent_.Method("void AddWorldTransform(const FTransform& DeltaTransform)",
	[](USceneComponent* Component, const FTransform& Delta)
	{
		Component->AddWorldTransform(Delta);
	});

	USceneComponent_.Method("void AttachToComponent(USceneComponent Parent, FName SocketName = NAME_None, EAttachmentRule AttachmentRule = EAttachmentRule::SnapToTarget)",
	[](USceneComponent* Component, USceneComponent* Parent, FName SocketName, EAttachmentRule AttachmentRule)
	{
#if WITH_EDITOR
		FUObjectThreadContext& ThreadContext = FUObjectThreadContext::Get();
		if (ThreadContext.IsInConstructor)
		{
			FAngelscriptManager::Throw("Calling AttachToComponent in a default statement is invalid. Please use the 'Attach =' and 'AttachSocket = ' UPROPERTY specifiers instead.");
			return;
		}
#endif
		Component->K2_AttachToComponent(Parent, SocketName, AttachmentRule, AttachmentRule, EAttachmentRule::KeepWorld, false);
	});

	USceneComponent_.Method("void SetbVisualizeComponent(bool bVisualize)",
	[](USceneComponent* Component, bool bVisualize)
	{
#if WITH_EDITORONLY_DATA
		Component->bVisualizeComponent = bVisualize;
#endif
	});

	USceneComponent_.Method("bool IsAttachedTo(USceneComponent Other) const", &USceneComponent::IsAttachedTo);

	USceneComponent_.Method("bool IsAttachedTo(AActor Actor) const",
	[](USceneComponent* Component, AActor* CheckActor)
	{
		USceneComponent* CheckComp = Component;
		while(CheckComp != nullptr)
		{
			if (CheckComp->GetOwner() == CheckActor)
				return true;
			CheckComp = CheckComp->GetAttachParent();
		}

		return false;
	});

	USceneComponent_.Method("FVector GetShapeCenter() const",
		[](USceneComponent* Component)
	{
		return Component->Bounds.Origin;
	});

	USceneComponent_.Method("FBoxSphereBounds GetBounds() const",
	[](USceneComponent* Component)
	{
		return Component->Bounds;
	});

	USceneComponent_.Method("void GetChildrenComponentsByClass(UClass ComponentClass, bool bIncludeAllDescendants, ?& OutChildren)",
	[](USceneComponent* ParentComp, UClass* ComponentClass, bool bIncludeAllDescendants, TArray<USceneComponent*>& OutComponents, int TypeId)
	{
		auto& Manager = FAngelscriptManager::Get();
		asCTypeInfo* ScriptType = (asCTypeInfo*)Manager.Engine->GetTypeInfoById(TypeId);
		if (ScriptType == nullptr
			|| (ScriptType->flags & asOBJ_VALUE) == 0)
		{
			FAngelscriptManager::Throw("GetChildrenComponentsByClass must take a TArray of scene components as its out argument.");
			return;
		}

		asCObjectType* ObjectType = (asCObjectType*)(ScriptType);
		if (ObjectType->templateBaseType != FAngelscriptType::ArrayTemplateTypeInfo)
		{
			FAngelscriptManager::Throw("GetChildrenComponentsByClass must take a TArray of scene components as its out argument.");
			return;
		}

		auto* SubTypeInfo = ObjectType->templateSubTypes[0].GetTypeInfo();
		if (SubTypeInfo == nullptr
			|| (SubTypeInfo->GetFlags() & asOBJ_REF) == 0
			|| (SubTypeInfo->plainUserData == 0))
		{
			FAngelscriptManager::Throw("GetChildrenComponentsByClass must take a TArray of scene components as its out argument.");
			return;
		}

		UClass* SubClass = (UClass*)SubTypeInfo->plainUserData;
		if (!SubClass->IsChildOf<USceneComponent>())
		{
			FAngelscriptManager::Throw("GetChildrenComponentsByClass must take a TArray of scene components as its out argument.");
			return;
		}

		if (ParentComp == nullptr)
		{
			FAngelscriptManager::Throw("Scene component was null.");
			return;
		}

		if (ComponentClass == nullptr)
		{
			FAngelscriptManager::Throw("Component class was null.");
			return;
		}

		if (!ComponentClass->IsChildOf(SubClass))
		{
			FAngelscriptManager::Throw("Class specified to GetChildrenComponentsByClass is not a child of array element class.");
			return;
		}

		TArray<USceneComponent*> Children;
		ParentComp->GetChildrenComponents(bIncludeAllDescendants, Children);
		for (USceneComponent* Comp : Children)
		{
			if (Comp == nullptr)
				continue;
			if (Comp->IsA(ComponentClass))
				OutComponents.Add(Comp);
		}
	});

#if WITH_EDITOR
	// Small hack: We want to have GetSocketQuaternion in script, but the BP version is deprecated.
	// To avoid having two binds, one deprecated and one manual, we mark the function as not bound automatically here:
	UFunction* Function_GetSocketQuaternion = FindObject<UFunction>(nullptr, TEXT("/Script/Engine.SceneComponent:GetSocketQuaternion"));
	if (Function_GetSocketQuaternion != nullptr)
		Function_GetSocketQuaternion->SetMetaData(TEXT("NotInAngelscript"), TEXT("true"));
#endif
});
