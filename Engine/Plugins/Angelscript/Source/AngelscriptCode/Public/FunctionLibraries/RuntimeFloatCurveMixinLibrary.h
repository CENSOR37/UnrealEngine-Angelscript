
#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "RuntimeFloatCurveMixinLibrary.generated.h"

UCLASS(meta = (ScriptMixin = "FRuntimeFloatCurve"))
class ANGELSCRIPTCODE_API URuntimeFloatCurveMixinLibrary  : public UObject
{
	GENERATED_BODY()
	
public:

	/** Evaluate this float curve at the specified time */
	UFUNCTION(ScriptCallable, Category = "Math|Curves")
    static float GetFloatValue(const FRuntimeFloatCurve& Target, const float InTime, const float DefaultValue = 0)
	{
		return Target.GetRichCurveConst()->Eval(InTime, DefaultValue);
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves")
    static void GetTimeRange(const FRuntimeFloatCurve& Target, float& MinTime, float& MaxTime)
	{
		Target.GetRichCurveConst()->GetTimeRange(MinTime, MaxTime);
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves")
    static void GetValueRange(const FRuntimeFloatCurve& Target, float& MinValue, float& MaxValue)
	{
		Target.GetRichCurveConst()->GetValueRange(MinValue, MaxValue);
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves", Meta = (ScriptName = "GetTimeRange"))
    static void GetTimeRange_Double(const FRuntimeFloatCurve& Target, double& MinTime, double& MaxTime)
	{
		float MinTimeFlt, MaxTimeFlt;
		Target.GetRichCurveConst()->GetTimeRange(MinTimeFlt, MaxTimeFlt);
		MinTime = MinTimeFlt;
		MaxTime = MaxTimeFlt;
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves", Meta = (ScriptName = "GetValueRange"))
    static void GetValueRange_Double(const FRuntimeFloatCurve& Target, double& MinValue, double& MaxValue)
	{
		float MinValueFlt, MaxValueFlt;
		Target.GetRichCurveConst()->GetValueRange(MinValueFlt, MaxValueFlt);
		MinValue = MinValueFlt;
		MaxValue = MaxValueFlt;
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves")
    static int32 GetNumKeys(const FRuntimeFloatCurve& Target)
	{
		return Target.GetRichCurveConst()->GetNumKeys();
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves")
    static bool Equals(const FRuntimeFloatCurve& Target, const FRuntimeFloatCurve& Other)
	{
		const FRichCurve* TargetCurve = Target.GetRichCurveConst();
		const FRichCurve* OtherCurve = Other.GetRichCurveConst();
		if (!TargetCurve || !OtherCurve)
			return (!TargetCurve && !OtherCurve); // Equal only if both are nullptr
			
		return (*TargetCurve) == (*OtherCurve);
	}

	UFUNCTION(ScriptCallable, Category = "Math|Curves")
	static void AddDefaultKey(FRuntimeFloatCurve& Target, float InTime, float InValue)
	{
		Target.EditorCurveData.AddKey(InTime, InValue);
	}
};
