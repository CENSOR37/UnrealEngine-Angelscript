#include "CoreMinimal.h"

#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

#include "UObject/UObjectIterator.h"
#include "UObject/Class.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"


FAngelscriptBinds::FBind Bind_UPrimitiveComponent([]
{
	FAngelscriptBinds UPrimitiveComponent_ = FAngelscriptBinds::ExistingClass("UPrimitiveComponent");

	UPrimitiveComponent_.Method("FVector GetBoundingBoxExtents() const", [](const UPrimitiveComponent* Component)->FVector
	{
		return Component->GetCollisionShape().GetExtent();
	});

	UPrimitiveComponent_.Method("bool GetbSelectable() const", [](const UPrimitiveComponent* Component) -> bool
	{
		return Component->bSelectable;
	});

	UPrimitiveComponent_.Method("void SetbSelectable(bool bSelectable)", [](UPrimitiveComponent* Component, bool bSelectable)
	{
		Component->bSelectable = bSelectable;
	});
});