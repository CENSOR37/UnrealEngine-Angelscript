#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Curves/CurveFloat.h"

FAngelscriptBinds::FBind Bind_FRuntimeFloatCurve(FAngelscriptBinds::EOrder::Late, []
{
	auto FRuntimeFloatCurve_ = FAngelscriptBinds::ExistingClass("FRuntimeFloatCurve");

	FRuntimeFloatCurve_.Method("float GetFloatValue(float InTime) const",
		[](FRuntimeFloatCurve* RunTimeFloatCurve, float InTime)
	{
		return RunTimeFloatCurve->GetRichCurveConst()->Eval(InTime);
	});

	FRuntimeFloatCurve_.Method("void GetTimeRange(float& MinTime, float& MaxTime) const",
		[](FRuntimeFloatCurve* RunTimeFloatCurve, float& MinTime, float& MaxTime)
	{
		RunTimeFloatCurve->GetRichCurveConst()->GetTimeRange(MinTime, MaxTime);
	});

	FRuntimeFloatCurve_.Method("void GetValueRange(float& MinValue, float& MaxValue) const",
		[](FRuntimeFloatCurve* RunTimeFloatCurve, float& MinValue, float& MaxValue)
	{
		RunTimeFloatCurve->GetRichCurveConst()->GetValueRange(MinValue, MaxValue);
	});
});

