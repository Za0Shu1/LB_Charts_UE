#pragma once

#include "PieChart/LBPieChart.h"

namespace LBCharts
{
struct FPieSlice
{
	int32 Index;
	double Start;
	double End;
	double RadiusRatio;
	double Share;

	double MidAngle() const { return (Start + End) * 0.5; }
};

// Both the mesh and the hit test use the radii where a ray intersects this shape.
struct FPieSliceShape
{
	FPieSliceShape(const FPieSlice& Slice, double InnerRadius, double OuterRadius, double CornerRadius);

	FVector2D GetRadii(double Angle) const;
	void SampleAngles(double PixelsPerUnit, TArray<double>& Angles) const;

private:
	double Start;
	double End;
	double Inner;
	double Outer;
	double Corner;
	double InnerTangent = 0.0;
	double OuterTangent = 0.0;
};

double WrapPieAngle(double Angle);
FVector2D PieDirection(double Angle);
TArray<FPieSlice> BuildPieSlices(TArrayView<const FLBPieItem> Items, const FLBPieChartStyle& Style, const TSet<int32>& Hidden);
}
