#pragma once

#include "CoreMinimal.h"

#include "GameplayTasks/Classes/GameplayTask.h"

#include "GameplayTaskMixinLibrary.generated.h"

UCLASS(Meta = (ScriptMixin = "UGameplayTask"))
class UGameplayTaskMixinLibrary : public UObject
{
	GENERATED_BODY()

	UFUNCTION(ScriptCallable, Category = "Gameplay Tasks")
	static void ReadyForActivation(UGameplayTask* Task)
	{
		Task->ReadyForActivation();
	}
};
