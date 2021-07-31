#pragma once

#include "CoreMinimal.h"

#include "Runtime/Engine/Classes/Kismet/BlueprintFunctionLibrary.h"
#include "GameplayAbilities/Public/GameplayEffectTypes.h"
#include "GameplayAbilities/Public/GameplayEffectExecutionCalculation.h"

#include "AngelscriptGameplayEffectUtils.generated.h"

// Wrapper type for FAggregatorEvaluateParameters
// @TODO: This should become a bind...
USTRUCT(BlueprintType)
struct FGameplayEffectExecutionParameters
{
	GENERATED_BODY()

public:
	FGameplayEffectExecutionParameters()
		: IncludePredictiveMods(false)
		, Spec(nullptr)
	{
	}

	FGameplayEffectExecutionParameters(FGameplayEffectSpec* InSpec)
		: IncludePredictiveMods(false)
		, Spec(InSpec)
	{
	}

	/** Any mods with one of these handles will be ignored during evaluation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Params")
	TArray<FActiveGameplayEffectHandle> IgnoreHandles;

	/** If any tags are specified in the filter, a mod's owning active gameplay effect's source tags must match ALL of them in order for the mod to count during evaluation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Params")
	FGameplayTagContainer AppliedSourceTagFilter;

	/** If any tags are specified in the filter, a mod's owning active gameplay effect's target tags must match ALL of them in order for the mod to count during evaluation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Params")
	FGameplayTagContainer AppliedTargetTagFilter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Params")
	bool IncludePredictiveMods;

	FAggregatorEvaluateParameters MakeNativeParams() const
	{
		FAggregatorEvaluateParameters Params;
		Params.IgnoreHandles = IgnoreHandles;
		Params.AppliedSourceTagFilter = AppliedSourceTagFilter;
		Params.AppliedTargetTagFilter = AppliedTargetTagFilter;
		Params.IncludePredictiveMods = IncludePredictiveMods;

		if (Spec)
		{
			Params.SourceTags = Spec->CapturedSourceTags.GetAggregatedTags();
			Params.TargetTags = Spec->CapturedTargetTags.GetAggregatedTags();
		}

		return Params;
	}

private:
	FGameplayEffectSpec* Spec;
};

UCLASS()
class ANGELSCRIPTGAS_API UAngelscriptGameplayEffectUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayEffectAttributeCaptureDefinition CaptureGameplayAttribute(UStruct* AttributeSetType, FName AttributeName, EGameplayEffectAttributeCaptureSource InSource, bool bIsSnapshot)
	{
		if (ensureMsgf(AttributeSetType, TEXT("Struct from Angelscript should never be null!")))
		{
			FProperty* AttributeProperty = FindFieldChecked<FProperty>(AttributeSetType, AttributeName);
			return FGameplayEffectAttributeCaptureDefinition(FGameplayAttribute(AttributeProperty), InSource, bIsSnapshot);
		}

		return FGameplayEffectAttributeCaptureDefinition();
	}

	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayEffectExecutionParameters MakeAggregatorEvaluationParameters(FGameplayEffectSpec& Spec)
	{
		return FGameplayEffectExecutionParameters(&Spec);
	}

	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayModifierEvaluatedData MakeGameplayModifierEvaluationData(const FGameplayAttribute& InAttribute, TEnumAsByte<EGameplayModOp::Type> InModOp, float InMagnitude)
	{
		return FGameplayModifierEvaluatedData(InAttribute, InModOp, InMagnitude, FActiveGameplayEffectHandle());
	}

	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayEffectExecutionScopedModifierInfo MakeGameplayEffectExecutionScopedModifierInfo(const FGameplayEffectAttributeCaptureDefinition& InCaptureDef)
	{
		return FGameplayEffectExecutionScopedModifierInfo(InCaptureDef);
	}
};
