#pragma once

#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"

#include "GameplayLibrary.generated.h"

/** Delegate called from AsyncLoadGameFromSlot. First two parameters are passed in SlotName and UserIndex, third
 * parameter is a bool indicating success (true) or failure (false).
 */
DECLARE_DYNAMIC_DELEGATE_ThreeParams(
	FAsyncSaveGameToSlotDynamicDelegate, const FString&, SlotName, const int32, UserIndex, bool, bSuccess);

UCLASS(MinimalAPI)
class UGameplayLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(ScriptCallable)
	static void AsyncSaveGameToSlot(USaveGame* SaveGameObject, const FString& SlotName, const int32 UserIndex,
		FAsyncSaveGameToSlotDynamicDelegate Delegate)
	{
		UGameplayStatics::AsyncSaveGameToSlot(SaveGameObject, SlotName, UserIndex,
			FAsyncSaveGameToSlotDelegate::CreateLambda(
				[Delegate](const FString& InSlotName, const int32 InUserIndex, bool bSuccess)
				{ Delegate.ExecuteIfBound(InSlotName, InUserIndex, bSuccess); }));
	}
};
