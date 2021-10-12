#include "AngelscriptBinds.h"
#include "AngelscriptDocs.h"
#include "AngelscriptManager.h"
#include "AngelscriptSettings.h"
#include "Kismet/KismetMathLibrary.h"

FAngelscriptBinds::FBind Bind_FMath([]
{
	FAngelscriptBinds::FNamespace ns(
		(UAngelscriptSettings::Get().MathNamespace == EAngelscriptMathNamespace::Math)
		? "Math": "FMath"
	);

	FAngelscriptBinds::BindGlobalFunction("int32 RandHelper(int32 Max)", FUNCPR_TRIVIAL(int32, FMath::RandHelper, (int32)));
	FAngelscriptBinds::BindGlobalFunction("int32 RandRange(int32 Min, int32 Max)", FUNCPR_TRIVIAL(int32, FMath::RandRange, (int32, int32)));
	FAngelscriptBinds::BindGlobalFunction("float RandRange(float Min, float Max)", FUNCPR_TRIVIAL(float, FMath::RandRange, (float, float)));
	FAngelscriptBinds::BindGlobalFunction("bool RandBool()", FUNC_TRIVIAL(FMath::RandBool));
	FAngelscriptBinds::BindGlobalFunction("FVector VRand()", FUNC_TRIVIAL(FMath::VRand));
	SCRIPT_BIND_DOCUMENTATION("Returns a random vector with length of 1");

	FAngelscriptBinds::BindGlobalFunction("FVector VRandCone(const FVector& DDir, float ConeHalfAngleRad)",
		FUNCPR_TRIVIAL(FVector, FMath::VRandCone, (const FVector&, float)));



	FAngelscriptBinds::BindGlobalFunction("FVector VRandCone(const FVector& DDir, float HorizontalConeHalfAngleRad, float VerticalConeHalfAngleRad)",
		FUNCPR_TRIVIAL(FVector, FMath::VRandCone, (const FVector&, float, float)));
	SCRIPT_BIND_DOCUMENTATION(
    "Returns a random unit vector, uniformly distributed, within the specified cone\n"
    "ConeHalfAngleRad is the half-angle of cone, in radians.  Returns a normalized vector."
    );
	
	FAngelscriptBinds::BindGlobalFunction("FVector2D RandPointInCircle(float Radius)",
		FUNCPR_TRIVIAL(FVector2D, FMath::RandPointInCircle, (float)));
	SCRIPT_BIND_DOCUMENTATION("Get a random point on a unit circle, evenly spread across the circumference.");

	FAngelscriptBinds::BindGlobalFunction("FVector GetReflectionVector(const FVector& Direction, const FVector& SurfaceNormal)", FUNC_TRIVIAL(FMath::GetReflectionVector));
	SCRIPT_BIND_DOCUMENTATION(
	"Given a direction vector and a surface normal, returns the vector reflected across the surface normal.\n"
    "Produces a result like shining a laser at a mirror!\n"
    "@param Direction Direction vector the ray is coming from.\n"
    "@param SurfaceNormal A normal of the surface the ray should be reflected on.\n"
    "@returns Reflected vector."
    );
	
	FAngelscriptBinds::BindGlobalFunction("float MakePulsatingValue( const double InCurrentTime, const float InPulsesPerSecond, const float InPhase = 0.0f )", FUNC_TRIVIAL(FMath::MakePulsatingValue));
	SCRIPT_BIND_DOCUMENTATION(
	"Simple function to create a pulsating scalar value\n"
    "@param  InCurrentTime  Current absolute time\n"
    "@param  InPulsesPerSecond  How many full pulses per second?\n"
    "@param  InPhase  Optional phase amount, between 0.0 and 1.0 (to synchronize pulses)\n"
    "@return  Pulsating value (0.0-1.0)"
    );

	FAngelscriptBinds::BindGlobalFunction("bool IsWithin(const float& TestValue, const float&  MinValue, const float&  MaxValue)", FUNC_TRIVIAL(FMath::IsWithin<float>));
	FAngelscriptBinds::BindGlobalFunction("bool IsWithin(const int32& TestValue, const int32& MinValue, const int32& MaxValue)", FUNC_TRIVIAL(FMath::IsWithin<int32>));
	FAngelscriptBinds::BindGlobalFunction("bool IsWithin(const double& TestValue, const double& MinValue, const double& MaxValue)", FUNC_TRIVIAL(FMath::IsWithin<double>));
	FAngelscriptBinds::BindGlobalFunction("bool IsWithinInclusive(const float& TestValue, const float& MinValue, const float& MaxValue)", FUNC_TRIVIAL(FMath::IsWithinInclusive<float>));
	FAngelscriptBinds::BindGlobalFunction("bool IsWithinInclusive(const int32& TestValue, const int32& MinValue, const int32& MaxValue)", FUNC_TRIVIAL(FMath::IsWithinInclusive<int32>));
	FAngelscriptBinds::BindGlobalFunction("bool IsWithinInclusive(const double& TestValue, const double& MinValue, const double& MaxValue)", FUNC_TRIVIAL(FMath::IsWithinInclusive<double>));

	FAngelscriptBinds::BindGlobalFunction("bool IsNearlyEqual(float A, float B, float ErrorTolerance = SMALL_NUMBER)",
		FUNCPR_TRIVIAL(bool, FMath::IsNearlyEqual, (float, float, float)));
	FAngelscriptBinds::BindGlobalFunction("bool IsNearlyEqual(double A, double B, double ErrorTolerance = SMALL_NUMBER)",
		FUNCPR_TRIVIAL(bool, FMath::IsNearlyEqual, (double, double, double)));

	FAngelscriptBinds::BindGlobalFunction("bool IsNearlyZero(float Value, float ErrorTolerance = SMALL_NUMBER)",
		FUNCPR_TRIVIAL(bool, FMath::IsNearlyZero, (float, float)));
	FAngelscriptBinds::BindGlobalFunction("bool IsNearlyZero(double Value, double ErrorTolerance = SMALL_NUMBER)",
		FUNCPR_TRIVIAL(bool, FMath::IsNearlyZero, (double, double)));

	FAngelscriptBinds::BindGlobalFunction("bool IsPowerOfTwo(int32 Value)", FUNC_TRIVIAL(FMath::IsPowerOfTwo<int32>));

	FAngelscriptBinds::BindGlobalFunction("float SmoothStep(float A, float B, float X)", FUNCPR_TRIVIAL(float, FMath::SmoothStep, (float, float, float)));
	SCRIPT_BIND_DOCUMENTATION(
		"Returns a smooth Hermite interpolation between 0 and 1 for the value X (where X ranges between A and B)\n"
		"Clamped to 0 for X <= A and 1 for X >= B.\n"
		"@param A Minimum value of X\n"
		"@param B Maximum value of X\n"
		"@param X Parameter\n"
		"@return Smoothed value between 0 and 1\n"
	);

	FAngelscriptBinds::BindGlobalFunction("double SmoothStep(double A, double B, double X)", FUNCPR_TRIVIAL(double, FMath::SmoothStep, (double, double, double)));
	SCRIPT_BIND_DOCUMENTATION(
		"Returns a smooth Hermite interpolation between 0 and 1 for the value X (where X ranges between A and B)\n"
		"Clamped to 0 for X <= A and 1 for X >= B.\n"
		"@param A Minimum value of X\n"
		"@param B Maximum value of X\n"
		"@param X Parameter\n"
		"@return Smoothed value between 0 and 1\n"
	);

	FAngelscriptBinds::BindGlobalFunction("float Clamp(float X, float Min, float Max)", FUNC_TRIVIAL(FMath::Clamp<float>));
	FAngelscriptBinds::BindGlobalFunction("int32 Clamp(int32 X, int32 Min, int32 Max)", FUNC_TRIVIAL(FMath::Clamp<int32>));
	FAngelscriptBinds::BindGlobalFunction("double Clamp(double X, double Min, double Max)", FUNC_TRIVIAL(FMath::Clamp<double>));

	FAngelscriptBinds::BindGlobalFunction("float Wrap(float X, float Min, float Max)", FUNC_TRIVIAL(FMath::Wrap<float>));
	FAngelscriptBinds::BindGlobalFunction("int32 Wrap(int32 X, int32 Min, int32 Max)", FUNC_TRIVIAL(FMath::Wrap<int32>));
	FAngelscriptBinds::BindGlobalFunction("double Wrap(double X, double Min, double Max)", FUNC_TRIVIAL(FMath::Wrap<double>));

	FAngelscriptBinds::BindGlobalFunction("void SinCos(float& ScalarSin, float& ScalarCos, float Value)", &FMath::SinCos);
	FAngelscriptBinds::BindGlobalFunction("float FastAsin(float Value)", FUNC_TRIVIAL(FMath::FastAsin));

	FAngelscriptBinds::BindGlobalFunction("float RadiansToDegrees(const float& RadVal)", FUNC_TRIVIAL(FMath::RadiansToDegrees<float>));
	FAngelscriptBinds::BindGlobalFunction("float DegreesToRadians(const float& DegVal)", FUNC_TRIVIAL(FMath::DegreesToRadians<float>));

	FAngelscriptBinds::BindGlobalFunction("float ClampAngle(float AngleDegrees, float MinAngleDegrees, float MaxAngleDegrees)", FUNC_TRIVIAL(FMath::ClampAngle));

	FAngelscriptBinds::BindGlobalFunction("float FindDeltaAngleDegrees(float A1, float A2)", FUNC_TRIVIAL(FMath::FindDeltaAngleDegrees));
	FAngelscriptBinds::BindGlobalFunction("float FindDeltaAngleRadians(float A1, float A2)", FUNC_TRIVIAL(FMath::FindDeltaAngleRadians));

	FAngelscriptBinds::BindGlobalFunction("float UnwindDegrees(float A)", FUNC_TRIVIAL(FMath::UnwindDegrees));
	SCRIPT_BIND_DOCUMENTATION("Utility to ensure angle is between +/- 180 degrees by unwinding.")
	
	FAngelscriptBinds::BindGlobalFunction("float UnwindRadians(float A)", FUNC_TRIVIAL(FMath::UnwindRadians));
	SCRIPT_BIND_DOCUMENTATION("Utility to ensure angle is between +/- 180 degrees by unwinding.")
	
	FAngelscriptBinds::BindGlobalFunction(
		"float LerpStable(const float& A, const float& B, float Alpha)",
		FUNCPR_TRIVIAL(float, FMath::LerpStable<float>, (const float&, const float&, float))
	);

	// The helper macros break due to the , for stuff with multiple template arguments
#if AS_CAN_GENERATE_JIT
	FAngelscriptBinds::BindGlobalFunction("float Lerp(const float& A, const float& B, const float& Alpha)", &FMath::Lerp<float, float>, "FMath::Lerp<float, float>", true);
	FAngelscriptBinds::BindGlobalFunction("FVector Lerp(const FVector& A, const FVector& B, const float& Alpha)", &FMath::Lerp<FVector, float>, "FMath::Lerp<FVector, float>", true);
	FAngelscriptBinds::BindGlobalFunction("FVector2D Lerp(const FVector2D& A, const FVector2D& B, const float& Alpha)", &FMath::Lerp<FVector2D, float>, "FMath::Lerp<FVector2D, float>", true);
	FAngelscriptBinds::BindGlobalFunction("FVector VLerp(const FVector& A, const FVector& B, const FVector& Alpha)", &FMath::Lerp<FVector, FVector>, "FMath::Lerp<FVector, FVector>", true);
	FAngelscriptBinds::BindGlobalFunction("FLinearColor Lerp(const FLinearColor& A, const FLinearColor& B, const float& Alpha)", &FMath::Lerp<FLinearColor, float>, "FMath::Lerp<FLinearColor, float>", true);
#else
	FAngelscriptBinds::BindGlobalFunction("float Lerp(const float& A, const float& B, const float& Alpha)", &FMath::Lerp<float, float>);
	FAngelscriptBinds::BindGlobalFunction("FVector Lerp(const FVector& A, const FVector& B, const float& Alpha)", &FMath::Lerp<FVector, float>);
	FAngelscriptBinds::BindGlobalFunction("FVector2D Lerp(const FVector2D& A, const FVector2D& B, const float& Alpha)", &FMath::Lerp<FVector2D, float>);
	FAngelscriptBinds::BindGlobalFunction("FVector VLerp(const FVector& A, const FVector& B, const FVector& Alpha)", &FMath::Lerp<FVector, FVector>);
	FAngelscriptBinds::BindGlobalFunction("FLinearColor Lerp(const FLinearColor& A, const FLinearColor& B, const float& Alpha)", &FMath::Lerp<FLinearColor, float>);
#endif

	FAngelscriptBinds::BindGlobalFunction("FVector CubicInterp(const FVector& Point0, const FVector& Tangent0, const FVector& Point1, const FVector& Tangent1, const float& Alpha)", &FMath::CubicInterp<FVector, float>, "FMath::CubicInterp<FVector, float>", true);
	FAngelscriptBinds::BindGlobalFunction("FRotator CubicInterp(const FRotator& Point0, const FRotator& Tangent0, const FRotator& Point1, const FRotator& Tangent1, const float& Alpha)", &FMath::CubicInterp<FRotator, float>, "FMath::CubicInterp<FRotator, float>", true);
	FAngelscriptBinds::BindGlobalFunction("FQuat CubicInterp(const FQuat& Point0, const FQuat& Tangent0, const FQuat& Point1, const FQuat& Tangent1, const float& Alpha)", &FMath::CubicInterp<float>, "FMath::CubicInterp<float>", true);

	FAngelscriptBinds::BindGlobalFunction("FVector CubicInterpDerivative(const FVector& Point0, const FVector& Tangent0, const FVector& Point1, const FVector& Tangent1, const float& Alpha)", &FMath::CubicInterpDerivative<FVector, float>, "FMath::CubicInterpDerivative<FVector, float>", true);
	FAngelscriptBinds::BindGlobalFunction("FRotator CubicInterpDerivative(const FRotator& Point0, const FRotator& Tangent0, const FRotator& Point1, const FRotator& Tangent1, const float& Alpha)", &FMath::CubicInterpDerivative<FRotator, float>, "FMath::CubicInterpDerivative<FRotator, float>", true);

	FAngelscriptBinds::BindGlobalFunction("FVector VInterpNormalRotationTo(const FVector& Current, const FVector& Target, float DeltaTime, float RotationSpeedDegrees)", FUNC_TRIVIAL(FMath::VInterpNormalRotationTo));
	FAngelscriptBinds::BindGlobalFunction("FVector VInterpConstantTo(const FVector& Current, const FVector& Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::VInterpConstantTo));
	FAngelscriptBinds::BindGlobalFunction("FVector VInterpTo(const FVector& Current, const FVector& Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::VInterpTo));

	FAngelscriptBinds::BindGlobalFunction("FRotator RInterpConstantTo(const FRotator& Current, const FRotator& Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::RInterpConstantTo));
	FAngelscriptBinds::BindGlobalFunction("FRotator RInterpTo(const FRotator& Current, const FRotator& Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::RInterpTo));
	FAngelscriptBinds::BindGlobalFunction("FRotator RotatorFromAxisAndAngle(FVector Axis, float Angle)", FUNC_TRIVIAL(UKismetMathLibrary::RotatorFromAxisAndAngle));

	// Helper function for lerping rotators using shortest path
	FAngelscriptBinds::BindGlobalFunction("FRotator LerpShortestPath(const FRotator& A, const FRotator& B, float Alpha)",
	[](const FRotator& A, const FRotator& B, float Alpha) -> FRotator
	{
		FQuat AQuat(A);
		FQuat BQuat(B);
		FQuat Result = FQuat::Slerp(AQuat, BQuat, Alpha);
		Result.Normalize();
		return Result.Rotator();
	});

	FAngelscriptBinds::BindGlobalFunction("FQuat QInterpConstantTo(const FQuat& Current, const FQuat& Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::QInterpConstantTo));
	FAngelscriptBinds::BindGlobalFunction("FQuat QInterpTo(const FQuat& Current, const FQuat& Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::QInterpTo));

	FAngelscriptBinds::BindGlobalFunction("float FInterpConstantTo(float Current, float Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::FInterpConstantTo));
	FAngelscriptBinds::BindGlobalFunction("float FInterpTo(float Current, float Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::FInterpTo));

	FAngelscriptBinds::BindGlobalFunction("FLinearColor CInterpTo(FLinearColor Current, FLinearColor Target, float DeltaTime, float InterpSpeed)", FUNC_TRIVIAL(FMath::CInterpTo));


	FAngelscriptBinds::BindGlobalFunction("bool SphereAABBIntersection(const FVector& SphereCenter, const float RadiusSquared, const FBox& AABB)",
		FUNCPR_TRIVIAL(bool, FMath::SphereAABBIntersection, (const FVector&, const float, const FBox&)));
	FAngelscriptBinds::BindGlobalFunction("bool SphereAABBIntersection(const FSphere& Sphere, const FBox& AABB)",
		FUNCPR_TRIVIAL(bool, FMath::SphereAABBIntersection, (const FSphere&, const FBox&)));

	FAngelscriptBinds::BindGlobalFunction("FVector LinePlaneIntersection(const FVector& Point1, const FVector& Point2, const FVector& PlaneOrigin, const FVector& PlaneNormal)",
		FUNCPR_TRIVIAL(FVector, FMath::LinePlaneIntersection, (const FVector&, const FVector&, const FVector&, const FVector&)));

	FAngelscriptBinds::BindGlobalFunction("bool LineSphereIntersection(const FVector& Start, const FVector& Dir, float Length, const FVector& Origin, float Radius)", FUNC_TRIVIAL(FMath::LineSphereIntersection));
	FAngelscriptBinds::BindGlobalFunction("FVector ClosestPointOnLine(const FVector& LineStart, const FVector& LineEnd, const FVector& Point)", FUNC_TRIVIAL(FMath::ClosestPointOnLine));
	FAngelscriptBinds::BindGlobalFunction("FVector ClosestPointOnInfiniteLine(const FVector& LineStart, const FVector& LineEnd, const FVector& Point)", FUNC_TRIVIAL(FMath::ClosestPointOnInfiniteLine));

	FAngelscriptBinds::BindGlobalFunction("FSphere ComputeBoundingSphereForCone(const FVector& ConeOrigin, const FVector& ConeDirection, float ConeRadius, float CosConeAngle, float SinConeAngle)",
		FUNCPR_TRIVIAL(FSphere, FMath::ComputeBoundingSphereForCone, (const FVector&, const FVector&, float, float, float)));

	FAngelscriptBinds::BindGlobalFunction("int32 TruncToInt(float F)", FUNC_TRIVIAL(FMath::TruncToInt));
	FAngelscriptBinds::BindGlobalFunction("float TruncToFloat(float F)", FUNC_TRIVIAL(FMath::TruncToFloat));

	FAngelscriptBinds::BindGlobalFunction("int32 RoundToInt(float F)", FUNC_TRIVIAL(FMath::RoundToInt));
	FAngelscriptBinds::BindGlobalFunction("float RoundToFloat(float F)", FUNC_TRIVIAL(FMath::RoundToFloat));

	FAngelscriptBinds::BindGlobalFunction("int32 FloorToInt(float F)", FUNC_TRIVIAL(FMath::FloorToInt));
	FAngelscriptBinds::BindGlobalFunction("float FloorToFloat(float F)", FUNC_TRIVIAL(FMath::FloorToFloat));

	FAngelscriptBinds::BindGlobalFunction("int32 CeilToInt(float F)", FUNC_TRIVIAL(FMath::CeilToInt));
	FAngelscriptBinds::BindGlobalFunction("float CeilToFloat(float F)", FUNC_TRIVIAL(FMath::CeilToFloat));

	FAngelscriptBinds::BindGlobalFunction("bool IsNaN(float F)", FUNCPR_TRIVIAL(bool, FMath::IsNaN, (float)));
	FAngelscriptBinds::BindGlobalFunction("bool IsFinite(float F)", FUNCPR_TRIVIAL(bool, FMath::IsFinite, (float)));

	FAngelscriptBinds::BindGlobalFunction("bool IsNaN(double F)", FUNCPR_TRIVIAL(bool, FMath::IsNaN, (double)));
	FAngelscriptBinds::BindGlobalFunction("bool IsFinite(double F)", FUNCPR_TRIVIAL(bool, FMath::IsFinite, (double)));

	FAngelscriptBinds::BindGlobalFunction("float InvSqrt(float F)", FUNC_TRIVIAL(FMath::InvSqrt));
	FAngelscriptBinds::BindGlobalFunction("float InvSqrtEst(float F)", FUNC_TRIVIAL(FMath::InvSqrtEst));

	FAngelscriptBinds::BindGlobalFunction("float Fractional(float Value)", FUNC_TRIVIAL(FMath::Fractional));
	FAngelscriptBinds::BindGlobalFunction("float Frac(float Value)", FUNC_TRIVIAL(FMath::Frac));

	FAngelscriptBinds::BindGlobalFunction("float Modf(float InValue, float& OutIntPart)",
	[](float InValue, float& OutIntPart) -> float
	{
		return FMath::Modf(InValue, &OutIntPart);
	});

	FAngelscriptBinds::BindGlobalFunction("double Modf(double InValue, double& OutIntPart)",
	[](double InValue, double& OutIntPart) -> double
	{
		return FMath::Modf(InValue, &OutIntPart);
	});

	FAngelscriptBinds::BindGlobalFunction("float Exp(float Value)", FUNCPR_TRIVIAL(float, FMath::Exp, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Exp2(float Value)", FUNCPR_TRIVIAL(float, FMath::Exp2, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Loge(float Value)", FUNCPR_TRIVIAL(float, FMath::Loge, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Log2(float Value)", FUNCPR_TRIVIAL(float, FMath::Log2, (float)));
	FAngelscriptBinds::BindGlobalFunction("float LogX(float Base, float Value)", FUNCPR_TRIVIAL(float, FMath::LogX, (float, float)));

	FAngelscriptBinds::BindGlobalFunction("float Fmod(float X, float Y)", FUNCPR_TRIVIAL(float, FMath::Fmod, (float, float)));
	FAngelscriptBinds::BindGlobalFunction("float Sin(float Value)", FUNCPR_TRIVIAL(float, FMath::Sin, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Asin(float Value)", FUNCPR_TRIVIAL(float, FMath::Asin, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Sinh(float Value)", FUNCPR_TRIVIAL(float, FMath::Sinh, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Cos(float Value)", FUNCPR_TRIVIAL(float, FMath::Cos, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Acos(float Value)", FUNCPR_TRIVIAL(float, FMath::Acos, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Tan(float Value)", FUNCPR_TRIVIAL(float, FMath::Tan, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Atan(float Value)", FUNCPR_TRIVIAL(float, FMath::Atan, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Atan2(float Y, float X)", FUNCPR_TRIVIAL(float, FMath::Atan2, (float, float)));
	FAngelscriptBinds::BindGlobalFunction("float Sqrt(float Value)", FUNCPR_TRIVIAL(float, FMath::Sqrt, (float)));
	FAngelscriptBinds::BindGlobalFunction("float Pow(float A, float B)", FUNCPR_TRIVIAL(float, FMath::Pow, (float, float)));

	FAngelscriptBinds::BindGlobalFunction("int32 Rand()", FUNC_TRIVIAL(FMath::Rand));
	FAngelscriptBinds::BindGlobalFunction("float FRand()", FUNC_TRIVIAL(FMath::FRand));

	FAngelscriptBinds::BindGlobalFunction("float Abs(float Value)", FUNC_TRIVIAL(FMath::Abs<float>));
	FAngelscriptBinds::BindGlobalFunction("int32 Abs(int32 Value)", FUNC_TRIVIAL(FMath::Abs<int32>));
	FAngelscriptBinds::BindGlobalFunction("double Abs(double Value)", FUNC_TRIVIAL(FMath::Abs<double>));

	FAngelscriptBinds::BindGlobalFunction("float Sign(float Value)", FUNC_TRIVIAL(FMath::Sign<float>));
	FAngelscriptBinds::BindGlobalFunction("int32 Sign(int32 Value)", FUNC_TRIVIAL(FMath::Sign<int32>));
	FAngelscriptBinds::BindGlobalFunction("double Sign(double Value)", FUNC_TRIVIAL(FMath::Sign<double>));

	FAngelscriptBinds::BindGlobalFunction("float Min(float A, float B)", FUNCPR_TRIVIAL(float, FMath::Min<float>, (const float, const float)));
	FAngelscriptBinds::BindGlobalFunction("int32 Min(int32 A, int32 B)", FUNCPR_TRIVIAL(int32, FMath::Min<int32>, (const int32, const int32)));
	FAngelscriptBinds::BindGlobalFunction("double Min(double A, double B)", FUNCPR_TRIVIAL(double, FMath::Min<double>, (const double, const double)));
	FAngelscriptBinds::BindGlobalFunction("FVector Min(const FVector& A, const FVector& B)", [](const FVector& A, const FVector& B)
	{
		return (A.SizeSquared() <= B.SizeSquared()) ? A : B;
	});

	FAngelscriptBinds::BindGlobalFunction("float Max3(float A, float B, float C)", FUNCPR_TRIVIAL(float, FMath::Max3<float>, (const float, const float, const float)));
	FAngelscriptBinds::BindGlobalFunction("float Max(float A, float B)", FUNCPR_TRIVIAL(float, FMath::Max<float>, (const float, const float)));
	FAngelscriptBinds::BindGlobalFunction("int32 Max(int32 A, int32 B)", FUNCPR_TRIVIAL(int32, FMath::Max<int32>, (const int32, const int32)));
	FAngelscriptBinds::BindGlobalFunction("double Max(double A, double B)", FUNCPR_TRIVIAL(double, FMath::Max<double>, (const double, const double)));
	FAngelscriptBinds::BindGlobalFunction("FVector Max(const FVector& A, const FVector& B)", [](const FVector& A, const FVector& B)
	{
		return (A.SizeSquared() >= B.SizeSquared()) ? A : B;
	});

	FAngelscriptBinds::BindGlobalFunction("float Square(float Value)", FUNC_TRIVIAL(FMath::Square<float>));
	FAngelscriptBinds::BindGlobalFunction("int32 Square(int32 Value)", FUNC_TRIVIAL(FMath::Square<int32>));
	FAngelscriptBinds::BindGlobalFunction("double Square(double Value)", FUNC_TRIVIAL(FMath::Square<double>));

	FAngelscriptBinds::BindGlobalFunction("float GetMappedRangeValueClamped(const FVector2D& InputRange, const FVector2D& OutputRange, const float Value)", FUNCPR_TRIVIAL(float, FMath::GetMappedRangeValueClamped, (const FVector2D&, const FVector2D&, const float)));
	FAngelscriptBinds::BindGlobalFunction("float GetMappedRangeValueUnclamped(const FVector2D& InputRange, const FVector2D& OutputRange, const float Value)", FUNCPR_TRIVIAL(float, FMath::GetMappedRangeValueUnclamped, (const FVector2D&, const FVector2D&, const float)));

	FAngelscriptBinds::BindGlobalFunction("float PerlinNoise1D(float X)", FUNC_TRIVIAL(FMath::PerlinNoise1D));
	SCRIPT_BIND_DOCUMENTATION(
	"Generates a 1D Perlin noise from the given value.  Returns a continuous random value between -1.0 and 1.0.\n"
    "@param	Value	The input value that Perlin noise will be generated from.  This is usually a steadily incrementing time value.\n"
    "@return	Perlin noise in the range of -1.0 to 1.0"
    )
	
	FAngelscriptBinds::BindGlobalFunction("float PerlinNoise2D(const FVector2D& Location)", FUNC_TRIVIAL(FMath::PerlinNoise2D));
	SCRIPT_BIND_DOCUMENTATION(
	"Generates a 1D Perlin noise sample at the given location.  Returns a continuous random value between -1.0 and 1.0.\n"
    "@param	Location	Where to sample\n"
    "@return	Perlin noise in the range of -1.0 to 1.0\n"
	)

	FAngelscriptBinds::BindGlobalFunction("float PerlinNoise3D(const FVector& Location)", FUNC_TRIVIAL(FMath::PerlinNoise3D));
	SCRIPT_BIND_DOCUMENTATION(
	"Generates a 3D Perlin noise sample at the given location.  Returns a continuous random value between -1.0 and 1.0.\n"
    "@param	Location	Where to sample\n"
    "@return	Perlin noise in the range of -1.0 to 1.0"
	)


	FAngelscriptBinds::BindGlobalFunction("float GridSnap(float Location, float Grid)", FUNCPR_TRIVIAL(float, FMath::GridSnap, (float, float)));
	FAngelscriptBinds::BindGlobalFunction("double GridSnap(double Location, double Grid)", FUNCPR_TRIVIAL(double, FMath::GridSnap, (double, double)));

	FAngelscriptBinds::BindGlobalFunction("bool SegmentIntersection2D(const FVector& SegmentStartA, const FVector& SegmentEndA, const FVector& SegmentStartB, const FVector& SegmentEndB, FVector& out_IntersectionPoint)", FUNC_TRIVIAL(FMath::SegmentIntersection2D));
	SCRIPT_BIND_DOCUMENTATION(
	"Returns true if there is an intersection between the segment specified by SegmentStartA and SegmentEndA, and\n"
    "the segment specified by SegmentStartB and SegmentEndB, in 2D space. If there is an intersection, the point is placed in out_IntersectionPoint\n"
    "@param SegmentStartA - start point of first segment\n"
    "@param SegmentEndA   - end point of first segment\n"
    "@param SegmentStartB - start point of second segment\n"
    "@param SegmentEndB   - end point of second segment\n"
    "@param out_IntersectionPoint - out var for the intersection point (if any)\n"
    "@return true if intersection occurred"
    )

	FAngelscriptBinds::BindGlobalFunction("float FloatSpringInterp(float Current, float Target, FFloatSpringState& SpringState, float Stiffness, float CriticalDampingFactor, float DeltaTime, float Mass = 1.f)",
	[](float Current, float Target, FFloatSpringState& SpringState, float Stiffness, float CriticalDampingFactor, float DeltaTime, float Mass = 1.f) -> float
	{
		return UKismetMathLibrary::FloatSpringInterp(Current, Target, SpringState, Stiffness, CriticalDampingFactor, DeltaTime, Mass);
	});
	SCRIPT_BIND_DOCUMENTATION(
		"Uses a simple spring model to interpolate a float from Current to Target.\n"
		"@param Current				Current value\n"
		"@param Target				Target value\n"
		"@param SpringState			Data related to spring model (velocity, error, etc..) - Create a unique variable per spring\n"
		"@param Stiffness				How stiff the spring model is (more stiffness means more oscillation around the target value)\n"
		"@param CriticalDampingFactor	How much damping to apply to the spring (0 means no damping, 1 means critically damped which means no oscillation)\n"
		"@param Mass					Multiplier that acts like mass on a spring")


	// Ease float
	FAngelscriptBinds::BindGlobalFunction("float EaseIn(const float& A, const float& B, float Alpha, float Exp)", [](const float& A, const float& B, float Alpha, float Exp)
	{
		return FMath::Lerp(A, B, FMath::InterpEaseIn<float>(0.f, 1.f, Alpha, Exp));
	});

	FAngelscriptBinds::BindGlobalFunction("float EaseOut(const float& A, const float& B, float Alpha, float Exp)", [](const float& A, const float& B, float Alpha, float Exp)
	{
		return FMath::Lerp(A, B, FMath::InterpEaseOut<float>(0.f, 1.f, Alpha, Exp));
	});
	
	FAngelscriptBinds::BindGlobalFunction("float EaseInOut(const float& A, const float& B, float Alpha, float Exp)", [](const float& A, const float& B, float Alpha, float Exp)
	{
		return FMath::Lerp(A, B, FMath::InterpEaseInOut<float>(0.f, 1.f, Alpha, Exp));
	});

	FAngelscriptBinds::BindGlobalFunction("float SinusoidalIn(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpSinIn<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float SinusoidalOut(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpSinOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float SinusoidalInOut(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpSinInOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float ExpoIn(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpExpoIn<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float ExpoOut(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpExpoOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float ExpoInOut(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpExpoInOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float CircularIn(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpCircularIn<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float CircularOut(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpCircularOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("float CircularInOut(const float& A, const float& B, float Alpha)", [](const float& A, const float& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpCircularInOut<float>(0.f, 1.f, Alpha));
	});


	// Ease Vector
	FAngelscriptBinds::BindGlobalFunction("FVector EaseIn(const FVector& A, const FVector& B, float Alpha, float Exp)", [](const FVector& A, const FVector& B, float Alpha, float Exp)
	{
		return FMath::Lerp(A, B, FMath::InterpEaseIn<float>(0.f, 1.f, Alpha, Exp));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector EaseOut(const FVector& A, const FVector& B, float Alpha, float Exp)", [](const FVector& A, const FVector& B, float Alpha, float Exp)
	{
		return FMath::Lerp(A, B, FMath::InterpEaseOut<float>(0.f, 1.f, Alpha, Exp));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector EaseInOut(const FVector& A, const FVector& B, float Alpha, float Exp)", [](const FVector& A, const FVector& B, float Alpha, float Exp)
	{
		return FMath::Lerp(A, B, FMath::InterpEaseInOut<float>(0.f, 1.f, Alpha, Exp));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector SinusoidalIn(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpSinIn<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector SinusoidalOut(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpSinOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector SinusoidalInOut(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpSinInOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector ExpoIn(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpExpoIn<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector ExpoOut(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpExpoOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector ExpoInOut(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpExpoInOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector CircularIn(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpCircularIn<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector CircularOut(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpCircularOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("FVector CircularInOut(const FVector& A, const FVector& B, float Alpha)", [](const FVector& A, const FVector& B, float Alpha)
	{
		return FMath::Lerp(A, B, FMath::InterpCircularInOut<float>(0.f, 1.f, Alpha));
	});

	FAngelscriptBinds::BindGlobalFunction("bool IsPointInBox(const FVector& Point, const FVector& BoxOrigin, const FVector& BoxExtent)",
	[](const FVector& Point, const FVector& BoxOrigin, const FVector& BoxExtent) -> bool
	{
		return UKismetMathLibrary::IsPointInBox(Point, BoxOrigin, BoxExtent);
	});

	FAngelscriptBinds::BindGlobalFunction("bool IsPointInBoxWithTransform(const FVector& Point, const FTransform& BoxWorldTransform, const FVector& BoxExtent)",
	[](const FVector& Point, const FTransform& BoxWorldTransform, const FVector& BoxExtent) -> bool
	{
		return UKismetMathLibrary::IsPointInBoxWithTransform(Point, BoxWorldTransform, BoxExtent);
	});

	FAngelscriptBinds::BindGlobalFunction("void FindNearestPointsOnLineSegments(FVector Segment1Start, FVector Segment1End, FVector Segment2Start, FVector Segment2End, FVector& Segment1Point, FVector& Segment2Point)",
	[](FVector Segment1Start, FVector Segment1End, FVector Segment2Start, FVector Segment2End, FVector& Segment1Point, FVector& Segment2Point)
	{
		return UKismetMathLibrary::FindNearestPointsOnLineSegments(Segment1Start, Segment1End, Segment2Start, Segment2End, Segment1Point, Segment2Point);
	});

	FAngelscriptBinds::BindGlobalFunction("float NormalizeToRange(float Value, float RangeMin, float RangeMax)", FUNC_TRIVIAL(UKismetMathLibrary::NormalizeToRange));
});
