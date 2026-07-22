#pragma once

#include "CoreMinimal.h"

#include "AngelscriptManager.h"

#include "ASStruct.generated.h"

UCLASS()
class ANGELSCRIPTCODE_API UASStruct : public UScriptStruct
{
	GENERATED_BODY()
public:
	UASStruct* NewerVersion = nullptr;
	class asITypeInfo* ScriptType = nullptr;
	FGuid Guid;
	bool bIsEditorOnlyStruct = false;

#if WITH_EDITOR
	FString AngelscriptTypename;
#endif

	bool IsNameStableForNetworking() const override { return true; }

	UScriptStruct* GetNewestVersion() override
	{
#if !AS_CAN_HOTRELOAD
		return this;
#else
		if (NewerVersion == nullptr)
			return this;

		UASStruct* NewerStruct = NewerVersion;
		while (NewerStruct->NewerVersion != nullptr)
			NewerStruct = NewerStruct->NewerVersion;
		return NewerStruct;
#endif
	}

	asIScriptFunction* GetToStringFunction() const;

	FGuid GetCustomGuid() const override
	{
		return Guid;
	}

	void SetGuid(FName FromName);

	UASStruct(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	void UpdateScriptType();

	void PrepareCppStructOps() override;
	ICppStructOps* CreateCppStructOps();

	virtual bool IsEditorOnly() const override { return bIsEditorOnlyStruct; }
};

// Wildcard struct used to enable DeterminesOutputType support for structs
USTRUCT(BlueprintType)
struct FScriptStructWildcard
{
	GENERATED_BODY()
};