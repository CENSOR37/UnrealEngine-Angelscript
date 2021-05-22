#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"
#include "AngelscriptDocs.h"

FAngelscriptBinds::FBind Bind_FPlane(FAngelscriptBinds::EOrder::Late, []
{
	auto FPlane_ = FAngelscriptBinds::ExistingClass("FPlane");

	FPlane_.Constructor("void f(FVector InLocation, FVector InNormal)", [](FHitResult* Address, const FVector& InLocation, const FVector& InNormal)
	{
		new(Address) FPlane(InLocation, InNormal);
	});

	FPlane_.Constructor("void f(FVector PointA, FVector PointB, FVector PointC)", [](FHitResult* Address, const FVector& PointA, const FVector& PointB, const FVector& PointC)
	{
	    new(Address) FPlane(PointA, PointB, PointC);
	});

	FPlane_.Method("float PlaneDot(FVector Location) const", METHOD_TRIVIAL(FPlane, PlaneDot));
	FPlane_.Method("FVector GetOrigin() const", METHOD_TRIVIAL(FPlane, GetOrigin));
	FPlane_.Method("FVector GetNormal() const", METHOD_TRIVIAL(FPlane, GetNormal));

	FPlane_.Method("bool SegmentPlaneIntersection(FVector StartPoint, FVector EndPoint, FVector& OutIntersectionPoint) const",
	[](const FPlane& Plane, const FVector& StartPoint, const FVector& EndPoint, FVector& OutIntersectionPoint)
	{
	    return FMath::SegmentPlaneIntersection(StartPoint, EndPoint, Plane, OutIntersectionPoint);
	});
	SCRIPT_BIND_DOCUMENTATION(
	"Returns true if there is an intersection between the segment specified by StartPoint and Endpoint, and"
    "the plane on which polygon Plane lies. If there is an intersection, the point is placed in out_IntersectionPoint"
    "@param StartPoint - start point of segment"
    "@param EndPoint   - end point of segment"
    "@param OutIntersectionPoint - the point on the segment that intersects the mesh (if any)"
    "@return true if intersection occurred"
	);

});