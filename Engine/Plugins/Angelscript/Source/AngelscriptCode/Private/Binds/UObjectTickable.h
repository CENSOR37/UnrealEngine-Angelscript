#pragma once

#include "CoreMinimal.h"
#include "UObjectTickable.generated.h"

UCLASS(Blueprintable)
class ANGELSCRIPTCODE_API UObjectTickable : public UObject, public FTickableGameObject
{
	GENERATED_BODY()

public:
	UPROPERTY(ScriptReadWrite)
	UWorld* World;

	virtual UWorld* GetWorld() const override;

	UFUNCTION(ScriptCallable)
	void SetWorld(UWorld* InWorld);

	UFUNCTION(ScriptCallable)
	void SetWorldContext(UObject* WorldContext);

	UFUNCTION(ScriptCallable)
	void DestroyObject()
	{
		MarkPendingKill();
	}

	UFUNCTION(BlueprintImplementableEvent)
	void BP_Tick(float DeltaTime);

	bool IsTickableWhenPaused() const override { return true; }
	UWorld* GetTickableGameObjectWorld() const { return GetWorld(); }
	bool IsTickable() const override { return !HasAnyFlags(RF_ClassDefaultObject); }

	void Tick(float DeltaTime) override;
	TStatId GetStatId() const override;
};