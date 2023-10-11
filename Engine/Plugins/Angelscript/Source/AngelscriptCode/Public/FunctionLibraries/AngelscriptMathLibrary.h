#pragma once
#include "MatrixTypes.h"
#include "AngelscriptManager.h"
#include "AngelscriptMathLibrary.generated.h"

UCLASS(Meta = (ScriptName = "Math"))
class UAngelscriptMathLibrary : public UObject
{
	GENERATED_BODY()

public:
	
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptName = "SinCos"))
	static void SinCos_32(float& ScalarSin, float& ScalarCos, float Value)
	{
		FMath::SinCos(&ScalarSin, &ScalarCos, Value);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptName = "SinCos"))
	static void SinCos_64(double& ScalarSin, double& ScalarCos, double Value)
	{
		FMath::SinCos(&ScalarSin, &ScalarCos, Value);
	}

	// Lerp between two rotators along the shortest path between them. Uses a quaternion slerp internally. 
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FRotator LerpShortestPath(const FRotator& A, const FRotator& B, double Alpha)
	{
		FQuat AQuat(A);
		FQuat BQuat(B);
		FQuat Result = FQuat::Slerp(AQuat, BQuat, Alpha);
		Result.Normalize();
		return Result.Rotator();
	}

	// Interp between two rotators along the shortest path between them. Uses a quaternion interp internally.
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FRotator RInterpShortestPathTo(const FRotator& Current, const FRotator& Target, float DeltaTime, float InterpSpeed)
	{
		FQuat AQuat(Current);
		FQuat BQuat(Target);
		FQuat Result = FMath::QInterpTo(AQuat, BQuat, DeltaTime, InterpSpeed);
		Result.Normalize();
		return Result.Rotator();
	}

	// Interp with constant speed between two rotators along the shortest path between them. Uses a quaternion interp internally.
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FRotator RInterpConstantShortestPathTo(const FRotator& Current, const FRotator& Target, float DeltaTime, float InterpSpeedDegrees)
	{
		FQuat AQuat(Current);
		FQuat BQuat(Target);
		FQuat Result = FMath::QInterpConstantTo(AQuat, BQuat, DeltaTime, FMath::DegreesToRadians(InterpSpeedDegrees));
		Result.Normalize();
		return Result.Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static bool LineBoxIntersection(const FBox& Box, const FVector& Start, const FVector& End)
	{
		return FMath::LineBoxIntersection(Box, Start, End, End - Start);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptName = "Modf", ScriptNoDiscard))
	static float Modf_32(float InValue, float& OutIntPart)
	{
		return FMath::Modf(InValue, &OutIntPart);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptName = "Modf", ScriptNoDiscard))
	static double Modf_64(double InValue, double& OutIntPart)
	{
		return FMath::Modf(InValue, &OutIntPart);
	}
};

UCLASS(Meta = (ScriptMixin = "FVector"))
class UAngelscriptFVectorMixinLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static double Size2D(const FVector& Vector, const FVector& UpDirection)
	{
		return FVector::VectorPlaneProject(Vector, UpDirection).Size();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static double SizeSquared2D(const FVector& Vector, const FVector& UpDirection)
	{
		return FVector::VectorPlaneProject(Vector, UpDirection).SizeSquared();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector PointPlaneProject(const FVector& Vector, const FVector& PlaneBase, const FVector& PlaneNormal)
	{
		return FVector::PointPlaneProject(Vector, PlaneBase, PlaneNormal);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static double Dist2D(const FVector& Vector, const FVector& Other, const FVector& UpDirection)
	{
		return FMath::Sqrt(FVector::DistSquaredXY(FVector::VectorPlaneProject(Vector, UpDirection), FVector::VectorPlaneProject(Other, UpDirection)));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static double DistSquared2D(const FVector& Vector, const FVector& Other, const FVector& UpDirection)
	{
		return FVector::DistSquaredXY(FVector::VectorPlaneProject(Vector, UpDirection), FVector::VectorPlaneProject(Other, UpDirection));
	}

	// Get the angle in radians between two vectors. Vectors are not assumed to be normalized.
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static double AngularDistance(const FVector& A, const FVector& B)
	{
		return FMath::Acos(FVector::DotProduct(A, B) / FMath::Sqrt(A.SizeSquared() * B.SizeSquared()));
	}

	// Get the angle in radians between two normal vectors. Both vectors are assumed to be unit length, or a wrong value will be returned.
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static double AngularDistanceForNormals(const FVector& A, const FVector& B)
	{
		return FMath::Acos(FVector::DotProduct(A, B));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector ConstrainToPlane(const FVector& Vector, const FVector& PlaneUp)
	{
		return FVector::VectorPlaneProject(Vector, PlaneUp);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector ConstrainToDirection(const FVector& Vector, const FVector& Direction)
	{
		return Direction * FVector::DotProduct(Vector, Direction);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FString ToColorString(const FVector& Vector)
	{
		FString XString = FString::Printf(TEXT("<Red>X=%3.3f </>"), Vector.X);
		FString YString = FString::Printf(TEXT("<Green>Y=%3.3f </>"), Vector.Y);
		FString ZString = FString::Printf(TEXT("<Blue>Z=%3.3f </>"), Vector.Z);
		return XString + YString + ZString;
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector MoveTowards(const FVector& Vector, const FVector& Target, double StepSize)
	{
		return FMath::VInterpConstantTo(Vector, Target, StepSize, 1.0f);
	}
};

UCLASS(Meta = (ScriptMixin = "FVector3f"))
class UAngelscriptFVector3fMixinLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static float Size2D(const FVector3f& Vector, const FVector3f& UpDirection)
	{
		return FVector3f::VectorPlaneProject(Vector, UpDirection).Size();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static float SizeSquared2D(const FVector3f& Vector, const FVector3f& UpDirection)
	{
		return FVector3f::VectorPlaneProject(Vector, UpDirection).SizeSquared();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector3f PointPlaneProject(const FVector3f& Vector, const FVector3f& PlaneBase, const FVector3f& PlaneNormal)
	{
		return FVector3f::PointPlaneProject(Vector, PlaneBase, PlaneNormal);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static float Dist2D(const FVector3f& Vector, const FVector3f& Other, const FVector3f& UpDirection)
	{
		return FMath::Sqrt(FVector3f::DistSquaredXY(FVector3f::VectorPlaneProject(Vector, UpDirection), FVector3f::VectorPlaneProject(Other, UpDirection)));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static float DistSquared2D(const FVector3f& Vector, const FVector3f& Other, const FVector3f& UpDirection)
	{
		return FVector3f::DistSquaredXY(FVector3f::VectorPlaneProject(Vector, UpDirection), FVector3f::VectorPlaneProject(Other, UpDirection));
	}

	// Get the angle in radians between two vectors. Vectors are not assumed to be normalized.
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static float AngularDistance(const FVector3f& A, const FVector3f& B)
	{
		return FMath::Acos(FVector3f::DotProduct(A, B) / FMath::Sqrt(A.SizeSquared() * B.SizeSquared()));
	}

	// Get the angle in radians between two normal vectors. Both vectors are assumed to be unit length, or a wrong value will be returned.
	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static float AngularDistanceForNormals(const FVector3f& A, const FVector3f& B)
	{
		return FMath::Acos(FVector3f::DotProduct(A, B));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector3f ConstrainToPlane(const FVector3f& Vector, const FVector3f& PlaneUp)
	{
		return FVector3f::VectorPlaneProject(Vector, PlaneUp);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector3f ConstrainToDirection(const FVector3f& Vector, const FVector3f& Direction)
	{
		return Direction * FVector3f::DotProduct(Vector, Direction);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FString ToColorString(const FVector3f& Vector)
	{
		FString XString = FString::Printf(TEXT("<Red>X=%3.3f </>"), Vector.X);
		FString YString = FString::Printf(TEXT("<Green>Y=%3.3f </>"), Vector.Y);
		FString ZString = FString::Printf(TEXT("<Blue>Z=%3.3f </>"), Vector.Z);
		return XString + YString + ZString;
	}
};

UCLASS(Meta = (ScriptMixin = "FRotator", ScriptName = "FRotator"))
class UAngelscriptFRotatorLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FRotator MakeFromAxes(const FVector& Forward, const FVector& Right, const FVector& Up)
	{
		return FMatrix(Forward.GetSafeNormal(), Right.GetSafeNormal(), Up.GetSafeNormal(), FVector::ZeroVector).Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector GetForwardVector(const FRotator& Rotator)
	{
		return Rotator.Vector();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector GetRightVector(const FRotator& Rotator)
	{
		return FRotationMatrix(Rotator).GetScaledAxis(EAxis::Y);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector GetUpVector(const FRotator& Rotator)
	{
		return FRotationMatrix(Rotator).GetScaledAxis(EAxis::Z);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FRotator Compose(const FRotator& A, const FRotator& B)
	{
		const FQuat AQuat(A);
		const FQuat BQuat(B);

		return FRotator(BQuat*AQuat);
	}
};

UCLASS(Meta = (ScriptMixin = "FRotator3f", ScriptName = "FRotator3f"))
class UAngelscriptFRotator3fLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FRotator3f MakeFromAxes(const FVector3f& Forward, const FVector3f& Right, const FVector3f& Up)
	{
		return FMatrix44f(Forward.GetSafeNormal(), Right.GetSafeNormal(), Up.GetSafeNormal(), FVector3f::ZeroVector).Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector3f GetForwardVector(const FRotator3f& Rotator)
	{
		return Rotator.Vector();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector3f GetRightVector(const FRotator3f& Rotator)
	{
		return FRotationMatrix44f(Rotator).GetScaledAxis(EAxis::Y);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FVector3f GetUpVector(const FRotator3f& Rotator)
	{
		return FRotationMatrix44f(Rotator).GetScaledAxis(EAxis::Z);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FRotator3f Compose(const FRotator3f& A, const FRotator3f& B)
	{
		const FQuat4f AQuat(A);
		const FQuat4f BQuat(B);

		return FRotator3f(BQuat*AQuat);
	}
};

UCLASS(Meta = (ScriptMixin = "FQuat", ScriptName = "FQuat"))
class UAngelscriptFQuatLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromX(const FVector& XAxis)
	{
		return FRotationMatrix::MakeFromX(XAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromY(const FVector& YAxis)
	{
		return FRotationMatrix::MakeFromY(YAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromZ(const FVector& ZAxis)
	{
		return FRotationMatrix::MakeFromZ(ZAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromXY(const FVector& XAxis, const FVector& YAxis)
	{
		return FRotationMatrix::MakeFromXY(XAxis, YAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromXZ(const FVector& XAxis, const FVector& ZAxis)
	{
		return FRotationMatrix::MakeFromXZ(XAxis, ZAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromYX(const FVector& YAxis, const FVector& XAxis)
	{
		return FRotationMatrix::MakeFromYX(YAxis, XAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromYZ(const FVector& YAxis, const FVector& ZAxis)
	{
		return FRotationMatrix::MakeFromYZ(YAxis, ZAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromZX(const FVector& ZAxis, const FVector& XAxis)
	{
		return FRotationMatrix::MakeFromZX(ZAxis, XAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromZY(const FVector& ZAxis, const FVector& YAxis)
	{
		return FRotationMatrix::MakeFromZY(ZAxis, YAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat MakeFromAxes(const FVector& Forward, const FVector& Right, const FVector& Up)
	{
		return FMatrix(Forward.GetSafeNormal(), Right.GetSafeNormal(), Up.GetSafeNormal(), FVector::ZeroVector).ToQuat();
	}
};

UCLASS(Meta = (ScriptMixin = "FQuat4f", ScriptName = "FQuat4f"))
class UAngelscriptFQuat4fLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromX(const FVector3f& XAxis)
	{
		return FRotationMatrix44f::MakeFromX(XAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromY(const FVector3f& YAxis)
	{
		return FRotationMatrix44f::MakeFromY(YAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromZ(const FVector3f& ZAxis)
	{
		return FRotationMatrix44f::MakeFromZ(ZAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromXY(const FVector3f& XAxis, const FVector3f& YAxis)
	{
		return FRotationMatrix44f::MakeFromXY(XAxis, YAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromXZ(const FVector3f& XAxis, const FVector3f& ZAxis)
	{
		return FRotationMatrix44f::MakeFromXZ(XAxis, ZAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromYX(const FVector3f& YAxis, const FVector3f& XAxis)
	{
		return FRotationMatrix44f::MakeFromYX(YAxis, XAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromYZ(const FVector3f& YAxis, const FVector3f& ZAxis)
	{
		return FRotationMatrix44f::MakeFromYZ(YAxis, ZAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromZX(const FVector3f& ZAxis, const FVector3f& XAxis)
	{
		return FRotationMatrix44f::MakeFromZX(ZAxis, XAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromZY(const FVector3f& ZAxis, const FVector3f& YAxis)
	{
		return FRotationMatrix44f::MakeFromZY(ZAxis, YAxis).ToQuat();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FQuat4f MakeFromAxes(const FVector3f& Forward, const FVector3f& Right, const FVector3f& Up)
	{
		return FMatrix44f(Forward.GetSafeNormal(), Right.GetSafeNormal(), Up.GetSafeNormal(), FVector3f::ZeroVector).ToQuat();
	}
};

UCLASS(Meta = (ScriptMixin = "FTransform", ScriptName = "FTransform"))
class UAngelscriptFTransformLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static void Blend(FTransform& Transform, const FTransform& Atom1, const FTransform& Atom2, double Alpha)
	{
		Transform.Blend(Atom1, Atom2, (float)Alpha);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static void BlendWith(FTransform& Transform, const FTransform& OtherAtom, double Alpha)
	{
		return Transform.BlendWith(OtherAtom, (float)Alpha);
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FRotator TransformRotation(const FTransform& Transform, const FRotator& R)
	{
		return Transform.TransformRotation(R.Quaternion()).Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FRotator InverseTransformRotation(const FTransform& Transform, const FRotator& R)
	{
		return Transform.InverseTransformRotation(R.Quaternion()).Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, NotAngelscriptProperty))
	static void SetRotation(FTransform& Transform, const FRotator& NewRotation)
	{
		Transform.SetRotation(NewRotation.Quaternion());
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform MakeFromXY(const FVector& XAxis, const FVector& YAxis)
	{
		return FTransform(FRotationMatrix::MakeFromXY(XAxis, YAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform MakeFromXZ(const FVector& XAxis, const FVector& ZAxis)
	{
		return FTransform(FRotationMatrix::MakeFromXZ(XAxis, ZAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform MakeFromYX(const FVector& YAxis, const FVector& XAxis)
	{
		return FTransform(FRotationMatrix::MakeFromYX(YAxis, XAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform MakeFromYZ(const FVector& YAxis, const FVector& ZAxis)
	{
		return FTransform(FRotationMatrix::MakeFromYZ(YAxis, ZAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform MakeFromZX(const FVector& ZAxis, const FVector& XAxis)
	{
		return FTransform(FRotationMatrix::MakeFromZX(ZAxis, XAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform MakeFromZY(const FVector& ZAxis, const FVector& YAxis)
	{
		return FTransform(FRotationMatrix::MakeFromZY(ZAxis, YAxis));
	}
};

UCLASS(Meta = (ScriptMixin = "FTransform3f", ScriptName = "FTransform3f"))
class UAngelscriptFTransform3fLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FRotator3f TransformRotation(const FTransform3f& Transform, const FRotator3f& R)
	{
		return Transform.TransformRotation(R.Quaternion()).Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static FRotator3f InverseTransformRotation(const FTransform3f& Transform, const FRotator3f& R)
	{
		return Transform.InverseTransformRotation(R.Quaternion()).Rotator();
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial))
	static void SetRotation(FTransform3f& Transform, const FRotator3f& NewRotation)
	{
		Transform.SetRotation(NewRotation.Quaternion());
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform3f MakeFromXY(const FVector3f& XAxis, const FVector3f& YAxis)
	{
		return FTransform3f(FRotationMatrix44f::MakeFromXY(XAxis, YAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform3f MakeFromXZ(const FVector3f& XAxis, const FVector3f& ZAxis)
	{
		return FTransform3f(FRotationMatrix44f::MakeFromXZ(XAxis, ZAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform3f MakeFromYX(const FVector3f& YAxis, const FVector3f& XAxis)
	{
		return FTransform3f(FRotationMatrix44f::MakeFromYX(YAxis, XAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform3f MakeFromYZ(const FVector3f& YAxis, const FVector3f& ZAxis)
	{
		return FTransform3f(FRotationMatrix44f::MakeFromYZ(YAxis, ZAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform3f MakeFromZX(const FVector3f& ZAxis, const FVector3f& XAxis)
	{
		return FTransform3f(FRotationMatrix44f::MakeFromZX(ZAxis, XAxis));
	}

	UFUNCTION(ScriptCallable, Meta = (ScriptTrivial, ScriptNoDiscard))
	static FTransform3f MakeFromZY(const FVector3f& ZAxis, const FVector3f& YAxis)
	{
		return FTransform3f(FRotationMatrix44f::MakeFromZY(ZAxis, YAxis));
	}
};
