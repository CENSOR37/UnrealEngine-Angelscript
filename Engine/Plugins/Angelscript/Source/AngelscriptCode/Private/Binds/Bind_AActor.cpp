#include "Engine/Engine.h"

#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

#include "AngelscriptCodeModule.h"

#include "UObject/UObjectIterator.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

/**
 * Binds default methods that all AActors have
 */
FAngelscriptBinds::FBind Bind_AActor_Base((int32)FAngelscriptBinds::EOrder::Late-1, []
{
	auto AActor_ = FAngelscriptBinds::ExistingClass("AActor");

#if ENGINE_MAJOR_VERSION == 4
	AActor_.Method("ULevel GetLevel() const", METHOD_TRIVIAL(AActor, GetLevel));
#endif

	AActor_.Method("bool IsActorInitialized() const", METHOD_TRIVIAL(AActor, IsActorInitialized));
	AActor_.Method("bool HasActorBegunPlay() const", METHOD_TRIVIAL(AActor, HasActorBegunPlay));
	AActor_.Method("bool IsHidden() const", METHOD_TRIVIAL(AActor, IsHidden));

	AActor_.Method("void SetActorRelativeLocation(const FVector& NewRelativeLocation)",
	[](AActor* Actor, const FVector& NewRelativeLocation)
	{
		Actor->SetActorRelativeLocation(NewRelativeLocation);
	});

	AActor_.Method("FVector GetActorRelativeLocation() const",
	[](AActor* Actor) -> FVector
	{
		if (auto* RootComp = Actor->GetRootComponent())
			return RootComp->GetRelativeLocation();
		return FVector::ZeroVector;
	});
	
	AActor_.Method("void SetActorRelativeRotation(const FRotator& NewRelativeRotation)",
	[](AActor* Actor, const FRotator& NewRelativeRotation)
	{
		Actor->SetActorRelativeRotation(NewRelativeRotation);
	});

	AActor_.Method("FRotator GetActorRelativeRotation() const",
	[](AActor* Actor) -> FRotator
	{
		if (auto* RootComp = Actor->GetRootComponent())
			return RootComp->GetRelativeRotation();
		return FRotator::ZeroRotator;
	});

	AActor_.Method("void SetActorRelativeRotation(const FQuat& NewRelativeRotation)",
	[](AActor* Actor, const FQuat& NewRelativeRotation)
	{
		Actor->SetActorRelativeRotation(NewRelativeRotation);
	});
	
	AActor_.Method("void SetActorRelativeTransform(const FTransform& NewTransform)",
	[](AActor* Actor, const FTransform& NewTransform)
	{
		Actor->SetActorRelativeTransform(NewTransform);
	});

	AActor_.Method("FTransform GetActorRelativeTransform() const",
	[](AActor* Actor) -> FTransform
	{
		if (auto* RootComp = Actor->GetRootComponent())
			return RootComp->GetRelativeTransform();
		return FTransform::Identity;
	});

	AActor_.Method("void SetActorLocation(const FVector& NewLocation)",
	[](AActor* Actor, const FVector& NewLocation)
	{
		Actor->SetActorLocation(NewLocation);
	});

	AActor_.Method("void SetActorRotation(const FRotator& NewRotation)",
	[](AActor* Actor, const FRotator& NewRotation)
	{
		Actor->SetActorRotation(NewRotation);
	});

	AActor_.Method("void SetActorRotation(const FQuat& NewRotation)",
	[](AActor* Actor, const FQuat& NewRotation)
	{
		Actor->SetActorRotation(NewRotation);
	});

	AActor_.Method("void SetActorLocationAndRotation(const FVector& NewLocation, const FRotator& Rotation, bool bTeleport = false)",
	[](AActor* Actor, const FVector& NewLocation, const FRotator& NewRotation, bool bTeleport)
	{
		Actor->SetActorLocationAndRotation(NewLocation, NewRotation, false, nullptr, TeleportFlagToEnum(bTeleport));
	});

	AActor_.Method("void SetActorLocationAndRotation(const FVector& NewLocation, const FQuat& Rotation, bool bTeleport = false)",
	[](AActor* Actor, const FVector& NewLocation, const FQuat& NewRotation, bool bTeleport)
	{
		Actor->SetActorLocationAndRotation(NewLocation, NewRotation, false, nullptr, TeleportFlagToEnum(bTeleport));
	});

	AActor_.Method("void SetActorTransform(const FTransform& NewTransform)",
	[](AActor* Actor, const FTransform& NewTransform)
	{
		Actor->SetActorTransform(NewTransform);
	});

	AActor_.Method("FQuat GetActorQuat() const",
		[](const AActor* Actor)->FQuat
	{
		return Actor->GetActorQuat();
	});

	AActor_.Method("void AddActorLocalOffset(const FVector& DeltaLocation)",
	[](AActor* Actor, const FVector& DeltaLocation)
	{
		Actor->AddActorLocalOffset(DeltaLocation);
	});

	AActor_.Method("void AddActorLocalRotation(const FRotator& DeltaRotation)",
	[](AActor* Actor, const FRotator& DeltaRotation)
	{
		Actor->AddActorLocalRotation(DeltaRotation);
	});

	AActor_.Method("void AddActorLocalRotation(const FQuat& DeltaRotation)",
	[](AActor* Actor, const FQuat& DeltaRotation)
	{
		Actor->AddActorLocalRotation(DeltaRotation);
	});

	AActor_.Method("void AddActorLocalTransform(const FTransform& DeltaTransform)",
	[](AActor* Actor, const FTransform& Delta)
	{
		Actor->AddActorLocalTransform(Delta);
	});

	AActor_.Method("void AddActorWorldOffset(const FVector& DeltaLocation)",
	[](AActor* Actor, const FVector& DeltaLocation)
	{
		Actor->AddActorWorldOffset(DeltaLocation);
	});

	AActor_.Method("void AddActorWorldRotation(const FRotator& DeltaRotation)",
	[](AActor* Actor, const FRotator& DeltaRotation)
	{
		Actor->AddActorWorldRotation(DeltaRotation);
	});

	AActor_.Method("void AddActorWorldRotation(const FQuat& DeltaRotation)",
	[](AActor* Actor, const FQuat& DeltaRotation)
	{
		Actor->AddActorWorldRotation(DeltaRotation);
	});

	AActor_.Method("void AddActorWorldTransform(const FTransform& DeltaTransform)",
	[](AActor* Actor, const FTransform& Delta)
	{
		Actor->AddActorWorldTransform(Delta);
	});

	AActor_.Method("void AttachToComponent(USceneComponent Parent, FName SocketName = NAME_None, EAttachmentRule AttachmentRule = EAttachmentRule::SnapToTarget)",
	[](AActor* Actor, USceneComponent* Parent, FName SocketName, EAttachmentRule AttachmentRule)
	{
		Actor->K2_AttachToComponent(Parent, SocketName, AttachmentRule, AttachmentRule, EAttachmentRule::KeepWorld, false);
	});

	AActor_.Method("void AttachToActor(AActor ParentActor, FName SocketName = NAME_None, EAttachmentRule AttachmentRule = EAttachmentRule::SnapToTarget)",
	[](AActor* Actor, AActor* ParentActor, FName SocketName, EAttachmentRule AttachmentRule)
	{
	    Actor->K2_AttachToActor(ParentActor, SocketName, AttachmentRule, AttachmentRule, EAttachmentRule::KeepWorld, false);
	});

	AActor_.Method("void SetbRunConstructionScriptOnDrag(bool Value)",
	[](AActor* Actor, bool Value)
	{
#if WITH_EDITOR
		Actor->bRunConstructionScriptOnDrag = Value;
#endif
	});

	AActor_.Method("void RerunConstructionScripts()",
	[](AActor* Actor)
	{
#if WITH_EDITOR
		Actor->RerunConstructionScripts();
#endif
	});

	AActor_.Method("void GetComponentsByClass(?& OutComponents)",
	[](AActor* Actor, TArray<UActorComponent*>& OutComponents, int TypeId)
	{
		auto& Manager = FAngelscriptManager::Get();
		asCTypeInfo* ScriptType = (asCTypeInfo*)Manager.Engine->GetTypeInfoById(TypeId);
		if (ScriptType == nullptr
			|| (ScriptType->flags & asOBJ_VALUE) == 0)
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		asCObjectType* ObjectType = (asCObjectType*)(ScriptType);
		if (ObjectType->templateBaseType != FAngelscriptType::ArrayTemplateTypeInfo)
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		auto* SubTypeInfo = ObjectType->templateSubTypes[0].GetTypeInfo();
		if (SubTypeInfo == nullptr
			|| (SubTypeInfo->GetFlags() & asOBJ_REF) == 0
			|| (SubTypeInfo->plainUserData == 0))
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		UClass* SubClass = (UClass*)SubTypeInfo->plainUserData;
		if (!SubClass->IsChildOf<UActorComponent>())
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		if (Actor == nullptr)
		{
			FAngelscriptManager::Throw("Actor was null.");
			return;
		}

		for (UActorComponent* Comp : Actor->GetComponents())
		{
			if (Comp == nullptr)
				continue;
			if (Comp->IsA(SubClass))
				OutComponents.Add(Comp);
		}
	});

	AActor_.Method("void GetComponentsByClass(UClass ComponentClass, ?& OutComponents)",
	[](AActor* Actor, UClass* ComponentClass, TArray<UActorComponent*>& OutComponents, int TypeId)
	{
		auto& Manager = FAngelscriptManager::Get();
		asCTypeInfo* ScriptType = (asCTypeInfo*)Manager.Engine->GetTypeInfoById(TypeId);
		if (ScriptType == nullptr
			|| (ScriptType->flags & asOBJ_VALUE) == 0)
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		asCObjectType* ObjectType = (asCObjectType*)(ScriptType);
		if (ObjectType->templateBaseType != FAngelscriptType::ArrayTemplateTypeInfo)
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		auto* SubTypeInfo = ObjectType->templateSubTypes[0].GetTypeInfo();
		if (SubTypeInfo == nullptr
			|| (SubTypeInfo->GetFlags() & asOBJ_REF) == 0
			|| (SubTypeInfo->plainUserData == 0))
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		UClass* SubClass = (UClass*)SubTypeInfo->plainUserData;
		if (!SubClass->IsChildOf<UActorComponent>())
		{
			FAngelscriptManager::Throw("GetComponentsByClass must take a TArray of components as its out argument.");
			return;
		}

		if (Actor == nullptr)
		{
			FAngelscriptManager::Throw("Actor was null.");
			return;
		}

		if (ComponentClass == nullptr)
		{
			FAngelscriptManager::Throw("Component class was null.");
			return;
		}

		if (!ComponentClass->IsChildOf(SubClass))
		{
			FAngelscriptManager::Throw("Class specified to GetComponentsByClass is not a child of array element class.");
			return;
		}

		for (UActorComponent* Comp : Actor->GetComponents())
		{
			if (Comp == nullptr)
				continue;
			if (Comp->IsA(ComponentClass))
				OutComponents.Add(Comp);
		}
	});

#if !WITH_ANGELSCRIPT_HAZE
	AActor_.Method("APawn GetActorInstigator() const",
	[](const AActor* Actor) -> APawn*
	{
		return Actor->GetInstigator();
	});
		
	AActor_.Method("AController GetActorInstigatorController() const",
	[](const AActor* Actor) -> AController*
	{
		return Actor->GetInstigatorController();
	});
#endif
});

FAngelscriptBinds::FBind Bind_Actors((int32)FAngelscriptBinds::EOrder::Late + 150, []
{
	for (UClass* Class : TObjectRange<UClass>())
	{
		if (!Class->IsChildOf(AActor::StaticClass()))
			continue;

		auto Type = FAngelscriptType::GetByClass(Class);
		if (!Type.IsValid())
			continue;

		FString ClassName = Type->GetAngelscriptTypeName();

		// Static accessors to get or spawn actors
		{
			FAngelscriptBinds::FNamespace ns(ClassName);

			// AActor::GetAll(TArray<AActor>& )
			/*{
				FString FuncDecl = FString::Printf(TEXT("void GetAll(TArray<%s>& OutActors)"), *ClassName);
				FAngelscriptBinds::BindGlobalFunction(FuncDecl,
				[](TArray<AActor*>& OutActors)
				{
					UClass* ActorClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
					UGameplayStatics::GetAllActorsOfClass(FAngelscriptManager::CurrentWorldContext, ActorClass, OutActors);
				}, Class);
			}*/

			// AActor::Spawn(const FVector& Location, const FRotator& Rotation, FName Name)
			{
				FString FuncDecl = FString::Printf(
					TEXT("%s Spawn(const FVector& Location = FVector::ZeroVector, ")
					TEXT("const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, ULevel Level = nullptr)"),
					*ClassName);

				FAngelscriptBinds::BindGlobalFunction(FuncDecl,
				[](const FVector& Location, const FRotator& Rotation, const FName& Name, ULevel* Level) -> AActor*
				{
					UClass* ActorClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
					UObject* WorldContext = FAngelscriptManager::CurrentWorldContext;
					UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
					if (World == nullptr)
					{
						FAngelscriptManager::Throw("Invalid World Context");
						return nullptr;
					}

					if (ActorClass == nullptr)
					{
						FAngelscriptManager::Throw("Class was nullptr.");
						return nullptr;
					}

					FActorSpawnParameters Params;
					Params.Name = Name;
					Params.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;

					if (Level != nullptr)
						Params.OverrideLevel = Level;
					else if (World->IsGameWorld() && FAngelscriptCodeModule::GetDynamicSpawnLevel().IsBound())
						Params.OverrideLevel = FAngelscriptCodeModule::GetDynamicSpawnLevel().Execute();
					else if (auto* Comp = Cast<UActorComponent>(WorldContext))
						Params.OverrideLevel = Comp->GetOwner() ? Comp->GetOwner()->GetLevel() : nullptr;
					else if (auto* Actor = Cast<AActor>(WorldContext))
						Params.OverrideLevel = Actor->GetLevel();

					return World->SpawnActor(ActorClass, &Location, &Rotation, Params);
				}, Class);
			}
		}
	}

	FAngelscriptBinds::BindGlobalFunction("void GetAllActorsOfClass(?& OutActors)",
	[](TArray<AActor*>& OutActors, int TypeId)
	{
		auto& Manager = FAngelscriptManager::Get();
		asCTypeInfo* ScriptType = (asCTypeInfo*)Manager.Engine->GetTypeInfoById(TypeId);
		if (ScriptType == nullptr
			|| (ScriptType->flags & asOBJ_VALUE) == 0)
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		asCObjectType* ObjectType = (asCObjectType*)(ScriptType);
		if (ObjectType->templateBaseType != FAngelscriptType::ArrayTemplateTypeInfo)
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		auto* ActorTypeInfo = ObjectType->templateSubTypes[0].GetTypeInfo();
		if (ActorTypeInfo == nullptr
			|| (ActorTypeInfo->GetFlags() & asOBJ_REF) == 0
			|| (ActorTypeInfo->plainUserData == 0))
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		UClass* ActorClass = (UClass*)ActorTypeInfo->plainUserData;
		if (!ActorClass->IsChildOf<AActor>())
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		UGameplayStatics::GetAllActorsOfClass(FAngelscriptManager::CurrentWorldContext, ActorClass, OutActors);
	});

	FAngelscriptBinds::BindGlobalFunction("void GetAllActorsOfClass(UClass Class, ?& OutActors)",
	[](UClass* ActorClass, TArray<AActor*>& OutActors, int TypeId)
	{
		auto& Manager = FAngelscriptManager::Get();
		asCTypeInfo* ScriptType = (asCTypeInfo*)Manager.Engine->GetTypeInfoById(TypeId);
		if (ScriptType == nullptr
			|| (ScriptType->flags & asOBJ_VALUE) == 0)
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		asCObjectType* ObjectType = (asCObjectType*)(ScriptType);
		if (ObjectType->templateBaseType != FAngelscriptType::ArrayTemplateTypeInfo)
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		auto* ActorTypeInfo = ObjectType->templateSubTypes[0].GetTypeInfo();
		if (ActorTypeInfo == nullptr
			|| (ActorTypeInfo->GetFlags() & asOBJ_REF) == 0
			|| (ActorTypeInfo->plainUserData == 0))
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		UClass* ArraySubClass = (UClass*)ActorTypeInfo->plainUserData;
		if (!ArraySubClass->IsChildOf<AActor>())
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		if (ActorClass == nullptr)
		{
			FAngelscriptManager::Throw("Actor class was null.");
			return;
		}

		if (!ActorClass->IsChildOf(ArraySubClass))
		{
			FAngelscriptManager::Throw("Class specified to GetAllActorsOfClass is not a child of array element class.");
			return;
		}

		UGameplayStatics::GetAllActorsOfClass(FAngelscriptManager::CurrentWorldContext, ActorClass, OutActors);
	});


	FAngelscriptBinds::BindGlobalFunction("void __Actor_GetAllByClass(UClass Class, ?& OutActors)",
	[](UClass* ActorClass, TArray<AActor*>& OutActors, int TypeId)
	{
		UGameplayStatics::GetAllActorsOfClass(FAngelscriptManager::CurrentWorldContext, ActorClass, OutActors);
	});

	FAngelscriptBinds::BindGlobalFunction("void GetAllActorsOfClassWithTag(FName TagName, ?& OutActors)",
	[](FName Tag, TArray<AActor*>& OutActors, int TypeId)
	{
		auto& Manager = FAngelscriptManager::Get();
		asCTypeInfo* ScriptType = (asCTypeInfo*)Manager.Engine->GetTypeInfoById(TypeId);
		if (ScriptType == nullptr
			|| (ScriptType->flags & asOBJ_VALUE) == 0)
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		asCObjectType* ObjectType = (asCObjectType*)(ScriptType);
		if (ObjectType->templateBaseType != FAngelscriptType::ArrayTemplateTypeInfo)
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		auto* ActorTypeInfo = ObjectType->templateSubTypes[0].GetTypeInfo();
		if (ActorTypeInfo == nullptr
			|| (ActorTypeInfo->GetFlags() & asOBJ_REF) == 0
			|| (ActorTypeInfo->plainUserData == 0))
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		UClass* ActorClass = (UClass*)ActorTypeInfo->plainUserData;
		if (!ActorClass->IsChildOf<AActor>())
		{
			FAngelscriptManager::Throw("GetAllActors must take a TArray of actors as its out argument.");
			return;
		}

		UGameplayStatics::GetAllActorsOfClassWithTag(FAngelscriptManager::CurrentWorldContext, ActorClass, Tag, OutActors);
	});

	FAngelscriptBinds::BindGlobalFunction(
	  "AActor SpawnActor(UClass Class, const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, bool bDeferredSpawn = false, ULevel Level = nullptr)",
	[](UClass* Class, const FVector& Location, const FRotator& Rotation, const FName& Name, bool bDeferredSpawn, ULevel* Level) -> UObject*
	{
		UObject* WorldContext = FAngelscriptManager::CurrentWorldContext;
		UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
		if (World == nullptr)
		{
			FAngelscriptManager::Throw("Invalid World Context");
			return nullptr;
		}

		if (Class == nullptr)
		{
			FAngelscriptManager::Throw("Class was nullptr.");
			return nullptr;
		}

		FActorSpawnParameters Params;
		Params.Name = Name;
		Params.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
		Params.bDeferConstruction = bDeferredSpawn;

		if (Level != nullptr)
			Params.OverrideLevel = Level;
		else if (World->IsGameWorld() && FAngelscriptCodeModule::GetDynamicSpawnLevel().IsBound())
			Params.OverrideLevel = FAngelscriptCodeModule::GetDynamicSpawnLevel().Execute();
		else if (auto* Comp = Cast<UActorComponent>(WorldContext))
			Params.OverrideLevel = Comp->GetOwner() ? Comp->GetOwner()->GetLevel() : nullptr;
		else if (auto* Actor = Cast<AActor>(WorldContext))
			Params.OverrideLevel = Actor->GetLevel();

		return World->SpawnActor(Class, &Location, &Rotation, Params);
	});

	FAngelscriptBinds::BindGlobalFunction(
	  "void FinishSpawningActor(AActor Actor)",
	[](AActor* Actor)
	{
		if (Actor->HasActorBegunPlay())
		{
			FAngelscriptManager::Throw("Actor has already finished spawning. Did you pass bDeferredSpawn=true to the spawn call?");
			return;
		}
		Actor->FinishSpawning(Actor->GetActorTransform());
	});

	FAngelscriptBinds::BindGlobalFunction(
		"void FinishSpawningActor(AActor Actor, const FTransform& SpawnTransform)",
		[](AActor* Actor, const FTransform& SpawnTransform)
	{
		if (Actor->HasActorBegunPlay())
		{
			FAngelscriptManager::Throw("Actor has already finished spawning. Did you pass bDeferredSpawn=true to the spawn call?");
			return;
		}
		Actor->FinishSpawning(SpawnTransform);
	});

	// SpawnPersistentActor is a special case for player-tied things that should always stick around
	FAngelscriptBinds::BindGlobalFunction(
	  "AActor SpawnPersistentActor(UClass Class, const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, bool bDeferredSpawn = false)",
	[](UClass* Class, const FVector& Location, const FRotator& Rotation, const FName& Name, bool bDeferredSpawn) -> UObject*
	{
		UObject* WorldContext = FAngelscriptManager::CurrentWorldContext;
		UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
		if (World == nullptr)
		{
			FAngelscriptManager::Throw("Invalid World Context");
			return nullptr;
		}

		if (Class == nullptr)
		{
			FAngelscriptManager::Throw("Class was nullptr.");
			return nullptr;
		}

		FActorSpawnParameters Params;
		Params.Name = Name;
		Params.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
		Params.bDeferConstruction = bDeferredSpawn;

		return World->SpawnActor(Class, &Location, &Rotation, Params);
	});

});
