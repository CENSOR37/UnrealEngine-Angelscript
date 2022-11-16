// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/Set.h"
#include "CoreMinimal.h"
#include "Serialization/ArchiveUObject.h"

class FArchive;
class UObject;

class COREUOBJECT_API FArchiveHasReferences : private FArchiveUObject
{
public:
	FArchiveHasReferences(UObject* InTarget, const TSet<UObject*>& InPotentiallyReferencedObjects);

	bool HasReferences() const { return Result; }

	static TArray<UObject*> GetAllReferencers(const TArray<UObject*>& Referencees, const TSet<UObject*>* ObjectsToIgnore );
	static TArray<UObject*> GetAllReferencers(const TSet<UObject*>& Referencees, const TSet<UObject*>* ObjectsToIgnore );

// HAZE FIX(LV): Add a pre-cache for referencer lookups during hot reloads for performance
	static void CacheReferencersForObjects(const TSet<UObject*>& Referencees);
	static void ClearReferencerCache();
// END HAZE FIX

private:
	virtual FArchive& operator<<( UObject*& Obj ) override;

	UObject* Target;
	const TSet<UObject*>& PotentiallyReferencedObjects;
	bool Result;
};
