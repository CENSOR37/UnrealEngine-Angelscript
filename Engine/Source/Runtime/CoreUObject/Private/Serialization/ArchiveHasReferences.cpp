// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#include "Serialization/ArchiveHasReferences.h"

#include "UObject/UObjectIterator.h"

FArchiveHasReferences::FArchiveHasReferences(UObject* InTarget, const TSet<UObject*>& InPotentiallyReferencedObjects)
	: Target(InTarget)
	, PotentiallyReferencedObjects(InPotentiallyReferencedObjects)
	, Result(false)
{
	check(InTarget);

	ArIsObjectReferenceCollector = true;
	InTarget->Serialize(*this);

	class FArchiveProxyCollector : public FReferenceCollector
	{
		/** Archive we are a proxy for */
		FArchive& Archive;
	public:
		FArchiveProxyCollector(FArchive& InArchive)
			: Archive(InArchive)
		{
		}
		virtual void HandleObjectReference(UObject*& Object, const UObject* ReferencingObject, const UProperty* ReferencingProperty) override
		{
			Archive << Object;
		}
		virtual void HandleObjectReferences(UObject** InObjects, const int32 ObjectNum, const UObject* InReferencingObject, const UProperty* InReferencingProperty) override
		{
			for (int32 ObjectIndex = 0; ObjectIndex < ObjectNum; ++ObjectIndex)
			{
				UObject*& Object = InObjects[ObjectIndex];
				Archive << Object;
			}
		}
		virtual bool IsIgnoringArchetypeRef() const override
		{
			return false;
		}
		virtual bool IsIgnoringTransient() const override
		{
			return false;
		}
	} ArchiveProxyCollector(*this);

	if(!Result)
	{
		InTarget->GetClass()->CallAddReferencedObjects(InTarget, ArchiveProxyCollector);
	}
}

FArchive& FArchiveHasReferences::operator<<( UObject*& Obj )
{
	if ( Obj != nullptr && Obj != Target )
	{
		if(PotentiallyReferencedObjects.Contains(Obj))
		{
			Result = true;
		}
	}
	return *this;
}

// HAZE FIX(LV): Add a pre-cache for referencer lookups during hot reloads for performance
/**
 * This caches referencers for a set of objects at a specific time. Because hot reload
 * looks for references to classes many times, this significantly improves hot reload 
 * performance.
 *
 * OBS! Make sure objects don't have a chance to be changed while the cache is up,
 * or the referencers returned could be wrong.
 */
struct FReferencerCache : public FArchiveUObject, public FReferenceCollector, public FUObjectArray::FUObjectCreateListener, public FUObjectArray::FUObjectDeleteListener
{
	bool bShutdown = false;

	FReferencerCache(const TSet<UObject*>& CachedReferencedObjects)
	{
		ArIsObjectReferenceCollector = true;

		for (UObject* Obj : CachedReferencedObjects)
			CachedReferencers.Add(Obj);

		for (FObjectIterator It; It; ++It)
			ProcessObject(*It);

		GUObjectArray.AddUObjectCreateListener(this);
		GUObjectArray.AddUObjectDeleteListener(this);
	}

	~FReferencerCache()
	{
		if (!bShutdown)
		{
			GUObjectArray.RemoveUObjectCreateListener(this);
			GUObjectArray.RemoveUObjectDeleteListener(this);
		}
	}

	TSet<UObject*>* GetCachedReferencers(UObject* Object)
	{
		// If any objects have been deleted but not reused we can't use the cache anymore :(
		if (DeletedObjects.Num() != 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("Object was deleted during referencer cache uptime, this will invalidate the referencer cache and cause performance loss."));
			ensure(false);
			return nullptr;
		}

		// Process anything that hasn't been processed yet
		for (UObject* Obj : UnprocessedObjects)
			ProcessObject(Obj);
		UnprocessedObjects.Empty();

		TSet<UObject*>* CachedList = CachedReferencers.Find(Object);
		if (CachedList == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Requested an object that wasn't in the refencer cache while a referencer cache was existing."));
		}

		return CachedList;
	}

	FORCEINLINE void ProcessObject(UObject* Obj)
	{
		CurrentObject = Obj;
		CurrentObject->Serialize(*this);
		CurrentObject->GetClass()->CallAddReferencedObjects(CurrentObject, *this);
	}

	void NotifyUObjectCreated(const class UObjectBase *Object, int32 Index)
	{
		DeletedObjects.Remove((UObject*)Object);
		UnprocessedObjects.Add((UObject*)Object);
	}

	void NotifyUObjectDeleted(const class UObjectBase *Object, int32 Index)
	{
		DeletedObjects.Add((UObject*)Object);
	}

	void OnUObjectArrayShutdown()
	{
		GUObjectArray.RemoveUObjectCreateListener(this);
		GUObjectArray.RemoveUObjectDeleteListener(this);
		bShutdown = true;
	}

	virtual FArchive& operator<<( UObject*& Obj ) override
	{
		TSet<UObject*>* ReferencerList = CachedReferencers.Find(Obj);
		if (ReferencerList != nullptr)
			ReferencerList->Add(CurrentObject);
		return *this;
	}

	virtual void HandleObjectReference(UObject*& Object, const UObject* ReferencingObject, const UProperty* ReferencingProperty) override
	{
		*this << Object;
	}

	virtual void HandleObjectReferences(UObject** InObjects, const int32 ObjectNum, const UObject* InReferencingObject, const UProperty* InReferencingProperty) override
	{
		for (int32 ObjectIndex = 0; ObjectIndex < ObjectNum; ++ObjectIndex)
		{
			UObject*& Object = InObjects[ObjectIndex];
			*this << Object;
		}
	}

	virtual bool IsIgnoringArchetypeRef() const override
	{
		return false;
	}

	virtual bool IsIgnoringTransient() const override
	{
		return false;
	}

private:
	TMap<UObject*, TSet<UObject*>> CachedReferencers;
	TSet<UObject*> UnprocessedObjects;
	TSet<UObject*> DeletedObjects;
	UObject* CurrentObject = nullptr;
};

static FReferencerCache* GReferencerCache = nullptr;

void FArchiveHasReferences::CacheReferencersForObjects(const TSet<UObject*>& Referencees)
{
	check(GReferencerCache == nullptr);
	GReferencerCache = new FReferencerCache(Referencees);
}

void FArchiveHasReferences::ClearReferencerCache()
{
	check(GReferencerCache != nullptr);
	delete GReferencerCache;
	GReferencerCache = nullptr;
}

TArray<UObject*> FArchiveHasReferences::GetAllReferencers(const TArray<UObject*>& Referencees, const TSet<UObject*>* ObjectsToIgnore )
{
	return GetAllReferencers(TSet<UObject*>(Referencees), ObjectsToIgnore);
}

TArray<UObject*> FArchiveHasReferences::GetAllReferencers(const TSet<UObject*>& Referencees, const TSet<UObject*>* ObjectsToIgnore )
{
	TArray<UObject*> Ret;
	bool bDoManualLookup = true;

	// Apply cached referencers if a cache is up
	if (GReferencerCache != nullptr)
	{
		bDoManualLookup = false;

		TSet<UObject*> ReferencingObjects;
		for (UObject* Obj : Referencees)
		{
			TSet<UObject*>* CachedSet = GReferencerCache->GetCachedReferencers(Obj);
			if (CachedSet == nullptr)
			{
				// We couldn't find a cache for this object, so we need to do a manual lookup for everything
				bDoManualLookup = true;
				break;
			}

			ReferencingObjects.Append(*CachedSet);
		}

		// Remove any objects we're ignoring from the cached set
		if (ObjectsToIgnore != nullptr)
			ReferencingObjects = ReferencingObjects.Difference(*ObjectsToIgnore);

		// Remove objects that we're looking for references in from the cache
		for (UObject* Obj : Referencees)
			ReferencingObjects.Remove(Obj);

		if (!bDoManualLookup)
		{
			/*
			// Do a very slow verify that the referencing objects are the same
			auto* PrevCache = GReferencerCache;
			GReferencerCache = nullptr;
			TArray<UObject*> VerifyObjects = GetAllReferencers(Referencees, ObjectsToIgnore);

			for (UObject* Obj : VerifyObjects)
			{
				if (Obj->IsA<UGCObjectReferencer>())
					continue;
				check(ReferencingObjects.Contains(Obj));
			}

			GReferencerCache = PrevCache;
			*/

			return ReferencingObjects.Array();
		}
	}

	if(bDoManualLookup)
	{
		for (FObjectIterator It; It; ++It)
		{
			UObject* PotentialReferencer = *It;
			if (ObjectsToIgnore && ObjectsToIgnore->Contains(PotentialReferencer))
			{
				continue;
			}

			if ( !Referencees.Contains(PotentialReferencer) )
			{
				// serialize the object, looking for any to SourceObjectsSet:
				FArchiveHasReferences HasReferences(PotentialReferencer, Referencees);
				if(HasReferences.HasReferences())
				{
					Ret.Add(PotentialReferencer);
				}
			}
		}
	}
	return Ret;
}

// END HAZE FIX
