#include "Engine/Engine.h"

#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"
#include "UObject/ObjectRedirector.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"
#include "AngelscriptDocs.h"
#include "AngelscriptCodeModule.h"
#include "AngelscriptSettings.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"

#include "ClassGenerator/ASClass.h"
#include "Engine/SimpleConstructionScript.h"

#include "Helper_ToString.h"

#if WITH_EDITOR
#include "UObject/MetaData.h"
#endif

#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

/**
 * Binds default methods that all UObjects have
 */
AS_FORCE_LINK const FAngelscriptBinds::FBind Bind_UObject_Base((int32)FAngelscriptBinds::EOrder::Late-1, []
{
	auto UObject_ = FAngelscriptBinds::ExistingClass("UObject");
	UObject_.Method("void AddToRoot()", METHOD_TRIVIAL(UObject, AddToRoot));
	UObject_.Method("void RemoveFromRoot()", METHOD_TRIVIAL(UObject, RemoveFromRoot));
	UObject_.Method("bool GetIsRooted() const", METHOD_TRIVIAL(UObject, IsRooted));
	UObject_.Method("bool IsTransient() const", [](UObject* Object) { return Object->HasAnyFlags(RF_Transient); });
	UObject_.Method("bool Modify(bool bAlwaysMarkDirty = true)", METHOD(UObject, Modify));
	UObject_.Method("void SetTransactional(bool bTransactional)", [](UObject* Object, bool bTransactional)
	{
		if (bTransactional)
			Object->SetFlags(RF_Transactional);
		else
			Object->ClearFlags(RF_Transactional);
	});

#if !WITH_ANGELSCRIPT_HAZE
	UObject_.Method("bool IsSupportedForNetworking() const", METHOD_TRIVIAL(UObject, IsSupportedForNetworking));
#endif

	UObject_.Method("UClass GetClass() const", METHOD_TRIVIAL(UObject, GetClass));
	UObject_.Method("UObject GetOuter() const", METHOD_TRIVIAL(UObject, GetOuter));
	UObject_.Method("UPackage GetOutermost() const", METHOD_TRIVIAL(UObject, GetOutermost));
	UObject_.Method("UPackage GetPackage() const", METHOD_TRIVIAL(UObject, GetPackage));
	UObject_.Method("bool MarkPackageDirty() const allow_discard", METHOD_TRIVIAL(UObject, MarkPackageDirty));
	UObject_.Method("UWorld GetWorld() const", METHOD_TRIVIAL(UObject, GetWorld));

	UObject_.Method("FName GetName() const", METHODPR_TRIVIAL(FName, UObject, GetFName, () const));

	UObject_.Method("FString GetFullName(const UObject StopOuter = nullptr) const", [](const UObject* Object, const UObject* StopOuter) -> FString
	{
		return Object->GetFullName(StopOuter);
	});

	UObject_.Method("FString GetPathName(const UObject StopOuter = nullptr) const", METHODPR_TRIVIAL(FString, UObject, GetPathName, (const UObject*) const));

	UObject_.Method("bool IsA(const UClass Class) const", [](UObject* Object, UClass* Class)
	{
		if (Class == nullptr)
		{
			FAngelscriptManager::Throw("Class passed in to IsA was nullptr.");
			return false;
		}

		return Object->IsA(Class);
	});
	SCRIPT_BIND_DOCUMENTATION("Returns true if this object is of the specified type, or a child of that type.")

	// Save config property changes to ini files
	UObject_.Method("void SaveConfig()", [](UObject* Object)
	{
		Object->SaveConfig();
	});

	// Load config property changes from ini files
	UObject_.Method("void LoadConfig()", [](UObject* Object)
	{
		Object->LoadConfig();
	});

	// Reload config property changes from ini files
	UObject_.Method("void ReloadConfig()", [](UObject* Object)
	{
		Object->ReloadConfig();
	});

	// Ability to copy all properties from a different object
	UObject_.Method("void CopyScriptPropertiesFrom(const UObject OtherObject)",
	[](UObject* Object, const UObject* OtherObject)
	{
		*(asIScriptObject*)Object = *(asIScriptObject*)OtherObject;
	});

	// Down-casting is handled generically so we don't have to register a gajillion different functions
	UObject_.Method("void opCast(?& Address) const",
	[](UObject* Object, void* OutAddress, int TypeId)
	{
		// Can't cast if it's not a handle, need to store somewhere
		if (!(TypeId & asTYPEID_OBJHANDLE))
			return;

		auto& Manager = FAngelscriptManager::Get();
		asCObjectType* ScriptType = (asCObjectType*)Manager.Engine->GetTypeInfoById(TypeId);
		checkSlow(ScriptType != nullptr);

		// Structs cannot be cast to uobjects
		if (ScriptType->GetFlags() & asOBJ_VALUE)
			return;

		UClass* AssociatedClass = (UClass*)ScriptType->GetUserData();
		checkSlow(AssociatedClass != nullptr);

		// The cast is valid if the script type we're casting to
		// has a UClass associated with it that is one of the
		// parent classes of our UObject.
		if (Object->IsA(AssociatedClass))
		{
			*(UObject**)OutAddress = Object;
		}
		else
		{
			*(UObject**)OutAddress = nullptr;
		}
	});
	SCRIPT_TRIVIAL_NATIVE_UOBJECT_CAST(UObject_, TEXT("?"), false);

	FToStringHelper::Register(TEXT("UObject"), [](void* Ptr, FString& Str)
	{
		UObject* Object = (UObject*)Ptr;
		if (Object == nullptr)
		{
			Str += TEXT("{ nullptr }");
		}
		else
		{
			UClass* ObjClass = Object->GetClass();

			FString Suffix;
			auto& Delegate = FAngelscriptCodeModule::GetDebugObjectSuffix();
			if (Delegate.IsBound())
			{
				Delegate.Execute(Object, Suffix);
			}

#if WITH_EDITOR
			if (AActor* Actor = Cast<AActor>(Object))
			{
				Str += FString::Printf(TEXT("{ %s %s(%s%s) (ID: %s) }"),
					*Actor->GetActorLabel(),
					*Suffix,
					(ObjClass->HasAnyClassFlags(CLASS_Native) || ObjClass->bIsScriptClass) ? ObjClass->GetPrefixCPP() : TEXT(""),
					*ObjClass->GetName(),
					*Object->GetName());
			}
			else
#endif
			{

				Str += FString::Printf(TEXT("{ %s %s(%s%s) }"),
					*Object->GetName(),
					*Suffix,
					(ObjClass->HasAnyClassFlags(CLASS_Native) || ObjClass->bIsScriptClass) ? ObjClass->GetPrefixCPP() : TEXT(""),
					*ObjClass->GetName());
			}
		}
	}, /*bImplicitConversion = */false, /*bIsHandleType = */true);

	FAngelscriptBinds::BindGlobalFunction("bool IsValid(const UObject Object)", FUNCPR_TRIVIAL(bool, ::IsValid, (UObject*)));
	SCRIPT_BIND_DOCUMENTATION("Returns true if the object is usable: non-null and not pending kill");
});

/**
 * Binds default methods that all UClasses have
 */
AS_FORCE_LINK const FAngelscriptBinds::FBind Bind_UClass_Base((int32)FAngelscriptBinds::EOrder::Late-1, []
{
	auto UClass_ = FAngelscriptBinds::ExistingClass("UClass");
	UClass_.Method("UObject GetDefaultObject() const", [](UClass* Class)
	{
		return Class->GetDefaultObject();
	});

	UClass_.Method("bool IsChildOf(UClass Other) const", METHODPR_TRIVIAL(bool, UClass, IsChildOf, (const UStruct*) const));
	SCRIPT_BIND_DOCUMENTATION("Returns true if this class either is the same class, or is a child class of the other class.")

	UClass_.Method("bool IsAbstract() const", [](UClass* Class)
	{
		return Class->HasAnyClassFlags(CLASS_Abstract);
	});

	UClass_.Method("UClass GetSuperClass() const", [](UClass* Class) -> UClass*
	{
		return Class->GetSuperClass();
	});

	{
		FAngelscriptBinds::FNamespace ns("UClass");
		FAngelscriptBinds::BindGlobalFunction("TArray<UClass> GetAllSubclassesOf(UClass Class, bool bIncludeAbstractClasses = false)",
		[](UClass* ParentClass, bool bIncludeAbstractClasses) -> TArray<UClass*>
		{
			TArray<UClass*> Subclasses;
			if (ParentClass == nullptr)
				return Subclasses;

			for (TObjectIterator<UClass> ClassIt; ClassIt; ++ClassIt)
			{
				UClass* Class = *ClassIt;
				if (!ensure(Class))
					continue;
				if (Class->HasAnyClassFlags(CLASS_Deprecated | CLASS_NewerVersionExists))
					continue;
				if (!bIncludeAbstractClasses && Class->HasAnyClassFlags(CLASS_Abstract))
					continue;

				if (!Class->IsChildOf(ParentClass))
					continue;

				Subclasses.Add(Class);
			}

			return Subclasses;
		});
	}
});

static UObject* GetASConstructionScriptObject()
{
	auto* Context = asGetActiveContext();
	if (Context == nullptr)
		return nullptr;

	int32 StackDepth = Context->GetCallstackSize();
	for (int32 Frame = 0; Frame < StackDepth; ++Frame)
	{
		int ThisType = Context->GetThisTypeId(Frame);
		if (ThisType == 0)
			continue;

		auto* TypeInfo = Context->GetEngine()->GetTypeInfoById(ThisType);
		if (TypeInfo == nullptr)
			continue;

		const bool bIsScriptObject = (TypeInfo->GetFlags() & asOBJ_SCRIPT_OBJECT) != 0;
		const bool bIsRefObject = (TypeInfo->GetFlags() & asOBJ_REF) != 0;

		if (!bIsScriptObject || !bIsRefObject)
			continue;

		UObject* ThisObj = (UObject*)Context->GetThisPointer(Frame);
		if (ThisObj == nullptr)
			continue;

		// Check for functions being construct or defaults
		asIScriptFunction* Func = Context->GetFunction(Frame);
		UClass* CheckClass = ThisObj->GetClass();
		while (CheckClass != nullptr)
		{
			UASClass* ASClass = Cast<UASClass>(CheckClass);
			if (ASClass != nullptr)
			{
				if (ASClass->ConstructFunction == Func)
					return ThisObj;
				if (ASClass->DefaultsFunction == Func)
					return ThisObj;
			}

			CheckClass = CheckClass->GetSuperClass();
		}

		// Check for actors running construction scripts
		AActor* Actor = Cast<AActor>(ThisObj);
		if (Actor != nullptr)
		{
			if (Actor->IsRunningUserConstructionScript())
				return Actor;
		}
	}

	return nullptr;
}

static bool IsPlayingPIE()
{
#if WITH_EDITOR
	if (GEngine == nullptr)
		return false;
	for (auto& WorldContext : GEngine->GetWorldContexts())
	{
		if (WorldContext.WorldType == EWorldType::PIE)
			return true;
	}
#endif
	return false;
}

/**
 * Bind global operations manipulating or finding UObjects.
 */
static IAssetRegistry* GetBindAssetRegistry();
AS_FORCE_LINK const FAngelscriptBinds::FBind Bind_UObject_Operations((int32)FAngelscriptBinds::EOrder::Late-1, []
{
	FAngelscriptBinds::BindGlobalFunction("UPackage GetTransientPackage()", FUNC_TRIVIAL(GetTransientPackage));
	FAngelscriptBinds::BindGlobalFunction("UPackage GetAngelscriptPackage()", []() {
		return FAngelscriptManager::GetPackage();
	});

	FAngelscriptBinds::BindGlobalFunction(
	  "UObject NewObject(UObject Outer, UClass Class, FName Name = NAME_None, bool bTransient = false)",
	[](UObject* Outer, const UClass* Class, FName Name, bool bTransient) -> UObject*
	{
		if (Class == nullptr)
		{
			FAngelscriptManager::Throw("Class was nullptr.");
			return nullptr;
		}

		if (Outer == nullptr)
		{
			Outer = GetTransientPackage();
			bTransient = true;
		}

		EObjectFlags Flags = RF_NoFlags;
		if (bTransient)
			Flags |= RF_Transient;

		FAngelscriptExcludeScopeFromLoopTimeout TimeoutExclusion;
		return NewObject<UObject>(Outer, Class, Name, Flags);
	});

#if !WITH_ANGELSCRIPT_HAZE
	FAngelscriptBinds::BindGlobalFunction(
  	  "UObject LoadObject(UObject Outer, const FString& Name)",
	[](UObject* Outer, const FString& Name) -> UObject*
	{
		FAngelscriptExcludeScopeFromLoopTimeout TimeoutExclusion;
		return LoadObject<UObject>(Outer, *Name);
	});
#endif

	FAngelscriptBinds::BindGlobalFunction(
  	  "UObject FindObject(const FString& Name)",
	[](const FString& Name) -> UObject*
	{
		return FindObject<UObject>(nullptr, *Name);
	});

	FAngelscriptBinds::BindGlobalFunction(
	  "UObject FindObject(UObject Outer, const FString& Name)",
	[](UObject* Outer, const FString& Name) -> UObject*
	{
		return FindObject<UObject>(Outer, *Name);
	});

	// Used by asset literal blocks to create their asset objects
	FAngelscriptBinds::BindGlobalFunction(
	  "UObject __CreateLiteralAsset(UClass AssetClass, const FString& Name)",
	[](UClass* AssetClass, const FString& AssetName) -> UObject*
	{
		auto* AssetsPackage = FAngelscriptManager::Get().AssetsPackage;
		auto* ExistingObject = FindObject<UObject>(AssetsPackage, *AssetName);

#if AS_CAN_HOTRELOAD
		UObject* ReloadedObject = nullptr;
#endif

		if (ExistingObject != nullptr)
		{
#if AS_CAN_HOTRELOAD
			if (ExistingObject->GetClass()->HasAnyClassFlags(CLASS_NewerVersionExists))
			{
				static int32 AssetReplacementCounter = 1;
				FString NewName = FString::Printf(TEXT("REPLACED_ASSET_%s_%d"), *AssetName, AssetReplacementCounter++);
				ExistingObject->Rename(*NewName, nullptr, REN_DontCreateRedirectors);

				ReloadedObject = ExistingObject;
				ExistingObject = nullptr;
			}
			else
#endif
			if (!ExistingObject->IsA(AssetClass))
			{
				FAngelscriptManager::Throw(TCHAR_TO_ANSI(*FString::Printf(TEXT("Script literal asset %s of type %s was already declared before as a different type (%s)."),
					*AssetName, *AssetClass->GetName(),
					*ExistingObject->GetClass()->GetName())));
				return nullptr;
			}
		}

		if (ExistingObject == nullptr)
		{
			// Create a new object for this asset
			ExistingObject = NewObject<UObject>(
				AssetsPackage,
				AssetClass,
				*AssetName,
				RF_Public | RF_Standalone | RF_MarkAsRootSet);

#if WITH_EDITOR
			// Add a redirector from the old location where these assets used to live
			auto* ScriptPackage = FAngelscriptManager::Get().AngelscriptPackage;

			FString RedirectorName = TEXT("Asset_") + AssetName;
			UObjectRedirector* Redirector = FindObject<UObjectRedirector>(ScriptPackage, *RedirectorName);
			if (Redirector == nullptr)
				Redirector = NewObject<UObjectRedirector>(ScriptPackage, *RedirectorName, RF_Standalone | RF_Public);
			Redirector->DestinationObject = ExistingObject;

			// Add metadata so the script can be located
			if (AssetsPackage->HasMetaData())
			{
				FString Filename;
				int LineNumber;

				FAngelscriptManager::GetAngelscriptExecutionFileAndLine(Filename, LineNumber);

				AssetsPackage->GetMetaData()->SetValue(ExistingObject, TEXT("ScriptAssetFilename"), *Filename);
				AssetsPackage->GetMetaData()->SetValue(ExistingObject, TEXT("ScriptAssetLineNumber"), *FString::Printf(TEXT("%d"), LineNumber));
			}
#endif

#if AS_CAN_HOTRELOAD
			if (ReloadedObject != nullptr)
				FAngelscriptClassGenerator::OnLiteralAssetReload.Broadcast(ReloadedObject, ExistingObject);
#endif
		}
		else
		{
			// Reset all the properties in the asset, we're soft reloading it and want new data
			auto* CDO = AssetClass->GetDefaultObject();
			for (TFieldIterator<FProperty> It(AssetClass); It; ++It)
			{
				FProperty* Prop = *It;
				Prop->CopyCompleteValue_InContainer(ExistingObject, CDO);
			}
		}

		FAngelscriptCodeModule::GetOnLiteralAssetCreated().Broadcast(ExistingObject, AssetName);
		return ExistingObject;
	});

	FAngelscriptBinds::BindGlobalFunction(
	  "void __PostLiteralAssetSetup(UObject Asset, const FString& Name)",
	[](UObject* Asset, const FString& Name)
	{
		// Tell the loading system the literal asset exists
		NotifyRegistrationEvent(TEXT("/Script/AngelscriptAssets"), *Asset->GetName(), ENotifyRegistrationType::NRT_NoExportObject,
			ENotifyRegistrationPhase::NRP_Finished, nullptr, false, Asset);

		FAngelscriptCodeModule::GetPostLiteralAssetSetup().Broadcast(Asset, Name);
	});

	if (UAngelscriptSettings::Get().bAllowScriptAssetReferences)
	{
		auto AssetRef = FAngelscriptBinds::ReferenceClass("Asset");
		AssetRef.Factory("Asset f(const FString& Path)", [](const FString& Path) -> UObject*
		{
	#if WITH_EDITOR
			UObject* Asset = nullptr;
			bool bShouldForceLoad = false;

			UObject* ConstructingObject = UASClass::GetConstructingASObject();
			if (ConstructingObject == nullptr)
				ConstructingObject = GetASConstructionScriptObject();

			if (ConstructingObject == nullptr)
			{
				FAngelscriptManager::TraceError("Asset() can only resolve paths within 'default' statements or construction scripts.");
				return nullptr;
			}

			UASClass* ASClass = UASClass::GetFirstASClass(ConstructingObject);

			if (!ConstructingObject->GetClass()->IsChildOf(AActor::StaticClass())
				&& !ConstructingObject->GetClass()->IsChildOf(UActorComponent::StaticClass()))
			{
				FAngelscriptManager::TraceError("Asset() can only resolve paths on actor or component classes.");
				return nullptr;
			}

			// Force load in editor, but not in PIE
			bShouldForceLoad = !IsPlayingPIE() || IsInAsyncLoadingThread();

			bool bMissingIsError = true;
			bool bMissingIsThrow = IsPlayingPIE();

			// Determine whether what we're creating is a script CDO or a template in a script CDO
			bool bCreatingScriptCDO = false;
			if (ConstructingObject != nullptr)
			{
				const bool bIsCDO = ConstructingObject->HasAnyFlags(RF_ClassDefaultObject);
				const bool bIsArchetype = ConstructingObject->HasAnyFlags(RF_ArchetypeObject);
				const bool bIsASClass = ConstructingObject->GetClass()->bIsScriptClass;
				if (bIsASClass && bIsCDO)
				{
					// CDOs for script classes should not resolve assets during cook
					bCreatingScriptCDO = true;
				}
				else if (bIsASClass && bIsArchetype)
				{
					// Archetypes of components inside CDOs for script actor classes should not resolve during cook
					UObject* OuterObject = ConstructingObject->GetOuter();
					if (OuterObject != nullptr && OuterObject->GetClass()->bIsScriptClass && OuterObject->HasAnyFlags(RF_ClassDefaultObject))
						bCreatingScriptCDO = true;
				}
			}

			const bool bIsCooking = IsRunningCommandlet();
			if (bIsCooking)
			{
				if (bCreatingScriptCDO)
					return nullptr;

				if (!FAngelscriptManager::bTestErrors)
					bMissingIsError = false;
			}

			// In PIE, if we're dynamically spawning an object (no force load),
			// and the object we're constructing is not a BP subclass, then this
			// load will fail in cooked, so we should error out now.
			if (!bShouldForceLoad)
			{
				bool bWouldAssetBeLoaded = false;

				// If the level we're in is not yet visible, we're duplicating
				// a level during PIE, which should be fine for loading assets
				ULevel* FoundLevel = nullptr;
				auto* CheckForLevel = ConstructingObject;
				while (CheckForLevel != nullptr)
				{
					FoundLevel = Cast<ULevel>(CheckForLevel);
					if (FoundLevel != nullptr)
						break;
					CheckForLevel = CheckForLevel->GetOuter();
				}

				if (FoundLevel != nullptr && !FoundLevel->bIsVisible)
				{
					bWouldAssetBeLoaded = true;
				}

				// If we have a blueprint class, then the property in the blueprint class would
				// have been set, so the asset would definitely be loaded
				if (auto* BPClass = Cast<UBlueprintGeneratedClass>(ConstructingObject->GetClass()))
				{
					bWouldAssetBeLoaded = true;
				}

				// If we are a being created as a default object that's part of a class that
				// is a blueprint class, then the asset will definitely be loaded
				if (auto* Component = Cast<UActorComponent>(ConstructingObject))
				{
					if (auto* Actor = Component->GetOwner())
					{
						if (!Actor->HasActorBegunPlay())
						{
							if (auto* ActorBPClass = Cast<UBlueprintGeneratedClass>(Actor->GetClass()))
							{
								if (ActorBPClass->GetDefaultSubobjectByName(Component->GetFName()) != nullptr)
								{
									bWouldAssetBeLoaded = true;
								}

								auto* CheckBPClass = ActorBPClass;
								while (CheckBPClass != nullptr)
								{
									if (CheckBPClass->SimpleConstructionScript != nullptr
										&& CheckBPClass->SimpleConstructionScript->FindSCSNode(Component->GetFName()) != nullptr)
									{
										bWouldAssetBeLoaded = true;
									}

									CheckBPClass = Cast<UBlueprintGeneratedClass>(CheckBPClass->GetSuperClass());
								}
							}
						}
					}
				}

				// If this is part of a hot reload, don't bother checking for loaded
				if (FAngelscriptManager::bIsHotReloading)
					bWouldAssetBeLoaded = true;

				// RF_WasLoaded usually indicates we're being loaded or duplicated
				// from something in the level already, which we should allow
				if (ConstructingObject->HasAnyFlags(RF_WasLoaded))
					bWouldAssetBeLoaded = true;

				// If we're instantiating a script CDO during PIE that must mean
				// we're in EnsureFullyConstructed for a partially constructed script class.
				// These are fine to load in PIE, since cooked will have them present at all times.
				if (bCreatingScriptCDO)
					bWouldAssetBeLoaded = true;

				if (!bWouldAssetBeLoaded)
				{
					FString Msg = FString::Printf(TEXT("Asset() is only allowed on actors/components placed in the level, or if a blueprint subclass exists. Dynamically spawned script class %s cannot load asset at path '%s'."), *ConstructingObject->GetName(), *Path);
					FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Msg));
					return nullptr;
				}
				else
				{
					// If the asset would be loaded, that means we should load it now,
					// even if it isn't already loaded. This will cause a hitch but only in editor.
					bShouldForceLoad = true;
				}
			}

			// Load or find the asset depending on where we're executing
			if (bShouldForceLoad)
				Asset = LoadObject<UObject>(nullptr, *Path);
			else
				Asset = FindObject<UObject>(nullptr, *Path);

			// Show the appropriate error if the asset is missing
			if (Asset == nullptr)
			{
				if (bMissingIsThrow)
				{
					FString Msg = FString::Printf(TEXT("Could not find default Asset() at path %s while constructing %s."), *Path, *ConstructingObject->GetName());
					FAngelscriptManager::Throw(TCHAR_TO_ANSI(*Msg));
				}
				else if (bMissingIsError)
				{
					if (bShouldForceLoad)
					{
						UE_LOG(Angelscript, Error, TEXT("Could not find default Asset() at path %s while constructing %s."), *Path, *ConstructingObject->GetName());
					}
					else
					{
						UE_LOG(Angelscript, Error, TEXT("Default Asset() at path %s was not loaded when object %s was constructed."), *Path, *ConstructingObject->GetName());
					}
				}
				else
				{
					if (bShouldForceLoad)
					{
						UE_LOG(Angelscript, Warning, TEXT("Could not find default Asset() at path %s while constructing %s."), *Path, *ConstructingObject->GetName());
					}
					else
					{
						UE_LOG(Angelscript, Warning, TEXT("Default Asset() at path %s was not loaded when object %s was constructed."), *Path, *ConstructingObject->GetName());
					}
				}

				return nullptr;
			}

			// Make sure the asset manager knows that there is a dependency here that wasn't there in editor!
			if (IsRunningCommandlet() && Asset != nullptr)
			{
				UPackage* PackageCausingLoad = ConstructingObject->GetOutermost();
				UPackage* PackageOfObject = Asset->GetOutermost();
				if (PackageCausingLoad != nullptr && PackageOfObject != nullptr)
				{
					if (IAssetRegistry* AssetRegistry = GetBindAssetRegistry())
					{
						extern ASSETREGISTRY_API void Hack_AddManualAssetDependency(IAssetRegistry& AssetRegistry, FName ReferencerPackage, FName DependencyPackage);
						Hack_AddManualAssetDependency(*AssetRegistry, PackageCausingLoad->GetFName(), PackageOfObject->GetFName());
					}
				}
			}

			// Resolve a redirector if we loaded one
			if (auto* Redirector = Cast<UObjectRedirector>(Asset))
				Asset = Redirector->DestinationObject;

			return Asset;
	#else
			// Outside the editor we should *never* load anything.
			return nullptr;
	#endif
		});

		AssetRef.Method("void opImplCast(?&) const", [](UObject* Object, void* OutAddress, int TypeId)
		{
			// Can't cast if it's not a handle, need to store somewhere
			if (!(TypeId & asTYPEID_OBJHANDLE))
				return;

			auto& Manager = FAngelscriptManager::Get();
			asCObjectType* ScriptType = (asCObjectType*)Manager.Engine->GetTypeInfoById(TypeId);

			// Structs cannot be cast to uobjects
			if (ScriptType->GetFlags() & asOBJ_VALUE)
				return;

			check(ScriptType != nullptr);

			UClass* AssociatedClass = (UClass*)ScriptType->GetUserData();

			check(AssociatedClass != nullptr);

			// The cast is valid if the script type we're casting to
			// has a UClass associated with it that is one of the
			// parent classes of our UObject.
			bool bCastIsValid = false;
			if (Object->IsA(AssociatedClass))
				bCastIsValid = true;

			if (bCastIsValid)
			{
				*(UObject**)OutAddress = Object;
			}
			else
			{
				FAngelscriptManager::Throw("Asset() is not of the right type for variable.");
			}
		});
	}
});

IAssetRegistry* GetBindAssetRegistry()
{
	static auto* AssetRegistryModule = FModuleManager::GetModulePtr<FAssetRegistryModule>(FName(TEXT("AssetRegistry")));
	static IAssetRegistry* AssetRegistry = AssetRegistryModule ? &AssetRegistryModule->Get() : nullptr;

	return AssetRegistry;
}
