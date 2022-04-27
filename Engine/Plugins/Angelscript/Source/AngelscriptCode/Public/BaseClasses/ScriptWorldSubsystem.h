#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ScriptWorldSubsystem.generated.h"

UCLASS(Blueprintable, Abstract)
class ANGELSCRIPTCODE_API UScriptWorldSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:

	// Create this subsystem for worlds representing levels loaded in the editor
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Subsystem")
	bool bCreateForLevelEditorWorlds = false;

	// Create this subsystem for worlds in gameplay (including Play-In-Editor)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Subsystem")
	bool bCreateForGameWorlds = true;

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override
	{
		if (IsUnreachable())
			return false;

		UWorld* World = Cast<UWorld>(Outer);
		switch (World->WorldType)
		{
		case EWorldType::Game:
		case EWorldType::PIE:
			if (!bCreateForGameWorlds)
				return false;
		break;
		case EWorldType::Editor:
			if (!bCreateForLevelEditorWorlds)
				return false;
		break;
		default:
			return false;
		break;
		}

		return BP_ShouldCreateSubsystem(Outer);
	}

	virtual void Initialize(FSubsystemCollectionBase& Collection) override
	{
		if (!IsUnreachable())
			BP_Initialize();
	}

	virtual void Deinitialize() override
	{
		if (!IsUnreachable())
			BP_Deinitialize();
	}

	virtual void PostInitialize() override
	{
		if (!IsUnreachable())
			BP_PostInitialize();
	}

	virtual void Tick(float DeltaTime) override
	{
		if (!IsUnreachable())
			BP_Tick(DeltaTime);
	}

	virtual void OnWorldBeginPlay(UWorld& InWorld) override
	{
		if (!IsUnreachable())
			BP_OnWorldBeginPlay();
	}

	virtual void OnWorldComponentsUpdated(UWorld& InWorld) override
	{
		if (!IsUnreachable())
			BP_OnWorldComponentsUpdated();
	}

	virtual void UpdateStreamingState() override
	{
		if (!IsUnreachable())
			BP_UpdateStreamingState();
	}

	UFUNCTION(BlueprintNativeEvent)
	bool BP_ShouldCreateSubsystem(UObject* Outer) const;
	bool BP_ShouldCreateSubsystem_Implementation(UObject* Outer) const { return true; }

	UFUNCTION(BlueprintImplementableEvent)
	void BP_Initialize();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_Deinitialize();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_PostInitialize();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnWorldBeginPlay();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnWorldComponentsUpdated();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_UpdateStreamingState();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_Tick(float DeltaTime);

	virtual TStatId GetStatId() const override
	{
		return GetStatID();
	}

};