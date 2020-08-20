#pragma once

#include "CoreMinimal.h"

#include "Runtime/Engine/Classes/Kismet/BlueprintFunctionLibrary.h"
#include "GameplayAbilities/Public/GameplayEffectTypes.h"
#include "GameplayAbilities/Public/GameplayEffectExecutionCalculation.h"

#include "AngelscriptGameplayEffectUtils.generated.h"

// Wrapper type for FAggregatorEvaluateParameters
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

// Wrapper type for FTagContainerAggregator
USTRUCT(BlueprintType)
struct FAngelscriptTagContainerAggregator
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tags")
	FGameplayTagContainer CapturedActorTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tags")
	FGameplayTagContainer CapturedSpecTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tags")
	FGameplayTagContainer AggregatedTags;

public:
	FAngelscriptTagContainerAggregator()
		: CapturedActorTags()
		, CapturedSpecTags()
		, AggregatedTags()
	{
	}

	FAngelscriptTagContainerAggregator(const FTagContainerAggregator& SourceContainer)
		: CapturedActorTags(SourceContainer.GetActorTags())
		, CapturedSpecTags(SourceContainer.GetSpecTags())
		, AggregatedTags(*SourceContainer.GetAggregatedTags())
	{
	}
};

UCLASS()
class ANGELSCRIPTGAS_API UAngelscriptGameplayEffectUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayEffectAttributeCaptureDefinition CaptureGameplayAttribute(UStruct* AttributeSetType, FName AttributeName, EGameplayEffectAttributeCaptureSource InSource, bool bIsSnapshot);

	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayEffectExecutionParameters MakeAggregatorEvaluationParameters(FGameplayEffectSpec& Spec);

	UFUNCTION(ScriptCallable, Category = "Angelscript|Gameplay Effect Helpers")
	static FGameplayModifierEvaluatedData MakeGameplayModifierEvaluationData(const FGameplayAttribute& InAttribute, TEnumAsByte<EGameplayModOp::Type> InModOp, float InMagnitude);
};


UCLASS(Meta = (ScriptMixin = "FGameplayEffectCustomExecutionParameters"))
class ANGELSCRIPTGAS_API UGameplayEffectCustomExecutionParametersScriptMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	/** Simple accessor to owning gameplay spec */
	UFUNCTION(ScriptCallable)
	static const FGameplayEffectSpec& GetOwningSpec(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return CustomExecutionParameters.GetOwningSpec();
	}

	/** Non const access. Be careful with this, especially when modifying a spec after attribute capture. */
	UFUNCTION(ScriptCallable)
	static FGameplayEffectSpec& GetOwningSpecForPreExecuteMod(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return *CustomExecutionParameters.GetOwningSpecForPreExecuteMod();
	}

	/** Simple accessor to target ability system component */
	UFUNCTION(ScriptCallable)
	static UAbilitySystemComponent* GetTargetAbilitySystemComponent(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return CustomExecutionParameters.GetTargetAbilitySystemComponent();
	}

	/** Simple accessor to source ability system component (could be null!) */
	UFUNCTION(ScriptCallable)
	static UAbilitySystemComponent* GetSourceAbilitySystemComponent(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return CustomExecutionParameters.GetSourceAbilitySystemComponent();
	}

	/** Simple accessor to the Passed In Tags to this execution */
	UFUNCTION(ScriptCallable)
	static const FGameplayTagContainer& GetPassedInTags(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return CustomExecutionParameters.GetPassedInTags();
	}

	UFUNCTION(ScriptCallable)
	static TArray<FActiveGameplayEffectHandle> GetIgnoreHandles(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return CustomExecutionParameters.GetIgnoreHandles();
	}

	UFUNCTION(ScriptCallable)
	static FPredictionKey GetPredictionKey(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters)
	{
		return CustomExecutionParameters.GetPredictionKey();
	}

	/**
	 * Attempts to calculate the magnitude of a captured attribute given the specified parameters. Can fail if the gameplay spec doesn't have
	 * a valid capture for the attribute.
	 *
	 * @param InCaptureDef	Attribute definition to attempt to calculate the magnitude of
	 * @param InEvalParams	Parameters to evaluate the attribute under
	 * @param OutMagnitude	[OUT] Computed magnitude
	 *
	 * @return True if the magnitude was successfully calculated, false if it was not
	 */
	UFUNCTION(ScriptCallable)
	static bool AttemptCalculateCapturedAttributeMagnitude(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters, const FGameplayEffectAttributeCaptureDefinition& InCaptureDef, const FGameplayEffectExecutionParameters& InParams, float& OutMagnitude)
	{
		return CustomExecutionParameters.AttemptCalculateCapturedAttributeMagnitude(InCaptureDef, InParams.MakeNativeParams(), OutMagnitude);
	}

	/**
	 * Attempts to calculate the magnitude of a captured attribute given the specified parameters, including a starting base value.
	 * Can fail if the gameplay spec doesn't have a valid capture for the attribute.
	 *
	 * @param InCaptureDef	Attribute definition to attempt to calculate the magnitude of
	 * @param InEvalParams	Parameters to evaluate the attribute under
	 * @param InBaseValue	Base value to evaluate the attribute under
	 * @param OutMagnitude	[OUT] Computed magnitude
	 *
	 * @return True if the magnitude was successfully calculated, false if it was not
	 */
	UFUNCTION(ScriptCallable)
	static bool AttemptCalculateCapturedAttributeMagnitudeWithBase(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters, const FGameplayEffectAttributeCaptureDefinition& InCaptureDef, const FGameplayEffectExecutionParameters& InParams, float InBaseValue, float& OutMagnitude)
	{
		return CustomExecutionParameters.AttemptCalculateCapturedAttributeMagnitudeWithBase(InCaptureDef, InParams.MakeNativeParams(), InBaseValue, OutMagnitude);
	}

	/**
	 * Attempts to calculate the base value of a captured attribute given the specified parameters. Can fail if the gameplay spec doesn't have
	 * a valid capture for the attribute.
	 *
	 * @param InCaptureDef	Attribute definition to attempt to calculate the base value of
	 * @param OutBaseValue	[OUT] Computed base value
	 *
	 * @return True if the base value was successfully calculated, false if it was not
	 */
	UFUNCTION(ScriptCallable)
	static bool AttemptCalculateCapturedAttributeBaseValue(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters, const FGameplayEffectAttributeCaptureDefinition& InCaptureDef, float& OutBaseValue)
	{
		return CustomExecutionParameters.AttemptCalculateCapturedAttributeBaseValue(InCaptureDef, OutBaseValue);
	}

	/**
	 * Attempts to calculate the bonus magnitude of a captured attribute given the specified parameters. Can fail if the gameplay spec doesn't have
	 * a valid capture for the attribute.
	 *
	 * @param InCaptureDef		Attribute definition to attempt to calculate the bonus magnitude of
	 * @param InEvalParams		Parameters to evaluate the attribute under
	 * @param OutBonusMagnitude	[OUT] Computed bonus magnitude
	 *
	 * @return True if the bonus magnitude was successfully calculated, false if it was not
	 */
	UFUNCTION(ScriptCallable)
	static bool AttemptCalculateCapturedAttributeBonusMagnitude(const FGameplayEffectCustomExecutionParameters& CustomExecutionParameters, const FGameplayEffectAttributeCaptureDefinition& InCaptureDef, const FGameplayEffectExecutionParameters& InParams, float& OutBonusMagnitude)
	{
		return CustomExecutionParameters.AttemptCalculateCapturedAttributeBonusMagnitude(InCaptureDef, InParams.MakeNativeParams(), OutBonusMagnitude);
	}
};

UCLASS(Meta = (ScriptMixin = "FGameplayEffectCustomExecutionOutput"))
class ANGELSCRIPTGAS_API UGameplayEffectCustomExecutionOutputScriptMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	/** Mark that the execution has manually handled the stack count and the GE system should not attempt to automatically act upon it for emitted modifiers */
	UFUNCTION(ScriptCallable)
	static void MarkStackCountHandledManually(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { CustomExecutionOutput.MarkStackCountHandledManually(); }

	/** Simple accessor for determining whether the execution has manually handled the stack count or not */
	UFUNCTION(ScriptCallable)
	static bool IsStackCountHandledManually(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { return CustomExecutionOutput.IsStackCountHandledManually(); }

	/** Accessor for determining if GameplayCue events have already been handled */
	UFUNCTION(ScriptCallable)
	static bool AreGameplayCuesHandledManually(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { return CustomExecutionOutput.AreGameplayCuesHandledManually(); }

	/** Mark that the execution wants conditional gameplay effects to trigger */
	UFUNCTION(ScriptCallable)
	static void MarkConditionalGameplayEffectsToTrigger(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { CustomExecutionOutput.MarkConditionalGameplayEffectsToTrigger(); }

	/** Mark that the execution wants conditional gameplay effects to trigger */
	UFUNCTION(ScriptCallable)
	static void MarkGameplayCuesHandledManually(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { CustomExecutionOutput.MarkGameplayCuesHandledManually(); }

	/** Simple accessor for determining whether the execution wants conditional gameplay effects to trigger or not */
	UFUNCTION(ScriptCallable)
	static bool ShouldTriggerConditionalGameplayEffects(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { return CustomExecutionOutput.ShouldTriggerConditionalGameplayEffects(); }

	/** Add the specified evaluated data to the execution's output modifiers */
	UFUNCTION(ScriptCallable)
	static void AddOutputModifier(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput, const FGameplayModifierEvaluatedData& InOutputMod) { CustomExecutionOutput.AddOutputModifier(InOutputMod); }

	/** Simple accessor to output modifiers of the execution */
	UFUNCTION(ScriptCallable)
	static const TArray<FGameplayModifierEvaluatedData>& GetOutputModifiers(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { return CustomExecutionOutput.GetOutputModifiers(); }

	/** Returns direct access to output modifiers of the execution (avoid copy) */
	UFUNCTION(ScriptCallable)
	static TArray<FGameplayModifierEvaluatedData>& GetOutputModifiersRef(FGameplayEffectCustomExecutionOutput& CustomExecutionOutput) { return CustomExecutionOutput.GetOutputModifiersRef(); }
};

UCLASS(Meta = (ScriptMixin = "FGameplayModifierEvaluatedData"))
class ANGELSCRIPTGAS_API UGameplayModifierEvaluatedDataScriptMixinLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(ScriptCallable)
	static FGameplayAttribute& GetAttribute(FGameplayModifierEvaluatedData& Data) { return Data.Attribute; }
	UFUNCTION(ScriptCallable)
	static void SetAttribute(FGameplayModifierEvaluatedData& Data, FGameplayAttribute& NewValue) { Data.Attribute = NewValue; }

	UFUNCTION(ScriptCallable)
	static TEnumAsByte<EGameplayModOp::Type> GetModifierOp(FGameplayModifierEvaluatedData& Data) { return Data.ModifierOp; }
	UFUNCTION(ScriptCallable)
	static void SetModifierOp(FGameplayModifierEvaluatedData& Data, TEnumAsByte<EGameplayModOp::Type> NewValue) { Data.ModifierOp = NewValue; }

	UFUNCTION(ScriptCallable)
	static float GetMagnitude(FGameplayModifierEvaluatedData& Data) { return Data.Magnitude; }
	UFUNCTION(ScriptCallable)
	static void SetMagnitude(FGameplayModifierEvaluatedData& Data, float NewValue) { Data.Magnitude = NewValue; }

	UFUNCTION(ScriptCallable)
	static FActiveGameplayEffectHandle GetHandle(FGameplayModifierEvaluatedData& Data) { return Data.Handle; }
	UFUNCTION(ScriptCallable)
	static void SetHandle(FGameplayModifierEvaluatedData& Data, FActiveGameplayEffectHandle NewValue) { Data.Handle = NewValue; }

	UFUNCTION(ScriptCallable)
	static bool GetIsValid(FGameplayModifierEvaluatedData& Data) { return Data.IsValid; }
	UFUNCTION(ScriptCallable)
	static void SetIsValid(FGameplayModifierEvaluatedData& Data, bool NewValue) { Data.IsValid = NewValue; }

	UFUNCTION(ScriptCallable)
	static FString ToSimpleString(FGameplayModifierEvaluatedData& Data) { return Data.ToSimpleString(); }
};

UCLASS(Meta = (ScriptMixin = "FGameplayEffectSpecHandle"))
class ANGELSCRIPTGAS_API UGameplayEffectSpecHandleLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static bool IsValid(FGameplayEffectSpecHandle& Handle)
	{
		return Handle.Data.IsValid();
	}

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FGameplayEffectSpec& GetSpec(FGameplayEffectSpecHandle& Handle)
	{
		ensureMsgf(Handle.Data.IsValid(), TEXT("FGameplayEffectSpecHandle contained invalid spec! Should never happen!"));
		return *Handle.Data.Get();
	}
};

UCLASS(Meta = (ScriptMixin = "FGameplayEffectSpec"))
class ANGELSCRIPTGAS_API UGameplayEffectSpecLibrary : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void SetContext(FGameplayEffectSpec& Spec, FGameplayEffectContextHandle NewEffectContextHandle);
	
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void SetByCallerMagnitude(FGameplayEffectSpec& Spec, FGameplayTag DataTag, float Magnitude);

	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void SetLevel(FGameplayEffectSpec& Spec, float InLevel);

	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void CaptureAttributeDataFromTarget(FGameplayEffectSpec& Spec, UAbilitySystemComponent* TargetAbilitySystemComponent);

	/** Fills out the modifier magnitudes inside the Modifier Specs */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void CalculateModifierMagnitudes(FGameplayEffectSpec& Spec);

	/** Recapture attributes from source and target for cloning */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void RecaptureAttributeDataForClone(FGameplayEffectSpec& Spec, UAbilitySystemComponent* OriginalASC, UAbilitySystemComponent* NewASC);

	/** Recaptures source actor tags of this spec without modifying anything else */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void RecaptureSourceActorTags(FGameplayEffectSpec& Spec);

	/** Helper function to initialize all of the capture definitions required by the spec */
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void SetupAttributeCaptureDefinitions(FGameplayEffectSpec& Spec);

	/** Helper function that returns the duration after applying relevant modifiers from the source and target ability system components */
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float CalculateModifiedDuration(FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetModifiedAttributeMagnitude(FGameplayEffectSpec& Spec, const FGameplayAttribute& Attribute);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetDuration(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetPeriod(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetChanceToApplyToTarget(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FGameplayEffectContextHandle GetContext(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetSetByCallerMagnitude(const FGameplayEffectSpec& Spec, FGameplayTag DataTag, float DefaultIfNotFound = 0.f);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FGameplayTagContainer GetAllGrantedTags(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FGameplayTagContainer GetAllAssetTags(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetLevel(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void PrintAll(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static FString ToSimpleString(const FGameplayEffectSpec& Spec);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec")
	static float GetModifierMagnitude(const FGameplayEffectSpec& Spec, int32 ModifierIdx, bool bFactorInStackCount);
	
	UFUNCTION(BlueprintCallable, Category = "Gameplay Effect Spec")
	static void ApplyExecutorModifiersForDefinition(FGameplayEffectSpec& Spec, UClass* CalculationClass, const FGameplayEffectAttributeCaptureDefinition& InCaptureDef, float& ValueToModify);

	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static FAngelscriptTagContainerAggregator GetCapturedSourceTags(const FGameplayEffectSpec& Spec) { return FAngelscriptTagContainerAggregator(Spec.CapturedSourceTags); }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static FAngelscriptTagContainerAggregator GetCapturedTargetTags(const FGameplayEffectSpec& Spec) { return FAngelscriptTagContainerAggregator(Spec.CapturedTargetTags); }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static FGameplayTagContainer GetDynamicGrantedTags(const FGameplayEffectSpec& Spec) { return Spec.DynamicGrantedTags; }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static FGameplayTagContainer GetDynamicAssetTags(const FGameplayEffectSpec& Spec) { return Spec.DynamicAssetTags; }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static int32 GetStackCount(const FGameplayEffectSpec& Spec) { return Spec.StackCount; }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static int32 GetCompletedSourceAttributeCapture(const FGameplayEffectSpec& Spec) { return Spec.bCompletedSourceAttributeCapture; }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static int32 GetCompletedTargetAttributeCapture(const FGameplayEffectSpec& Spec) { return Spec.bCompletedTargetAttributeCapture; }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static int32 GetDurationLocked(const FGameplayEffectSpec& Spec) { return Spec.bDurationLocked; }
	UFUNCTION(BlueprintPure, Category = "Gameplay Effect Spec Properties")
	static TArray<FGameplayAbilitySpecDef> GetGrantedAbilitySpecs(const FGameplayEffectSpec& Spec) { return Spec.GrantedAbilitySpecs; }
};
