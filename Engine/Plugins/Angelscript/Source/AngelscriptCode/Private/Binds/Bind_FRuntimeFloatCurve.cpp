#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Curves/CurveFloat.h"

FAngelscriptBinds::FBind Bind_FRuntimeFloatCurve(FAngelscriptBinds::EOrder::Late, []
{
	auto FRuntimeFloatCurve_ = FAngelscriptBinds::ExistingClass("FRuntimeFloatCurve");

	FRuntimeFloatCurve_.Method("float GetFloatValue(float InTime)",
		[](FRuntimeFloatCurve* RunTimeFloatCurve, float InTime)
	{
		return RunTimeFloatCurve->GetRichCurve()->Eval(InTime);
	});

	FRuntimeFloatCurve_.Method("void GetTimeRange(float& MinTime, float& MaxTime)",
		[](FRuntimeFloatCurve* RunTimeFloatCurve, float& MinTime, float& MaxTime)
	{
		RunTimeFloatCurve->GetRichCurve()->GetTimeRange(MinTime, MaxTime);
	});

	FRuntimeFloatCurve_.Method("void GetValueRange(float& MinValue, float& MaxValue)",
		[](FRuntimeFloatCurve* RunTimeFloatCurve, float& MinValue, float& MaxValue)
	{
		RunTimeFloatCurve->GetRichCurve()->GetValueRange(MinValue, MaxValue);
	});
});

