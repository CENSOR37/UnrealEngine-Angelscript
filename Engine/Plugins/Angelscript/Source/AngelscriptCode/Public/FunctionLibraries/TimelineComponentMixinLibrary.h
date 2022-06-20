
#pragma once

#include "CoreMinimal.h"
#include "Components/TimelineComponent.h"
#include "TimelineComponentMixinLibrary.generated.h"

UCLASS(meta = (ScriptMixin = "UTimelineComponent"))
class ANGELSCRIPTCODE_API UTimelineComponentMixinLibrary : public UObject
{
	GENERATED_BODY()

public:

	/**
	 * Add a callback event to the timeline
	 */
	UFUNCTION(ScriptCallable)
	static void SetTimelineFinishedFunc(UTimelineComponent* Component, FOnTimelineEvent NewTimelineFinishedFunc)
	{
		return Component->SetTimelineFinishedFunc(NewTimelineFinishedFunc);
	}

	/**
	 * Add a callback event to the timeline
	 */
	UFUNCTION(ScriptCallable)
	static void AddEvent(UTimelineComponent* Component, float Time, FOnTimelineEvent EventFunc)
	{
		return Component->AddEvent(Time, EventFunc);
	}

	/**
	 * Add a vector interpolation to the timeline
	 */
	UFUNCTION(ScriptCallable)
	static void AddInterpVector(UTimelineComponent* Component, UCurveVector* VectorCurve, FOnTimelineVector InterpFunc, FName PropertyName = NAME_None, FName TrackName = NAME_None)
	{
		return Component->AddInterpVector(VectorCurve, InterpFunc, PropertyName, TrackName);
	}

	/**
	 * Add a float interpolation to the timeline
	 */
	UFUNCTION(ScriptCallable)
	static void AddInterpFloat(UTimelineComponent* Component, UCurveFloat* FloatCurve, FOnTimelineFloat InterpFunc, FName PropertyName = NAME_None, FName TrackName = NAME_None)
	{
		return Component->AddInterpFloat(FloatCurve, InterpFunc, PropertyName, TrackName);
	}

	/**
	 * Add a linear color interpolation to the timeline
	 */
	UFUNCTION(ScriptCallable)
	static void AddInterpLinearColor(UTimelineComponent* Component, UCurveLinearColor* LinearColorCurve, FOnTimelineLinearColor InterpFunc, FName PropertyName = NAME_None, FName TrackName = NAME_None)
	{
		return Component->AddInterpLinearColor(LinearColorCurve, InterpFunc, PropertyName, TrackName);
	}
};
