#pragma once

#include "LBBarData.h"
#include "../Common/LBChartPlot.h"

namespace LBCharts
{
struct FBarValueScale
{
	FValueAxis Axis;
	TArray<FTickLabel, TInlineAllocator<12>> Labels;
	double LabelWidth = 0.0;
};

struct FBarPlot
{
	FBarValueScale Primary;
	TOptional<FBarValueScale> Secondary;
	FSlateRect Bounds;
	bool bHorizontal;
	double TextHeight;

	FCategoryAxis MakeCategoryAxis(int32 Count) const;
	int32 HitCategory(FVector2D Pointer, int32 Count) const;
	double MapValue(double Value, bool bRightAxis = false) const;
	FVector2f Position(double Category, double ValuePosition) const;
	FSlateRect Rectangle(double CategoryMin, double CategoryMax, double ValueA, double ValueB) const;
};

TOptional<FBarPlot> MakeBarPlot(FVector2D Size, TArrayView<const FText> Categories, const FBarData& Data,
	bool bHorizontal, const FText& LeftUnit, const FText& RightUnit, double TopInset,
	const FSlateFontInfo& Font, const FSlateFontMeasure& Measure);

void DrawBarAxes(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry, const FBarPlot& Plot,
	TArrayView<const FText> Categories, const FSlateFontInfo& Font, const FSlateFontMeasure& Measure,
	const FLBBarChartStyle& ChartStyle, ESlateDrawEffect Effects, FLinearColor Tint);
}
