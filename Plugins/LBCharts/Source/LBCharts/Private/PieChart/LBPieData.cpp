#include "LBPieData.h"

namespace LBCharts
{
double WrapPieAngle(double Angle)
{
	const double Wrapped = FMath::Fmod(Angle, 360.0);
	return Wrapped < 0.0 ? Wrapped + 360.0 : Wrapped;
}

FVector2D PieDirection(double Angle)
{
	const double Radians = FMath::DegreesToRadians(Angle);
	return FVector2D(FMath::Sin(Radians), -FMath::Cos(Radians));
}

FPieSliceShape::FPieSliceShape(const FPieSlice& Slice, double InnerRadius, double OuterRadius, double CornerRadius)
	: Start(Slice.Start), End(Slice.End), Inner(InnerRadius), Outer(OuterRadius), Corner(0.0)
{
	const double Span = End - Start;
	if (CornerRadius <= 0.0 || Span >= 360.0 - UE_DOUBLE_KINDA_SMALL_NUMBER || Outer <= Inner)
	{
		return;
	}

	// A fillet center is one corner radius from the radial side and from the arc.
	const double Side = FMath::Sin(FMath::DegreesToRadians(FMath::Min(Span * 0.5, 90.0)));
	Corner = FMath::Min3(CornerRadius, (Outer - Inner) * 0.5, Outer * Side / (1.0 + Side));
	if (Inner > 0.0 && Side < 1.0)
	{
		Corner = FMath::Min(Corner, Inner * Side / (1.0 - Side));
	}
	if (Corner > UE_DOUBLE_SMALL_NUMBER)
	{
		InnerTangent = Inner > 0.0 ? FMath::Asin(Corner / (Inner + Corner)) : 0.0;
		OuterTangent = FMath::Asin(Corner / (Outer - Corner));
	}
}

FVector2D FPieSliceShape::GetRadii(double Angle) const
{
	const double FromSide = FMath::DegreesToRadians(FMath::Max(0.0, FMath::Min(Angle - Start, End - Angle)));
	const auto IntersectFillet = [&](double Center, double Tangent, double Sign)
	{
		const double Offset = Tangent - FromSide;
		const double Perpendicular = Center * FMath::Sin(Offset);
		return Center * FMath::Cos(Offset) + Sign * FMath::Sqrt(FMath::Max(0.0, Corner * Corner - Perpendicular * Perpendicular));
	};
	const double MinRadius = FromSide < InnerTangent ? IntersectFillet(Inner + Corner, InnerTangent, -1.0) : Inner;
	const double MaxRadius = FromSide < OuterTangent ? IntersectFillet(Outer - Corner, OuterTangent, 1.0) : Outer;
	return FVector2D(MinRadius, MaxRadius);
}

void FPieSliceShape::SampleAngles(double PixelsPerUnit, TArray<double>& Angles) const
{
	const double Span = End - Start;
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(FMath::DegreesToRadians(Span) * Outer * PixelsPerUnit / 2.5), 6, 768);
	Angles.Reset(Steps + 1);
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		Angles.Add(FMath::Lerp(Start, End, static_cast<double>(Step) / Steps));
	}
	if (Corner <= UE_DOUBLE_SMALL_NUMBER)
	{
		return;
	}

	// Sample in the fillet's own angle. Uniform polar steps skip most of the curve near the side.
	const auto AddFillet = [&](double Center, double Tangent, double LastNormal)
	{
		const double CenterX = Center * FMath::Cos(Tangent);
		const double FirstNormal = -UE_DOUBLE_HALF_PI;
		const int32 Count = FMath::Clamp(FMath::CeilToInt32(FMath::Abs(LastNormal - FirstNormal) * Corner * PixelsPerUnit), 4, 64);
		for (int32 Point = 1; Point <= Count; ++Point)
		{
			const double Normal = FMath::Lerp(FirstNormal, LastNormal, static_cast<double>(Point) / Count);
			const double Offset = FMath::RadiansToDegrees(FMath::Atan2(Corner * (1.0 + FMath::Sin(Normal)),
				CenterX + Corner * FMath::Cos(Normal)));
			Angles.Add(Start + Offset);
			Angles.Add(End - Offset);
		}
	};
	AddFillet(Outer - Corner, OuterTangent, OuterTangent);
	if (InnerTangent > 0.0)
	{
		AddFillet(Inner + Corner, InnerTangent, InnerTangent - UE_DOUBLE_PI);
	}
	Angles.Sort();
	for (int32 Index = Angles.Num() - 1; Index > 0; --Index)
	{
		if (FMath::IsNearlyEqual(Angles[Index], Angles[Index - 1], UE_DOUBLE_SMALL_NUMBER))
		{
			Angles.RemoveAt(Index, 1, EAllowShrinking::No);
		}
	}
}

TArray<FPieSlice> BuildPieSlices(TArrayView<const FLBPieItem> Items, const FLBPieChartStyle& Style, const TSet<int32>& Hidden)
{
	TArray<int32> Visible;
	double Sum = 0.0;
	double Largest = 0.0;
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const double Value = Items[Index].Value;
		if (Value > 0.0 && FMath::IsFinite(Value) && !Hidden.Contains(Index))
		{
			Visible.Add(Index);
			Sum += Value;
			Largest = FMath::Max(Largest, Value);
		}
	}

	TArray<FPieSlice> Result;
	Result.Reserve(Visible.Num());
	const bool bRose = Style.Layout == ELBPieLayout::RoseArea;
	double Angle = WrapPieAngle(Style.StartAngle);
	for (int32 Index : Visible)
	{
		const double Share = Items[Index].Value / Sum;
		const double Span = Style.SweepAngle * (bRose ? 1.0 / Visible.Num() : Share);
		const bool bFullCircle = Span >= 360.0;
		const double Padding = bFullCircle ? 0.0 : FMath::Min(static_cast<double>(Style.GapAngle), Span * 0.8) * 0.5;
		const double RadiusRatio = bRose ? Items[Index].Value / Largest : 1.0;
		Result.Add({Index, Angle + Padding, Angle + Span - Padding, RadiusRatio, Share});
		Angle += Span;
	}
	return Result;
}
}
