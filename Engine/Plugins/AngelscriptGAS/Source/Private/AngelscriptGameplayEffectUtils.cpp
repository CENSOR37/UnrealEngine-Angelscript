#include "AngelscriptGameplayEffectUtils.h"

FGameplayEffectAttributeCaptureDefinition UAngelscriptGameplayEffectUtils::CaptureGameplayAttribute(UStruct* AttributeSetType, FName AttributeName, EGameplayEffectAttributeCaptureSource InSource, bool bIsSnapshot)
{
	if (ensureMsgf(AttributeSetType, TEXT("Struct from Angelscript should never be null!")))
	{
		FProperty* AttributeProperty = FindFieldChecked<FProperty>(AttributeSetType, AttributeName);
		return FGameplayEffectAttributeCaptureDefinition(FGameplayAttribute(AttributeProperty), InSource, bIsSnapshot);
	}

	return FGameplayEffectAttributeCaptureDefinition();
}

FGameplayEffectExecutionParameters UAngelscriptGameplayEffectUtils::MakeAggregatorEvaluationParameters(FGameplayEffectSpec& Spec)
{
	return FGameplayEffectExecutionParameters(&Spec);
}

FGameplayModifierEvaluatedData UAngelscriptGameplayEffectUtils::MakeGameplayModifierEvaluationData(const FGameplayAttribute& InAttribute, TEnumAsByte<EGameplayModOp::Type> InModOp, float InMagnitude)
{
	return FGameplayModifierEvaluatedData(InAttribute, InModOp, InMagnitude, FActiveGameplayEffectHandle());
}

void UGameplayEffectSpecLibrary::SetContext(FGameplayEffectSpec& Spec, FGameplayEffectContextHandle NewEffectContextHandle) { Spec.SetContext(NewEffectContextHandle); }
void UGameplayEffectSpecLibrary::SetByCallerMagnitude(FGameplayEffectSpec& Spec, FGameplayTag DataTag, float Magnitude) { Spec.SetSetByCallerMagnitude(DataTag, Magnitude); }
void UGameplayEffectSpecLibrary::SetLevel(FGameplayEffectSpec& Spec, float InLevel) { Spec.SetLevel(InLevel); }
void UGameplayEffectSpecLibrary::CaptureAttributeDataFromTarget(FGameplayEffectSpec& Spec, UAbilitySystemComponent* TargetAbilitySystemComponent) { Spec.CaptureAttributeDataFromTarget(TargetAbilitySystemComponent); }
void UGameplayEffectSpecLibrary::CalculateModifierMagnitudes(FGameplayEffectSpec& Spec) { Spec.CalculateModifierMagnitudes(); }
void UGameplayEffectSpecLibrary::RecaptureAttributeDataForClone(FGameplayEffectSpec& Spec, UAbilitySystemComponent* OriginalASC, UAbilitySystemComponent* NewASC) { Spec.RecaptureAttributeDataForClone(OriginalASC, NewASC); }
void UGameplayEffectSpecLibrary::RecaptureSourceActorTags(FGameplayEffectSpec& Spec) { Spec.RecaptureSourceActorTags(); }
void UGameplayEffectSpecLibrary::SetupAttributeCaptureDefinitions(FGameplayEffectSpec& Spec) { Spec.SetupAttributeCaptureDefinitions(); }
float UGameplayEffectSpecLibrary::CalculateModifiedDuration(FGameplayEffectSpec& Spec) { return Spec.CalculateModifiedDuration(); }
float UGameplayEffectSpecLibrary::GetModifiedAttributeMagnitude(FGameplayEffectSpec& Spec, const FGameplayAttribute& Attribute) { FGameplayEffectModifiedAttribute* ModAttributePointer = Spec.GetModifiedAttribute(Attribute); return ModAttributePointer ? ModAttributePointer->TotalMagnitude : 0.0f; }
float UGameplayEffectSpecLibrary::GetDuration(const FGameplayEffectSpec& Spec) { return Spec.GetDuration(); }
float UGameplayEffectSpecLibrary::GetPeriod(const FGameplayEffectSpec& Spec) { return Spec.GetPeriod(); }
float UGameplayEffectSpecLibrary::GetChanceToApplyToTarget(const FGameplayEffectSpec& Spec) { return Spec.GetChanceToApplyToTarget(); }
FGameplayEffectContextHandle UGameplayEffectSpecLibrary::GetContext(const FGameplayEffectSpec& Spec) { return Spec.GetContext(); }
float UGameplayEffectSpecLibrary::GetSetByCallerMagnitude(const FGameplayEffectSpec& Spec, FGameplayTag DataTag, float DefaultIfNotFound) { return Spec.GetSetByCallerMagnitude(DataTag, true, DefaultIfNotFound); }
FGameplayTagContainer UGameplayEffectSpecLibrary::GetAllGrantedTags(const FGameplayEffectSpec& Spec) { FGameplayTagContainer OutContainer; Spec.GetAllGrantedTags(OutContainer); return OutContainer; }
FGameplayTagContainer UGameplayEffectSpecLibrary::GetAllAssetTags(const FGameplayEffectSpec& Spec) { FGameplayTagContainer OutContainer; Spec.GetAllAssetTags(OutContainer); return OutContainer; }
float UGameplayEffectSpecLibrary::GetLevel(const FGameplayEffectSpec& Spec) { return Spec.GetLevel(); }
void UGameplayEffectSpecLibrary::PrintAll(const FGameplayEffectSpec& Spec) { Spec.PrintAll(); }
FString UGameplayEffectSpecLibrary::ToSimpleString(const FGameplayEffectSpec& Spec) { return Spec.ToSimpleString(); }
float UGameplayEffectSpecLibrary::GetModifierMagnitude(const FGameplayEffectSpec& Spec, int32 ModifierIdx, bool bFactorInStackCount) { return Spec.GetModifierMagnitude(ModifierIdx, bFactorInStackCount); }

void UGameplayEffectSpecLibrary::ApplyExecutorModifiersForDefinition(FGameplayEffectSpec& Spec, UClass* CalculationClass, const FGameplayEffectAttributeCaptureDefinition& InCaptureDef, float& ValueToModify)
{
	if (Spec.Def)
	{
		// There is a big caveat here. If some gameplay effect has multiple executors of the same type, this will not work as intended. There is no way we can know which executor this is called from since it all goes via CDO.
		// Since even adding an executor is rare, and we still haven't even seen an effect with two, having more than one executor of the same type should pretty much never happen. I have an ensure here to guard a bit more.
		int32 NrCalcsOfWantedType = 0;
		for (const FGameplayEffectExecutionDefinition& Execution : Spec.Def->Executions)
		{
			if (Execution.CalculationClass != CalculationClass)
			{
				continue;
			}

			NrCalcsOfWantedType++;
			for (const FGameplayEffectExecutionScopedModifierInfo& Modifier : Execution.CalculationModifiers)
			{
				if (Modifier.CapturedAttribute == InCaptureDef)
				{
					float OutCalcMagnitide = 0.0f;
					Modifier.ModifierMagnitude.AttemptCalculateMagnitude(Spec, OutCalcMagnitide);

					switch (Modifier.ModifierOp)
					{
						case EGameplayModOp::Override:
						{
							ValueToModify = OutCalcMagnitide;
							break;
						}
						case EGameplayModOp::Additive:
						{
							ValueToModify += OutCalcMagnitide;
							break;
						}
						case EGameplayModOp::Division:
						{
							if (OutCalcMagnitide != 0.0f)
							{
								ValueToModify /= OutCalcMagnitide;
							}
							break;
						}
						case EGameplayModOp::Multiplicitive:
						{
							ValueToModify *= OutCalcMagnitide;
							break;
						}
						default:
						{
							break;
						}
					}
				}
			}
		}

		ensureMsgf(NrCalcsOfWantedType <= 1, TEXT("More than one executor of wanted type detected! This is not allowed! Split them into multiple effects instead."));
	}
}