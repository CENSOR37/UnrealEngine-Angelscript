#include "CoreMinimal.h"

#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"

#include "UObject/UObjectIterator.h"
#include "UObject/Class.h"

#include "AngelscriptManager.h"
#include "AngelscriptCodeModule.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

FORCEINLINE static UActorComponent* ASAddComponent(UClass* ComponentClass, AActor* InActor, FName WithName)
{
	UActorComponent* Component = NewObject<UActorComponent>(InActor, ComponentClass, WithName);

	if (!ensure(Component))
		return nullptr;

	Component->CreationMethod = InActor->IsRunningUserConstructionScript() ? EComponentCreationMethod::UserConstructionScript : EComponentCreationMethod::Native;
	InActor->BlueprintCreatedComponents.Add(Component);

	FAngelscriptCodeModule::GetComponentCreated().ExecuteIfBound(Component);
	Component->OnComponentCreated();

	if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
	{
		if (InActor->GetRootComponent() == nullptr)
		{
			// Set as root component if the actor doesn't have a root component
			InActor->SetRootComponent(SceneComponent);
		}
		else
		{
			// Attach to actor root component by default if the actor has a root component
			FAttachmentTransformRules AttachmentRules(EAttachmentRule::KeepRelative, false);
			SceneComponent->AttachToComponent(InActor->GetRootComponent(), AttachmentRules);
		}
	}

	Component->RegisterComponent();

	return Component;
}

FAngelscriptBinds::FBind Bind_UActorComponent([]
{
	FAngelscriptBinds Binds = FAngelscriptBinds::ExistingClass("UActorComponent");
	Binds.Method("void MarkRenderStateDirty()", [](UActorComponent* Component)
	{
		Component->MarkRenderStateDirty();
	});;

	Binds.Method("void SetbTickInEditor(bool Value)", [](UActorComponent* Component, bool bTickInEditor)
	{
		Component->bTickInEditor = bTickInEditor;
	});
});

FAngelscriptBinds::FBind Bind_Components((int32)FAngelscriptBinds::EOrder::Late + 150, []
{
	for (UClass* Class : TObjectRange<UClass>())
	{
		if (!Class->IsChildOf(UActorComponent::StaticClass()))
			continue;

		auto Type = FAngelscriptType::GetByClass(Class);
		if (!Type.IsValid())
			continue;

		FString ClassName = Type->GetAngelscriptTypeName();
		FAngelscriptBinds Binds = FAngelscriptBinds::ExistingClass(TCHAR_TO_ANSI(*ClassName));
		FString Decl = FString::Printf(TEXT("%s f(AActor@ InActor, FName Name = NAME_None)"), *ClassName);

		Binds.Factory(TCHAR_TO_ANSI(*Decl),
		[](AActor* InActor, FName Name) -> UActorComponent*
		{
			UClass* ComponentClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
			return ASAddComponent(ComponentClass, InActor, Name);
		}, Class);

		// Static accessors to get or create components
		{
			FAngelscriptBinds::FNamespace ns(TCHAR_TO_ANSI(*ClassName));

			// UActorComponent::Get(Actor)
			{
				FString FuncDecl = FString::Printf(TEXT("%s Get(AActor Actor, const FName& WithName = NAME_None)"), *ClassName);
				FAngelscriptBinds::BindGlobalFunction(TCHAR_TO_ANSI(*FuncDecl),
				[](AActor* OnActor, const FName& WithName) -> UActorComponent*
				{
					if (OnActor == nullptr)
					{
						FAngelscriptManager::Throw("Actor was null.");
						return nullptr;
					}

					// If a name is passed in, always find a component with that name only
					UClass* ComponentClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
					if (WithName == NAME_None)
					{
						for (UActorComponent* Comp : OnActor->GetComponents())
						{
							if (Comp->IsA(ComponentClass))
								return Comp;
						}
					}
					else
					{
						for (UActorComponent* Comp : OnActor->GetComponents())
						{
							if (Comp->GetFName() != WithName)
								continue;
							if (Comp->IsA(ComponentClass))
								return Comp;
						}
					}

					return nullptr;
				}, Class);
			}

			// UActorComponent::GetAll(Actor, TArray<UActorComponent>& )
			{
				FString FuncDecl = FString::Printf(TEXT("void GetAll(AActor Actor, TArray<%s>& OutComponents)"), *ClassName);
				FAngelscriptBinds::BindGlobalFunction(TCHAR_TO_ANSI(*FuncDecl),
				[](AActor* OnActor, TArray<UActorComponent*>& OutComponents)
				{
					if (OnActor == nullptr)
					{
						FAngelscriptManager::Throw("Actor was null.");
						return;
					}

					UClass* ComponentClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
					for (UActorComponent* Comp : OnActor->GetComponents())
					{
						if (Comp->IsA(ComponentClass))
							OutComponents.Add(Comp);
					}
				}, Class);
			}

			// UActorComponent::GetOrCreate(Actor)
			{
				FString FuncDecl = FString::Printf(TEXT("%s GetOrCreate(AActor Actor, const FName& WithName = NAME_None)"), *ClassName);
				FAngelscriptBinds::BindGlobalFunction(TCHAR_TO_ANSI(*FuncDecl),
				[](AActor* OnActor, const FName& WithName) -> UActorComponent*
				{
					if (OnActor == nullptr)
					{
						FAngelscriptManager::Throw("Actor was null.");
						return nullptr;
					}

					// If a name is passed in, always find a component with that name only, or create it
					UClass* ComponentClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
					if (WithName == NAME_None)
					{
						for (UActorComponent* Comp : OnActor->GetComponents())
						{
							if (Comp->IsA(ComponentClass))
								return Comp;
						}
					}
					else
					{
						for (UActorComponent* Comp : OnActor->GetComponents())
						{
							if (Comp->GetFName() != WithName)
								continue;
							if (Comp->IsA(ComponentClass))
								return Comp;
						}
					}

					return ASAddComponent(ComponentClass, OnActor, WithName);
				}, Class);
			}

			// UActorComponent::Create(Actor)
			{
				FString FuncDecl = FString::Printf(TEXT("%s Create(AActor Actor, const FName& WithName = NAME_None)"), *ClassName);
				FAngelscriptBinds::BindGlobalFunction(TCHAR_TO_ANSI(*FuncDecl),
				[](AActor* OnActor, const FName& WithName) -> UActorComponent*
				{
					UClass* ComponentClass = FAngelscriptManager::GetCurrentFunctionUserData<UClass>();
					return ASAddComponent(ComponentClass, OnActor, WithName);
				}, Class);
			}
		}
	}

	FAngelscriptBinds::BindGlobalFunction("void __Actor_GetComponentByClass(AActor Actor, UClass Class, ?& OutComponent, const FName& WithName)",
	[](AActor* OnActor, UClass* ComponentClass, UActorComponent*& OutComponent, int TypeId, const FName& WithName)
	{
		if (OnActor == nullptr)
		{
			FAngelscriptManager::Throw("Actor was null.");
			return;
		}

		if (ComponentClass == nullptr)
		{
			FAngelscriptManager::Throw("Class was null.");
			return;
		}

		// If a name is passed in, always find a component with that name only, or create it
		if (WithName == NAME_None)
		{
			for (UActorComponent* Comp : OnActor->GetComponents())
			{
				if (Comp->IsA(ComponentClass))
				{
					OutComponent = Comp;
					return;
				}
			}
		}
		else
		{
			for (UActorComponent* Comp : OnActor->GetComponents())
			{
				if (Comp->GetFName() != WithName)
					continue;
				if (Comp->IsA(ComponentClass))
				{
					OutComponent = Comp;
					return;
				}
			}
		}
	});

	FAngelscriptBinds::BindGlobalFunction("void __Actor_GetOrCreateComponentByClass(AActor Actor, UClass Class, ?& OutComponent, const FName& WithName)",
	[](AActor* OnActor, UClass* ComponentClass, UActorComponent*& OutComponent, int TypeId, const FName& WithName)
	{
		if (OnActor == nullptr)
		{
			FAngelscriptManager::Throw("Actor was null.");
			return;
		}

		if (ComponentClass == nullptr)
		{
			FAngelscriptManager::Throw("Class was null.");
			return;
		}

		// If a name is passed in, always find a component with that name only, or create it
		if (WithName == NAME_None)
		{
			for (UActorComponent* Comp : OnActor->GetComponents())
			{
				if (Comp->IsA(ComponentClass))
				{
					OutComponent = Comp;
					return;
				}
			}
		}
		else
		{
			for (UActorComponent* Comp : OnActor->GetComponents())
			{
				if (Comp->GetFName() != WithName)
					continue;
				if (Comp->IsA(ComponentClass))
				{
					OutComponent = Comp;
					return;
				}
			}
		}

		OutComponent = ASAddComponent(ComponentClass, OnActor, WithName);
		return;
	});

	FAngelscriptBinds::BindGlobalFunction("void __Actor_GetAllComponentsByClass(AActor Actor, UClass Class, ?& OutComponents)",
	[](AActor* OnActor, UClass* ComponentClass, TArray<UActorComponent*>& OutComponents, int TypeId)
	{
		if (OnActor == nullptr)
		{
			FAngelscriptManager::Throw("Actor was null.");
			return;
		}

		if (ComponentClass == nullptr)
		{
			FAngelscriptManager::Throw("Class was null.");
			return;
		}

		for (UActorComponent* Comp : OnActor->GetComponents())
		{
			if (Comp->IsA(ComponentClass))
				OutComponents.Add(Comp);
		}
	});

	FAngelscriptBinds::BindGlobalFunction("void __Actor_CreateComponentByClass(AActor Actor, UClass Class, ?& OutComponent, const FName& WithName)",
	[](AActor* OnActor, UClass* ComponentClass, UActorComponent*& OutComponent, int TypeId, const FName& WithName)
	{
		OutComponent = ASAddComponent(ComponentClass, OnActor, WithName);
		return;
	});
});
